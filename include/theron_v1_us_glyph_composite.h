#ifndef THERON_V1_US_GLYPH_COMPOSITE_H
#define THERON_V1_US_GLYPH_COMPOSITE_H

#include "theron_v1_us_glyph_prepare.h"
#include <stdbool.h>
#include <stdint.h>

enum { THERON_V1_US_GLYPH_TILE_BYTES = 32, THERON_V1_US_GLYPH_MAX_TILES = 4 };

typedef struct {
    uint16_t word_address;
    uint8_t source_row, tile_row, row_count, mask;
    bool spill;
} TheronV1UsGlyphTileSpan;

/* Plan the US $71:A172–A1B2 tile operations in source order. The
 * offsets are pixel positions within an 8x8 tile. base_word is $93/$94
 * and row_stride is $97/$98. Addresses wrap as 16-bit words. Returns
 * 0 for invalid arguments. The caller reads and writes each tile in
 * order, including when addresses alias. */
unsigned theron_v1_us_glyph_tile_plan(uint8_t x_offset, uint8_t y_offset,
    uint16_t base_word, uint16_t row_stride,
    TheronV1UsGlyphTileSpan spans[THERON_V1_US_GLYPH_MAX_TILES]);

/* Apply $A1D3–A276 to one 32-byte VDC tile read from span.word_address.
 * The tile uses two groups of eight 16-bit rows for planes 0/1 and 2/3.
 * color is $09, with background in bits 0–3 and foreground in bits 4–7.
 * preserve_mask corresponds to nonzero $2875. A span must come from
 * tile_plan. The caller owns VRAM I/O. Invalid spans leave tile unchanged. */
bool theron_v1_us_glyph_composite(const TheronV1UsGlyphPrepared *glyph,
    const TheronV1UsGlyphTileSpan *span, uint8_t color, bool preserve_mask,
    uint8_t tile[THERON_V1_US_GLYPH_TILE_BYTES]);

typedef struct {
    uint16_t tile_word;
    uint8_t x_offset, position, remaining;
} TheronV1UsGlyphCursor;

/* Model $71:A342–A360 after a glyph. advance is caller-owned $A4.
 * position and remaining correspond to $2873 and $9F. */
bool theron_v1_us_glyph_advance(TheronV1UsGlyphCursor *cursor, uint8_t advance);

#endif
