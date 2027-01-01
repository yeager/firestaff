/* The Japanese letters that come with Firestaff. */
#include "theron_jp_font.h"
#include <stdio.h>
#include <string.h>

static int failures;
static void check(int ok, const char* what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        failures++;
    }
}
static int ink(uint8_t first, uint8_t second) {
    uint8_t rows[32];
    int n = 0;
    if (!theron_jp_font_glyph(first, second, rows)) return -1;
    for (int i = 0; i < 256; ++i) n += rows[i / 8] >> (7 - i % 8) & 1;
    return n;
}

int main(void) {
    static const uint8_t name[] = {0x83, 0x5a, 0x83, 0x8d, 0x83, 0x93, 0}; /* Theron */
    uint8_t rows[32], other[32], pixels[64 * 20];
    int cells = 0, outside = 0;
    /* Every kana and the first and last common kanji have a picture. */
    for (int c = 0x9f; c <= 0xf1; ++c) check(ink(0x82, (uint8_t)c) > 5, "hiragana");
    for (int c = 0x40; c <= 0x96; ++c)
        if (c != 0x7f) check(ink(0x83, (uint8_t)c) > 5, "katakana");
    check(ink(0x88, 0x9f) > 20 && ink(0x98, 0x72) > 20, "kanji");
    check(ink(0x81, 0x40) == 0, "space");
    /* Single letters are shown in full width. */
    for (int c = 0; c < 26; ++c) {
        check(theron_jp_font_glyph((uint8_t)('A' + c), 0, rows) &&
              theron_jp_font_glyph(0x82, (uint8_t)(0x60 + c), other) &&
              !memcmp(rows, other, 32) && ink((uint8_t)('A' + c), 0) > 5, "capital letter");
        check(theron_jp_font_glyph((uint8_t)('a' + c), 0, rows) &&
              theron_jp_font_glyph(0x82, (uint8_t)(0x81 + c), other) &&
              !memcmp(rows, other, 32), "small letter");
    }
    for (int c = '0'; c <= '9'; ++c) check(ink((uint8_t)c, 0) > 5, "digit");
    check(ink(0, 0) < 0 && ink('\n', 0) < 0 && ink(0x82, 0x20) < 0 && ink(0x82, 0x7f) < 0 &&
          ink(0xa0, 0x40) < 0 && ink(0x99, 0x40) < 0 && ink(0xff, 0x40) < 0, "not a character");
    /* Drawing stays inside its box, and broken text draws nothing. */
    memset(pixels, 0, sizeof pixels);
    check(theron_jp_font_draw_text(name, 6, pixels, 64, 20, 2, 2, 7) > 20, "name");
    for (int i = 0; i < 64 * 20; ++i)
        if (pixels[i] && (i % 64 < 2 || i / 64 < 2 || i / 64 >= 18)) outside++;
    check(!outside && memchr(pixels, 7, sizeof pixels), "place of the name");
    check(theron_jp_font_draw_text(name, 6, NULL, 0, 0, 0, 0, 7) ==
              theron_jp_font_draw_text(name, 6, pixels, 64, 20, 50, 10, 7), "width of a cut name");
    /* Letters take their own width and one column, a blank takes four. */
    check(theron_jp_font_draw_text((const uint8_t*)"A", 1, NULL, 0, 0, 0, 0, 7) <= 16 &&
          theron_jp_font_draw_text((const uint8_t*)"I", 1, NULL, 0, 0, 0, 0, 7) <
              theron_jp_font_draw_text((const uint8_t*)"W", 1, NULL, 0, 0, 0, 0, 7) &&
          theron_jp_font_draw_text((const uint8_t*)" ", 1, NULL, 0, 0, 0, 0, 7) == 4,
          "letter widths");
    memset(pixels, 0, sizeof pixels);
    check(theron_jp_font_draw_text(name, 5, pixels, 64, 20, 2, 2, 7) == -1 &&
          !theron_jp_font_draw_line(name, 5, &cells, pixels, 64, 20, 0, 0, 16, 7) &&
          !memchr(pixels, 7, sizeof pixels), "broken text");
    check(theron_jp_font_draw_line(name, 6, &cells, NULL, 0, 0, 0, 0, 16, 7) && cells == 3 &&
          theron_jp_font_draw_line(name, 6, &cells, pixels, 64, 20, -8, -4, 8, 7) && cells == 3,
          "line");
    puts(failures ? "theron jp font: FAILED" : "theron jp font: ok");
    return failures != 0;
}
