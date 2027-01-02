#ifndef FIRESTAFF_M11_MODERN_PAGE_TEXT_H
#define FIRESTAFF_M11_MODERN_PAGE_TEXT_H

#include <stdint.h>

/* The lettering of a 320x200 page, drawn in Modern as strokes instead of
 * enlarged pixels. Letters are recognised on the page by the game's own font,
 * five pixels by six at every sixth pixel, so they keep their form, place,
 * color and language. What is not recognised stays as it was. */

enum { M11_PAGE_FONT_BYTES = 768 };
enum { M11_INK_LETTER = 1, M11_INK_SHADOW = 2 };

/* Make a font known: 128 glyphs side by side in six rows of 128 bytes, each
 * glyph in the low five bits. Fonts add up. NULL is ignored. */
void m11_modern_page_text_font(const uint8_t *rows);

/* Find the letters outside the skipped rectangle (width 0 for none). Each of
 * their pixels gets M11_INK_LETTER in `ink` and its color in `tint`, and each
 * pixel of a dark shadow below it or right of that gets M11_INK_SHADOW. Both are
 * removed from the page, which shows what lies around them instead. Returns
 * the number of letters. */
int m11_modern_page_text(uint8_t *page, const uint8_t palette[256][3],
                         int skipX, int skipY, int skipWidth, int skipHeight,
                         int japanese, uint8_t *ink, uint8_t *tint);

/* Remove a word from a place of the page: everything colorful or dark, with
 * what lies around it shown instead. */
void m11_modern_page_text_erase(uint8_t *page, const uint8_t palette[256][3],
                                int x, int y, int width, int height);

#endif
