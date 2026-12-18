#ifndef M11_CSB_ATARI_ST_FADE_H
#define M11_CSB_ATARI_ST_FADE_H
#include <stdint.h>

enum { M11_CSB_ST_FADE_NONE = 0, M11_CSB_ST_FADE_OUT = 1,
       M11_CSB_ST_FADE_IN = 2, M11_CSB_ST_FADE_VBLANKS = 8 };

/* F0442 fades out the entrance, then fades in credits. Keyboard
 * characters remain in the Atari buffer until its first credits wait. */
static inline int m11_csb_atari_st_credits_entering(int phase, int active)
{
    return (phase == M11_CSB_ST_FADE_OUT && !active) ||
           (phase == M11_CSB_ST_FADE_IN && active);
}

/* PALETTE.C F0436, S20/S21. Each VBlank moves each 3-bit
 * channel one hardware level toward the target, for eight VBlanks. */
static inline uint16_t m11_csb_atari_st_fade_rgb3(uint16_t color,
                                                 int phase, unsigned step)
{
    uint16_t result = 0;
    for (unsigned shift = 0; shift <= 8; shift += 4) {
        unsigned target = (color >> shift) & 7u;
        unsigned level = target;
        if (phase == M11_CSB_ST_FADE_OUT)
            level = target > step ? target - step : 0u;
        else if (phase == M11_CSB_ST_FADE_IN)
            level = target < step ? target : step;
        result |= (uint16_t)(level << shift);
    }
    return result;
}
#endif
