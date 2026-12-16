#include "theron_v1_us_glyph_prepare.h"

bool theron_v1_us_glyph_prepare(const TheronV1CompactFont *font,
                                uint8_t index, uint8_t pixel_offset,
                                TheronV1UsGlyphPrepared *out)
{
    TheronV1UsGlyphPrepared result;
    if (!font || !font->ready || !out || index >= THERON_V1_COMPACT_FONT_COUNT ||
        pixel_offset > 7) return false;
    const uint8_t *rows = font->rows[index];
    for (unsigned y = 0; y < THERON_V1_US_GLYPH_ROWS; ++y) {
        uint16_t row = (uint16_t)(((uint16_t)rows[y] << 8) >> pixel_offset);
        result.main[y] = (uint8_t)(row >> 8);
        result.spill[y] = (uint8_t)row;
    }
    *out = result;
    return true;
}
