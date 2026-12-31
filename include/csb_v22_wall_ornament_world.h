#ifndef FIRESTAFF_CSB_V22_WALL_ORNAMENT_WORLD_H
#define FIRESTAFF_CSB_V22_WALL_ORNAMENT_WORLD_H

#include "csb_v22_wide_cells.h"
#include <stddef.h>
#include <stdint.h>

typedef enum CSB_V22_WallOrnamentFace {
    CSB_V22_WALL_ORNAMENT_FRONT,
    CSB_V22_WALL_ORNAMENT_RIGHT,
    CSB_V22_WALL_ORNAMENT_LEFT
} CSB_V22_WallOrnamentFace;

/* As source_graphic: text that is cut into the carved stone. Red is the
 * depth of the cut and green the light on its edges. */
enum { CSB_V22_WALL_CUT_TEXT = -1 };

typedef struct CSB_V22_WallOrnamentWorld {
    int source_slot, zone_index, mirror, width, height, source_graphic;
    float position[4][3], uv[4][2], q[4];
    float normal[3];
} CSB_V22_WallOrnamentWorld;

/* F31 F0107/F0675/F0635 ordinary wall ornament placement. The caller
 * supplies the visible wall face, its source bitmap dimensions and coordinate
 * set. Extra lateral cells translate the nearest same-depth source plane.
 * Native C696 clipping is omitted. Use (uv*q,q) with perspective-correct
 * interpolation and divide by q for source-screen-linear sampling.
 * Does not resolve ordinals, bitmap variants, occlusion, special D1C overlays,
 * wall clipping or depth bias. Invalid input leaves output unchanged. */
int csb_v22_wall_ornament_world_build(
    const uint8_t *layout, size_t layout_size, int coordinate_set,
    const CSB_V22_WideCell *cell, CSB_V22_WallOrnamentFace face,
    int source_width, int source_height, int max_height,
    CSB_V22_WallOrnamentWorld *output);

#endif
