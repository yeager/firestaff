#include "nexus_v1_title_scene_live_binding.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_relocated_scene_directory.h"
#include <string.h>

static uint16_t binding_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t binding_long(const uint8_t *p)
{
    return ((uint32_t)binding_word(p) << 16) | binding_word(p + 2);
}

int nexus_v1_title_scene_bind_live_nodes(const Nexus_V1_TitleSceneNode *nodes, size_t count,
    const uint8_t *ram, size_t size, int verified, uint32_t root, uint32_t directory,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size, uint32_t *addresses, size_t capacity)
{
    uint32_t traversal[257];
    size_t walked;
    const Nexus_V1_DgnStructure3PayloadReceipt *payload;
    if (!verified || !ram || size != 0x100000u || !nodes || count < 2 || count > 256 ||
        !addresses || capacity < count || !level || !dgn || dgn_size <= 0 ||
        !nexus_v1_scene_node_walk(ram, size, UINT32_C(0x06000000), root, traversal, 257, &walked) ||
        walked != count + 1u) return 0;
    payload = &level->structure3_payload;
    if (!payload->valid || payload->byte_offset < 0 || payload->byte_size < 4 ||
        payload->byte_offset > dgn_size || payload->byte_size > dgn_size - payload->byte_offset) return 0;
    for (size_t i = 0; i < count; ++i) {
        const uint8_t *raw = ram + (traversal[i + 1] - UINT32_C(0x06000000));
        uint32_t mesh = binding_long(raw + 24), index;
        if (!mesh || (i == 0 ? (nodes[i].mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
                              nodes[i].mesh_index != 1 || nodes[i].first_child != 1 ||
                              nodes[i].next != UINT32_MAX) :
            i == count - 1 ? (nodes[i].mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
                              nodes[i].mesh_index != 2 || nodes[i].first_child != UINT32_MAX ||
                              nodes[i].next != UINT32_MAX) :
                             (nodes[i].mesh_source != NEXUS_V1_SCENE_RETAIL_MESH ||
                              nodes[i].first_child != UINT32_MAX || nodes[i].next != i + 1))) return 0;
        if (i == 0 || i == count - 1) continue;
        if (binding_word(raw + 2) != 0 || nodes[i].placement.mesh_index != nodes[i].mesh_index ||
            nexus_v1_relocated_scene_directory_bind(ram, size, UINT32_C(0x06000000), directory,
                dgn + payload->byte_offset, (size_t)payload->byte_size, mesh, &index) != NEXUS_SCENE_DIRECTORY_BOUND ||
            index != nodes[i].mesh_index) return 0;
        for (unsigned j = 0; j < 3; ++j)
            if (binding_word(raw + 4 + j * 2u) != nodes[i].placement.angles[j] ||
                binding_long(raw + 12 + j * 4u) != (uint32_t)nodes[i].placement.position[j]) return 0;
    }
    memcpy(addresses, traversal + 1, count * sizeof(*addresses));
    return 1;
}

int nexus_v1_title_scene_resolve_live_nodes(const Nexus_V1_TitleSceneNode *nodes, size_t count,
    const uint8_t *ram, size_t size, int verified, const uint8_t *dm, size_t dm_size,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    uint32_t *root, uint32_t *directory)
{
    const uint32_t root_address = UINT32_C(0x06049b10);
    uint32_t directory_address, addresses[256];
    uint8_t root_template[36];
    if (!verified || !ram || size != 0x100000u || !root || !directory || root == directory ||
        !dgn || dgn_size <= 0 ||
        !nexus_v1_title_scene_link_root(dm, dm_size, 4, root_template, sizeof(root_template)) ||
        memcmp(ram + 0x49b10u, root_template, 32) ||
        !nexus_v1_title_scene_directory_base(dgn, (size_t)dgn_size,
            binding_long(ram + 0x6457cu), &directory_address) ||
        !nexus_v1_title_scene_bind_live_nodes(nodes, count, ram, size, verified,
            root_address, directory_address, level, dgn, dgn_size, addresses, 256)) return 0;
    *root = root_address;
    *directory = directory_address;
    return 1;
}
