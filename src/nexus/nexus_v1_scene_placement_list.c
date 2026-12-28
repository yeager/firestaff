#include "nexus_v1_scene_placement_list.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_flat_scene_placement.h"
#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_structure1e_placement.h"
#include <stdlib.h>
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

int nexus_v1_scene_slot_layout(const uint8_t *d, size_t size,
    uint32_t *floor_offset, uint32_t *slot_count)
{
    static const unsigned strides[3] = {8u, 12u, 16u};
    uint64_t start, length, table, cursor;
    uint32_t counts[3];
    if (!d || size < 20 || !floor_offset || !slot_count) return 0;
    start = (uint64_t)word(d + 12) * 2048u;
    length = longword(d + 16);
    if (!start || start > size || length > size - start || length < 0x38) return 0;
    table = longword(d + start + 0x34);
    if (table > length || length - table < 16) return 0;
    cursor = table + 16u;
    for (unsigned group = 0; group < 3u; ++group) {
        counts[group] = word(d + start + table + 4u + group * 2u);
        if (cursor > length || (uint64_t)counts[group] * strides[group] > length - cursor)
            return 0;
        for (uint32_t i = 0; i < counts[group]; ++i)
            if (d[start + cursor + (uint64_t)i * strides[group]] != 0x10u + group)
                return 0;
        cursor += (uint64_t)counts[group] * strides[group];
    }
    if (counts[0] + counts[1] + counts[2] > 0xffffu) return 0;
    *floor_offset = counts[0];
    *slot_count = counts[0] + counts[1] + counts[2];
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

static int placement_list(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    int include_families, Nexus_V1_ScenePlacement *out, size_t capacity, size_t *count)
{
    const uint8_t *floor;
    uint32_t floor_count, i, floor_offset = 0, slot_count = 0;
    uint32_t floor_heads[64 * 64], *floor_next = NULL;
    uint32_t third_heads[64 * 64], *third_next = NULL;
    uint8_t referenced[64 * 64] = {0};
    uint8_t *seen = NULL;
    size_t n = 0;
    unsigned pass, x, z;
    int ok = 0;
    if (!count || x0 > x1 || z0 > z1 || x1 >= 64 || z1 >= 64 ||
        (!out && capacity) || !floor_rows(d, size, &floor, &floor_count)) return 0;
    if (floor_count) {
        floor_next = malloc((size_t)floor_count * sizeof(*floor_next));
        if (!floor_next) return 0;
    }
    for (i = 0; i < 64u * 64u; ++i) floor_heads[i] = UINT32_MAX;
    if (include_families & 2) {
        if (!slots || !rows || !grid) goto done;
        for (i = 0; i < 64u * 64u; ++i) third_heads[i] = UINT32_MAX;
    }
    if (slots) {
        if (!rows || !grid || !nexus_v1_scene_slot_layout(d, size,
                &floor_offset, &slot_count) || floor_offset > slot_count ||
            floor_count > slot_count - floor_offset) goto done;
        if (slot_count && !(seen = calloc(slot_count, 1))) goto done;
        if ((include_families & 2) && slot_count &&
            !(third_next = malloc((size_t)slot_count * sizeof(*third_next)))) goto done;
        for (z = 0; z < 64u; ++z) {
            uint32_t previous = UINT32_MAX;
            i = word(rows + z * 2u);
            while (i != 0xffffu) {
                const uint8_t *slot;
                unsigned x;
                uint32_t next, prev;
                if (i >= slot_count || seen[i]++) goto done;
                slot = slots + i * 20u;
                x = slot[2];
                next = word(slot + 16); prev = word(slot + 18);
                if ((i < floor_offset ? slot[0] != 0x10 :
                     i < floor_offset + floor_count ? slot[0] != 0x11 :
                     slot[0] != 0x12) ||
                    (i >= floor_offset && i < floor_offset + floor_count &&
                        slot[1] != 3 && slot[1] != 0x82) ||
                    x >= 64u || slot[3] != z ||
                    prev != (previous == UINT32_MAX ? 0xffffu : previous) ||
                    (previous != UINT32_MAX && slots[previous * 20u + 2u] > x)) goto done;
                if (i >= floor_offset && i < floor_offset + floor_count &&
                    x >= x0 && x <= x1 && z >= z0 && z <= z1) {
                    uint32_t index = i - floor_offset, *link = &floor_heads[z * 64u + x];
                    while (*link != UINT32_MAX) link = &floor_next[*link];
                    *link = index;
                    floor_next[index] = UINT32_MAX;
                }
                if ((include_families & 2) && i >= floor_offset + floor_count &&
                    x >= x0 && x <= x1 && z >= z0 && z <= z1) {
                    uint32_t *link = &third_heads[z * 64u + x];
                    while (*link != UINT32_MAX) link = &third_next[*link];
                    *link = i;
                    third_next[i] = UINT32_MAX;
                }
                previous = i; i = next;
            }
        }
        for (i = 0; i < slot_count; ++i) if (!seen[i]) goto done;
    } else for (i = floor_count; i > 0; --i) {
        uint32_t index = i - 1u;
        unsigned fx = floor[12u * index + 1], fz = floor[12u * index + 2];
        if (fx >= x0 && fx <= x1 && fz >= z0 && fz <= z1) {
            unsigned cell = fz * 64u + fx;
            floor_next[index] = floor_heads[cell];
            floor_heads[cell] = index;
        }
    }
    for (pass = 0; pass < (out ? 2u : 1u); ++pass) {
        Nexus_V1_ScenePlacement *dst = pass ? out : NULL;
        memset(referenced, 0, sizeof(referenced));
        n = 0;
        for (z = z0; z <= z1; ++z) {
            for (x = x0; x <= x1; ++x) {
                Nexus_V1_FlatScenePlacement flat;
                Nexus_V1_Structure1EPlacement pair[2];
                uint16_t key;
                if (grid ? nexus_v1_flat_scene_placement_live(d, size, grid, 32768,
                        x, z, &flat, &key) :
                        nexus_v1_flat_scene_placement_keyed(d, size, x, z, &flat, &key)) {
                    append(dst, &n, NEXUS_V1_PLACEMENT_FLAT, flat.structure1a_index,
                        flat.structure3_index,
                        x, z, flat.grid_rotation, flat.position, flat.angles);
                    if (dst) dst[n - 1].resource_key = key;
                }
                /* SH-2 06012f7a..06012fb4 follows a Structure1B reference
                 * when its canonical cell lies outside the scene window.
                 * The canonical cell is emitted once per rebuild. */
                if (grid) {
                    const uint8_t *cell = grid + (z * 64u + x) * 8u;
                    if (!(cell[4] & 0x80u) && (cell[4] & 0x40u)) {
                        unsigned index = ((unsigned)cell[5] << 4) | (cell[6] >> 4);
                        unsigned rx = index % 64u, rz = index / 64u;
                        const uint8_t *target = grid + index * 8u;
                        if ((rx < x0 || rx > x1 || rz < z0 || rz > z1) &&
                            !referenced[index] && !(target[4] & 4u)) {
                            if (!nexus_v1_flat_scene_referenced_live(d, size, grid, 32768,
                                    rx, rz, &flat, &key)) goto done;
                            referenced[index] = 1;
                            append(dst, &n, NEXUS_V1_PLACEMENT_FLAT, flat.structure1a_index,
                                flat.structure3_index, rx, rz, flat.grid_rotation,
                                flat.position, flat.angles);
                            if (dst) dst[n - 1].resource_key = key;
                        }
                    }
                }
                if (grid ? nexus_v1_structure1e_placement_live(d, size, grid, 32768,
                        x, z, pair) : nexus_v1_structure1e_placement(d, size, x, z, pair))
                    for (i = 0; i < 2; ++i)
                        append(dst, &n, NEXUS_V1_PLACEMENT_STRUCTURE1E, pair[i].record_index,
                            pair[i].structure3_index, x, z, 0, pair[i].position, pair[i].angles);
                for (i = floor_heads[z * 64u + x]; i != UINT32_MAX; i = floor_next[i]) {
                    Nexus_V1_FloorDecorationPlacement p;
                    Nexus_V1_FloorTexturePlacement texture;
                    static const int32_t unresolved_position[3] = {0, 0, 0};
                    static const uint16_t unresolved_angles[3] = {0, 0, 0};
                    if ((include_families & 1) && slots && slots[(i + floor_offset) * 20u + 1u] == 0x82u) {
                        if (!nexus_v1_floor_texture_live(d, size, i,
                                slots + (i + floor_offset) * 20u, &texture)) goto done;
                        append(dst, &n, NEXUS_V1_PLACEMENT_FLOOR_TEXTURE, i, texture.image_id,
                            x, z, texture.rotation, unresolved_position, unresolved_angles);
                    } else if (slots ? nexus_v1_floor_decoration_live(slots + (i + floor_offset) * 20u,
                            grid + (z * 64u + x) * 8u, i, &p) :
                            nexus_v1_floor_decoration_placement(d, size, i, &p))
                        append(dst, &n, NEXUS_V1_PLACEMENT_FLOOR_DECORATION, p.record_index,
                            p.structure3_index, x, z, 0, p.position, p.angles);
                }
                if (include_families & 2) {
                    static const int32_t position[3] = {0, 0, 0};
                    static const uint16_t angles[3] = {0, 0, 0};
                    for (i = third_heads[z * 64u + x]; i != UINT32_MAX; i = third_next[i])
                        append(dst, &n, NEXUS_V1_PLACEMENT_STRUCTURE1F12,
                            i - floor_offset - floor_count, (slots[i * 20u + 9u] >> 5) & 3u,
                            x, z, 0, position, angles);
                }
            }
        }
        if (!pass) {
            *count = n;
            if (out && capacity < n) goto done;
        }
    }
    ok = 1;
done:
    free(seen);
    free(floor_next);
    free(third_next);
    return ok;
}

int nexus_v1_scene_placement_list(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    Nexus_V1_ScenePlacement *out, size_t capacity, size_t *count)
{
    return placement_list(d, size, x0, z0, x1, z1, NULL, NULL, NULL, 0, out, capacity, count);
}

int nexus_v1_scene_placement_list_live(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_ScenePlacement *out, size_t capacity, size_t *count)
{
    if (!slots || !rows || !grid) return 0;
    return placement_list(d, size, x0, z0, x1, z1, slots, rows, grid, 0, out, capacity, count);
}

int nexus_v1_scene_placement_list_live_with_textures(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_ScenePlacement *out, size_t capacity, size_t *count)
{
    if (!slots || !rows || !grid) return 0;
    return placement_list(d, size, x0, z0, x1, z1, slots, rows, grid, 1, out, capacity, count);
}

int nexus_v1_scene_placement_list_live_with_procedural(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_ScenePlacement *out, size_t capacity, size_t *count)
{
    if (!slots || !rows || !grid) return 0;
    return placement_list(d, size, x0, z0, x1, z1, slots, rows, grid, 3, out, capacity, count);
}

int nexus_v1_scene_floor_texture_list_live(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_FloorTexturePlacement *out, size_t capacity, size_t *count)
{
    uint32_t first, total;
    size_t ignored, n;
    if (!slots || !rows || !grid || !count || (!out && capacity) ||
        x0 > x1 || z0 > z1 || x1 >= 64 || z1 >= 64 ||
        !nexus_v1_scene_slot_layout(d, size, &first, &total) ||
        !placement_list(d, size, 0, 0, 0, 0, slots, rows, grid, 0, NULL, 0, &ignored))
        return 0;
    /* The shared placement validator checks every row, link and slot before
     * this traversal. Read the same stable snapshot for both passes. */
    for (unsigned pass = 0; pass < (out ? 2u : 1u); ++pass) {
        n = 0;
        for (unsigned z = z0; z <= z1; ++z) {
            uint32_t index = word(rows + z * 2u);
            while (index != UINT16_MAX) {
                const uint8_t *slot = slots + index * 20u;
                if (index >= first && slot[0] == 0x11 && slot[1] == 0x82 &&
                    slot[2] >= x0 && slot[2] <= x1) {
                    Nexus_V1_FloorTexturePlacement p;
                    if (!nexus_v1_floor_texture_live(d, size, index - first, slot, &p))
                        return 0;
                    if (pass) out[n] = p;
                    ++n;
                }
                index = word(slot + 16);
            }
        }
        if (!pass) {
            *count = n;
            if (out && capacity < n) return 0;
        }
    }
    return 1;
}

int nexus_v1_structure1f12_list_live(const uint8_t *d, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_Structure1F12Placement *out, size_t capacity, size_t *count)
{
    const uint8_t *floor;
    uint32_t first, total, floor_count, third;
    size_t ignored, n;
    if (!slots || !rows || !grid || !count || (!out && capacity) ||
        x0 > x1 || z0 > z1 || x1 >= 64u || z1 >= 64u ||
        !nexus_v1_scene_slot_layout(d, size, &first, &total) ||
        !floor_rows(d, size, &floor, &floor_count) || first > total ||
        floor_count > total - first ||
        !placement_list(d, size, 0, 0, 0, 0, slots, rows, grid, 0, NULL, 0, &ignored)) return 0;
    third = first + floor_count;
    for (unsigned pass = 0; pass < (out ? 2u : 1u); ++pass) {
        n = 0;
        for (unsigned z = z0; z <= z1; ++z) {
            uint32_t index = word(rows + z * 2u);
            while (index != UINT16_MAX) {
                const uint8_t *slot = slots + index * 20u;
                if (index >= third && slot[0] == 0x12u && slot[2] >= x0 && slot[2] <= x1) {
                    if (pass) {
                        out[n].source_index = index - third;
                        out[n].slot_index = index;
                        out[n].grid_x = slot[2];
                        out[n].grid_z = slot[3];
                        out[n].kind = (slot[9] & 0x60u) >> 5;
                        memcpy(out[n].record, slot, 16u);
                    }
                    ++n;
                }
                index = word(slot + 16);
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

static void put_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void put_long(uint8_t *p, uint32_t value)
{
    put_word(p, (uint16_t)(value >> 16));
    put_word(p + 2, (uint16_t)value);
}

int nexus_v1_scene_placement_append(const Nexus_V1_ScenePlacement *placement,
    uint16_t header_word, uint32_t mesh_address, uint8_t *pool, size_t pool_size,
    uint32_t base, size_t *used, uint32_t parent, int sibling,
    uint32_t *out_address)
{
    uint8_t node[28] = {0};
    unsigned i;
    if (!placement || placement->family > NEXUS_V1_PLACEMENT_FLOOR_DECORATION ||
        !mesh_address) return 0;
    /* The three supported source families build type-zero nodes. Their
     * translations and rotation words occupy the traversal offsets at
     * 0x0c and 0x04 respectively, as decoded by nexus_v1_scene_node_decode. */
    put_word(node, header_word);
    for (i = 0; i < 3U; ++i) {
        put_word(node + 4U + i * 2U, placement->angles[i]);
        put_long(node + 12U + i * 4U, (uint32_t)placement->position[i]);
    }
    put_long(node + 24U, mesh_address);
    return nexus_v1_scene_node_append(pool, pool_size, base, used, parent,
                                      sibling, node, sizeof(node), out_address);
}
