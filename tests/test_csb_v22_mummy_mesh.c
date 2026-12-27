#include "csb_v22_mummy_mesh.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    enum { WIDTH = 160, HEIGHT = 112 };
    uint8_t *rgba = calloc(WIDTH * HEIGHT, 4u);
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    int quad;
    assert(rgba && mesh);
    /* A checkerboard forces coarse tiles whose geometric centers can be
     * transparent. Every extruded side must sample an opaque source texel. */
    for (int y = 0; y < HEIGHT; ++y)
        for (int x = 0; x < WIDTH; ++x)
            rgba[((size_t)y * WIDTH + x) * 4u + 3u] =
                ((x + y) & 1) ? 255u : 0u;
    assert(csb_v22_mummy_mesh_build(rgba, WIDTH * HEIGHT * 4u,
                                    WIDTH, HEIGHT, mesh));
    assert(mesh->quad_count > 2 && mesh->quad_count <= CSB_V22_MUMMY_MESH_MAX_QUADS);
    for (quad = 2; quad < mesh->quad_count; ++quad) {
        const CSB_V22_MummyMeshQuad *q = &mesh->quads[quad];
        int x = (int)(q->vertices[0].u * WIDTH);
        int y = (int)(q->vertices[0].v * HEIGHT);
        assert(x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT);
        assert(rgba[((size_t)y * WIDTH + x) * 4u + 3u] == 255u);
    }
    assert(csb_v22_creature_volume_mesh_build(
        rgba, WIDTH * HEIGHT * 4u, WIDTH, HEIGHT, mesh));
    {
        int front = 0, back = 0, curved = 0;
        for (quad = 0; quad < mesh->quad_count; ++quad) {
            const CSB_V22_MummyMeshQuad *q = &mesh->quads[quad];
            front += q->normal[2] > 0.1f;
            back += q->normal[2] < -0.1f;
            for (int v = 0; v < 4; ++v)
                curved |= q->vertices[v].z > 0.10f;
        }
        assert(front > 1 && back > 1 && curved);
        assert(mesh->quad_count <= CSB_V22_MUMMY_MESH_MAX_QUADS);
        assert(!csb_v22_creature_volume_mesh_build(rgba, 1u, WIDTH, HEIGHT, mesh));
    }
    free(mesh);
    free(rgba);
    puts("csb_v22_mummy_mesh: coarse sides sample opaque source texels");
    return 0;
}
