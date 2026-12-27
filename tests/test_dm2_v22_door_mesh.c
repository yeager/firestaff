#include "dm2_v22_door_mesh.h"
#include <math.h>
#include <stddef.h>

static int door_mesh_check(void)
{
    CSB_V22_MummyMesh mesh;
    const float widths[] = {0.01f, 0.45f, 1.5f, 10.0f};
    if (dm2_v22_door_mesh_build(0.0f, &mesh) ||
        dm2_v22_door_mesh_build(NAN, &mesh) ||
        dm2_v22_door_mesh_build(0.5f, NULL)) return 0;
    for (size_t w = 0; w < sizeof(widths)/sizeof(widths[0]); ++w) {
        int front = 0, back = 0, bevel = 0, side = 0;
        if (!dm2_v22_door_mesh_build(widths[w], &mesh) || mesh.quad_count != 14)
            return 0;
        for (int q = 0; q < mesh.quad_count; ++q) {
            const CSB_V22_MummyMeshQuad *quad = &mesh.quads[q];
            float length = 0.0f;
            for (int k = 0; k < 3; ++k) length += quad->normal[k] * quad->normal[k];
            if (!isfinite(length) || fabsf(length - 1.0f) > 0.001f) return 0;
            if (quad->normal[2] > 0.99f) ++front;
            else if (quad->normal[2] < -0.99f) ++back;
            else if (quad->normal[2] > 0.01f) ++bevel;
            else ++side;
            for (int k = 0; k < 4; ++k) {
                const CSB_V22_MummyMeshVertex *v = &quad->vertices[k];
                if (v->x < -widths[w] || v->x > widths[w] ||
                    v->y < 0.0f || v->y > 0.9f ||
                    v->u < -0.0001f || v->u > 1.0001f ||
                    v->v < -0.0001f || v->v > 1.0001f) return 0;
            }
        }
        if (!front || !back || !bevel || !side) return 0;
    }
    return 1;
}

int main(void)
{
    return door_mesh_check() ? 0 : 1;
}
