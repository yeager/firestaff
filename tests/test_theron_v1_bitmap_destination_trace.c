#include "theron_v1_bitmap_destination.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Reader for the private opt-in Mednafen upload probe. No captured rows are
 * distributed. Compare only complete producer invocations in this window. */
static int field(const char *line, const char *name, unsigned *out)
{
    char key[40], *end;
    if (snprintf(key, sizeof key, " %s=", name) < 0) return 0;
    const char *p = strstr(line, key);
    if (!p) return 0;
    p += strlen(key);
    unsigned long value = strtoul(p, &end, 16);
    if (end == p || (*end != ' ' && *end != '\n' && *end != '\0') ||
        value > 0xfffful) return 0;
    *out = (unsigned)value;
    return 1;
}

int main(int argc, char **argv)
{
    char line[1024];
    if (argc != 2) { fprintf(stderr, "Usage: %s upload.tsv\n", argv[0]); return 2; }
    unsigned sequence = 0, pending = 0, completed = 0;
    TheronV1BitmapDestination expected = {0};
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    if (!fgets(line, sizeof line, f) ||
        strcmp(line, "source=mednafen-pce-fast-theron-upload-probe-v1 frame=4231-4233\n"))
        goto fail;
    while (fgets(line, sizeof line, f)) {
        unsigned seq, pc, bank, status, ba, bb, dst, ptr, delta, table_hi, table_lo, mode;

        if (sscanf(line, "seq=%u frame=%*u pc=%x bank=%x a=%*x x=%*x y=%*x p=%x",
                   &seq, &pc, &bank, &status) != 4 || seq != sequence++ ||
            !field(line, "dst", &dst) || !field(line, "ptr", &ptr) ||
            !field(line, "delta", &delta) || !field(line, "col", &ba) ||
            !field(line, "row", &bb) || !field(line, "mode", &mode) ||
            sscanf(strstr(line, " table=") ? strstr(line, " table=") : "",
                   " table=%4x,%4x", &table_hi, &table_lo) != 2)
            goto fail;
        if (pc == 0xb8df) {
            uint8_t entry[4] = {(uint8_t)table_hi, (uint8_t)(table_hi >> 8),
                                (uint8_t)table_lo, (uint8_t)(table_lo >> 8)};
            if (pending || bank != 0x70 || ba > 255 || bb > 255 || mode > 255 ||
                !theron_v1_bitmap_destination((uint8_t)mode, (uint8_t)ba,
                    (uint8_t)bb, entry, (status & 8u) != 0, &expected))
                goto fail;
            pending = 1;
        } else if (pc == 0xb8f8) {
            if (pending != 1 || bank != 0x70 || ptr != expected.base ||
                delta != expected.delta) goto fail;
            pending = 2;
        } else if (pc == 0xb913) {
            if (pending != 2 || bank != 0x70 || ptr != expected.destination ||
                dst != expected.destination || delta != expected.delta) goto fail;
            pending = 0;
            ++completed;
        } else if (pending) goto fail;
    }
    if (ferror(f) || pending || !completed) goto fail;
    fclose(f);
    printf("PASS: %u complete source destination sequences\n", completed);
    return 0;
fail:
    fprintf(stderr, "Invalid or incomplete upload trace near sequence %u\n", sequence);
    fclose(f);
    return 1;
}
