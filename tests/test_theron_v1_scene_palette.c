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
    uint8_t first[32], second[32], bank[8192];
    size_t bank_base = (us ? 0x82000u : 0x81800u) + 14u * 8192u;
    size_t base = bank_base + 0xbf7u;
    read_user(f, pregap, bank_base, bank, sizeof bank);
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
        uint16_t repeated = i == 9u ? 0x82u : color(first + 2u*i);
        assert(ports.colors[0x30u + i] == repeated);
    }
    if (us) {
        /* Frame 5135, $68:4375-owned colors $10..$3F. */
        uint64_t hash = UINT64_C(14695981039346656037);
        for (unsigned i = 0x10u; i < 0x40u; ++i) {
            hash = (hash ^ (uint8_t)ports.colors[i]) * UINT64_C(1099511628211);
            hash = (hash ^ (uint8_t)(ports.colors[i] >> 8u)) * UINT64_C(1099511628211);
        }
        assert(hash == UINT64_C(0x8b2be51770c29df1));
    }
    assert(ports.colors[0] == 0x1ffu && ports.colors[0x40] == 0x1ffu);
    assert(theron_v1_scene_base_palette_to_vce(&ports, first));
    assert(ports.address == 16u);
    for (unsigned i = 0; i < 16u; ++i)
        assert(ports.colors[i] == color(first + 2u*i));
    uint8_t counter = 0xffu, scratch[32];
    before = ports;
    for (unsigned selector = 0; selector < 6u; ++selector) {
        static const unsigned offsets[] = {0xbf7, 0xc17, 0xc37, 0xc57, 0xc77, 0xc97};
        assert(theron_v1_scene_base_palette_select((uint8_t)selector,
            bank, sizeof bank, scratch, &counter));
        assert(counter == (uint8_t)selector && !memcmp(&ports, &before, sizeof ports));
        assert(!memcmp(scratch, bank + offsets[selector], sizeof scratch));
    }
    uint8_t saved_counter = counter;
    uint8_t saved_scratch[32];
    memcpy(saved_scratch, scratch, sizeof scratch);
    assert(!theron_v1_scene_base_palette_select(6, bank, sizeof bank, scratch, &counter));
    assert(!theron_v1_scene_base_palette_select(5, bank, 0xcb6u, scratch, &counter));
    assert(counter == saved_counter && !memcmp(scratch, saved_scratch, sizeof scratch));
    assert(!memcmp(&ports, &before, sizeof ports));
    return 0;
}
