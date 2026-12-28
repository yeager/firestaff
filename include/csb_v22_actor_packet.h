#ifndef FIRESTAFF_CSB_V22_ACTOR_PACKET_H
#define FIRESTAFF_CSB_V22_ACTOR_PACKET_H

#include "csb_v22_mummy_mesh.h"

#define CSB_V22_ACTOR_PACKET_VERTEX_FLOATS 8
#define CSB_V22_ACTOR_PACKET_MAX_VERTICES \
    (CSB_V22_MUMMY_MESH_MAX_QUADS * 6)

/* Authored high-detail actors may borrow a larger, caller-owned buffer. */
#define CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES 24300

typedef struct CSB_V22_ActorPacket {
    float vertices[CSB_V22_ACTOR_PACKET_MAX_VERTICES *
                   CSB_V22_ACTOR_PACKET_VERTEX_FLOATS];
    int vertex_count;
    const float *extended_vertices;
    uint32_t extended_shape_id; /* Stable local shape, independent of placement. */
} CSB_V22_ActorPacket;

static inline const float *csb_v22_actor_packet_vertices(
    const CSB_V22_ActorPacket *packet)
{
    return packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES
        ? packet->extended_vertices : packet->vertices;
}

/* Translate one source-derived actor volume into the scene shader's common
 * position/UV/normal layout. center_x/z are view-local world coordinates. */
int csb_v22_actor_packet_from_mummy(
    const CSB_V22_MummyMesh *mesh, float center_x, float center_z,
    CSB_V22_ActorPacket *output);

/* Find a conservative floor contact ellipse from the lowest vertices.
 * Returns zero for airborne or invalid actors. Output is x, z, radius x, z. */
int csb_v22_actor_contact_bounds(const CSB_V22_ActorPacket *packet,
                                 float output[4]);

/* Return zero, one or two consecutive contact ellipses. Ambiguous or
 * connected ground geometry keeps the single conservative ellipse. */
int csb_v22_actor_contact_patches(const CSB_V22_ActorPacket *packet, float output[8]);

/* Conservative body proxy for Modern torch shadows.
 * Output is center X, center Z, horizontal radius, height and bottom Y. */
int csb_v22_actor_shadow_bounds(const CSB_V22_ActorPacket *packet,
                                float output[5]);

#endif
