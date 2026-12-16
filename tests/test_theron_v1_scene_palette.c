#include "theron_v1_scene_palette.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void read_user(FILE *file, unsigned pregap, size_t offset, uint8_t *out, size_t n)
{
    while (n--) {
        size_t raw = pregap ? offset - pregap * 2048u :
                           (offset / 2048u) * 2352u + 16u + offset % 2048u;
        assert(fseek(file, (long)raw, SEEK_SET) == 0);
        int b = fgetc(file);
        assert(b != EOF);
        *out++ = (uint8_t)b;
        ++offset;
    }
}

static uint16_t color(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((p[1] & 1u) << 8u));
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    int us = !strcmp(argv[1], "us-bin") || !strcmp(argv[1], "us-iso");
    if (!us && strcmp(argv[1], "iso") && strcmp(argv[1], "bin")) return 2;
    unsigned pregap = !strcmp(argv[1], "iso") ? 224u :
                      !strcmp(argv[1], "us-iso") ? 225u : 0u;
    FILE *f = fopen(argv[2], "rb");
    assert(f);
    uint8_t first[32], second[32];
    size_t base = us ? 0x82000u + 14u * 8192u + 0xbf7u : 0x9e3f7u;
    read_user(f, pregap, base, first, sizeof first);
    read_user(f, pregap, base + 0x60u, second, sizeof second);
    fclose(f);
    /* Cold JP trace joins CD LBA 3830 offset $3F7 to $76:0BF7.
     * US uses the corresponding source window as test input only. */
    if (!us) assert(color(first + 2) == 0x92u);
    TheronV1VcePalettePorts ports, before;
    theron_v1_vce_palette_init(&ports);
    for (unsigned i = 0; i < 512u; ++i) ports.colors[i] = 0x1ffu;
    before = ports;
    assert(!theron_v1_scene_background_palette_to_vce(&ports, first, NULL));
    assert(!memcmp(&ports, &before, sizeof ports));
    assert(theron_v1_scene_background_palette_to_vce(&ports, first, second));
    assert(ports.address == 0x40u);
    for (unsigned i = 0; i < 16u; ++i) {
        assert(ports.colors[0x10u + i] == color(first + 2u*i));
        uint16_t expected = i == 8u ? 0x82u : color(second + 2u*i);
        assert(ports.colors[0x20u + i] == expected);
        assert(ports.colors[0x30u + i] == expected);
    }
    assert(ports.colors[0] == 0x1ffu && ports.colors[0x40] == 0x1ffu);
    assert(theron_v1_scene_base_palette_to_vce(&ports, first));
    assert(ports.address == 16u);
    for (unsigned i = 0; i < 16u; ++i)
        assert(ports.colors[i] == color(first + 2u*i));
    return 0;
}
