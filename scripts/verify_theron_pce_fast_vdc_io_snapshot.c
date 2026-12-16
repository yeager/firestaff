/* Verify a bounded PCE Fast CPU-port stream against its same-frame VRAM.
 * Build with src/theron/theron_v1_vdc_write_transport.c and -Iinclude.
 * This checks touched words only. DMA and untouched words are outside scope.
 */
#include "theron_v1_vdc_write_transport.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_WRITES = 2097152 };

static int read_line(FILE *file, char *line, size_t capacity)
{
    size_t n;
    if (!fgets(line, (int)capacity, file)) return 0;
    n = strlen(line);
    if (!n || line[n - 1] != '\n') return -1;
    line[n - 1] = '\0';
    return 1;
}

static int receipt_timestamp(const char *path, unsigned *timestamp)
{
    FILE *f = fopen(path, "rb");
    char line[512];
    unsigned frame = 0, input = 0;
    int boundary = 0, have_time = 0, status;
    if (!f) return 0;
    if (read_line(f, line, sizeof(line)) != 1 ||
        strcmp(line, "FIRESTAFF_THERON_PCE_FAST_VDC_FRAME_RECEIPT_V1")) {
        fclose(f); return 0;
    }
    while ((status = read_line(f, line, sizeof(line))) == 1) {
        if (!strcmp(line, "capture_boundary=after_VDC_RunFrame")) boundary++;
        else if (sscanf(line, "rendered_frame=%u", &frame) == 1) {}
        else if (sscanf(line, "input_script_frame=%u", &input) == 1) {}
        else if (sscanf(line, "cpu_timestamp=%u", timestamp) == 1) have_time++;
    }
    fclose(f);
    return status == 0 && boundary == 1 && have_time == 1 && frame && frame == input;
}

int main(int argc, char **argv)
{
    static uint8_t replay[THERON_V1_VDC_VRAM_BYTES];
    static unsigned char touched[THERON_V1_VDC_VRAM_WORDS], snapshot[65536];
    Theron_V1_VdcWriteTransport transport = {{0}, 0, 0};
    FILE *trace = NULL, *vram = NULL;
    char line[512];
    unsigned count = 0, commits = 0, words = 0, mismatches = 0, time = 0;
    int status, boundary = 0, result = 1;
    const char *error = "arguments or receipt";
    if (argc != 4) goto done;
    if (!receipt_timestamp(argv[3], &time)) goto done;
    error = "snapshot";
    vram = fopen(argv[2], "rb");
    if (!vram || fread(snapshot, 1, sizeof(snapshot), vram) != sizeof(snapshot) ||
        fgetc(vram) != EOF) goto done;
    fclose(vram); vram = NULL;
    error = "trace header";
    trace = fopen(argv[1], "rb");
    if (!trace || read_line(trace, line, sizeof(line)) != 1 ||
        strcmp(line, "FIRESTAFF_THERON_VDC_IO_TRACE_V1") ||
        read_line(trace, line, sizeof(line)) != 1 ||
        strcmp(line, "source=mednafen-pce-fast-instrumented-vdc-io")) goto done;
    error = "trace record or boundary";
    while ((status = read_line(trace, line, sizeof(line))) == 1) {
        unsigned seq, timestamp, logical, physical, value, pc, physical_pc, a, x, y;
        int n = 0;
        uint16_t address;
        if (boundary) goto done;
        if (sscanf(line, "vdc_snapshot_boundary sequence=%u timestamp=%u%n",
                   &seq, &timestamp, &n) == 2 && !line[n]) {
            if (!count || seq != count || timestamp != time) goto done;
            boundary = 1;
            continue;
        }
        n = 0;
        if (sscanf(line, "vdc_io_write sequence=%u timestamp=%u logical_address=%x physical_address=%x value=%x writer_pc=%x writer_physical_pc=%x a=%x x=%x y=%x%n",
                   &seq, &timestamp, &logical, &physical, &value, &pc,
                   &physical_pc, &a, &x, &y, &n) != 10 || line[n] ||
            seq != count || count >= MAX_WRITES || logical > 0xffff ||
            value > 0xff || pc > 0xffff || physical_pc > 0x1fffff ||
            a > 0xff || x > 0xff || y > 0xff) goto done;
        if (physical & 0x80000000u) {
            /* ST0/ST1/ST2 use the dedicated VDC port. */
            if (physical != (0x80000000u | logical) ||
                (logical != 0 && logical != 2 && logical != 3)) goto done;
        } else if (physical < 0x1fe000 || physical >= 0x1fe400 ||
                   (logical & 0x1fff) != (physical & 0x1fff)) goto done;
        count++;
        if (theron_v1_vdc_write_port(&transport, replay, (uint8_t)physical,
                                      (uint8_t)value, &address)) {
            commits++;
            touched[address] = 1;
        }
    }
    if (status != 0 || !boundary) goto done;
    for (unsigned i = 0; i < THERON_V1_VDC_VRAM_WORDS; i++) {
        unsigned expected;
        if (!touched[i]) continue;
        words++;
        expected = snapshot[2 * i] | ((unsigned)snapshot[2 * i + 1] << 8);
        if ((unsigned)(replay[2 * i] | ((unsigned)replay[2 * i + 1] << 8)) != expected) mismatches++;
    }
    error = "no touched words";
    if (!words) goto done;
    if (mismatches) {
        fprintf(stderr, "FAIL: snapshot mismatch touched=%u matched=%u mismatched=%u (DMA excluded)\n",
                words, words - mismatches, mismatches);
        result = 1;
        goto cleanup;
    }
    printf("PASS: writes=%u commits=%u touched=%u matched=%u mismatched=0 semantic=0\n",
           count, commits, words, words);
    result = 0;
done:
    if (result) fprintf(stderr, "FAIL: %s\n", error);
cleanup:
    if (trace) fclose(trace);
    if (vram) fclose(vram);
    return result;
}
