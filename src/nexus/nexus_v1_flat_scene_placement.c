#include "nexus_v1_flat_scene_placement.h"
#include <string.h>

static uint32_t word16(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t word32(const uint8_t *p)
{
    return (word16(p) << 16) | word16(p + 2);
}

static const uint8_t *span(const uint8_t *data, size_t size,
                           uint64_t offset, uint64_t length)
{
    if (offset > size || length > (uint64_t)size - offset) return NULL;
    return data + (size_t)offset;
}

int nexus_v1_flat_scene_placement(const uint8_t *dgn, size_t size,
                                   unsigned x, unsigned z,
                                   Nexus_V1_FlatScenePlacement *output)
{
    const uint8_t *header, *structure, *grid, *model;
    uint32_t block, blocks, useful, count, model_offset, grid_offset, index;
    uint64_t start;
    unsigned dx, dz;
    Nexus_V1_FlatScenePlacement placement;
    if (!dgn || !output || x >= 63 || z >= 63) return 0;
    header = span(dgn, size, 0, 0x14);
    if (!header) return 0;
    block = word16(header + 0x0c);
    blocks = word16(header + 0x0e);
    useful = word32(header + 0x10);
    if (!block || !blocks || useful > (uint64_t)blocks * 2048) return 0;
    start = (uint64_t)block * 2048;
    structure = span(dgn, size, start, useful);
    if (!structure || useful < 0x38 || structure[2] != 64 || structure[3] != 64)
        return 0;
    count = word32(structure + 0x0c);
    model_offset = word32(structure + 0x10);
    grid_offset = word32(structure + 0x14);
    if (model_offset != 0x38 || grid_offset > useful ||
        model_offset > grid_offset || count > (grid_offset - model_offset) / 24 ||
        (uint64_t)64 * 64 * 8 > useful - grid_offset)
        return 0;
    grid = structure + grid_offset;
    for (dz = 0; dz < 2; ++dz) {
        for (dx = 0; dx < 2; ++dx) {
            const uint8_t *cell = grid + 8 * ((z + dz) * 64 + x + dx);
            if (cell[3] || (cell[1] & 0x30)) return 0;
        }
    }
    {
        const uint8_t *cell = grid + 8 * (z * 64 + x);
        if (!(cell[4] & 0x80) || (cell[0] & 0xc0)) return 0;
        index = (((uint32_t)cell[5] << 4) | (cell[6] >> 4)) & 0xfff;
    }
    if (index >= count) return 0;
    model = structure + model_offset + (size_t)index * 24;
    if (model[0] || model[2] || model[3] ||
        memcmp(model + 4, "\0\0\0\0\0\0\0\0\0\0\0\0", 12) ||
        word32(model + 20))
        return 0;
    placement.structure1a_index = index;
    placement.structure3_index = model[1];
    placement.position[0] = (int32_t)(x * 0x14000u + 0xa000u);
    placement.position[1] = 0;
    placement.position[2] = (int32_t)(z * 0x14000u + 0xa000u);
    *output = placement;
    return 1;
}
