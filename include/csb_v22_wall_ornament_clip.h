#ifndef FIRESTAFF_CSB_V22_WALL_ORNAMENT_CLIP_H
#define FIRESTAFF_CSB_V22_WALL_ORNAMENT_CLIP_H

#include "csb_v22_wall_ornament_world.h"

#define CSB_V22_WALL_CLIP_MAX_VERTICES 8

typedef struct CSB_V22_WallClipVertex {
    float position[3], uv[2], q;
} CSB_V22_WallClipVertex;

typedef struct CSB_V22_WallClippedOrnament {
    int count;
    CSB_V22_WallClipVertex vertex[CSB_V22_WALL_CLIP_MAX_VERTICES];
    float normal[3];
} CSB_V22_WallClippedOrnament;

/* Clip a convex source-projected ornament to the solid cell face emitted by
 * scene_mesh. This is a Modern physical-surface constraint, not native C004
 * screen clipping. An empty intersection succeeds with count zero. Invalid
 * input leaves output unchanged. Triangulate the resulting convex polygon as
 * a fan; interpolate (uv*q,q), then divide in the fragment shader. */
int csb_v22_wall_ornament_clip(
    const CSB_V22_WallOrnamentWorld *world, const CSB_V22_WideCell *cell,
    CSB_V22_WallOrnamentFace face, CSB_V22_WallClippedOrnament *output);

#endif
