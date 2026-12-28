#ifndef FIRESTAFF_CSB_V22_WIDE_FLOOR_FOOTPRINTS_H
#define FIRESTAFF_CSB_V22_WIDE_FLOOR_FOOTPRINTS_H

#include "csb_v22_floor_ornament_world.h"

typedef struct CSB_V22_WideFloorFootprints {
    int present, graphic_index, zone_index, source_slot, mirror;
} CSB_V22_WideFloorFootprints;

/* F0172 scent visibility and F0108 C15 bitmap selection for one wide cell.
 * A valid cell without visible footprints succeeds with present == 0.
 * Additional lateral lanes reuse the nearest native lane. The caller must
 * still apply F0108 pass visibility and scene occlusion. Failure leaves output
 * unchanged. */
int csb_v22_wide_floor_footprints_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCells *cells,
    int cell_index, CSB_V22_WideFloorFootprints *output);

/* Inverse-project the C15 bitmap onto the floor using the same F31 C696
 * anchors as floor ornaments. The returned UVs apply F0108's right-side
 * mirror and G0076's centre flip. Bitmap dimensions must be those of the
 * selected original graphic. No GPU state or image storage is owned here. */
int csb_v22_floor_footprints_world_build(
    const uint8_t *layout, size_t layout_size,
    const CSB_V22_WideFloorFootprints *footprints,
    const CSB_V22_WideCell *cell, int bitmap_width, int bitmap_height,
    CSB_V22_FloorOrnamentWorld *output);

#endif
