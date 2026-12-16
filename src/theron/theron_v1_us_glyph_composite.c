#include "theron_v1_us_glyph_composite.h"

static const uint8_t main_masks[8] = {0x03,0x81,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe};
static const uint8_t spill_masks[8] = {0,0,0,0x7f,0x3f,0x1f,0x0f,0x07};

unsigned theron_v1_us_glyph_tile_plan(uint8_t x, uint8_t y,
    uint16_t base_word, uint16_t row_stride, TheronV1UsGlyphTileSpan spans[4])
{
    unsigned count = 0;
    if (!spans || x > 7 || y > 7) return 0;
    unsigned upper = 8u - y;
    if (upper > 6) upper = 6;
    for (unsigned lower = 0; lower < (y >= 3 ? 2u : 1u); ++lower)
        for (unsigned right = 0; right < (x >= 3 ? 2u : 1u); ++right) {
            TheronV1UsGlyphTileSpan s;
            s.word_address = (uint16_t)(base_word + (lower ? row_stride : 0u) +
                                        (right ? 0x10u : 0u));
            s.source_row = (uint8_t)(lower ? upper : 0);
            s.tile_row = (uint8_t)(lower ? 0 : y);
            s.row_count = (uint8_t)(lower ? 6u - upper : upper);
            s.mask = right ? spill_masks[x] : main_masks[x];
            s.spill = right != 0;
            spans[count++] = s;
        }
    return count;
}

bool theron_v1_us_glyph_composite(const TheronV1UsGlyphPrepared *glyph,
    const TheronV1UsGlyphTileSpan *span, uint8_t color, bool preserve_mask,
    uint8_t tile[32])
{
    if (!glyph || !span || !tile || !span->row_count ||
        span->source_row >= 6 || span->row_count > 6u - span->source_row ||
        span->tile_row >= 8 || span->row_count > 8u - span->tile_row)
        return false;
    uint8_t mask = preserve_mask ? 0xffu : span->mask;
    uint8_t bg_mask = preserve_mask ? 0xffu : (uint8_t)~mask;
    const uint8_t *rows = span->spill ? glyph->spill : glyph->main;
    for (unsigned i = 0; i < span->row_count; ++i) {
        uint8_t bits = rows[span->source_row + i];
        for (unsigned plane = 0; plane < 4; ++plane) {
            unsigned offset = (plane / 2u) * 16u +
                              (span->tile_row + i) * 2u + plane % 2u;
            uint8_t value = tile[offset] & mask;
            if (color & (1u << plane)) value |= bg_mask;
            value &= (uint8_t)~bits;
            if (color & (1u << (plane + 4u))) value |= bits;
            tile[offset] = value;
        }
    }
    return true;
}

bool theron_v1_us_glyph_advance(TheronV1UsGlyphCursor *cursor, uint8_t advance)
{
    if (!cursor || cursor->x_offset > 7) return false;
    uint8_t x = (uint8_t)(cursor->x_offset + advance);
    cursor->remaining = (uint8_t)(cursor->remaining - 1u);
    cursor->position = (uint8_t)(cursor->position + advance);
    cursor->tile_word = (uint16_t)(cursor->tile_word + (unsigned)(x / 8u) * 16u);
    cursor->x_offset = x % 8u;
    return true;
}
