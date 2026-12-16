#include "theron_v1_outline_draw.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t actual[0x8000], expected[0x8000];
static uint32_t seed = 0x98c1743bu;

static uint32_t random_value(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void pixel(uint16_t *words, TheronV1RectSurface surface,
                  unsigned color, unsigned x, unsigned y)
{
    size_t tile = surface.base_word + (size_t)(y / 8) * surface.row_stride_words +
                  (size_t)(x / 8) * 16;
    for (unsigned plane = 0; plane < 4; ++plane) {
        size_t word = tile + (plane / 2) * 8 + y % 8;
        uint16_t bit = (uint16_t)(1u << (7 - x % 8 + (plane % 2) * 8));
        if (color & (1u << plane)) words[word] |= bit;
        else words[word] &= (uint16_t)~bit;
    }
}

static void reference(TheronV1RectSurface s, unsigned color, const uint8_t r[4])
{
    if (r[0] != r[1]) {
        for (unsigned x = r[0]; x <= r[1]; ++x) {
            pixel(expected, s, color, x, r[2]);
            pixel(expected, s, color, x, r[3]);
        }
    }
    for (unsigned y = r[2]; y < r[3]; ++y) {
        pixel(expected, s, color, r[0], y);
        if (r[0] != r[1]) pixel(expected, s, color, r[1], y);
    }
}

int main(int argc, char **argv)
{
    const uint8_t entry[8] = {0x09, 0x04, 0x00, 0x48, 0xa4, 0x14, 0x09, 0x00};
    const uint8_t sample[4] = {0x02, 0x14, 0x09, 0x1a};
    TheronV1RectSurface surface;
    assert(theron_v1_rect_surface_decode(entry, &surface));
    if (argc == 2 && (!strcmp(argv[1], "--sample") || !strcmp(argv[1], "--mask"))) {
        unsigned color = !strcmp(argv[1], "--mask") ? 15 : 2;
        assert(theron_v1_outline_draw(actual, 0x8000, &surface, color, sample));
        for (size_t i = 0; i < 0x8000; ++i) {
            if (putchar(actual[i] & 255) == EOF || putchar(actual[i] >> 8) == EOF)
                return 1;
        }
        return fflush(stdout) == EOF;
    }
    for (unsigned trial = 0; trial < 128; ++trial) {
        for (size_t i = 0; i < 0x8000; ++i)
            actual[i] = expected[i] = (uint16_t)random_value();
        uint8_t r[4];
        r[0] = (uint8_t)(random_value() % 72);
        r[1] = (uint8_t)(r[0] + random_value() % (72 - r[0]));
        r[2] = (uint8_t)(random_value() % 63);
        r[3] = (uint8_t)(r[2] + 1 + random_value() % (63 - r[2]));
        uint8_t color = (uint8_t)random_value();
        reference(surface, color, r);
        assert(theron_v1_outline_draw(actual, 0x8000, &surface, color, r));
        assert(!memcmp(actual, expected, sizeof actual));
    }
    memcpy(expected, actual, sizeof actual);
    const uint8_t reversed[] = {5, 4, 1, 2}, flat[] = {1, 2, 3, 3};
    const uint8_t end[] = {255, 255, 0, 1}, outside[] = {71, 72, 0, 1};
    assert(!theron_v1_outline_draw(actual, 0x8000, &surface, 1, reversed));
    assert(!theron_v1_outline_draw(actual, 0x8000, &surface, 1, flat));
    assert(!theron_v1_outline_draw(actual, 0x8000, &surface, 1, end));
    assert(!theron_v1_outline_draw(actual, 0x8000, &surface, 1, outside));
    assert(!theron_v1_outline_draw(actual, 0x4801, &surface, 1, sample));
    assert(!memcmp(actual, expected, sizeof actual));
    return 0;
}
