#ifndef FIRESTAFF_CSB_V22_WIDE_DRAW_PACKET_H
#define FIRESTAFF_CSB_V22_WIDE_DRAW_PACKET_H

#include "csb_v22_draw_packet.h"
#include "csb_v22_wide_mesh.h"

#define CSB_V22_WIDE_MAX_VERTICES (CSB_V22_WIDE_MAX_QUADS * 6)
#define CSB_V22_WIDE_MAX_WALLS (CSB_V22_WIDE_MAX_CELLS * 4)

typedef struct CSB_V22_WideDrawPacket {
    float vertices[CSB_V22_WIDE_MAX_VERTICES * CSB_V22_DRAW_VERTEX_FLOATS];
    int vertex_count;
    CSB_V22_DrawWall walls[CSB_V22_WIDE_MAX_WALLS];
    int wall_count;
} CSB_V22_WideDrawPacket;

/* Translate standalone wide geometry using the same atlas and shadow
 * rules as the source-framed draw packet. Output is unchanged on failure.
 * The existing GL renderer does not yet accept this larger packet. */
int csb_v22_wide_draw_packet_build(
    const CSB_V22_WideMesh *mesh,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideDrawPacket *output);

#endif
