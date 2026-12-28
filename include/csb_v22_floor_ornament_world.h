#ifndef FIRESTAFF_CSB_V22_FLOOR_ORNAMENT_WORLD_H
#define FIRESTAFF_CSB_V22_FLOOR_ORNAMENT_WORLD_H

#include "csb_v22_wide_floor_ornament.h"

typedef struct CSB_V22_FloorOrnamentWorld {
    /* Top-left, top-right, bottom-right, bottom-left in native bitmap order.
     * World X points right, Y is up, and negative Z points into the dungeon. */
    float position[4][3];
    float uv[4][2];
    /* For source-pixel-linear sampling, interpolate (uv * q, q) with
     * perspective correction and divide by q in the fragment shader.
     * Ordinary UV interpolation instead gives a physically tiled decal. */
    float q[4];
} CSB_V22_FloorOrnamentWorld;

/* Inverse-project the F31 C696/F0635 bitmap rectangle onto the floor using
 * the calibrated Modern source projection. Extra lanes translate the nearest
 * source lane's quad by whole world squares. C696 native clipping is not
 * applied. This is a planar Modern approximation of the painted perspective.
 * Layout is the decoded original C696. No occlusion, depth bias or draw state
 * is implied. Invalid inputs leave output unchanged. */
int csb_v22_floor_ornament_world_build(
    const uint8_t *layout, size_t layout_size,
    const CSB_V22_WideFloorOrnament *ornament,
    const CSB_V22_WideCell *cell, int bitmap_width, int bitmap_height,
    CSB_V22_FloorOrnamentWorld *output);

#endif
