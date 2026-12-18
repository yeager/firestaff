/* TEXT2.C F0644, COORD.C G2086_=1 and G2083_=6:
 * the M653 cell starts at Y + 1 - (6 - 1). */
#include "m11_game_view.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    M11_FontState font;
    unsigned char bitmap[M11_FONT_BITMAP_BYTES] = {0};
    unsigned char pixels[40 * 40];
    const unsigned char chars[] = {'A', 'B'};
    memset(pixels, 9, sizeof(pixels));
    /* One marked pixel per glyph in the original 1024x6 M653 layout. */
    for (int i = 0; i < 2; ++i) {
        int x = chars[i] * 8 + M11_FONT_X_OFFSET;
        bitmap[x / 8] |= (unsigned char)(0x80u >> (x & 7));
    }
    if (!M11_Font_LoadFromRawBitmap(&font, M11_FONT_GRAPHIC_INDEX_PC34,
                                    bitmap, sizeof(bitmap)) ||
        !M11_GameView_ProbeDrawCsbFmtownsJapaneseAsciiText(
            &font, pixels, 40, 40, 2, 20, "AB", 13, 12)) return 1;
    for (int y = 0; y < 40; ++y) {
        for (int x = 0; x < 40; ++x) {
            unsigned char expected = 9;
            if (y >= 16 && y <= 21 && x >= 2 && x < 14)
                expected = y == 16 && (x == 2 || x == 8) ? 13 : 12;
            if (pixels[y * 40 + x] != expected) {
                fprintf(stderr, "F31J ASCII pixel mismatch at %d,%d\n", x, y);
                return 1;
            }
        }
    }
    return 0;
}
