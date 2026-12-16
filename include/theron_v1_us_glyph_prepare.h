#ifndef THERON_V1_US_GLYPH_PREPARE_H
#define THERON_V1_US_GLYPH_PREPARE_H

#include "theron_v1_compact_font.h"
#include <stdbool.h>
#include <stdint.h>

enum { THERON_V1_US_GLYPH_ROWS = 6 };

typedef struct {
    uint8_t main[THERON_V1_US_GLYPH_ROWS];
    uint8_t spill[THERON_V1_US_GLYPH_ROWS];
} TheronV1UsGlyphPrepared;

/* Model US $71:A110–A172 after glyph selection. Index is the byte
 * passed in A, and pixel_offset is $9D (0..7). The source font table
 * has 120 authenticated entries. Output corresponds to $2EFD and
 * $2F03, six bytes each. The caller owns $A0 (copied to $A4),
 * cursor state, VDC composition and control-byte handling.
 * Reject unproven indices and offsets without changing output. */
bool theron_v1_us_glyph_prepare(const TheronV1CompactFont *font,
                                uint8_t index, uint8_t pixel_offset,
                                TheronV1UsGlyphPrepared *out);

#endif
