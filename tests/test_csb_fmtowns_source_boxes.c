#include "csb_v1_fmtowns_utility_render.h"

#include <stdio.h>
#include <string.h>

/* Independent F7030 oracle in source coordinates, before F31J's 2x scaling. */
static int box_pixel(int x, int y, int l, int r, int t, int b,
                     int width, int fill, int line, int previous)
{
    if (width < 0) {
        l += width; r -= width; t += width; b -= width;
        width = -width;
    }
    if (x < l || x > r || y < t || y > b) return previous;
    if (width && (x <= l + width || x >= r - width ||
                  y <= t + width || y >= b - width)) return fill;
    return line;
}

int main(void)
{
    static const int colors[16] = {0,12,1,2,13,15,3,5,10,8,9,11,7,6,4,14};
    static uint8_t pixels[CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS];
    CSB_V1_FmtownsUtilityHandoffReceipt handoff = {0};
    handoff.valid = handoff.static_art_verified = 1;
    handoff.language = CSB_FMTOWNS_SWITCH_JAPANESE;
    memset(pixels, 0xaa, sizeof(pixels));
    if (!csb_v1_fmtowns_utility_draw_japanese_editor_initial_panels(
            &handoff, pixels, sizeof(pixels))) return 1;
    for (int y = 0; y < 400; ++y) {
        for (int x = 0; x < 640; ++x) {
            int sx = x / 2, sy = y / 2;
            int expected = box_pixel(sx, sy, 157,252,60,146,3,3,0,0xaa);
            expected = box_pixel(sx, sy, 284,305,41,171,2,2,0,expected);
            for (int i = 1; i < 16; ++i)
                if (sx >= 286 && sx <= 303 && sy >= 43+i*8 && sy <= 49+i*8)
                    expected = colors[i];
            expected = box_pixel(sx, sy, 286,303,43,49,1,15,colors[0],expected);
            if (pixels[y*640+x] != expected) {
                fprintf(stderr, "F7030 mismatch at %d,%d: %u != %d\n",
                        x, y, pixels[y*640+x], expected);
                return 1;
            }
        }
    }
    return 0;
}
