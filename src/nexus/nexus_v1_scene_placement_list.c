#include "nexus_v1_scene_placement_list.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_flat_scene_placement.h"
#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_structure1e_placement.h"
#include <string.h>

static uint32_t word(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t longword(const uint8_t *p)
{
    return (word(p) << 16) | word(p + 2);
}

/* Locate the 12-byte Structure1F rows after the first table family. */
static int floor_rows(const uint8_t *d, size_t size, const uint8_t **rows,
                      uint32_t *count)
{
    uint64_t start, useful, table, offset;
    if (!d || size < 20) return 0;
    start = (uint64_t)word(d + 12) * 2048;
    useful = longword(d + 16);
    if (!start || start > size || useful > size - start || useful < 0x38) return 0;
    table = longword(d + start + 0x34);
    if (table > useful || useful - table < 16) return 0;
    offset = 16 + (uint64_t)word(d + start + table + 4) * 8;
    *count = word(d + start + table + 6);
    if (offset > useful - table || (uint64_t)*count * 12 > useful - table - offset)
        return 0;
    *rows = d + start + table + offset;
    return 1;
}

static void append(Nexus_V1_ScenePlacement *out, size_t *count,
    Nexus_V1_PlacementFamily family, uint32_t index, uint32_t mesh,
    unsigned x, unsigned z, uint32_t rotation, const int32_t position[3],
    const uint16_t angles[3])
{
    if (out) {
        Nexus_V1_ScenePlacement *p = &out[*count];
        memset(p, 0, sizeof(*p));
        p->family = family;
        p->source_index = index;
        p->mesh_index = mesh;
        p->next = UINT32_MAX;
        p->grid_x = x;
        p->grid_z = z;
        p->grid_rotation = rotation;
        memcpy(p->position, position, sizeof(p->position));
        memcpy(p->angles, angles, sizeof(p->angles));
        if (*count) out[*count - 1].next = (uint32_t)*count;
    }
    ++*count;
}

int nexus_v1_scene_placement_list(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    Nexus_V1_ScenePlacement *out, size_t capacity, size_t *count)
{
    const uint8_t *floor;
    uint32_t floor_count, i;
    size_t n = 0;
    unsigned pass, x, z;
    if (!count || x0 > x1 || z0 > z1 || x1 >= 63 || z1 >= 63 ||
        (!out && capacity) || !floor_rows(d, size, &floor, &floor_count)) return 0;
    for (pass = 0; pass < (out ? 2u : 1u); ++pass) {
        Nexus_V1_ScenePlacement *dst = pass ? out : NULL;
        n = 0;
        for (z = z0; z <= z1; ++z) {
            for (x = x0; x <= x1; ++x) {
                Nexus_V1_FlatScenePlacement flat;
                Nexus_V1_Structure1EPlacement pair[2];
                if (nexus_v1_flat_scene_placement(d, size, x, z, &flat))
                    append(dst, &n, NEXUS_V1_PLACEMENT_FLAT, flat.structure1a_index,
                        flat.structure3_index, x, z, flat.grid_rotation, flat.position, flat.angles);
                if (nexus_v1_structure1e_placement(d, size, x, z, pair))
                    for (i = 0; i < 2; ++i)
                        append(dst, &n, NEXUS_V1_PLACEMENT_STRUCTURE1E, pair[i].record_index,
                            pair[i].structure3_index, x, z, 0, pair[i].position, pair[i].angles);
                for (i = 0; i < floor_count; ++i) {
                    Nexus_V1_FloorDecorationPlacement p;
                    if (floor[12u * i + 1] == x && floor[12u * i + 2] == z &&
                        nexus_v1_floor_decoration_placement(d, size, i, &p))
                        append(dst, &n, NEXUS_V1_PLACEMENT_FLOOR_DECORATION, p.record_index,
                            p.structure3_index, x, z, 0, p.position, p.angles);
                }
            }
        }
        if (!pass) {
            *count = n;
            if (out && capacity < n) return 0;
        }
    }
    return 1;
}

int nexus_v1_scene_placement_transform(const Nexus_V1_ScenePlacement *placement,
    const uint8_t *dm_bin, size_t dm_size, const int32_t parent[12],
    int32_t output[12])
{
    Nexus_V1_SceneNode node = {0};
    unsigned i;
    if (!placement || placement->family > NEXUS_V1_PLACEMENT_FLOOR_DECORATION)
        return 0;
    /* The supported builders create type-zero nodes. Their rotations use
     * traversal operations 4, 5 and 6 in that order. */
    node.kind = 0;
    node.rotation_count = 3;
    for (i = 0; i < 3; ++i) {
        node.translation[i] = placement->position[i];
        node.rotations[i].angle = placement->angles[i];
        node.rotations[i].operation = (uint8_t)(4 + i);
    }
    return nexus_v1_scene_node_transform(&node, dm_bin, dm_size, parent, output);
}
