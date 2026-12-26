#include "csb_v22_bob_creature.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    static const int types[] = {5, 19, 25, 10, 18};
    uint8_t palette[16][3], rgba[CSB_V22_BOB_TEXTURE_BYTES];
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    CSB_V22_MummyMesh *previous = malloc(sizeof(*previous));
    assert(mesh && previous);
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) palette[i][c] = (uint8_t)(i * 4);
    for (int t = 0; t < (int)(sizeof(types) / sizeof(types[0])); ++t) {
        for (int direction = 0; direction < 4; ++direction) {
            assert(csb_v22_bob_creature_build(types[t], direction, 0,
                palette, rgba, sizeof(rgba), NULL, 0, 0, 0, mesh));
            assert(mesh->quad_count > 100 &&
                   mesh->quad_count <= CSB_V22_MUMMY_MESH_MAX_QUADS);
            for (int i = 0; i < CSB_V22_BOB_TEXTURE_WIDTH *
                                CSB_V22_BOB_TEXTURE_HEIGHT; ++i)
                assert(rgba[4*i+3] == 255);
            assert(memcmp(rgba + 4*100, rgba + 4*110, 3) != 0 ||
                   memcmp(rgba + 4*101, rgba + 4*111, 3) != 0);
            for (int q = 0; q < mesh->quad_count; ++q) {
                const CSB_V22_MummyMeshQuad *face = &mesh->quads[q];
                float length = face->normal[0]*face->normal[0] +
                    face->normal[1]*face->normal[1] +
                    face->normal[2]*face->normal[2];
                assert(isfinite(length) && fabsf(length - 1) < 0.001f);
                for (int k = 0; k < 4; ++k)
                    assert(face->vertices[k].u > 0 &&
                           face->vertices[k].u < 1 &&
                           face->vertices[k].v > 0 &&
                           face->vertices[k].v < 1);
            }
            if (direction == 1) {
                assert(fabsf(mesh->quads[0].vertices[0].z -
                             previous->quads[0].vertices[0].z) > 0.0001f ||
                       fabsf(mesh->quads[0].vertices[0].x -
                             previous->quads[0].vertices[0].x) > 0.0001f);
            }
            *previous = *mesh;
        }
    }
    assert(csb_v22_bob_creature_build(19, 2, 0, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, previous));
    assert(csb_v22_bob_creature_build(19, 2, 1, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(memcmp(mesh, previous, sizeof(*mesh)) != 0);
    assert(csb_v22_bob_creature_build(18, 2, 0, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, previous));
    assert(csb_v22_bob_creature_build(18, 2, 1, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(memcmp(mesh, previous, sizeof(*mesh)) != 0);
    *previous = *mesh;
    assert(!csb_v22_bob_creature_build(6, 2, 0, palette, rgba,
                                       sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(!csb_v22_bob_creature_build(5, 4, 0, palette, rgba,
                                       sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(!csb_v22_bob_creature_build(5, 2, 0, palette, rgba, 1, NULL, 0, 0, 0, mesh));
    assert(memcmp(mesh, previous, sizeof(*mesh)) == 0);
    {
        const uint8_t source[16] = {
            120, 80, 40, 255, 200, 180, 90, 255,
            50, 60, 70, 0, 90, 100, 110, 255
        };
        int projected = 0;
        assert(!csb_v22_bob_creature_build(25, 2, 0, palette, rgba,
                sizeof(rgba), source, 161, 2, 0, mesh));
        assert(memcmp(mesh, previous, sizeof(*mesh)) == 0);
        assert(csb_v22_bob_creature_build(25, 2, 0, palette, rgba,
                sizeof(rgba), source, 2, 2, 0, mesh));
        for (int q = 0; q < mesh->quad_count; ++q)
            if (mesh->quads[q].vertices[0].u < 0.5f) ++projected;
        assert(projected > 0 && rgba[0] == 120 && rgba[1] == 80);
    }
    free(previous);
    free(mesh);
    puts("CSB Bob creature geometry and palette checks passed");
    return 0;
}
