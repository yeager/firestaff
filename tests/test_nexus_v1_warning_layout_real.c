#include "nexus_v1_warning_layout.h"

#include <stdio.h>
#include <string.h>

static int read_exact(const char *path, uint8_t *out, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(out, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

int main(int argc, char **argv)
{
    static uint8_t dm[555144], warning[101256], surface[320 * 200], palette[256][3];
    static const unsigned xs[] = {40,40,60,24}, ys[] = {56,56,70,42};
    static const unsigned ws[] = {240,240,200,272}, hs[] = {96,96,80,136};
    static const unsigned offsets[] = {0x48,0x5c58,0xb868,0xf8f8};
    Nexus_V1_WarningLayout layout, saved;
    unsigned i, x, y, channel;
    if (argc != 3) return 77;
    if (!read_exact(argv[1], dm, sizeof(dm)) ||
        !read_exact(argv[2], warning, sizeof(warning))) return 1;
    for (i = 0; i < 4; ++i) {
        memset(surface, 0xcc, sizeof(surface));
        memset(palette, 0xcc, sizeof(palette));
        if (!nexus_v1_warning_layout(dm, sizeof(dm), i, &layout) ||
            layout.x != xs[i] || layout.y != ys[i] ||
            !nexus_v1_warning_layout_present(dm, sizeof(dm), warning, sizeof(warning),
                i, surface, sizeof(surface), palette)) return 1;
        for (y = 0; y < 200; ++y) for (x = 0; x < 320; ++x) {
            uint8_t expected = 0xcc;
            if (x >= xs[i] && x < xs[i]+ws[i] && y >= ys[i] && y < ys[i]+hs[i])
                expected = warning[offsets[i]+526+(y-ys[i])*ws[i]+x-xs[i]];
            if (surface[y*320+x] != expected) return 1;
        }
        for (x = 0; x < 256; ++x) {
            unsigned off = offsets[i]+14+2*x;
            unsigned word = ((unsigned)warning[off]<<8) | warning[off+1];
            for (channel = 0; channel < 3; ++channel) {
                unsigned v = (word >> (5*channel)) & 31;
                if (palette[x][channel] != ((v<<1)|(v>>4))) return 1;
            }
        }
    }
    saved = layout;
    if (nexus_v1_warning_layout(dm, sizeof(dm), 4, &layout) ||
        memcmp(&saved, &layout, sizeof(saved))) return 1;
    dm[0] ^= 1;
    if (nexus_v1_warning_layout(dm, sizeof(dm), 0, &layout)) return 1;
    dm[0] ^= 1;
    memset(surface, 0xcc, sizeof(surface));
    memset(palette, 0xcc, sizeof(palette));
    warning[0] ^= 1;
    if (nexus_v1_warning_layout_present(dm, sizeof(dm), warning, sizeof(warning),
            0, surface, sizeof(surface), palette)) return 1;
    for (x = 0; x < sizeof(surface); ++x) if (surface[x] != 0xcc) return 1;
    for (x = 0; x < sizeof(palette); ++x) if (((uint8_t *)palette)[x] != 0xcc) return 1;
    puts("PASS: authentic Japanese warning selectors, placement, pixels and palette");
    return 0;
}
