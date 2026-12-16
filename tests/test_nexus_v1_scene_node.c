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
