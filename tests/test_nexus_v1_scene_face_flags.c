#include "nexus_v1_scene_face_flags.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    Nexus_V1_DgnStructure3MeshEntryReceipt receipt = {0};
    Nexus_V1_DgnStructure3Face faces[2] = {{{0,1,1,1},0,0,0,0},{{1,0,0,0},0,0,0,0}};
    Nexus_V1_DgnStructure3Vector normals[2] = {{0,0,65536},{0,0,65536}};
    Nexus_V1_DgnStructure3Vector vertices[2] = {{0,0,0},{0,0,-65536}};
    const int32_t matrix[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const int32_t direction[3] = {0,0,0};
    uint32_t flags[2] = {123,456};
    receipt.source_identity_valid = receipt.valid = 1;
    receipt.vertex_count = receipt.face_count = receipt.normal_count = 2;
    assert(nexus_v1_scene_face_flags(&receipt, faces, 2, normals, 2, vertices, 2,
                                     matrix, direction, flags, 2));
    assert(flags[0] == 16 && flags[1] == 16);
    faces[1].vertex_indexes[3] = 2;
    flags[0] = 123;
    assert(!nexus_v1_scene_face_flags(&receipt, faces, 2, normals, 2, vertices, 2,
                                      matrix, direction, flags, 2));
    assert(flags[0] == 123 && flags[1] == 16);
    faces[1].vertex_indexes[3] = 0;
    assert(!nexus_v1_scene_face_flags(&receipt, faces, 2, normals, 2, vertices, 2,
                                      matrix, direction, flags, 1));
    receipt.source_identity_valid = 0;
    assert(!nexus_v1_scene_face_flags(&receipt, faces, 2, normals, 2, vertices, 2,
                                      matrix, direction, flags, 2));
    return 0;
}
