#include "csb_v1_atari_f0115_creature_plan.h"
#include <stdio.h>

int main(void)
{
    /* MEDIA009 F0129, BLTSHRNK.C:258-276, for a 32/20 shrink.
     * The mirrored image reverses these output samples after shrinking. */
    const int expected[5] = {1, 2, 4, 6, 7};
    unsigned int i;
    for (i = 0; i < 5; ++i) {
        int actual = csb_v1_atari_f0115_scaled_pixel(8, 5, i);
        if (actual != expected[i]) {
            fprintf(stderr, "sample %u: got %d expected %d\n", i, actual, expected[i]);
            return 1;
        }
    }
    /* C10's native 64-pixel projectile at scale 25/32 draws 50 pixels.
     * Full-precision division incorrectly samples source pixel 60 here. */
    if (csb_v1_atari_f0115_scaled_pixel(64, 50, 46) != 59) return 4;
    for (i = 0; i < 8; ++i)
        if (csb_v1_atari_f0115_scaled_pixel(8, 8, i) != (int)i) return 2;
    if (csb_v1_atari_f0115_scaled_pixel(0, 5, 0) != -1 ||
        csb_v1_atari_f0115_scaled_pixel(8, 0, 0) != -1 ||
        csb_v1_atari_f0115_scaled_pixel(8, 5, 5) != -1) return 3;
    return 0;
}
