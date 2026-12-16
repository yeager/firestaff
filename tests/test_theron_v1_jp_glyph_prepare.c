#include "theron_v1_jp_glyph_prepare.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int pixel(const uint8_t *rows, unsigned x, unsigned y)
{
    return (rows[2 * y + x / 8] >> (7 - x % 8)) & 1;
}

static void set_pixel(uint8_t *rows, unsigned x, unsigned y)
{
    rows[2 * y + x / 8] |= (uint8_t)(1u << (7 - x % 8));
}

static void check(const uint8_t input[32])
{
    uint8_t actual[32], expected[32] = {0};
    unsigned left = 16, right = 0;
    for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 16; ++x)
            if (pixel(input, x, y)) {
                if (x < left) left = x;
                if (x > right) right = x;
            }
    if (left < 16)
        for (unsigned y = 0; y < 16; ++y)
            for (unsigned x = left; x < 16; ++x)
                if (pixel(input, x, y)) set_pixel(expected, x - left, y);
    unsigned advance = left == 16 ? 4 : right - left + 2;
    if (advance > 16) advance = 16;
    memcpy(actual, input, 32);
    assert(theron_v1_jp_glyph_prepare(actual, false) == advance);
    assert(!memcmp(actual, expected, 32));
    memcpy(actual, input, 32);
    assert(theron_v1_jp_glyph_prepare(actual, true) == 16);
    assert(!memcmp(actual, input, 32));
}

int main(void)
{
    uint8_t rows[32] = {0};
    assert(theron_v1_jp_glyph_prepare(NULL, false) == 0);
    check(rows);
    for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 16; ++x) {
            memset(rows, 0, sizeof rows);
            set_pixel(rows, x, y);
            check(rows);
        }
    for (unsigned left = 0; left < 16; ++left)
        for (unsigned right = left; right < 16; ++right) {
            memset(rows, 0, sizeof rows);
            set_pixel(rows, left, 1);
            set_pixel(rows, right, 14);
            check(rows);
        }
    uint32_t state = 0x12345678u;
    for (unsigned n = 0; n < 1000; ++n) {
        for (unsigned i = 0; i < 32; ++i) {
            state = state * 1664525u + 1013904223u;
            rows[i] = (uint8_t)(state >> 24);
        }
        check(rows);
    }
    puts("PASS: JP glyph preparation");
    return 0;
}
