#ifndef M11_CSB_AMIGA_ENTRANCE_TIMING_H
#define M11_CSB_AMIGA_ENTRANCE_TIMING_H

/* ENTRANCE.C F0438 schedules C03 at the first composite and every
 * 40 VBlanks thereafter. A31/A35 composites advance two pixels every
 * two VBlanks. The host debt must be zero at the source boundary. */
static inline int m11_csb_amiga_entrance_rattle_due(int step, int debt)
{
    return debt == 0 && step >= 1 && step < 64 && (step - 1) % 20 == 0;
}

#endif
