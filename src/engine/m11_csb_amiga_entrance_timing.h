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

/* SOUND.C F0710 waits for both Paula pairs on A35. The last C03
 * starts at composite 61, six PAL VBlanks before composite 64. F0709
 * derives the hardware period from 72800 / the source period. */
static inline int m11_csb_amiga_entrance_sound_wait_vbl(
    unsigned int sample_bytes, unsigned int source_period,
    unsigned int audio_clock_hz)
{
    uint64_t units, vblanks;
    if (!sample_bytes || sample_bytes > 65535u || !source_period ||
        source_period > 255u || !audio_clock_hz) return 0;
    units = (uint64_t)sample_bytes * (72800u / source_period) * 50u;
    vblanks = (units + audio_clock_hz - 1u) / audio_clock_hz;
    return vblanks > 6u ? (int)(vblanks - 6u) : 0;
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
