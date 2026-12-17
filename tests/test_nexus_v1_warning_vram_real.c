#include "nexus_v1_warning_vram.h"
#include <stdio.h>
#include <string.h>

static int load(const char *path, uint8_t *out, size_t n)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(out, 1, n, f) == n && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

int main(int argc, char **argv)
{
    static uint8_t dm[555144], warning[101256], vram[512*224], expected[512*224];
    static const unsigned xs[] = {40,40,60,24}, ys[] = {56,56,70,42};
    static const unsigned widths[] = {240,240,200,272}, heights[] = {96,96,80,136};
    static const unsigned pixels[] = {0x48+526,0x5c58+526,0xb868+526,0xf8f8+526};
    uint8_t descriptor[20] = {0x25,0xe0,0,0, 0,0,2,0, 0,0,1,0x40, 0,0,0,0xe0, 0,0,0,0};
    unsigned s, y;
    if (argc != 3) return 77;
    if (!load(argv[1], dm, sizeof(dm)) || !load(argv[2], warning, sizeof(warning))) return 1;
    /* 06023124..0602312e inner byte copy and 06023130..0602313e
     * descriptor pitch adjustment and outer loop. */
    if (memcmp(dm + 0x13124, (const uint8_t[]){
            0x62,0x54,0x71,0xff,0x24,0x20,0x41,0x15,0x8d,0xfa,0x74,0x01,
            0x62,0x02,0x77,0xff,0x53,0x21,0x61,0x63,0x33,0x18,0x34,0x3c,
            0x47,0x15}, 26) != 0) return 1;
    for (s = 0; s < 4; ++s) {
        memset(vram, 0xa5, sizeof(vram));
        memset(expected, 0xa5, sizeof(expected));
        for (y = 0; y < heights[s]; ++y)
            memcpy(expected + (ys[s]+y)*512 + xs[s], warning + pixels[s]+y*widths[s], widths[s]);
        if (!nexus_v1_warning_vram_write(dm, sizeof(dm), warning, sizeof(warning), s,
                descriptor, 0x25e00000u, vram, sizeof(vram)) ||
            memcmp(vram, expected, sizeof(vram))) return 1;
    }
    memset(vram, 0xa5, sizeof(vram));
    memset(expected, 0xa5, sizeof(expected));
    if (nexus_v1_warning_vram_write(dm, sizeof(dm), warning, sizeof(warning), 4,
            descriptor, 0x25e00000u, vram, sizeof(vram)) ||
        nexus_v1_warning_vram_write(dm, sizeof(dm), warning, sizeof(warning), 0,
            descriptor, 0x25e00000u, vram, 0x7200) ||
        memcmp(vram, expected, sizeof(vram))) return 1;
    warning[0] ^= 1;
    if (nexus_v1_warning_vram_write(dm, sizeof(dm), warning, sizeof(warning), 0,
            descriptor, 0x25e00000u, vram, sizeof(vram)) ||
        memcmp(vram, expected, sizeof(vram))) return 1;
    puts("PASS: authentic DGT2 indexed rows, pitch, bounds and atomic failure");
    return 0;
}
