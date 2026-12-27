#include "dm2_v22_door_mesh.h"

#include <math.h>
#include <string.h>

static void door_quad(CSB_V22_MummyMesh *mesh,
    const CSB_V22_MummyMeshVertex v[4])
{
    CSB_V22_MummyMeshQuad *q = &mesh->quads[mesh->quad_count++];
    float a[3] = {v[1].x-v[0].x, v[1].y-v[0].y, v[1].z-v[0].z};
    float b[3] = {v[2].x-v[0].x, v[2].y-v[0].y, v[2].z-v[0].z};
    float n[3] = {a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2],
                  a[0]*b[1]-a[1]*b[0]};
    float length = sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
    memset(q, 0, sizeof(*q));
    memcpy(q->vertices, v, sizeof(q->vertices));
    for (int i = 0; i < 3; ++i) q->normal[i] = n[i] / length;
}

static CSB_V22_MummyMeshVertex door_vertex(float x, float y, float z, float w)
{
    CSB_V22_MummyMeshVertex v = {x, y, z, x / (2.0f*w) + 0.5f,
                                 1.0f - y / 0.9f};
    return v;
}

int dm2_v22_door_mesh_build(float w, CSB_V22_MummyMesh *out)
{
    CSB_V22_MummyMeshVertex ring[4][4], q[4];
    const float h = 0.9f;
    if (!out || !isfinite(w) || w < 0.01f || w > 10.0f) return 0;
    out->quad_count = 0;
    out->smooth_normals = 0;
    /* Front rim, inset bevel, recessed face and back. The UVs remain in
     * source-face coordinates on every ring. */
    for (int ring_id = 0; ring_id < 4; ++ring_id) {
        float inset_x = ring_id == 1 ? w * 0.10f :
                        ring_id == 2 ? w * 0.16f : 0.0f;
        float inset_y = ring_id == 1 ? h * 0.055f :
                        ring_id == 2 ? h * 0.085f : 0.0f;
        float z = ring_id == 0 ? 0.045f : ring_id == 1 ? 0.045f :
                  ring_id == 2 ? 0.012f : -0.045f;
        ring[ring_id][0] = door_vertex(-w+inset_x, inset_y, z, w);
        ring[ring_id][1] = door_vertex(w-inset_x, inset_y, z, w);
        ring[ring_id][2] = door_vertex(w-inset_x, h-inset_y, z, w);
        ring[ring_id][3] = door_vertex(-w+inset_x, h-inset_y, z, w);
    }
    for (int r = 0; r < 2; ++r) for (int i = 0; i < 4; ++i) {
        int j = (i+1)%4;
        q[0] = ring[r][i]; q[1] = ring[r][j];
        q[2] = ring[r+1][j]; q[3] = ring[r+1][i];
        door_quad(out, q);
    }
    door_quad(out, ring[2]);
    for (int i = 0; i < 4; ++i) {
        int j = (i+1)%4;
        q[0] = ring[0][j]; q[1] = ring[0][i];
        q[2] = ring[3][i]; q[3] = ring[3][j];
        door_quad(out, q);
    }
    for (int i = 0; i < 4; ++i) q[i] = ring[3][3-i];
    door_quad(out, q);
    return 1;
}
