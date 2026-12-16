/* Test-only bridge for checking the mesh adapter against extracted retail data. */
#include "nexus_v1_fixed_projection.h"

#include <stdlib.h>

void *nexus_test_projection_mesh(const int32_t (*vertices)[3], size_t count,
                                 const uint8_t (*faces)[12], size_t face_count)
{
    Nexus_V1_DgnMesh *mesh;
    Nexus_V1_DgnMeshFixedVertex *v;
    Nexus_V1_DgnMeshSourceFace *f;
    Nexus_V1_DgnMeshInput input;
    size_t i, j;
    if (!vertices || !faces || !count || !face_count ||
        count > NEXUS_V1_DGN_MESH_MAX_VERTICES || face_count > NEXUS_V1_DGN_MESH_MAX_FACES)
        return NULL;
    mesh = malloc(sizeof(*mesh));
    v = calloc(count, sizeof(*v));
    f = calloc(face_count, sizeof(*f));
    if (!mesh || !v || !f) { free(mesh); free(v); free(f); return NULL; }
    for (i = 0; i < count; ++i) {
        v[i].x = vertices[i][0]; v[i].y = vertices[i][1]; v[i].z = vertices[i][2];
    }
    for (i = 0; i < face_count; ++i) {
        for (j = 0; j < 4; ++j)
            f[i].vertex_index[j] = (uint16_t)((uint16_t)faces[i][2*j] << 8 | faces[i][2*j+1]);
        f[i].flags = faces[i][8];
        f[i].fill_selector = (uint16_t)((uint16_t)faces[i][10] << 8 | faces[i][11]);
    }
    input = (Nexus_V1_DgnMeshInput){v, (int)count, f, (int)face_count, 1, 1, 1};
    if (!nexus_v1_dgn_mesh_build(&input, mesh)) { free(mesh); mesh = NULL; }
    free(v); free(f);
    return mesh;
}

void nexus_test_projection_mesh_free(void *mesh) { free(mesh); }
