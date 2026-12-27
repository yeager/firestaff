#ifndef FIRESTAFF_TEST_DM1_MODERN_T447_ITEM_PROBE_H
#define FIRESTAFF_TEST_DM1_MODERN_T447_ITEM_PROBE_H

#include "m11_game_view.h"

typedef struct Dm1ModernT447ItemProbeResult {
    unsigned short sourceThing;
    int sourceX, sourceY, sourceCell;
    unsigned int projectedOpaque;
    unsigned int finalOwned;
    unsigned int finalCovered;
    unsigned int mummyCovered;
} Dm1ModernT447ItemProbeResult;

/* Test-only differential oracle. Alters decoded G500 pixels in memory,
 * restores them, and checks the original source frame is byte-identical. */
int dm1_modern_t447_item_probe(M11_GameViewState *state,
    Dm1ModernT447ItemProbeResult *out);

#endif
