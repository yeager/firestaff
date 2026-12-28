#ifndef FIRESTAFF_CSB_V22_WIDE_FLOOR_ORNAMENT_H
#define FIRESTAFF_CSB_V22_WIDE_FLOOR_ORNAMENT_H

#include "csb_v1_boot.h"
#include "csb_v22_wide_cells.h"

typedef struct CSB_V22_WideFloorOrnament {
    int present;
    int ordinal;
    int graphic_index;
    int zone_index;
    int source_slot;
    int mirror;
} CSB_V22_WideFloorOrnament;

/* F0108/M558 floor ornament only. Source depths 1..3 have eleven
 * MEDIA720 slots. Extra lateral cells use the nearest slot at that depth
 * for bitmap variant and C696 anchor, as a Modern extension. Door-front
 * M552, footprints, ceiling pits and walls have separate source paths.
 * A valid unornamented cell returns success with present == 0.
 * Failure leaves output unchanged. Visibility/occlusion is caller-owned. */
int csb_v22_wide_floor_ornament_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCells *cells,
    int cell_index, CSB_V22_WideFloorOrnament *output);

/* Resolve F0635 against the retained original F31 C696 layout once bitmap
 * dimensions are known. Coordinates are native viewport pixels. The
 * source helper can reject anchors entirely outside the native aperture;
 * this is not a wide-world visibility test. */
int csb_v22_wide_floor_ornament_origin(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideFloorOrnament *ornament,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);

#endif
