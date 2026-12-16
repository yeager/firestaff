#include "theron_v1_scene_stage_text.h"
#include "theron_v1_us_glyph_prepare.h"
#include "theron_v1_us_glyph_vdc.h"

#include <stdlib.h>

static bool draw(Theron_V1_VdcDevice *device, const TheronV1CompactFont *font,
    const uint8_t *text, size_t count, uint16_t tile_word, uint16_t row_stride,
    uint8_t x, uint8_t y, uint8_t color)
{
    for (size_t i = 0; i < count; ++i) {
        TheronV1UsGlyphPrepared glyph;
        if (!theron_v1_us_glyph_prepare(font, text[i], x, &glyph) ||
            !theron_v1_us_glyph_to_vdc(device, &glyph, x, y, tile_word,
                                       row_stride, color, false))
            return false;
        /* $A4BB advances by $A4, moving the tile address on wrap. */
        unsigned next = x + 6u;
        tile_word = (uint16_t)(tile_word + (next / 8u) * 16u);
        x = (uint8_t)(next & 7u);
    }
    return true;
}

bool theron_v1_scene_stage_text_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1CompactFont *font, const uint8_t *text, size_t capacity,
    uint16_t tile_word, uint16_t row_stride, uint8_t x, uint8_t y, uint8_t color)
{
    if (!device || !font || !font->ready || !text || !capacity ||
        x > 7u || y > 7u || !row_stride ||
        (device->ports.registers[5] & 0x1800u)) return false;
    size_t count = 0;
    while (count < capacity && text[count]) {
        /* Control bytes and glyphs outside the ASCII font are excluded. */
        if (count >= 32u || text[count] < 0x21u || text[count] > 0x5fu)
            return false;
        ++count;
    }
    if (count == capacity) return false;
    /* Reject address wrap before the glyph planner's 16-bit arithmetic. */
    unsigned last_x = x + (count ? (unsigned)(count - 1u) * 6u : 0u);
    size_t last = (size_t)tile_word + (last_x / 8u) * 16u +
        (y >= 3u ? row_stride : 0u) +
        ((last_x % 8u) >= 3u ? 16u : 0u) + 15u;
    if (last >= THERON_V1_VDC_VRAM_WORDS) return false;
    Theron_V1_VdcDevice *trial = malloc(sizeof *trial);
    if (!trial) return false;
    *trial = *device;
    trial->vwr_observer = NULL;
    trial->vwr_observer_context = NULL;
    bool valid = draw(trial, font, text, count, tile_word, row_stride, x, y, color);
    free(trial);
    if (!valid) return false;
    return draw(device, font, text, count, tile_word, row_stride, x, y, color);
}
