#include "nexus_v1_flat_scene_placement.h"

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

static int32_t signed_word32(const uint8_t *p)
{
    uint32_t value = word32(p);
    if (value <= INT32_MAX) return (int32_t)value;
    return -1 - (int32_t)(UINT32_MAX - value);
}

static int32_t grid_height(const uint8_t *cell)
{
    int32_t value = (int32_t)(word16(cell + 2) & 0x3ffu);
    if (value & 0x200) value -= 0x400;
    return value * 4096;
}

static int flat_source(const uint8_t *dgn, size_t size, const uint8_t *live_grid,
    unsigned x, unsigned z, int referenced,
    const uint8_t **out_cell, const uint8_t **out_model, uint32_t *out_index)
{
    const uint8_t *header, *structure, *grid, *model, *cell;
    uint32_t block, blocks, useful, count, model_offset, grid_offset, index;
    uint64_t start;
    if (!dgn || !out_cell || !out_model || !out_index || x >= 64 || z >= 64) return 0;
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
    grid = live_grid ? live_grid : structure + grid_offset;
    cell = grid + 8 * (z * 64 + x);
    if (!referenced && !(cell[4] & 0x80)) return 0;
    index = (((uint32_t)cell[5] << 4) | (cell[6] >> 4)) & 0xfff;
    if (index >= count) return 0;
    model = structure + model_offset + (size_t)index * 24;
    *out_cell = cell;
    *out_model = model;
    *out_index = index;
    return 1;
}

int nexus_v1_flat_scene_model_key(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, uint16_t *key)
{
    const uint8_t *cell, *model;
    uint32_t index;
    if (!key || !flat_source(dgn, size, NULL, x, z, 0, &cell, &model, &index)) return 0;
    *key = (uint16_t)word16(model);
    return 1;
}

static int flat_placement(const uint8_t *dgn, size_t size, const uint8_t *grid,
    unsigned x, unsigned z, int referenced, Nexus_V1_FlatScenePlacement *output, uint16_t *key)
{
    const uint8_t *cell, *model;
    uint32_t index;
    int32_t elevation;
    Nexus_V1_FlatScenePlacement placement;
    if (!output || !key || !flat_source(dgn, size, grid, x, z, referenced,
            &cell, &model, &index)) return 0;
    /* SH-2 0601300e..06013024 averages the four generated vertex heights.
     * Directional steps use the adjacent height when it exists. */
    elevation = grid_height(cell);
    if (cell[1] & 0x20u) {
        int has_adjacent = (cell[1] & 0x10u) ? z + 1u < 64u : x + 1u < 64u;
        if (has_adjacent) {
            const uint8_t *adjacent = cell + ((cell[1] & 0x10u) ? 512u : 8u);
            elevation = (elevation + grid_height(adjacent)) / 2;
        }
    }
    placement.grid_rotation = cell[0] >> 6;
    placement.structure1a_index = index;
    /* SH-2 0601312a..06013134 indexes the relocated Structure3
     * pointer directory with byte 1 of the source record. The full word
     * remains the resource-cache identity at 06012fca. */
    placement.structure3_index = model[1];
    {
        int64_t position[3] = {
            (int64_t)x * 0x14000 + 0xa000 + signed_word32(model + 4),
            (int64_t)signed_word32(model + 8) + elevation,
            (int64_t)z * 0x14000 + 0xa000 + signed_word32(model + 12)
        };
        unsigned i;
        for (i = 0; i < 3; ++i) {
            if (position[i] < INT32_MIN || position[i] > INT32_MAX) return 0;
            placement.position[i] = (int32_t)position[i];
        }
    }
    placement.angles[0] = (uint16_t)word16(model + 20);
    placement.angles[1] = (uint16_t)word16(model + 2);
    placement.angles[2] = (uint16_t)word16(model + 22);
    *output = placement;
    *key = (uint16_t)word16(model);
    return 1;
}

int nexus_v1_flat_scene_placement_keyed(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, Nexus_V1_FlatScenePlacement *output, uint16_t *key)
{
    return flat_placement(dgn, size, NULL, x, z, 0, output, key);
}

int nexus_v1_flat_scene_placement_live(const uint8_t *dgn, size_t size,
    const uint8_t *grid, size_t grid_size, unsigned x, unsigned z,
    Nexus_V1_FlatScenePlacement *output, uint16_t *key)
{
    if (!grid || grid_size != 64u * 64u * 8u) return 0;
    return flat_placement(dgn, size, grid, x, z, 0, output, key);
}

int nexus_v1_flat_scene_referenced_live(const uint8_t *dgn, size_t size,
    const uint8_t *grid, size_t grid_size, unsigned x, unsigned z,
    Nexus_V1_FlatScenePlacement *output, uint16_t *key)
{
    if (!grid || grid_size != 64u * 64u * 8u) return 0;
    return flat_placement(dgn, size, grid, x, z, 1, output, key);
}

int nexus_v1_flat_scene_placement(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, Nexus_V1_FlatScenePlacement *output)
{
    Nexus_V1_FlatScenePlacement placement;
    uint16_t key;
    if (!output || !nexus_v1_flat_scene_placement_keyed(dgn, size, x, z,
            &placement, &key)) return 0;
    *output = placement;
    return 1;
}
