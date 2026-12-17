#include "nexus_v1_scene_node.h"
#include <limits.h>

int main(void)
{
    static const unsigned expected[6][3] = {
        {4, 5, 6}, {5, 4, 6}, {4, 6, 5},
        {6, 4, 5}, {6, 5, 4}, {5, 6, 4}
    };
    uint8_t bytes[36] = {0};
    Nexus_V1_SceneNode node;
    uint32_t words[16] = {0};
    unsigned kind, i;
    {
        uint8_t memory[80] = {0};
        const int32_t parent[12] = {65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0};
        Nexus_V1_SceneTransform transforms[2] = {{0}};
        size_t count = 0;
        /* Nonrotating nodes exercise hierarchy composition without a trig table. */
        memory[3] = 6; memory[15] = 1;
        memory[34] = 0x10; memory[35] = 0x28;
        memory[43] = 6; memory[55] = 2;
        if (!nexus_v1_scene_node_transforms(memory, sizeof(memory), 0x1000, 0x1000,
                NULL, 0, parent, NULL, 0, &count) || count != 2 ||
            nexus_v1_scene_node_transforms(memory, sizeof(memory), 0x1000, 0x1000,
                NULL, 0, parent, transforms, 1, &count) || transforms[0].address != 0 ||
            !nexus_v1_scene_node_transforms(memory, sizeof(memory), 0x1000, 0x1000,
                NULL, 0, parent, transforms, 2, &count) ||
            transforms[0].address != 0x1000 || transforms[0].matrix[3] != 1 ||
            transforms[1].address != 0x1028 || transforms[1].parent_address != 0x1000 ||
            transforms[1].matrix[3] != 3) return 1;
    }
    {
        uint8_t memory[144] = {0};
        uint32_t walked[4] = {99, 99, 99, 99};
        size_t count = 0;
        /* Root has a child and a sibling, and the child has a sibling. */
        memory[30] = 0x10; memory[31] = 0x60;
        memory[34] = 0x10; memory[35] = 0x24;
        memory[0x24 + 30] = 0x10; memory[0x24 + 31] = 0x48;
        if (!nexus_v1_scene_node_walk(memory, sizeof(memory), 0x1000, 0x1000,
                                      NULL, 0, &count) || count != 4) return 1;
        if (nexus_v1_scene_node_walk(memory, sizeof(memory), 0x1000, 0x1000,
                                     walked, 3, &count) || count != 4 || walked[0] != 99)
            return 1;
        if (!nexus_v1_scene_node_walk(memory, sizeof(memory), 0x1000, 0x1000,
                                     walked, 4, &count) || walked[0] != 0x1000 ||
            walked[1] != 0x1024 || walked[2] != 0x1048 || walked[3] != 0x1060)
            return 1;
        memory[0x60 + 31] = 0; memory[0x60 + 30] = 0x10;
        if (nexus_v1_scene_node_walk(memory, sizeof(memory), 0x1000, 0x1000,
                                     walked, 4, &count) || count != 0) return 1;
        memory[0x60 + 30] = 0; memory[35] = 0xff;
        if (nexus_v1_scene_node_walk(memory, sizeof(memory), 0x1000, 0x1000,
                                     walked, 4, &count)) return 1;
    }
    bytes[4] = 0x12; bytes[5] = 0x34;
    bytes[6] = 0x56; bytes[7] = 0x78;
    bytes[8] = 0x9a; bytes[9] = 0xbc;
    bytes[12] = 0x80; bytes[23] = 1;
    bytes[27] = 7; bytes[31] = 8; bytes[35] = 9;
    if (nexus_v1_scene_node_decode(bytes, 35, &node) ||
        nexus_v1_scene_node_decode(NULL, 36, &node)) return 1;
    for (kind = 0; kind < 6; ++kind) {
        bytes[3] = (uint8_t)kind;
        if (!nexus_v1_scene_node_decode(bytes, sizeof(bytes), &node) ||
            node.kind != kind || node.rotation_count != 3 ||
            node.translation[0] != INT32_MIN || node.translation[1] != 0 ||
            node.translation[2] != 1 || node.mesh_address != 7 ||
            node.sibling_address != 8 || node.child_address != 9) return 1;
        for (i = 0; i < 3; ++i) {
            static const uint16_t angles[] = {0x1234, 0x5678, 0x9abc};
            unsigned op = expected[kind][i];
            if (node.rotations[i].operation != op || node.rotations[i].angle != angles[op - 4])
                return 1;
        }
    }
    if (nexus_v1_scene_node_dsp_inputs(&node, bytes, sizeof(bytes), words) || words[0] != 0)
        return 1;
    bytes[3] = 6;
    if (!nexus_v1_scene_node_decode(bytes, sizeof(bytes), &node) || node.rotation_count != 0)
        return 1;
    return 0;
}
