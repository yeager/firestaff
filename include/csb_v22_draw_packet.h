#ifndef FIRESTAFF_CSB_V22_DRAW_PACKET_H
#define FIRESTAFF_CSB_V22_DRAW_PACKET_H

#include "csb_v22_fmtowns_atlas.h"
#include "csb_v22_scene_mesh.h"

#define CSB_V22_DRAW_VERTEX_FLOATS 8
#define CSB_V22_DRAW_MAX_VERTICES (CSB_V22_SCENE_MESH_MAX_QUADS * 6)
#define CSB_V22_DRAW_MAX_WALLS (CSB_V22_SCENE_SNAPSHOT_CELLS * 4)

typedef struct CSB_V22_DrawWall {
    float x0, z0, x1, z1;
    float bottom, top;
} CSB_V22_DrawWall;

typedef struct CSB_V22_DrawPacket {
    /* Position xyz, atlas uv, world normal xyz; six vertices per quad. */
    float vertices[CSB_V22_DRAW_MAX_VERTICES * CSB_V22_DRAW_VERTEX_FLOATS];
    int vertex_count;
    /* Solid source walls for Modern local-light visibility. Doors and
     * cutout surfaces are deliberately excluded. */
    CSB_V22_DrawWall walls[CSB_V22_DRAW_MAX_WALLS];
    int wall_count;
} CSB_V22_DrawPacket;

/* Translate an admitted source scene to GPU-ready triangles. Atomic on
 * invalid geometry/material input; caller owns the current GL context and
 * all texture/program lifetime. No game state is advanced here. */
int csb_v22_draw_packet_build(
    const CSB_V22_SceneMesh *mesh,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_DrawPacket *output);

#endif
