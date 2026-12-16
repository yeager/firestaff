#ifndef THERON_V1_JP_GLYPH_PREPARE_H
#define THERON_V1_JP_GLYPH_PREPARE_H

#include <stdbool.h>
#include <stdint.h>

enum { THERON_V1_JP_GLYPH_BYTES = 32 };

/* Model JP $71:A19B–A207 after BIOS $E060. The caller supplies the
 * 16 rows of two bytes produced by the BIOS, high byte first. In
 * proportional mode the rows are shifted left in place until the first
 * occupied column is at bit 7 of the high byte. Fixed mode leaves them
 * untouched. The return is the $A4 advance in pixels (0 for a null
 * argument). The caller owns BIOS font lookup and destination rendering.
 * fixed corresponds to a nonzero $5E6F. */
uint8_t theron_v1_jp_glyph_prepare(uint8_t rows[THERON_V1_JP_GLYPH_BYTES],
                                  bool fixed);

#endif
