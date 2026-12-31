#ifndef DM2_V1_KANA_TEXT_H
#define DM2_V1_KANA_TEXT_H

#include <stddef.h>

/* Japanese text of the FM Towns edition. The letters are pictures in GDAT
 * category 0x1C (JAPANESE_FONT), so no system font is involved.
 *
 * Source: skproject SKWINSPX/src/v4 skgdat.cpp:546 KANJI_FONT_LOAD,
 * sktext.cpp:458 DRAW_MBCS_STR and skcore.cpp:6462 QUERY_CHAR_METRICS. */

/* A line of Japanese text takes 15 rows (kskval2.h _4976_013a). */
#define DM2_V1_KANA_LINE_HEIGHT 15

/* The font belongs to the asset loader that was opened last and has one, and
 * goes away with it. */

/* Nonzero when the text needs the Japanese font and the font is loaded.
 * Follows QUERY_MBCS_PRESENCE. */
int dm2_v1_text_is_kana(const char *text);

/* QUERY_STR_METRICS: 6n-1 by 5 pixels for the plain font. */
void dm2_v1_text_size(const char *text, int *out_width, int *out_height);

/* Bytes of the first letter, and how many bytes fit in max_width pixels.
 * A break falls between letters, never inside one. */
int dm2_v1_text_letter_bytes(const char *text);
int dm2_v1_text_fit_bytes(const char *text, int max_width);

/* Copies the next row of a Japanese text, up to a line feed or max_width, and
 * returns the bytes read without the line feed. The row starts with the code
 * that selects the Japanese font, as in _3929_04e2_DRAW_TEXT_STRINGS
 * (sktext.cpp:338), because it can hold plain letters only. */
int dm2_v1_kana_row(const char *text, int max_width, char *row,
                    size_t capacity);

/* Calls dot once for every set pixel, counted from the top left corner of
 * the first letter. Returns 0 when the text is not Japanese. */
typedef void (*DM2_V1_KanaDot)(void *context, int x, int y);
int dm2_v1_kana_draw(const char *text, DM2_V1_KanaDot dot, void *context);

/* The callers place plain text by the top row of its letters; its bottom row
 * is four rows below. Japanese letters end one row above that bottom row
 * (sktext.cpp:597, dsty -= 14), so they start ten rows higher. */
#define DM2_V1_KANA_ABOVE_ASCII_TOP 10

#endif
