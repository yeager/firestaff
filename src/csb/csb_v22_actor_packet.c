#include "csb_v22_actor_packet.h"

#include <math.h>

int csb_v22_actor_shadow_bounds(const CSB_V22_ActorPacket *packet,
                                float output[5])
{
    const float *vertices;
    float bottom, top, min_x = 0, max_x = 0, min_z = 0, max_z = 0;
    float all_min_x, all_max_x, all_min_z, all_max_z;
    int found = 0;
    if (!packet || !output || packet->vertex_count < 1 ||
        packet->vertex_count > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        !(vertices = csb_v22_actor_packet_vertices(packet))) return 0;
    bottom = top = vertices[1];
    all_min_x = all_max_x = vertices[0];
    all_min_z = all_max_z = vertices[2];
    for (int i = 0; i < packet->vertex_count; ++i) {
        const float *v = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if (!isfinite(v[0]) || !isfinite(v[1]) || !isfinite(v[2])) return 0;
        bottom = fminf(bottom, v[1]);
        top = fmaxf(top, v[1]);
        all_min_x = fminf(all_min_x, v[0]); all_max_x = fmaxf(all_max_x, v[0]);
        all_min_z = fminf(all_min_z, v[2]); all_max_z = fmaxf(all_max_z, v[2]);
    }
    if (bottom < -0.08f || bottom > 1.5f || top < 0.06f ||
        top - bottom < 0.06f || top > 2.5f)
        return 0;
    /* Middle-height vertices exclude feet and most extended weapon tips. */
    for (int i = 0; i < packet->vertex_count; ++i) {
        const float *v = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        float fraction = (v[1] - bottom) / (top - bottom);
        if (fraction < 0.25f || fraction > 0.75f) continue;
        if (!found) {
            min_x = max_x = v[0]; min_z = max_z = v[2]; found = 1;
        } else {
            min_x = fminf(min_x, v[0]); max_x = fmaxf(max_x, v[0]);
            min_z = fminf(min_z, v[2]); max_z = fmaxf(max_z, v[2]);
        }
    }
    if (!found) {
        min_x = all_min_x; max_x = all_max_x;
        min_z = all_min_z; max_z = all_max_z;
    }
    output[0] = (min_x + max_x) * 0.5f;
    output[1] = (min_z + max_z) * 0.5f;
    output[2] = fminf(0.30f, fmaxf(0.025f,
        0.35f * fmaxf(max_x - min_x, max_z - min_z)));
    output[4] = fmaxf(0.0f, bottom);
    output[3] = fminf(2.5f, fmaxf(0.06f, top - output[4]));
    return 1;
}

int csb_v22_actor_contact_bounds(const CSB_V22_ActorPacket *packet,
                                 float output[4])
{
    const float *vertices;
    float bottom, min_x = 0, max_x = 0, min_z = 0, max_z = 0;
    int found = 0;
    if (!packet || !output || packet->vertex_count < 1 ||
        packet->vertex_count > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        !(vertices = csb_v22_actor_packet_vertices(packet))) return 0;
    bottom = vertices[1];
    for (int i = 0; i < packet->vertex_count; ++i) {
        const float *v = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if (!isfinite(v[0]) || !isfinite(v[1]) || !isfinite(v[2])) return 0;
        if (v[1] < bottom) bottom = v[1];
    }
    /* The contact proxy belongs to the party-level floor. */
    if (bottom < -0.08f || bottom > 0.08f) return 0;
    for (int i = 0; i < packet->vertex_count; ++i) {
        const float *v = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if (v[1] > bottom + 0.035f) continue;
        if (!found) {
            min_x = max_x = v[0];
            min_z = max_z = v[2];
            found = 1;
        } else {
            min_x = fminf(min_x, v[0]); max_x = fmaxf(max_x, v[0]);
            min_z = fminf(min_z, v[2]); max_z = fmaxf(max_z, v[2]);
        }
    }
    if (!found) return 0;
    output[0] = (min_x + max_x) * 0.5f;
    output[1] = (min_z + max_z) * 0.5f;
    /* A small penumbra also covers point-like feet and thin coins. */
    output[2] = fminf(0.55f, fmaxf(0.025f, (max_x - min_x) * 0.65f + 0.015f));
    output[3] = fminf(0.55f, fmaxf(0.025f, (max_z - min_z) * 0.65f + 0.015f));
    return 1;
}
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
            const float *normal = mesh->smooth_normals
                ? source->corner_normals[triangles[vertex]] : source->normal;
            for (component = 0; component < 3; ++component)
                if (!isfinite(normal[component])) return 0;
            target[0] = point->x + center_x;
            target[1] = point->y;
            target[2] = point->z + center_z;
            target[3] = point->u;
            target[4] = point->v;
            target[5] = normal[0];
            target[6] = normal[1];
            target[7] = normal[2];
            ++candidate.vertex_count;
        }
    }
    candidate.extended_vertices = NULL;
    candidate.extended_shape_id = 0;
    *output = candidate;
    return 1;
}
