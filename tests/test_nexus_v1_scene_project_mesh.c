#include "nexus_v1_scene_project_mesh.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    Nexus_V1_DgnStructure3MeshEntryReceipt receipt = {0};
    const Nexus_V1_DgnStructure3Vector source[2] = {{65536,0,-65536},{0,0,-10000000}};
    const Nexus_V1_DgnStructure3Vector normals[1] = {{0,0,65536}};
    Nexus_V1_DgnStructure3Face face = {{0,1,1,1},0,0,0,0};
    const int32_t matrix[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const int32_t direction[3] = {0,0,0};
    Nexus_V1_DgnStructure3Vector camera[2] = {{9,8,7},{6,5,4}};
    uint16_t screen[2][2] = {{11,12},{13,14}};
    unsigned masks[2] = {99,99};
    uint32_t flags = 99;
    receipt.valid = receipt.source_identity_valid = 1;
    receipt.vertex_count = 2;
    receipt.face_count = receipt.normal_count = 1;
    assert(nexus_v1_scene_project_mesh(&receipt, source, 2, &face, 1, normals, 1,
        matrix, direction, -1000000, -1000, -65536, -65536, 256, 256,
        camera, screen, masks, 2, &flags, 1));
    assert(masks[0] == 31 && masks[1] == 4);
    assert(camera[0].x == 65536 && camera[0].z == -65536);
    /* The far branch writes the marker and leaves X/Y untouched. */
    assert(camera[1].x == 6 && camera[1].y == 5 && camera[1].z == 1);
    assert(screen[0][0] == (uint16_t)-256 && screen[1][0] == 13 && screen[1][1] == 14);
    face.vertex_indexes[3] = 2;
    masks[0] = 99;
    assert(!nexus_v1_scene_project_mesh(&receipt, source, 2, &face, 1, normals, 1,
        matrix, direction, -1000000, -1000, -65536, -65536, 256, 256,
        camera, screen, masks, 2, &flags, 1));
    assert(masks[0] == 99);
    face.vertex_indexes[3] = 1;
    assert(!nexus_v1_scene_project_mesh(&receipt, source, 2, &face, 1, normals, 1,
        matrix, direction, -1000000, -1000, -65536, -65536, 256, 256,
        camera, screen, masks, 1, &flags, 1));
    {
        /* A later zero-depth division must preserve every output workspace. */
        Nexus_V1_DgnStructure3Vector points[2] = {source[0], source[1]};
        Nexus_V1_DgnStructure3Vector saved_camera[2] = {camera[0], camera[1]};
        uint16_t saved_screen[2][2] = {{screen[0][0], screen[0][1]},
                                       {screen[1][0], screen[1][1]}};
        unsigned saved_masks[2] = {masks[0], masks[1]};
        uint32_t saved_flags = flags;
        points[1].z = 0;
        assert(!nexus_v1_scene_project_mesh(&receipt, points, 2, &face, 1, normals, 1,
            matrix, direction, -1000000, 0, 0, 0, 256, 256,
            camera, screen, masks, 2, &flags, 1));
        for (unsigned i = 0; i < 2; ++i) {
            assert(camera[i].x == saved_camera[i].x && camera[i].y == saved_camera[i].y &&
                   camera[i].z == saved_camera[i].z);
            assert(screen[i][0] == saved_screen[i][0] && screen[i][1] == saved_screen[i][1]);
            assert(masks[i] == saved_masks[i]);
        }
        assert(flags == saved_flags);
    }
    return 0;
}
