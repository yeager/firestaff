#ifndef FIRESTAFF_CSB_V22_ACTOR_PACKET_H
#define FIRESTAFF_CSB_V22_ACTOR_PACKET_H

#include "csb_v22_mummy_mesh.h"

#define CSB_V22_ACTOR_PACKET_VERTEX_FLOATS 8
#define CSB_V22_ACTOR_PACKET_MAX_VERTICES \
    (CSB_V22_MUMMY_MESH_MAX_QUADS * 6)

typedef struct CSB_V22_ActorPacket {
    float vertices[CSB_V22_ACTOR_PACKET_MAX_VERTICES *
                   CSB_V22_ACTOR_PACKET_VERTEX_FLOATS];
    int vertex_count;
} CSB_V22_ActorPacket;

/* Translate one source-derived actor volume into the scene shader's common
 * position/UV/normal layout. center_x/z are view-local world coordinates. */
int csb_v22_actor_packet_from_mummy(
    const CSB_V22_MummyMesh *mesh, float center_x, float center_z,
    CSB_V22_ActorPacket *output);

#endif
