#include "nexus_v1_structure1e_placement.h"

static uint32_t u16(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t u32(const uint8_t *p)
{
    return (u16(p) << 16) | u16(p + 2);
}

static const uint8_t *span(const uint8_t *p, size_t size, uint64_t offset,
                           uint64_t length)
{
    if (offset > size || length > (uint64_t)size - offset) return NULL;
    return p + (size_t)offset;
}

static int structure1e_placement(const uint8_t *dgn, size_t size, const uint8_t *live_grid,
                                   unsigned x, unsigned z,
                                   Nexus_V1_Structure1EPlacement output[2])
{
    const uint8_t *header, *structure, *table, *grid, *mesh;
    uint32_t block, blocks, useful, begin, end, grid_offset, mesh_count;
    uint32_t count, i, first = UINT32_MAX, second;
    int32_t elevation;
    Nexus_V1_Structure1EPlacement result[2];
    if (!dgn || !output || x >= 64 || z >= 64) return 0;
    header = span(dgn, size, 0, 0x20);
    if (!header) return 0;
    block = u16(header + 12);
    blocks = u16(header + 14);
    useful = u32(header + 16);
    if (!block || !blocks || useful > (uint64_t)blocks * 2048) return 0;
    structure = span(dgn, size, (uint64_t)block * 2048, useful);
    if (!structure || useful < 0x38 || structure[2] != 64 || structure[3] != 64)
        return 0;
    grid_offset = u32(structure + 0x14);
    begin = u32(structure + 0x30);
    end = u32(structure + 0x34);
    if (grid_offset < 0x38 || grid_offset > useful ||
        (uint64_t)64 * 64 * 8 > useful - grid_offset ||
        begin < (uint64_t)grid_offset + 64 * 64 * 8 ||
        begin > end || end > useful || (end - begin) % 16)
        return 0;
    grid = live_grid ? live_grid : structure + grid_offset;
    if (!(grid[8 * (z * 64 + x) + 1] & 1)) return 0;
    /* 0601a2e2 copies the first generated vertex height. The
     * zero-offset records below retain that height. */
    elevation = (int32_t)(u16(grid + 8 * (z * 64 + x) + 2) & 0x3ffu);
    if (elevation & 0x200) elevation -= 0x400;
    elevation *= 4096;
    table = structure + begin;
    count = (end - begin) / 16;
    for (i = 0; i < count; ++i) {
        const uint8_t *r = table + (size_t)i * 16;
        if (r[0] == 255) break;
        if (r[0] != z || r[1] != x || r[2] != 0) continue;
        if (first != UINT32_MAX) return 0;
        first = i;
    }
    if (first == UINT32_MAX) return 0;
    {
        const uint8_t *r = table + (size_t)first * 16;
        second = r[6];
    }
    if (second >= count || second == first) return 0;
    mesh = span(dgn, size, (uint64_t)u16(header + 28) * 2048,
                (uint64_t)u16(header + 30) * 2048);
    if (!mesh || !u16(header + 28) || !u16(header + 30)) return 0;
    mesh_count = u32(mesh);
    if (!mesh_count || mesh_count > ((uint32_t)u16(header + 30) * 2048 - 4) / 4)
        return 0;
    for (i = 0; i < 2; ++i) {
        uint32_t index = i ? second : first;
        const uint8_t *r = table + (size_t)index * 16;
        if (r[0] != z || r[1] != x || r[2] != i || (r[3] & 128) ||
            r[4] >= mesh_count || u32(r + 8) != 0 || (i && r[6] != 255))
            return 0;
        result[i].record_index = index;
        result[i].structure3_index = r[4];
        result[i].position[0] = (int32_t)(x * 0x14000u + 0xa000u);
        result[i].position[1] = elevation;
        result[i].position[2] = (int32_t)(z * 0x14000u + 0xa000u);
        result[i].angles[0] = 0;
        result[i].angles[1] = i ? 0x8000 : 0;
        result[i].angles[2] = 0;
    }
    output[0] = result[0];
    output[1] = result[1];
    return 1;
}

int nexus_v1_structure1e_placement(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, Nexus_V1_Structure1EPlacement output[2])
{
    return structure1e_placement(dgn, size, NULL, x, z, output);
}

int nexus_v1_structure1e_placement_live(const uint8_t *dgn, size_t size,
    const uint8_t *grid, size_t grid_size, unsigned x, unsigned z,
    Nexus_V1_Structure1EPlacement output[2])
{
    if (!grid || grid_size != 64u * 64u * 8u) return 0;
    return structure1e_placement(dgn, size, grid, x, z, output);
}
