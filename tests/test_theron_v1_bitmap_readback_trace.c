#include "theron_v1_bitmap_readback.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    uint16_t src, dst, select, marr, cr, buffer, word, value;
} Row;

typedef struct {
    unsigned count;
    uint8_t bytes[32];
    int invalid;
} Output;

static void write_byte(void *context, uint16_t address, uint8_t value)
{
    Output *out = context;
    if (out->count >= 32 || address != 0x2062u + out->count) {
        out->invalid = 1;
        return;
    }
    out->bytes[out->count++] = value;
}

static int replay(const Row rows[32])
{
    static Theron_V1_VdcDevice device;
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5] = rows[0].cr;
    static const unsigned increments[] = {1, 32, 64, 128};
    unsigned increment = increments[(rows[0].cr >> 11u) & 3u];
    for (unsigned i = 0; i < 32; ++i) {
        const Row *r = &rows[i];
        if (r->src != 2u + (i & 1u) || r->dst != 0x2062u + i ||
            r->select != 2 || r->cr != rows[0].cr ||
            r->marr != (uint16_t)(rows[0].marr + (i / 2u) * increment) ||
            r->buffer != r->word ||
            r->value != ((r->buffer >> ((i & 1u) * 8u)) & 255u)) return 0;
        unsigned address = (r->marr & 0x7fffu) * 2u;
        device.vram[address] = (uint8_t)r->word;
        device.vram[address + 1u] = (uint8_t)(r->word >> 8u);
    }
    Output output = {0};
    TheronV1BitmapBlockBus bus = {.context=&output, .write=write_byte};
    if (!theron_v1_bitmap_readback(&device, &bus, rows[0].marr) ||
        output.invalid || output.count != 32 || device.ports.selected != 2) return 0;
    for (unsigned i = 0; i < 32; ++i)
        if (output.bytes[i] != rows[i].value) return 0;
    return 1;
}

int main(int argc, char **argv)
{
    char line[512];
    Row rows[32];
    unsigned sequence = 0, count = 0, groups = 0;
    if (argc != 2) { fprintf(stderr, "Usage: %s readback.tsv\n", argv[0]); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    if (!fgets(line, sizeof line, f) ||
        strcmp(line, "source=mednafen-pce-fast-theron-readback-v1 frame=4231-4233\n"))
        goto fail;
    while (fgets(line, sizeof line, f)) {
        unsigned seq, frame, src, dst, select, marr, cr, buffer, word, value;
        if (sscanf(line, "seq=%u frame=%u src=%x dst=%x select=%x marr=%x cr=%x "
                         "buffer=%x word=%x value=%x",
                   &seq,&frame,&src,&dst,&select,&marr,&cr,&buffer,&word,&value) != 10 ||
            seq != sequence++ || frame < 4231 || frame > 4233 ||
            src > 65535 || dst > 65535 || select > 255 || marr > 65535 ||
            cr > 65535 || buffer > 65535 || word > 65535 || value > 255) goto fail;
        rows[count++] = (Row){src,dst,select,marr,cr,buffer,word,value};
        if (count == 32) {
            if (!replay(rows)) goto fail;
            count = 0;
            ++groups;
        }
    }
    if (ferror(f) || count || !groups) goto fail;
    fclose(f);
    printf("PASS: %u complete readback transfers\n", groups);
    return 0;
fail:
    fprintf(stderr, "Invalid or incomplete readback trace near sequence %u\n", sequence);
    fclose(f);
    return 1;
}
