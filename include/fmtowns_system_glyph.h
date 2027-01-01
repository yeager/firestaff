#ifndef FMTOWNS_SYSTEM_GLYPH_H
#define FMTOWNS_SYSTEM_GLYPH_H

#include <stdint.h>

/* FM Towns programs draw Japanese letters with the computer's font ROM. The
 * game must run without one, so Firestaff's own public domain letters stand in.
 * FIRESTAFF_FMTOWNS_FONT_ROM may name the user's own ROM, read in place, for
 * the original shapes. */
int fmtowns_system_font_bind(void);

/* One letter as EGB_sjisString draws it (F31J TEXT2.C F0952): 16x16 for a
 * Shift-JIS pair, 8x16 when `trail` is zero. Fits CSB_V1_F31JGlyphProvider. */
int fmtowns_system_glyph(void *context, uint8_t lead, uint8_t trail,
                         uint8_t glyph[32]);

#endif
