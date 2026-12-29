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

typedef struct ContactBox {
    float x0, x1, z0, z1;
    int count;
} ContactBox;

static void contact_point(ContactBox *box, const float *v)
{
    if (!box->count) {
        box->x0 = box->x1 = v[0];
        box->z0 = box->z1 = v[2];
    } else {
        if (v[0] < box->x0) box->x0 = v[0];
        if (v[0] > box->x1) box->x1 = v[0];
        if (v[2] < box->z0) box->z0 = v[2];
        if (v[2] > box->z1) box->z1 = v[2];
    }
    ++box->count;
}

static void contact_ellipse(const ContactBox *box, float *output)
{
    output[0] = (box->x0 + box->x1) * 0.5f;
    output[1] = (box->z0 + box->z1) * 0.5f;
    /* A small penumbra also covers point-like feet and thin coins. */
    output[2] = fminf(0.55f, fmaxf(0.025f, (box->x1 - box->x0) * 0.65f + 0.015f));
    output[3] = fminf(0.55f, fmaxf(0.025f, (box->z1 - box->z0) * 0.65f + 0.015f));
}

static int contact_bounds(const CSB_V22_ActorPacket *packet, float *output, int split)
{
    const float *vertices;
    ContactBox all = {0}, feet[2] = {0};
    float bottom;
    if (!packet || !output || packet->vertex_count < 1 ||
        packet->vertex_count > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        !(vertices = csb_v22_actor_packet_vertices(packet))) return 0;
    bottom = vertices[1];
    for (int i = 0; i < packet->vertex_count; ++i) {
        const float *v = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if (!isfinite(v[0]) || !isfinite(v[1]) || !isfinite(v[2])) return 0;
        if (v[1] < bottom) bottom = v[1];
    }
    if (bottom < -0.08f || bottom > 0.08f) return 0;
    const float cutoff = bottom + 0.035f;
    for (int i = 0; i < packet->vertex_count; ++i) {
        const float *v = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if (v[1] <= cutoff) contact_point(&all, v);
    }
    contact_ellipse(&all, output);
    if (!split || all.count < 6 || packet->vertex_count % 3) return 1;
    /* Look for a clear central strip along the wider ground extent.
     * Reject even a sparse triangle that bridges it. Upper limbs cannot
     * trigger a split or fill the gap between the soles. */
    const int axis = all.z1 - all.z0 > all.x1 - all.x0;
    const float span = axis ? all.z1 - all.z0 : all.x1 - all.x0;
    if (span < 0.14f) return 1;
    for (int i = 0; i < packet->vertex_count; i += 3) {
        const float *t = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        const int stride = CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if (t[1] > cutoff && t[stride+1] > cutoff &&
            t[2*stride+1] > cutoff) continue;
        int side = t[axis*2] > output[axis];
        for (int k = 0; k < 3; ++k) {
            const float *v = t + k*stride;
            float offset = v[axis*2] - output[axis];
            if ((offset > 0) != side) return 1;
            if (v[1] <= cutoff) contact_point(&feet[side], v);
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (feet[i].count < 3 || feet[i].x1 - feet[i].x0 < 0.01f ||
            feet[i].z1 - feet[i].z0 < 0.01f) return 1;
    }
    /* Require room for both soft edges. Tiny gaps from disconnected
     * surface details should leave the contact ellipse intact. */
    const float gap = axis ? feet[1].z0 - feet[0].z1 : feet[1].x0 - feet[0].x1;
    if (gap < 0.06f || gap < 0.3f * span) return 1;
    contact_ellipse(&feet[0], output);
    contact_ellipse(&feet[1], output+4);
    return 2;
}

int csb_v22_actor_contact_bounds(const CSB_V22_ActorPacket *packet, float output[4])
{
    return contact_bounds(packet, output, 0);
}

int csb_v22_actor_contact_patches(const CSB_V22_ActorPacket *packet, float output[8])
{
    return contact_bounds(packet, output, 1);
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
        /* Bob stores a triangle as a quad with its last corner repeated.
         * Do not submit the zero-area second triangle to the GPU. Validate
         * every corner first, including the repeated one. */
        for (int corner = 0; corner < 4; ++corner) {
            const CSB_V22_MummyMeshVertex *point = &source->vertices[corner];
            const float *normal = mesh->smooth_normals
                ? source->corner_normals[corner] : source->normal;
            if (!isfinite(point->x) || !isfinite(point->y) ||
                !isfinite(point->z) || !isfinite(point->u) ||
                !isfinite(point->v) || point->u < 0.0f || point->u > 1.0f ||
                point->v < 0.0f || point->v > 1.0f) return 0;
            for (int c = 0; c < 3; ++c) if (!isfinite(normal[c])) return 0;
        }
        const CSB_V22_MummyMeshVertex *a = &source->vertices[2];
        const CSB_V22_MummyMeshVertex *b = &source->vertices[3];
        int vertex_limit = a->x == b->x && a->y == b->y && a->z == b->z ? 3 : 6;
        for (vertex = 0; vertex < vertex_limit; ++vertex) {
            const CSB_V22_MummyMeshVertex *point =
                &source->vertices[triangles[vertex]];
            float *target = &candidate.vertices[
                candidate.vertex_count * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS];
            const float *normal = mesh->smooth_normals
                ? source->corner_normals[triangles[vertex]] : source->normal;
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
