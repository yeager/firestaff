#include "csb_v22_actor_packet.h"

#include <math.h>
#include <string.h>

int csb_v22_actor_packet_from_mummy(
    const CSB_V22_MummyMesh *mesh, float center_x, float center_z,
    CSB_V22_ActorPacket *output)
{
    static const int triangles[6] = {0,1,2,0,2,3};
    CSB_V22_ActorPacket candidate;
    int quad, vertex;
    if (!mesh || !output || mesh->quad_count < 1 ||
        mesh->quad_count > CSB_V22_MUMMY_MESH_MAX_QUADS ||
        !isfinite(center_x) || !isfinite(center_z)) return 0;
    memset(&candidate, 0, sizeof(candidate));
    for (quad = 0; quad < mesh->quad_count; ++quad) {
        const CSB_V22_MummyMeshQuad *source = &mesh->quads[quad];
        for (vertex = 0; vertex < 6; ++vertex) {
            const CSB_V22_MummyMeshVertex *point =
                &source->vertices[triangles[vertex]];
            float *target = &candidate.vertices[
                candidate.vertex_count * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS];
            int component;
            if (!isfinite(point->x) || !isfinite(point->y) ||
                !isfinite(point->z) || !isfinite(point->u) ||
                !isfinite(point->v) || point->u < 0.0f || point->u > 1.0f ||
                point->v < 0.0f || point->v > 1.0f) return 0;
            for (component = 0; component < 3; ++component)
                if (!isfinite(source->normal[component])) return 0;
            target[0] = point->x + center_x;
            target[1] = point->y;
            target[2] = point->z + center_z;
            target[3] = point->u;
            target[4] = point->v;
            target[5] = source->normal[0];
            target[6] = source->normal[1];
            target[7] = source->normal[2];
            ++candidate.vertex_count;
        }
    }
    candidate.extended_vertices = NULL;
    candidate.extended_shape_id = 0;
    *output = candidate;
    return 1;
}
