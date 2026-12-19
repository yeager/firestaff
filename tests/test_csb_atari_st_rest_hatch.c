#include "../src/engine/m11_csb_atari_st_hud_hatch.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    uint8_t pixels[320 * 200];
    for (int inventory = 0; inventory < 2; ++inventory) {
        memset(pixels, 7, sizeof(pixels));
        m11_csb_atari_st_hatch_rest_menus(pixels, inventory);
        for (int y = 0; y < 200; ++y) {
            for (int x = 0; x < 320; ++x) {
                const int in_box = x >= 224 &&
                    ((y >= 42 && y <= 74) || (y >= 77 && y <= 121) ||
                     (!inventory && y >= 124 && y <= 168));
                const uint8_t expected =
                    in_box && ((x ^ y) & 1) == 0 ? 0u : 7u;
                if (pixels[y * 320 + x] != expected) {
                    fprintf(stderr, "Rest hatch mismatch at %d,%d\n", x, y);
                    return 1;
                }
            }
        }
    }
    return 0;
}
