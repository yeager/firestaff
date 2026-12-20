#ifndef M11_CSB_AMIGA_ENTRANCE_TIMING_H
#define M11_CSB_AMIGA_ENTRANCE_TIMING_H

#include <stdint.h>

/* ENTRANCE.C F0438 schedules C03 at the first composite and every
 * 40 VBlanks thereafter. A31/A35 composites advance two pixels every
 * two VBlanks. The host debt must be zero at the source boundary. */
static inline int m11_csb_amiga_entrance_rattle_due(int step, int debt)
{
    return debt == 0 && step >= 1 && step < 64 && (step - 1) % 20 == 0;
}

/* Advance one PAL VBlank. Return the cue when the new composite becomes
 * visible, including the first composite after F0441's delay. */
static inline int m11_csb_amiga_entrance_tick(int *step, int *debt)
{
    int cue = 0;
    if (*step == 0 && *debt > 0) {
        if (--*debt == 0) {
            *step = 1;
            return m11_csb_amiga_entrance_rattle_due(*step, 0);
        }
        return 0;
    }
    *debt += 20;
    while (*debt >= 40 && *step < 64) {
        *debt -= 40;
        ++*step;
        if (m11_csb_amiga_entrance_rattle_due(*step, 0)) cue = 1;
    }
    return cue;
}

#endif
