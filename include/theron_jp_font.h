#ifndef THERON_JP_FONT_H
#define THERON_JP_FONT_H

#include <stddef.h>
#include <stdint.h>

/* The letters of the Japanese Theron's Quest.  The original borrows them from
 * the console's System Card.  Firestaff has a public domain font of the same
 * size instead, so that the game needs nothing but its own disc. */

/* The 16 rows of a character, two bytes each, left pixel in the highest bit.
 * `second` counts only when `first` is the lead byte of a Shift-JIS pair; a
 * single letter is shown in full width as the original does.  Returns 0 and
 * leaves `rows` alone for a code that is not a character. */
int theron_jp_font_glyph(uint8_t first, uint8_t second, uint8_t rows[32]);

/* Draw one line as the original does: each letter moves to the left edge of its
 * cell and takes only its own width and one column more ($71:A1AE-$71:A207).
 * Returns the width of the line, or -1 with nothing drawn when it is not text.
 * `pixels` may be NULL. */
int theron_jp_font_draw_text(const uint8_t* text, size_t length, uint8_t* pixels,
                             int width, int height, int x, int y, uint8_t color);

/* Count the characters of one line and, unless `pixels` is NULL, draw them
 * `cellSize` pixels wide and high.  Nothing is drawn when the line is not text. */
int theron_jp_font_draw_line(const uint8_t* text, size_t length, int* cells,
                             uint8_t* pixels, int width, int height, int x, int y,
                             int cellSize, uint8_t color);

/* JIS rows 1 to 7 and 16 to 47, in theron_jp_font_data.c. */
enum { THERON_JP_FONT_GLYPHS = 39 * 94 };
extern const uint16_t theron_jp_font_data[THERON_JP_FONT_GLYPHS][16];

#endif
