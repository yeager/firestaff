#include "theron_v1_scene_bat_init.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t expected[THERON_V1_VDC_VRAM_BYTES], capture[THERON_V1_VDC_VRAM_BYTES];

static void expect_entry(const uint8_t e[8], unsigned offset)
{
    unsigned tile = e[0] | ((unsigned)e[1] << 8);
    unsigned y = ((unsigned)e[3] + offset) & 255;
    for (unsigned r = 0; r < e[5]; ++r)
        for (unsigned c = 0; c < e[4]; ++c) {
            unsigned a = (y + r) * 64 + e[2] + c;
            expected[2 * a] = (uint8_t)tile;
            expected[2 * a + 1] = (uint8_t)(tile >> 8);
            ++tile;
        }
}

static void compare_capture_entry(const uint8_t e[8], unsigned offset)
{
    unsigned y = ((unsigned)e[3] + offset) & 255;
    for (unsigned r = 0; r < e[5]; ++r) {
        size_t a = ((y + r) * 64 + e[2]) * 2;
        assert(!memcmp(device.vram + a, capture + a, (size_t)e[4] * 2));
    }
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 2;
    long n = ftell(f);
    if (n <= 0 || fseek(f, 0, SEEK_SET)) return 2;
    uint8_t *raw = malloc((size_t)n);
    if (!raw || fread(raw, 1, (size_t)n, f) != (size_t)n) return 2;
    fclose(f);
    TheronV1SceneBatInitSource source;
    assert(theron_v1_scene_bat_init_read(raw, (size_t)n, argv[2], &source));
    raw[0] ^= 1;
    assert(!theron_v1_scene_bat_init_read(raw, (size_t)n, argv[2], &source));
    free(raw);
    if (argc == 4) {
        f = fopen(argv[3], "rb");
        if (!f || fread(capture, 1, sizeof capture, f) != sizeof capture) return 2;
        fclose(f);
    }
    theron_v1_vdc_device_init(&device);
    memset(device.vram, 0xa5, sizeof device.vram);
    memset(expected, 0xa5, sizeof expected);
    for (unsigned i = 2; i < 13; ++i) expect_entry(source.entries[i], 0);
    assert(theron_v1_scene_bat_init_main(&device, &source));
    assert(!memcmp(device.vram, expected, sizeof expected));
    if (argc == 4)
        for (unsigned i = 2; i < 13; ++i) compare_capture_entry(source.entries[i], 0);
    before = device;
    assert(!theron_v1_scene_bat_init_finish(&device, &source));
    assert(!memcmp(&before, &device, sizeof device));
    assert(theron_v1_scene_bat_init_start_copy(&device));
    assert(device.dma.running);
    assert(!theron_v1_scene_bat_init_start_copy(&device));
    assert(!theron_v1_scene_bat_init_finish(&device, &source));
    size_t cycles = 0;
    while (device.dma.running) {
        Theron_V1_VdcDmaStep step = theron_v1_vdc_device_dma_cycle(&device);
        assert(step != THERON_V1_DMA_INVALID && step != THERON_V1_DMA_IDLE);
        ++cycles;
    }
    assert(cycles == 3200);
    memmove(expected + 0x640 * 2, expected, 0x640 * 2);
    assert(!memcmp(device.vram, expected, sizeof expected));
    expect_entry(source.entries[0], 25);
    assert(theron_v1_scene_bat_init_finish(&device, &source));
    assert(!memcmp(device.vram, expected, sizeof expected));
    if (argc == 4) compare_capture_entry(source.entries[0], 25);
    puts("Theron source BAT initialization passed");
    return 0;
}
