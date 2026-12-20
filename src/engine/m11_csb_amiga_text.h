#ifndef M11_CSB_AMIGA_TEXT_H
#define M11_CSB_AMIGA_TEXT_H

#include "font_m11.h"

/* TEXT2.C F0644 (MEDIA746), Tloc_3EB2 masks five pixels per
 * character and advances six. The spacing column remains untouched.
 * The original font stores one ASCII byte per row and character. */
static inline void m11_csb_amiga_draw_text_char(
    const M11_FontState *font, unsigned char *fb, int width, int height,
    int x, int y, unsigned char ch, unsigned char foreground, int background,
    int scale)
{
    if (!font || !font->loaded || !fb || width <= 0 || height <= 0 ||
        ch >= 128 || scale != 1) return;
    for (int row = 0; row < M11_FONT_BITMAP_HEIGHT; ++row) {
        int py = y + row;
        if (py < 0 || py >= height) continue;
        unsigned char bits = font->bitmap[row * 128 + ch];
        for (int col = 0; col < 5; ++col) {
            int px = x + col;
            if (px < 0 || px >= width) continue;
            if (bits & (1u << (4 - col))) fb[py * width + px] = foreground;
            else if (background >= 0) fb[py * width + px] = (unsigned char)background;
        }
    }
}
#endif
