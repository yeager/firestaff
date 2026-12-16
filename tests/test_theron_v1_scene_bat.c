#include "theron_v1_scene_bat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t expected[THERON_V1_VDC_VRAM_BYTES], capture[THERON_V1_VDC_VRAM_BYTES];
static uint16_t addresses[8192], words[8192];
static size_t count, observed;

static void observe(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    assert(observed < count);
    assert(addresses[observed] == address && words[observed] == word);
    ++observed;
}

/* Independently assemble the source's row-major BAT write stream. */
static void expect_surface(const TheronV1SceneSurfaces *s, unsigned index,
                           unsigned offset, unsigned palette)
{
    const uint8_t *h = s->entries[index - 1] + 4;
    unsigned tile = (h[0] | (h[1] << 8)) & 0x0fff;
    unsigned width = s->entries[index][0], height = s->entries[index][1];
    unsigned x = h[2], y = (h[3] + offset) & 255;
    tile |= palette << 12;
    for (unsigned r = 0; r < height; ++r) {
        for (unsigned c = 0; c < width; ++c) {
            unsigned address = (((y + r) & 255) * 64 + x + c);
            unsigned value = (tile + r * width + c) & 65535;
            assert(count < sizeof addresses / sizeof addresses[0]);
            addresses[count] = (uint16_t)address;
            words[count++] = (uint16_t)value;
            expected[address * 2] = (uint8_t)value;
            expected[address * 2 + 1] = (uint8_t)(value >> 8);
        }
    }
}

int main(int argc, char **argv)
{
    TheronV1SceneSurfaces surfaces;
    int jp_capture = argc == 2 && !strcmp(argv[1], "--jp-capture");
    if (fread(surfaces.entries, 1, sizeof surfaces.entries, stdin) != sizeof surfaces.entries)
        return 2;
    if (jp_capture && fread(capture, 1, sizeof capture, stdin) != sizeof capture) return 2;
    for (unsigned index = 3; index <= 9; ++index) {
        for (unsigned palette = 0; palette < 16; ++palette) {
            theron_v1_vdc_device_init(&device);
            memset(device.vram, 0xa5, sizeof device.vram);
            memset(expected, 0xa5, sizeof expected);
            count = observed = 0;
            expect_surface(&surfaces, index, 0, palette);
            expect_surface(&surfaces, index + 1, 25, palette);
            theron_v1_vdc_device_set_vwr_observer(&device, observe, NULL);
            assert(theron_v1_scene_bat_pair_to_vdc(&device, &surfaces, index, palette));
            assert(observed == count && !memcmp(device.vram, expected, sizeof expected));
            if (jp_capture && palette == (index == 9 ? 3u : 1u)) {
                /* The first rectangle is visible in the authenticated
                 * gameplay frame. The shifted second rectangle may overlap
                 * later source calls and is checked through the write stream. */
                const uint8_t *h = surfaces.entries[index - 1] + 4;
                for (unsigned r = 0; r < surfaces.entries[index][1]; ++r)
                    for (unsigned c = 0; c < surfaces.entries[index][0]; ++c) {
                        unsigned a = ((unsigned)h[3] + r) * 64 + h[2] + c;
                        assert(device.vram[a * 2] == capture[a * 2] &&
                               device.vram[a * 2 + 1] == capture[a * 2 + 1]);
                    }
            }
        }
    }
    theron_v1_vdc_device_init(&device);
    before = device;
    assert(!theron_v1_scene_bat_pair_to_vdc(&device, &surfaces, 2, 1));
    assert(!theron_v1_scene_bat_pair_to_vdc(&device, &surfaces, 10, 1));
    assert(!theron_v1_scene_bat_pair_to_vdc(&device, &surfaces, 3, 16));
    assert(!memcmp(&device, &before, sizeof device));
    device.ports.registers[5] = 0x0800;
    before = device;
    assert(!theron_v1_scene_bat_pair_to_vdc(&device, &surfaces, 3, 1));
    assert(!memcmp(&device, &before, sizeof device));
    surfaces.entries[4][0] = 0;
    device.ports.registers[5] = 0;
    before = device;
    assert(!theron_v1_scene_bat_pair_to_vdc(&device, &surfaces, 3, 1));
    assert(!memcmp(&device, &before, sizeof device));
    puts("Theron source BAT pair passed");
    return 0;
}
