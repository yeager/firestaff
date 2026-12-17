#include "nexus_v1_scene_project_node.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

static void put16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

static void put32(uint8_t *p, uint32_t v)
{
    put16(p, v >> 16);
    put16(p + 2, v);
}

int main(void)
{
    static Nexus_V1_Level level;
    uint8_t ram[320] = {0}, dgn[192] = {0};
    Nexus_V1_SceneTransform node = {0};
    Nexus_V1_DgnStructure3Vector vertices[2], normals[1], camera[2] = {{0}};
    Nexus_V1_DgnStructure3Face faces[1];
    uint16_t screen[2][2] = {{0}};
    unsigned masks[2] = {0};
    uint32_t flags = 0, hash = 2166136261u;
    const int32_t direction[3] = {0,0,0};
    Nexus_V1_DgnStructure3MeshEntryReceipt receipt = {0};
    Nexus_V1_SceneNodeProjectionBuffers b = {
        vertices, normals, faces, 2, 1, 1, camera, screen, masks, 2, &flags, 1
    };
    unsigned i;
    node.address = 32;
    node.mesh_address = 80;
    node.matrix[0] = node.matrix[5] = node.matrix[10] = 65536;
    put32(ram + 32 + 24, 80);
    put16(ram + 80 + 4, 2); put16(ram + 80 + 6, 1);
    put32(ram + 80 + 8, 112); put32(ram + 80 + 16, 144);
    put32(ram + 80 + 20, 160);
    put32(dgn, 1); put32(dgn + 4, 16);
    put16(dgn + 16 + 4, 2); put16(dgn + 16 + 6, 1);
    put32(dgn + 16 + 8, 64); put32(dgn + 16 + 16, 100);
    put32(dgn + 16 + 20, 128);
    put32(dgn + 64, 65536); put32(dgn + 72, (uint32_t)-65536);
    put32(dgn + 84, (uint32_t)-65536);
    put16(dgn + 102, 1); put16(dgn + 104, 1); put16(dgn + 106, 1);
    put32(dgn + 136, 65536);
    memcpy(ram + 112, dgn + 64, 24);
    memcpy(ram + 144, dgn + 100, 8);
    memcpy(ram + 160, dgn + 128, 12);
    for (i = 0; i < sizeof(dgn); ++i) { hash ^= dgn[i]; hash *= 16777619u; }
    level.structure3_payload.valid = 1;
    level.structure3_payload.byte_size = sizeof(dgn);
    level.structure3_payload.raw_payload_hash = hash;
    level.structure3_directory.valid = 1;
    level.structure3_directory.entry_count = 1;
    level.structure3_entry_headers.valid = level.structure3_faces.valid = 1;
    level.structure3_vectors.valid = level.structure3_face_normal_pairs.valid = 1;
    assert(nexus_v1_scene_project_node(&node, ram, sizeof(ram), 0, &level, dgn, sizeof(dgn),
        direction, -1000000, -1000, -65536, -65536, 256, 256, &b, &receipt));
    assert(receipt.valid && receipt.entry_index == 0 && masks[0] == 31);
    assert(screen[0][0] == (uint16_t)-256 && camera[0].z == -65536);
    masks[0] = 99;
    ram[160] ^= 1;
    assert(!nexus_v1_scene_project_node(&node, ram, sizeof(ram), 0, &level, dgn, sizeof(dgn),
        direction, -1000000, -1000, -65536, -65536, 256, 256, &b, &receipt));
    assert(masks[0] == 99);
    ram[160] ^= 1; dgn[64] ^= 1;
    assert(!nexus_v1_scene_project_node(&node, ram, sizeof(ram), 0, &level, dgn, sizeof(dgn),
        direction, -1000000, -1000, -65536, -65536, 256, 256, &b, &receipt));
    assert(masks[0] == 99);
    return 0;
}
