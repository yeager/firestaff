#ifndef THERON_V1_JP_FONT_ASSET_H
#define THERON_V1_JP_FONT_ASSET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { THERON_V1_JP_FONT_GLYPHS = 3367, THERON_V1_JP_FONT_GLYPH_BYTES = 32,
       THERON_V1_JP_FONT_BYTES = THERON_V1_JP_FONT_GLYPHS * THERON_V1_JP_FONT_GLYPH_BYTES };

/* A borrowed, authenticated bitmap-only asset. No firmware is mapped or run. */
typedef struct {
    const uint8_t *bytes;
    size_t size;
    uint32_t tag;
} TheronV1JpFontAsset;

/* The caller retains the immutable asset until the view is discarded. */
bool theron_v1_jp_font_asset_bind(TheronV1JpFontAsset *, const uint8_t *, size_t);
/* Convert a Shift-JIS pair to the System Card 3 compact font ordinal.
 * The mapping follows glyph_offset in theron_v1_scene_jp_bios_glyph.c. */
bool theron_v1_jp_font_ordinal(uint8_t high, uint8_t low, uint16_t *ordinal);
/* Copies the original 16 big-endian rows. Invalid input leaves output intact. */
bool theron_v1_jp_font_asset_glyph(const TheronV1JpFontAsset *, uint16_t ordinal,
    uint8_t rows[THERON_V1_JP_FONT_GLYPH_BYTES]);

#endif
