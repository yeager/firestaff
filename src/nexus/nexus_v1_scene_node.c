#include "nexus_v1_scene_node.h"
#include "nexus_v1_sh2_trig.h"
#include "nexus_v1_fixed_projection.h"

#include <stdlib.h>
#include <string.h>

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

static void write_long(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

int nexus_v1_scene_node_append(uint8_t *memory, size_t memory_size,
    uint32_t base, size_t *used, uint32_t parent, int sibling,
    const uint8_t *source_node, size_t source_size, uint32_t *out_address)
{
    enum { STRIDE = 0x34 };
    uint8_t record[STRIDE] = {0};
    size_t count, offset, link = 0, traversed = 0;
    uint32_t address;
    if (!memory || !used || !source_node || source_size < 28U || !out_address ||
        !base || (base & 3U) || (sibling != 0 && sibling != 1)) return 0;
    count = *used;
    if (count >= memory_size / STRIDE || count > (UINT32_MAX - base) / STRIDE)
        return 0;
    offset = count * STRIDE;
    address = base + (uint32_t)offset;
    if (!count) {
        if (parent || sibling) return 0;
    } else {
        uint32_t cursor = parent;
        if (!cursor) return 0;
        for (;;) {
            uint32_t next;
            if (cursor < base || (cursor - base) % STRIDE != 0U ||
                (cursor - base) / STRIDE >= count || ++traversed > count)
                return 0;
            link = (size_t)(cursor - base) + (traversed == 1U && !sibling ? 32U : 28U);
            next = longword(memory + link);
            if (!next) break;
            /* The retail sibling insertion replaces an empty link. Reject
             * an occupied one to preserve the existing chain. */
            if (sibling) return 0;
            cursor = next;
        }
    }
    memcpy(record, source_node, 28U);
    memcpy(memory + offset, record, STRIDE);
    if (count) write_long(memory + link, address);
    *used = count + 1U;
    *out_address = address;
    return 1;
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

static int node_transform(const Nexus_V1_SceneNode *node,
                                  const uint8_t *dm_bin, size_t size,
                                  const int32_t parent[12], int32_t output[12],
                                  int cpu_trig)
{
    static const int32_t identity[12] = {65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0};
    int32_t local[12], current[12], next[12];
    unsigned seen = 0;
    size_t i;
    if (!node || !parent || !output ||
        (node->rotation_count != 3 && !(node->kind >= 6 && node->rotation_count == 0))) return 0;
    for (i = 0; i < 12; ++i) local[i] = identity[i];
    local[3] = node->translation[0];
    local[7] = node->translation[1];
    local[11] = node->translation[2];
    if (!nexus_v1_fixed_compose(parent, local, current)) return 0;
    for (i = 0; i < node->rotation_count; ++i) {
        unsigned op = node->rotations[i].operation;
        unsigned a, b;
        int32_t cosine, sine;
        size_t j;
        if (op < 4 || op > 6 || (seen & (1u << op)) ||
            !(cpu_trig ? nexus_v1_sh2_trig(dm_bin, size, node->rotations[i].angle, &cosine, &sine) :
                nexus_v1_sh2_dsp_trig(dm_bin, size, node->rotations[i].angle, &cosine, &sine)))
            return 0;
        seen |= 1u << op;
        a = (op - 4 + 1) % 3;
        b = (op - 4 + 2) % 3;
        for (j = 0; j < 12; ++j) local[j] = identity[j];
        local[4 * a + a] = local[4 * b + b] = cosine;
        local[4 * a + b] = -sine;
        local[4 * b + a] = sine;
        /* Each DSP operation stores its fixed-point result before the next. */
        if (!nexus_v1_fixed_compose(current, local, next)) return 0;
        for (j = 0; j < 12; ++j) current[j] = next[j];
    }
    for (i = 0; i < 12; ++i) output[i] = current[i];
    return 1;
}

int nexus_v1_scene_node_transform(const Nexus_V1_SceneNode *node,
    const uint8_t *dm_bin, size_t size, const int32_t parent[12], int32_t output[12])
{
    return node_transform(node, dm_bin, size, parent, output, 0);
}

int nexus_v1_scene_node_transform_sh2(const Nexus_V1_SceneNode *node,
    const uint8_t *dm_bin, size_t size, const int32_t parent[12], int32_t output[12])
{
    return node_transform(node, dm_bin, size, parent, output, 1);
}

int nexus_v1_scene_node_publish_bounds(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const int32_t world[12])
{
    int32_t camera[12], view[12], local_world[12];
    uint32_t slot;
    size_t view_offset, world_offset;
    if (!ram || size != 0x100000u || !verified || !world || (node_address & 3u) ||
        node_address < UINT32_C(0x06000000) ||
        node_address > UINT32_C(0x060ffffc) - 48u) return 0;
    slot = longword(ram + 0x971d4);
    if (slot > 1u) return 0;
    view_offset = 0x97114u + slot * 48u;
    world_offset = 0x97174u + slot * 48u;
    for (size_t i = 0; i < 12; ++i) {
        camera[i] = signed_long(ram + 0x969d4 + 4*i);
        local_world[i] = world[i];
    }
    if (!nexus_v1_fixed_compose_sh2(camera, local_world, view)) return 0;
    for (size_t i = 0; i < 12; ++i) {
        write_long(ram + view_offset + 4*i, (uint32_t)view[i]);
        write_long(ram + world_offset + 4*i, (uint32_t)local_world[i]);
    }
    write_long(ram + 0x971d8, 1);
    write_long(ram + 0x971d4, slot ^ 1u);
    write_long(ram + 0x97110, node_address);
    return 1;
}

int nexus_v1_scene_node_transforms(const uint8_t *memory, size_t memory_size,
                                   uint32_t base, uint32_t root,
                                   const uint8_t *dm_bin, size_t dm_size,
                                   const int32_t parent[12],
                                   Nexus_V1_SceneTransform *output, size_t capacity,
                                   size_t *count)
{
    typedef struct { uint32_t address; size_t parent_index; } Pending;
    Pending *pending = NULL;
    Nexus_V1_SceneTransform *result = NULL;
    size_t n = 0, todo = 0, used = 0;
    int ok = 0;
    if (!count) return 0;
    *count = 0;
    if ((!output && capacity) || !parent ||
        !nexus_v1_scene_node_walk(memory, memory_size, base, root, NULL, 0, &n)) return 0;
    *count = n;
    if (!output) return 1;
    if (capacity < n) return 0;
    if (!n) return 1;
    pending = malloc(n * sizeof(*pending));
    result = malloc(n * sizeof(*result));
    if (!pending || !result) goto done;
    pending[todo++] = (Pending){root, SIZE_MAX};
    while (todo) {
        Pending item = pending[--todo];
        Nexus_V1_SceneNode node;
        const int32_t *matrix = item.parent_index == SIZE_MAX ? parent : result[item.parent_index].matrix;
        size_t offset = (size_t)(item.address - base);
        if (used >= n || !nexus_v1_scene_node_decode(memory + offset, memory_size - offset, &node) ||
            !nexus_v1_scene_node_transform(&node, dm_bin, dm_size, matrix, result[used].matrix)) goto done;
        result[used].address = item.address;
        result[used].mesh_address = node.mesh_address;
        result[used].parent_address = item.parent_index == SIZE_MAX ? 0 : result[item.parent_index].address;
        if (node.sibling_address) {
            if (todo >= n) goto done;
            pending[todo++] = (Pending){node.sibling_address, item.parent_index};
        }
        if (node.child_address) {
            if (todo >= n) goto done;
            pending[todo++] = (Pending){node.child_address, used};
        }
        ++used;
    }
    if (used != n) goto done;
    memcpy(output, result, n * sizeof(*result));
    ok = 1;
done:
    free(result);
    free(pending);
    return ok;
}
