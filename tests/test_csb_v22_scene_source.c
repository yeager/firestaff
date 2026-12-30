/* The picture container of the CSB 3D scene, with synthetic pictures. What
 * goes in must come out of the FM Towns decoder pixel by pixel. */
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_scene_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); \
    return 1; } } while (0)

/* Noise, long runs, short runs and an odd width. Number 7 is absent. */
static int item(void *context, int index, uint8_t *pixels, size_t capacity,
                uint16_t *width, uint16_t *height)
{
    static const uint16_t sizes[][2] = {{1, 1}, {16, 16}, {33, 7}, {224, 136}, {320, 200}, {300, 3}};
    const uint16_t *size = sizes[index % 6];
    const size_t count = (size_t)size[0] * size[1];
    uint32_t noise = 1u + (uint32_t)index;
    ++*(int *)context;
    if (index == 7 || index > 40 || count > capacity) return 0;
    *width = size[0];
    *height = size[1];
    for (size_t i = 0; i < count; ++i) {
        noise = noise * 1664525u + 1013904223u;
        switch (index / 6 % 4) {
        case 0: pixels[i] = (uint8_t)(noise >> 28); break;
        case 1: pixels[i] = (uint8_t)(index & 15); break;
        case 2: pixels[i] = (uint8_t)(i / 5 % 16); break;
        default: pixels[i] = (uint8_t)(i % 700 < 600 ? 12 : noise >> 28); break;
        }
    }
    return 1;
}

int main(void)
{
    static uint8_t expected[320 * 200], actual[320 * 200];
    uint8_t *graphics = NULL;
    size_t size = 0;
    int calls = 0;
    CHECK(csb_v22_scene_container_build(item, &calls, &graphics, &size));
    CHECK(graphics && size && calls > 41);
    for (int i = 0; i <= 41; ++i) {
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        uint16_t width = 0, height = 0;
        const int there = item(&calls, i, expected, sizeof(expected), &width, &height);
        memset(actual, 0xee, sizeof(actual));
        const int decoded = csb_v1_fmtowns_graphics_decode_item(graphics, size, i,
            actual, sizeof(actual), &receipt);
        CHECK(there == (decoded != 0));
        if (!there) continue;
        CHECK(receipt.width == width && receipt.height == height);
        CHECK(!memcmp(expected, actual, (size_t)width * height));
    }
    free(graphics);
    /* No edition may reach the scene without its own pictures. */
    CHECK(!csb_v22_scene_source_prepare(NULL));
    CHECK(csb_v22_scene_variant_supported(CSB_V1_VARIANT_FMTOWNS_JA));
    CHECK(csb_v22_scene_variant_supported(CSB_V1_VARIANT_AMIGA35_EN));
    CHECK(csb_v22_scene_variant_supported(CSB_V1_VARIANT_ST20_EN));
    CHECK(!csb_v22_scene_variant_supported(CSB_V1_VARIANT_REFERENCE_I34_EN));
    puts("CSB scene pictures survive repacking");
    return 0;
}
