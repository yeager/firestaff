#include "nexus_v1_scene_node.h"
#include "nexus_v1_sh2_trig.h"

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t longword(const uint8_t *p)
{
    return ((uint32_t)word(p) << 16) | word(p + 2);
}

static int32_t signed_long(const uint8_t *p)
{
    uint32_t value = longword(p);
    if (value <= INT32_MAX) return (int32_t)value;
    return -1 - (int32_t)(UINT32_MAX - value);
}

int nexus_v1_scene_node_walk(const uint8_t *memory, size_t size, uint32_t base,
                             uint32_t root, uint32_t *output, size_t capacity,
                             size_t *count)
{
    enum { MAX_NODES = 4096 };
    uint32_t pending[MAX_NODES], visited[MAX_NODES];
    size_t pending_count = 0, visited_count = 0, i;
    if (!count) return 0;
    *count = 0;
    if (!output && capacity) return 0;
    if (!root) return 1;
    if (!memory) return 0;
    pending[pending_count++] = root;
    while (pending_count) {
        uint32_t address = pending[--pending_count], sibling, child;
        size_t offset;
        if ((address & 3u) || address < base || visited_count == MAX_NODES) return 0;
        offset = (size_t)(address - base);
        if (offset > size || size - offset < 36) return 0;
        for (i = 0; i < visited_count; ++i)
            if (visited[i] == address) return 0;
        visited[visited_count++] = address;
        sibling = longword(memory + offset + 28);
        child = longword(memory + offset + 32);
        /* The traversal recurses into the child at 0x06089ce0, then
         * continues with the sibling loaded in its delay slot. */
        if (sibling) {
            if (pending_count == MAX_NODES) return 0;
            pending[pending_count++] = sibling;
        }
        if (child) {
            if (pending_count == MAX_NODES) return 0;
            pending[pending_count++] = child;
        }
    }
    *count = visited_count;
    if (!output) return 1;
    if (capacity < visited_count) return 0;
    for (i = 0; i < visited_count; ++i) output[i] = visited[i];
    return 1;
}

int nexus_v1_scene_node_decode(const uint8_t *bytes, size_t size,
                               Nexus_V1_SceneNode *node)
{
    /* Byte offsets and operation codes follow the branches at 0x06089b50. */
    static const uint8_t offsets[6][3] = {
        {4, 6, 8}, {6, 4, 8}, {4, 8, 6},
        {8, 4, 6}, {8, 6, 4}, {6, 8, 4}
    };
    Nexus_V1_SceneNode decoded = {0};
    size_t i;
    if (!bytes || !node || size < 36) return 0;
    decoded.kind = word(bytes + 2);
    for (i = 0; i < 3; ++i) decoded.translation[i] = signed_long(bytes + 12 + 4 * i);
    decoded.mesh_address = longword(bytes + 24);
    decoded.sibling_address = longword(bytes + 28);
    decoded.child_address = longword(bytes + 32);
    if (decoded.kind < 6) {
        decoded.rotation_count = 3;
        for (i = 0; i < 3; ++i) {
            uint8_t offset = offsets[decoded.kind][i];
            decoded.rotations[i].angle = word(bytes + offset);
            decoded.rotations[i].operation = (uint8_t)(offset / 2 + 2);
        }
    }
    *node = decoded;
    return 1;
}

int nexus_v1_scene_node_dsp_inputs(const Nexus_V1_SceneNode *node,
                                   const uint8_t *dm_bin, size_t size,
                                   uint32_t words[16])
{
    uint32_t result[16];
    unsigned seen = 0;
    size_t i;
    if (!node || !words || node->rotation_count != 3) return 0;
    for (i = 0; i < 3; ++i) result[i] = (uint32_t)node->translation[i];
    result[3] = 3;
    for (i = 0; i < 3; ++i) {
        unsigned operation = node->rotations[i].operation;
        int32_t cosine, sine;
        if (operation < 4 || operation > 6 || (seen & (1u << operation)) ||
            !nexus_v1_sh2_dsp_trig(dm_bin, size, node->rotations[i].angle, &cosine, &sine))
            return 0;
        seen |= 1u << operation;
        result[4 + 4 * i] = (uint32_t)cosine;
        result[5 + 4 * i] = (uint32_t)sine;
        result[6 + 4 * i] = (uint32_t)sine;
        result[7 + 4 * i] = operation;
    }
    for (i = 0; i < 16; ++i) words[i] = result[i];
    return 1;
}
