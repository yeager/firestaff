#ifndef FMTOWNS_FREE_FONT_H
#define FMTOWNS_FREE_FONT_H

#include <stddef.h>
#include <stdint.h>

/* The Japanese letters of FM Towns games. The original programs take them from
 * the computer's font ROM. Firestaff must run with nothing but the game's own
 * files, so it lays out a public domain font of the same size (16x16 and 8x16)
 * in the same order as the ROM. The shapes differ in detail from the ROM's. */

enum { FMTOWNS_FREE_FONT_BYTES = 8192 * 32 };

/* Fill a 256 KiB image laid out as FMT_FNT.ROM: JIS rows 1 to 7 and 16 to 47
 * and the 256 half-width letters. Returns 0 when `size` is wrong. */
int fmtowns_free_font_build(uint8_t *image, size_t size);

/* JIS X 0201, in fmtowns_free_font_ank.c. */
extern const uint8_t fmtowns_free_font_ank[256][16];

#endif
