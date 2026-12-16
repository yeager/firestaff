#include "theron_v1_rect_draw.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t actual[0x8000], expected[0x8000];
static uint32_t seed = 0x13579bdfu;

static uint32_t next_value(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

/* Independent, deliberately slow pixel/plane reference. */
static void reference(uint16_t *words, TheronV1RectSurface s, const uint8_t d[5])
{
    for (unsigned y = d[2]; y < (unsigned)d[2] + d[4]; ++y) {
        for (unsigned x = d[1]; x < (unsigned)d[1] + d[3]; ++x) {
            size_t tile = s.base_word + (size_t)(y / 8) * s.row_stride_words +
                          (size_t)(x / 8) * 16;
            for (unsigned plane = 0; plane < 4; ++plane) {
                size_t at = tile + (plane / 2) * 8 + y % 8;
                uint16_t bit = (uint16_t)(1u << (7 - x % 8 + (plane % 2) * 8));
                if (d[0] & (1u << plane)) words[at] |= bit;
                else words[at] &= (uint16_t)~bit;
            }
        }
    }
}

static int emit_words(const uint16_t *words)
{
    for (size_t i = 0; i < 0x8000; ++i) {
        if (putchar(words[i] & 255) == EOF || putchar(words[i] >> 8) == EOF)
            return 1;
    }
    return fflush(stdout) == EOF;
}

int main(int argc, char **argv)
{
    const uint8_t entry[8] = {0x0c, 0x04, 0x00, 0x52, 0x50, 0x35, 0x1c, 0x08};
    const uint8_t clear[5] = {0, 0, 0, 0x60, 0x28};
    const uint8_t scene[5] = {1, 0, 0, 0x46, 0x1d};
    TheronV1RectSurface surface;
    assert(theron_v1_rect_surface_decode(entry, &surface));
    assert(surface.base_word == 0x5200 && surface.row_stride_words == 0xc0);
    if (argc == 2 && (!strcmp(argv[1], "--scene-vram") ||
                      !strcmp(argv[1], "--scene-mask"))) {
        const uint8_t scene_entry[8] = {0x09, 0x04, 0x00, 0x48, 0xa4, 0x14, 0x09, 0x00};
        uint8_t draw[5] = {1, 0, 0, 0x46, 0x1d};
        if (!strcmp(argv[1], "--scene-mask")) draw[0] = 15;
        assert(theron_v1_rect_surface_decode(scene_entry, &surface));
        assert(theron_v1_rect_draw(actual, 0x8000, &surface, draw));
        return emit_words(actual);
    }
    for (size_t i = 0; i < 0x8000; ++i) actual[i] = expected[i] = 0xffff;
    assert(theron_v1_rect_draw(actual, 0x8000, &surface, clear));
    for (size_t i = 0; i < 0x8000; ++i)
        assert(actual[i] == ((i >= 0x5200 && i < 0x55c0) ? 0 : 0xffff));

    if (argc == 2 && !strcmp(argv[1], "--clear-vram")) {
        return emit_words(actual);
    }

    reference(expected, surface, clear);
    reference(expected, surface, scene);
    assert(theron_v1_rect_draw(actual, 0x8000, &surface, scene));
    assert(!memcmp(actual, expected, sizeof actual));

    /* Arithmetic coverage uses generated values only as algorithm tests. */
    for (unsigned trial = 0; trial < 256; ++trial) {
        for (size_t i = 0; i < 0x8000; ++i)
            actual[i] = expected[i] = (uint16_t)next_value();
        uint8_t d[5];
        d[0] = (uint8_t)next_value();
        d[1] = (uint8_t)(next_value() % 96);
        d[2] = (uint8_t)(next_value() % 40);
        d[3] = (uint8_t)(next_value() % (97 - d[1]));
        d[4] = (uint8_t)(next_value() % (41 - d[2]));
        reference(expected, surface, d);
        assert(theron_v1_rect_draw(actual, 0x8000, &surface, d));
        assert(!memcmp(actual, expected, sizeof actual));
    }

    memcpy(expected, actual, sizeof actual);
    const uint8_t outside[5] = {15, 95, 0, 2, 1};
    assert(!theron_v1_rect_draw(actual, 0x8000, &surface, outside));
    assert(!theron_v1_rect_draw(actual, 0x5201, &surface, clear));
    surface.base_word = 0x7fff;
    assert(!theron_v1_rect_draw(actual, 0x8000, &surface, clear));
    assert(!memcmp(actual, expected, sizeof actual));
    assert(!theron_v1_rect_surface_decode(NULL, &surface));
    assert(!theron_v1_rect_draw(NULL, 0x8000, &surface, clear));
    return 0;
}
