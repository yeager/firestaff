#ifndef M11_CSB_AMIGA_CREDITS_FADE_H
#define M11_CSB_AMIGA_CREDITS_FADE_H
#include <stdint.h>
#include "m11_csb_atari_st_fade.h"

/* ReDMCSB PALETTE.C F0436/F1127, VDEOAMIG.C G3248. Each source
 * transition advances one row per VBL for 15 VBLs. */
static inline uint16_t m11_csb_amiga_credits_fade_rgb4(
    uint16_t color, int phase, unsigned step)
{
    static const unsigned char increments[15][16] = {
        { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1 },
        { 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 1, 1, 1 },
        { 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1 },
        { 0, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1 },
        { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 1, 1, 1 },
        { 0, 0, 0, 0, 1, 0, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1 },
        { 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1 },
        { 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1 },
        { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1 },
        { 0, 0, 1, 0, 1, 0, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1 },
        { 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1 },
        { 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 1, 0, 1, 1, 1 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 1 },
        { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }
    };
    uint16_t result = 0;
    if (phase == M11_CSB_ST_FADE_NONE) return color;
    if (step > 15u) step = 15u;
    for (unsigned shift = 0; shift <= 8; shift += 4) {
        unsigned value = (color >> shift) & 15u;
        unsigned delta = 0;
        for (unsigned i = 0; i < step; ++i) delta += increments[i][value];
        unsigned channel = phase == M11_CSB_ST_FADE_OUT ? value - delta : delta;
        result |= (uint16_t)(channel << shift);
    }
    return result;
}

/* F0439 draws C004 behind the blank palette, then fades to G0020. */
static inline void m11_csb_amiga_entrance_begin_fade(int *phase, unsigned *step)
{
    *phase = M11_CSB_ST_FADE_IN;
    *step = 0u;
}

/* F0442 fades out then in before its 1800-VBL wait. On return F0439
 * fades to black before revealing the entrance. */
static inline void m11_csb_amiga_credits_fade_tick(
    int *phase, unsigned *step, int *credits, int *remaining)
{
    if (*phase == M11_CSB_ST_FADE_OUT) {
        if (++*step >= (15u)) {
            *credits = !*credits;
            *remaining = 0;
            *step = 0;
            *phase = M11_CSB_ST_FADE_IN;
        }
    } else if (*phase == M11_CSB_ST_FADE_IN) {
        if (++*step >= 15u) {
            *step = 0;
            *phase = M11_CSB_ST_FADE_NONE;
            *remaining = *credits ? 1800 : 0;
        }
    } else if (*credits && *remaining > 0 && --*remaining == 0) {
        *phase = M11_CSB_ST_FADE_OUT;
        *step = 0;
    }
}
#endif
