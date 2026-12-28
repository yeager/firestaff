#ifndef FIRESTAFF_CSB_V22_WIDE_FLOOR_OBJECT_H
#define FIRESTAFF_CSB_V22_WIDE_FLOOR_OBJECT_H

#include "csb_v22_scene_things_pc34.h"

typedef struct CSB_V22_WideFloorObjectPlacement {
    int visible;
    int native_graphic; /* Existing central model/texture selection key. */
    int mirror;
    float x, z;
} CSB_V22_WideFloorObjectPlacement;

/* Non-potion C05..C10 floor objects only. The caller supplies the visible
 * pile ordinal for this square and absolute cell, as in the central path.
 * Source cells retain F0115 admission, mirror and pile placement. Extra
 * cells use quarter-square positions and the corresponding depth's source
 * pile cycle. Wall occlusion and model drawing remain the caller's work. */
int csb_v22_wide_floor_object_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction, int pile_ordinal,
    CSB_V22_WideFloorObjectPlacement *output);

#endif
