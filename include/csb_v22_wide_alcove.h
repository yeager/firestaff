#ifndef FIRESTAFF_CSB_V22_WIDE_ALCOVE_H
#define FIRESTAFF_CSB_V22_WIDE_ALCOVE_H

#include "csb_v22_wall_ornament_world.h"
#include "csb_v22_scene_things_pc34.h"

typedef struct CSB_V22_WideAlcoveObject {
    int graphic, zone, width, height, mirror;
    CSB_V22_WallOrnamentWorld world;
} CSB_V22_WideAlcoveObject;

/* F0107/F0115 front-wall alcove pass. The caller resolves the wall
 * ornament and supplies the source front-wall slot (4,5,6,9,10,11,14).
 * Objects on other absolute cells and non-object Things are not admitted.
 * The native bitmap dimensions belong to the graphic returned by the
 * existing F0115 alcove plan. Extra lateral cells translate the nearest
 * source lane. Invalid inputs leave output unchanged. */
int csb_v22_wide_alcove_object_build(
    const uint8_t *layout, size_t layout_size, const CSB_V22_WideCell *cell,
    const CSB_V22_SceneThing *thing, int party_direction, int source_slot,
    int pile_ordinal, int native_width, int native_height,
    CSB_V22_WideAlcoveObject *output);

#endif
