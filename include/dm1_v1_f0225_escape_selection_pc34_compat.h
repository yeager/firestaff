#ifndef FIRESTAFF_DM1_V1_F0225_ESCAPE_SELECTION_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_F0225_ESCAPE_SELECTION_PC34_COMPAT_H
#include "memory_combat_pc34_compat.h"
/* Slots: west, east, north, south, as PROJEXPL.C F0225:1080-1119.
 * These must be real F0221 cage facts and F0223 element admissions, not
 * runtime explosion mirrors or generic F0203/F0708 creature passability.
 * The caller resolves actual Chaos before calling this selection stage. */
typedef struct {
    int selected; /* Otherwise all initially uncaged directions were denied. */
    int slot;     /* -1 when trapped. */
    int drawCount;
} DM1_F0225EscapeSelectionPc34;
int DM1_F0225_SelectEscapePc34(
    const int nativeCages[4], const int sourceAllowed[4],
    struct RngState_Compat *rng, DM1_F0225EscapeSelectionPc34 *out);
#endif
