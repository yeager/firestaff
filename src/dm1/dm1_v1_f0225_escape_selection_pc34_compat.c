#include "dm1_v1_f0225_escape_selection_pc34_compat.h"

int DM1_F0225_SelectEscapePc34(
    const int nativeCages[4], const int sourceAllowed[4],
    struct RngState_Compat *rng, DM1_F0225EscapeSelectionPc34 *out)
{
    int tried[4], count = 0;
    if (!nativeCages || !sourceAllowed || !rng || !out) return 0;
    for (int i = 0; i < 4; ++i) {
        if ((nativeCages[i] != 0 && nativeCages[i] != 1) ||
            (sourceAllowed[i] != 0 && sourceAllowed[i] != 1)) return 0;
        tried[i] = nativeCages[i];
        count += tried[i];
    }
    out->selected = 0;
    out->slot = -1;
    out->drawCount = 0;
    /* PROJEXPL.C F0225:1083-1119, MEDIA298/MEDIA231 I34E/I34M:
     * each next untried candidate starts with a NEW RANDOM4. Exactly one
     * slot is marked per outer iteration. Four cages consume no draw.
     * F0223 is a pure element query, so pre-resolved admissions do not
     * reorder source mutations; movement must follow only after return. */
    while (count++ < 4) {
        int slot = F0732_COMBAT_RngRandom_Compat(rng, 4);
        ++out->drawCount;
        for (int scanned = 0; scanned < 4; ++scanned, slot = (slot + 1) & 3) {
            if (tried[slot]) continue;
            tried[slot] = 1;
            if (sourceAllowed[slot]) {
                out->selected = 1;
                out->slot = slot;
                return 1;
            }
            break;
        }
    }
    return 1;
}
