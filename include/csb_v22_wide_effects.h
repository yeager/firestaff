#ifndef FIRESTAFF_CSB_V22_WIDE_EFFECTS_H
#define FIRESTAFF_CSB_V22_WIDE_EFFECTS_H

#include "csb_v22_scene_things_pc34.h"

typedef struct CSB_V22_WideEffectPlacement {
    int visible;
    int type;             /* C07 scroll, C09 chest, C14 projectile or C15 explosion */
    int mirror;           /* Chest source-image right-side flip */
    int explosion_scale;  /* C15 source scale in 1/32 units, zero for other types */
    float x, z;
} CSB_V22_WideEffectPlacement;

/* Preserve F0115 source admission for central cells. Extra cells use the
 * source quarter-square transform and the nearest depth's C15 scale. C15
 * D0C uses a separate M636 pattern and is rejected, as are nonordinary
 * explosion types such as fluxcage and rebirth. Projectile direction,
 * image selection, wall occlusion and drawing remain caller-owned. Output
 * is unchanged on invalid input. */
int csb_v22_wide_effect_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction,
    CSB_V22_WideEffectPlacement *output);

#endif
