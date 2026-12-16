#include "theron_v1_us_glyph_composite.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned bit(uint8_t v, unsigned x) { return (v >> (7u - x)) & 1u; }

static void check(unsigned x, unsigned y, unsigned color, bool preserve)
{
    TheronV1UsGlyphPrepared glyph;
    TheronV1UsGlyphTileSpan spans[4];
    unsigned count = theron_v1_us_glyph_tile_plan((uint8_t)x, (uint8_t)y,
                                                 0xfff8, 0x0030, spans);
    assert(count == (x >= 3 ? 2u : 1u) * (y >= 3 ? 2u : 1u));
    for (unsigned i = 0; i < 6; ++i) {
        glyph.main[i] = (uint8_t)(0xa5u ^ (i * 43u));
        glyph.spill[i] = (uint8_t)(0x5au ^ (i * 29u));
    }
    for (unsigned n = 0; n < count; ++n) {
        bool right = x >= 3 && (n & 1u);
        bool lower = n >= (x >= 3 ? 2u : 1u);
        unsigned upper = 8u - y < 6u ? 8u - y : 6u;
        assert(spans[n].word_address == (uint16_t)(0xfff8u +
               (right ? 16u : 0u) + (lower ? 0x30u : 0u)));
        assert(spans[n].source_row == (lower ? upper : 0));
        assert(spans[n].tile_row == (lower ? 0 : y));
        assert(spans[n].row_count == (lower ? 6u - upper : upper));
        assert(spans[n].spill == right);
        uint8_t tile[32], expected[32];
        for (unsigned i = 0; i < 32; ++i)
            tile[i] = expected[i] = (uint8_t)(i * 37u + color * 13u + n);
        for (unsigned r = 0; r < spans[n].row_count; ++r)
            for (unsigned plane = 0; plane < 4; ++plane)
                for (unsigned col = 0; col < 8; ++col) {
                    unsigned global_x = col + (right ? 8u : 0u);
                    unsigned off = (plane / 2u) * 16u +
                        (spans[n].tile_row + r) * 2u + plane % 2u;
                    unsigned mask = 1u << (7u - col);
                    unsigned v = bit(expected[off], col);
                    if (preserve) {
                        if (color & (1u << plane)) v = 1;
                    } else if (global_x >= x && global_x < x + 6u) {
                        v = (color >> plane) & 1u;
                    }
                    uint8_t row = right ? glyph.spill[spans[n].source_row + r]
                                        : glyph.main[spans[n].source_row + r];
                    if (bit(row, col)) v = (color >> (plane + 4u)) & 1u;
                    if (v) expected[off] |= (uint8_t)mask;
                    else expected[off] &= (uint8_t)~mask;
                }
        assert(theron_v1_us_glyph_composite(&glyph, &spans[n], (uint8_t)color,
                                            preserve, tile));
        assert(!memcmp(tile, expected, 32));
    }
}

int main(void)
{
    for (unsigned x = 0; x < 8; ++x)
        for (unsigned y = 0; y < 8; ++y)
            for (unsigned color = 0; color < 256; ++color) {
                check(x, y, color, false);
                check(x, y, color, true);
            }
    for (unsigned x = 0; x < 8; ++x)
        for (unsigned advance = 0; advance < 256; ++advance) {
            TheronV1UsGlyphCursor cursor = {0xfff8, (uint8_t)x, 250, 0};
            unsigned sum = (x + advance) & 255u;
            assert(theron_v1_us_glyph_advance(&cursor, (uint8_t)advance));
            assert(cursor.x_offset == sum % 8u);
            assert(cursor.tile_word == (uint16_t)(0xfff8u + (sum / 8u) * 16u));
            assert(cursor.position == (uint8_t)(250u + advance));
            assert(cursor.remaining == 255);
        }
    TheronV1UsGlyphTileSpan spans[4], invalid = {0, 5, 7, 2, 0, false};
    TheronV1UsGlyphPrepared glyph = {{0}, {0}};
    uint8_t tile[32], before[32];
    memset(tile, 0x53, 32); memcpy(before, tile, 32);
    assert(!theron_v1_us_glyph_composite(&glyph, &invalid, 0, false, tile));
    assert(!memcmp(tile, before, 32));
    assert(!theron_v1_us_glyph_tile_plan(8, 0, 0, 0, spans));
    assert(!theron_v1_us_glyph_tile_plan(0, 8, 0, 0, spans));
    TheronV1UsGlyphCursor cursor = {0, 8, 0, 0};
    assert(!theron_v1_us_glyph_advance(&cursor, 6) && cursor.x_offset == 8);
    puts("PASS: US glyph tile composition and cursor advance");
}
