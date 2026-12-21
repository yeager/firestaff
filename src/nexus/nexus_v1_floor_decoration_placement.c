#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_sh2_trig.h"
#include <string.h>

static uint32_t read16(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t read32(const uint8_t *p)
{
    return (read16(p) << 16) | read16(p + 2);
}

static const uint8_t *span(const uint8_t *p, size_t size, uint64_t offset,
                           uint64_t length)
{
    if (offset > size || length > (uint64_t)size - offset) return NULL;
    return p + (size_t)offset;
}

static int signed_byte(uint8_t value)
{
    return value < 128 ? (int)value : (int)value - 256;
}

int nexus_v1_floor_decoration_live(const uint8_t slot[20], const uint8_t cell[8],
    uint32_t index, Nexus_V1_FloorDecorationPlacement *output)
{
    Nexus_V1_FloorDecorationPlacement result;
    if (!slot || !cell || !output || slot[0] != 0x11 || slot[1] != 3 ||
        slot[2] >= 64 || slot[3] >= 64 || (cell[1] & 0x30u)) return 0;
    result.record_index = index;
    result.structure3_index = slot[6];
    result.position[0] = (int32_t)(slot[2] * 0x14000u + 0xa000u) + signed_byte(slot[4]) * 1024;
    result.position[2] = (int32_t)(slot[3] * 0x14000u + 0xa000u) + signed_byte(slot[5]) * 1024;
    result.position[1] = (int32_t)(read16(cell + 2) & 0x3ffu);
    if (result.position[1] & 0x200) result.position[1] -= 0x400;
    result.position[1] *= 4096;
    result.angles[0] = result.angles[2] = 0;
    result.angles[1] = (uint16_t)((uint16_t)slot[7] << 8);
    *output = result;
    return 1;
}

static int records(const uint8_t *dgn, size_t size, const uint8_t **record_data,
                   uint32_t *record_count, uint32_t *mesh_count,
                   const uint8_t **grid_data)
{
    static const unsigned strides[6] = {8, 12, 16, 12, 12, 16};
    const uint8_t *header, *structure, *table, *mesh;
    uint32_t block, blocks, useful, grid_offset, table_offset, mesh_block, mesh_blocks;
    uint64_t cursor;
    unsigned i;
    if (!dgn) return 0;
    header = span(dgn, size, 0, 0x20);
    if (!header) return 0;
    block = read16(header + 12);
    blocks = read16(header + 14);
    useful = read32(header + 16);
    if (!block || !blocks || useful > (uint64_t)blocks * 2048) return 0;
    structure = span(dgn, size, (uint64_t)block * 2048, useful);
    if (!structure || useful < 0x38 || structure[2] != 64 || structure[3] != 64)
        return 0;
    grid_offset = read32(structure + 0x14);
    table_offset = read32(structure + 0x34);
    if (grid_offset > useful || (uint64_t)64 * 64 * 8 > useful - grid_offset ||
        table_offset > useful || useful - table_offset < 16)
        return 0;
    table = structure + table_offset;
    cursor = 16;
    for (i = 0; i < 6; ++i) {
        uint32_t count = read16(table + 4 + 2 * i);
        uint64_t bytes = (uint64_t)count * strides[i];
        if (cursor > useful - table_offset || bytes > useful - table_offset - cursor)
            return 0;
        if (i == 1) {
            *record_data = table + (size_t)cursor;
            *record_count = count;
        }
        cursor += bytes;
    }
    /* Other levels retain additional data after these six bounded tables. */
    if (mesh_count) {
        mesh_block = read16(header + 0x1c);
        mesh_blocks = read16(header + 0x1e);
        mesh = span(dgn, size, (uint64_t)mesh_block * 2048, (uint64_t)mesh_blocks * 2048);
        if (!mesh || !mesh_block || !mesh_blocks || mesh_blocks * 2048u < 4)
            return 0;
        *mesh_count = read32(mesh);
        if (!*mesh_count || *mesh_count > (mesh_blocks * 2048u - 4) / 4) return 0;
    }
    *grid_data = structure + grid_offset;
    return 1;
}

int nexus_v1_floor_decoration_placement(
    const uint8_t *dgn, size_t size, uint32_t index,
    Nexus_V1_FloorDecorationPlacement *output)
{
    const uint8_t *data, *grid, *record;
    uint32_t count, meshes;
    unsigned x, z;
    uint8_t slot[20] = {0};
    if (!output || !records(dgn, size, &data, &count, &meshes, &grid) || index >= count)
        return 0;
    record = data + (size_t)index * 12;
    if (record[0] != 0x11 || record[7] != 3 || record[5] >= meshes) return 0;
    x = record[1];
    z = record[2];
    if (x >= 64 || z >= 64) return 0;
    slot[0] = record[0]; slot[1] = record[7];
    slot[2] = record[1]; slot[3] = record[2];
    for (unsigned i = 0; i < 4; ++i) slot[4 + i] = record[3 + i];
    return nexus_v1_floor_decoration_live(slot, grid + 8 * (z * 64 + x), index, output);
}

int nexus_v1_floor_texture_placement(const uint8_t *dgn, size_t size,
    uint32_t index, Nexus_V1_FloorTexturePlacement *output)
{
    const uint8_t *data, *grid, *record;
    uint32_t count;
    Nexus_V1_FloorTexturePlacement result;
    if (!output || !records(dgn, size, &data, &count, NULL, &grid) || index >= count)
        return 0;
    record = data + (size_t)index * 12u;
    if (record[0] != 0x11 || record[1] >= 64 || record[2] >= 64 ||
        record[7] != 0x82 || !record[8] || !record[9]) return 0;
    result.record_index = index;
    result.grid_x = record[1];
    result.grid_z = record[2];
    result.offset_x = record[3];
    result.offset_z = record[4];
    result.image_id = record[5];
    result.rotation = record[6];
    result.width = record[8];
    result.height = record[9];
    *output = result;
    return 1;
}

int nexus_v1_floor_texture_live(const uint8_t *dgn, size_t size,
    uint32_t index, const uint8_t slot[20], Nexus_V1_FloorTexturePlacement *output)
{
    Nexus_V1_FloorTexturePlacement result;
    if (!slot || !output || slot[0] != 0x11 || slot[1] != 0x82 ||
        slot[2] >= 64 || slot[3] >= 64 || !slot[8] || !slot[9] ||
        !nexus_v1_floor_texture_placement(dgn, size, index, &result)) return 0;
    result.grid_x = slot[2];
    result.grid_z = slot[3];
    result.offset_x = slot[4];
    result.offset_z = slot[5];
    result.image_id = slot[6];
    result.rotation = slot[7];
    result.width = slot[8];
    result.height = slot[9];
    *output = result;
    return 1;
}

static void store16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

int nexus_v1_structure1f12_mesh_index(const uint8_t record[16], uint32_t mesh_count,
    uint32_t *index)
{
    unsigned selector;
    if (!record || !index || record[0] != 0x12u || (record[9] & 0x60u) != 0x60u)
        return 0;
    selector = record[(record[9] & 8u) ? 7u : 6u];
    if (selector == 255u || selector >= mesh_count) return 0;
    *index = selector;
    return 1;
}

int nexus_v1_structure1f12_mesh_fields(const uint8_t slot[20], uint32_t mesh_count,
    uint8_t temporary[24], uint32_t *index)
{
    uint8_t fields[24] = {0};
    uint32_t mesh;
    if (!temporary || !index || !nexus_v1_structure1f12_mesh_index(slot, mesh_count, &mesh))
        return 0;
    /* SH-2 060161ee..0601625e retains the signed offsets and rotation.
     * The directory owns the pointer stored at +16. */
    store16(fields, (uint16_t)signed_byte(slot[4]));
    store16(fields + 2, (uint16_t)signed_byte(slot[5]));
    store16(fields + 4, 3u);
    store16(fields + 10, (uint16_t)((uint16_t)slot[8] << 8));
    store16(fields + 22, UINT16_MAX);
    memcpy(temporary, fields, sizeof(fields));
    *index = mesh;
    return 1;
}

int nexus_v1_structure1f12_initialize(const uint8_t slot[20],
    int16_t resource_offset, int16_t texture_offset, uint8_t node[24])
{
    uint8_t result[24];
    unsigned kind, selector;
    if (!slot || !node || slot[0] != 0x12u || read16(node + 20) != 0) return 0;
    kind = (slot[9] & 0x60u) >> 5;
    if (kind == 3u) return 0;
    selector = slot[(slot[9] & 8u) ? 7u : 6u];
    memcpy(result, node, sizeof(result));
    /* SH-2 060161ee..060162ac initializes the procedural type-0x12
     * record. The caller retains the other temporary words. */
    store16(result, (uint16_t)signed_byte(slot[4]));
    store16(result + 2, (uint16_t)signed_byte(slot[5]));
    store16(result + 4, (uint16_t)kind);
    store16(result + 6, selector == 255u ? (uint16_t)resource_offset :
        (uint16_t)((int32_t)selector + resource_offset + texture_offset));
    store16(result + 8, (slot[9] & 0x80u) ? 0x6088u : 0x60a8u);
    store16(result + 10, (uint16_t)((uint16_t)slot[8] << 8));
    store16(result + 12, slot[10]);
    store16(result + 14, slot[11]);
    memset(result + 16, 0, 4);
    store16(result + 22, UINT16_MAX);
    memcpy(node, result, sizeof(result));
    return 1;
}

int nexus_v1_floor_texture_node_initialize(const uint8_t slot[20],
    int16_t resource_offset, int16_t texture_offset, uint8_t node[24])
{
    uint8_t result[24] = {0};
    if (!slot || !node || slot[0] != 0x11 || slot[1] != 0x82 ||
        node[20] || node[21]) return 0;
    /* SH-2 06016192..060162b0 constructs the type-two temporary
     * record. Offsets are signed bytes, while the resource sum wraps. */
    store16(result, (uint16_t)signed_byte(slot[4]));
    store16(result + 2, (uint16_t)signed_byte(slot[5]));
    store16(result + 4, 2);
    store16(result + 6, (uint16_t)((int32_t)slot[6] + resource_offset + texture_offset));
    store16(result + 8, 0x6088);
    store16(result + 10, (uint16_t)((uint16_t)slot[7] << 8));
    store16(result + 12, slot[8]);
    store16(result + 14, slot[9]);
    store16(result + 22, UINT16_MAX);
    memcpy(node, result, sizeof(result));
    return 1;
}

static int16_t signed_word(const uint8_t *p)
{
    uint32_t value = read16(p);
    return (int16_t)(value < 0x8000u ? (int32_t)value : (int32_t)value - 0x10000);
}

static int live_node_inputs(const uint8_t *ram, size_t size, int verified,
    uint32_t slot_address, const uint8_t **slot, int16_t *resource, int16_t *texture)
{
    const uint32_t base = UINT32_C(0x06000000);
    uint32_t texture_address;
    if (!verified || !ram || size != 0x100000u ||
        (slot_address & 3u) || slot_address < base ||
        slot_address - base > size - 20u) return 0;
    texture_address = read32(ram + 0x64630u);
    if ((texture_address & 1u) || texture_address < base ||
        texture_address - base > size - 2u) return 0;
    *slot = ram + (slot_address - base);
    *resource = signed_word(ram + 0x49b0au);
    *texture = signed_word(ram + (texture_address - base));
    return 1;
}

int nexus_v1_floor_texture_node_from_work_ram(const uint8_t *ram, size_t size,
    int verified, uint32_t slot_address, uint8_t node[24])
{
    const uint8_t *slot;
    int16_t resource, texture;
    return node && live_node_inputs(ram, size, verified, slot_address, &slot, &resource, &texture) &&
        nexus_v1_floor_texture_node_initialize(slot, resource, texture, node);
}

int nexus_v1_structure1f12_from_work_ram(const uint8_t *ram, size_t size,
    int verified, uint32_t slot_address, uint8_t node[24])
{
    const uint8_t *slot;
    int16_t resource, texture;
    return node && live_node_inputs(ram, size, verified, slot_address, &slot, &resource, &texture) &&
        nexus_v1_structure1f12_initialize(slot, resource, texture, node);
}

int nexus_v1_floor_texture_node_position_xz(const uint8_t node[24],
    unsigned grid_x, unsigned grid_z, int32_t xz[2])
{
    int32_t x, z;
    if (!node || !xz || read16(node + 4) != 2u || grid_x >= 64u || grid_z >= 64u)
        return 0;
    /* SH-2 060139f8..06013a16 and 06013ac0..06013aea. */
    x = (int32_t)grid_x * 0x14000 + 0xa000 + (int32_t)signed_word(node) * 1024;
    z = (int32_t)grid_z * 0x14000 + 0xa000 + (int32_t)signed_word(node + 2) * 1024;
    xz[0] = x;
    xz[1] = z;
    return 1;
}

int nexus_v1_floor_texture_node_position_flat(const uint8_t node[24],
    unsigned grid_x, unsigned grid_z, const uint8_t cell[8],
    const uint8_t bound[48], int32_t xyz[3])
{
    int32_t xz[2], result[3];
    uint32_t height;
    if (!cell || !bound || !xyz || (cell[1] & 0x20u) ||
        !nexus_v1_floor_texture_node_position_xz(node, grid_x, grid_z, xz))
        return 0;
    /* SH-2 06013a32..06013a3e copies bound+4 to the temporary
     * position. The caller has selected the branch with stack flag +52 clear. */
    height = read32(bound + 4);
    result[0] = xz[0];
    result[1] = (int32_t)(height <= INT32_MAX ? (int64_t)height :
                          (int64_t)height - INT64_C(4294967296));
    result[2] = xz[1];
    memcpy(xyz, result, sizeof(result));
    return 1;
}

static const uint8_t *ram_span(const uint8_t *ram, uint32_t address, size_t length)
{
    const uint32_t base = UINT32_C(0x06000000);
    if (!ram || (address & 3u) || address < base ||
        length > 0x100000u || address - base > 0x100000u - length) return NULL;
    return ram + (address - base);
}

int nexus_v1_floor_texture_default_parent(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t *output)
{
    uint32_t address;
    const uint8_t *parent;
    /* The builder calls 060168fc with index zero at 06013bc0. That routine
     * returns the literal pool base plus the signed index times 52. */
    if (!verified || !dm || dm_size < 0x6980u || !ram || ram_size != 0x100000u || !output ||
        memcmp(ram + 0x13bb8u, dm + 0x3bb8u, 0x20u) ||
        memcmp(ram + 0x13c3cu, dm + 0x3c3cu, 4u) ||
        memcmp(ram + 0x168fcu, dm + 0x68fcu, 0x12u) ||
        memcmp(ram + 0x1697cu, dm + 0x697cu, 4u) ||
        read32(dm + 0x3c3cu) != 0x060168fcu) return 0;
    address = read32(dm + 0x697cu);
    if (!(parent = ram_span(ram, address, 52u)) ||
        !ram_span(ram, read32(parent + 24), 12u)) return 0;
    *output = address;
    return 1;
}

int nexus_v1_floor_texture_bound_from_work_ram(const uint8_t *ram, size_t size,
    int verified, uint32_t parent_address, unsigned cell_index, uint8_t bound[48])
{
    const uint8_t *parent, *directory, *entry;
    uint32_t table_address;
    uint64_t address;
    if (!verified || size != 0x100000u || !bound || cell_index >= 64u * 64u ||
        !(parent = ram_span(ram, parent_address, 28)) ||
        !(directory = ram_span(ram, read32(parent + 24), 12))) return 0;
    table_address = read32(directory + 8);
    address = (uint64_t)table_address + (uint64_t)cell_index * 48u;
    if (address > UINT32_MAX || !(entry = ram_span(ram, (uint32_t)address, 48)))
        return 0;
    /* SH-2 0601391c..0601393a follows parent+24, directory+8
     * and indexes 48-byte records using the incoming cell index. */
    memmove(bound, entry, 48);
    return 1;
}

int nexus_v1_floor_texture_slope_angle(const uint8_t *dm, size_t size,
    const uint8_t cell[8], const uint8_t bound[48], uint16_t *angle)
{
    const size_t table = 0x78510u;
    const uint32_t run = 0x14000u;
    uint32_t difference, magnitude, index, value;
    uint16_t result;
    if (!dm || size < table + 512u * 2u || !cell || !bound || !angle ||
        !(cell[1] & 0x20u)) return 0;
    /* SH-2 0601393c..0601395e selects the far edge and subtracts
     * bound+4. The arctangent at 0608845e uses a 512-entry table. */
    difference = read32(bound + ((cell[1] & 0x10u) ? 40 : 16)) - read32(bound + 4);
    if (difference == UINT32_C(0x80000000)) return 0;
    magnitude = (difference & UINT32_C(0x80000000)) ? 0u - difference : difference;
    if (magnitude == run) value = 512u;
    else {
        uint32_t smaller = magnitude < run ? magnitude : run;
        uint32_t larger = magnitude < run ? run : magnitude;
        index = (uint32_t)((uint64_t)smaller * 512u / larger);
        value = read16(dm + table + index * 2u);
        if (value > 1024u) return 0;
        if (magnitude > run) value = 1024u - value;
    }
    if (difference & UINT32_C(0x80000000)) value = 4096u - value;
    result = (uint16_t)(value << 4);
    *angle = result;
    return 1;
}

static int32_t signed_longword(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value :
        -1 - (int32_t)(UINT32_MAX - value);
}

static const uint8_t *ram_offset(const uint8_t *ram, uint32_t base,
                                 uint32_t offset, size_t length)
{
    uint64_t address = (uint64_t)base + offset;
    return address <= UINT32_MAX ? ram_span(ram, (uint32_t)address, length) : NULL;
}

int nexus_v1_floor_cell_special_height(const uint8_t *ram, size_t size, int verified,
    uint32_t cell_address, int *present, int32_t *height)
{
    const uint8_t *cell, *context, *entry;
    uint32_t index, value;
    int32_t result;
    if (!verified || size != 0x100000u || !present || !height ||
        !(cell = ram_span(ram, cell_address, 8))) return 0;
    if (!(cell[4] & 0x40u) || ((cell[4] >> 4) & 3u) != 2u) {
        *present = 0;
        *height = 0;
        return 1;
    }
    context = ram_span(ram, read32(ram + 0x6457cu), 24);
    if (!context) return 0;
    if (!(cell[4] & 0x80u)) {
        index = (read32(cell + 4) >> 12) & 0xfffu;
        entry = ram_offset(ram, read32(context + 20), index * 8u, 8);
        if (!entry) return 0;
        cell = entry;
    }
    index = (read32(cell + 4) >> 12) & 0xfffu;
    entry = ram_offset(ram, read32(context + 16), index * 24u, 12);
    if (!entry) return 0;
    value = read16(cell + 2) & 0x3ffu;
    result = (value & 0x200u) ? (int32_t)value - 0x400 : (int32_t)value;
    /* SH-2 06019898..0601991c adds the signed ten-bit cell height
     * to the selected table's height, with eleven fractional shifts. */
    result = signed_longword(read32(entry + 8) + (uint32_t)(result * 2048));
    *present = 1;
    *height = result;
    return 1;
}

int nexus_v1_floor_height_override(const uint8_t *ram, size_t size, int verified,
    uint32_t cell_address, int *active, int32_t *height)
{
    const uint8_t *camera;
    int present;
    int32_t special;
    uint32_t difference;
    if (!active || !height ||
        !nexus_v1_floor_cell_special_height(ram, size, verified, cell_address,
                                            &present, &special)) return 0;
    if (!present) {
        *active = 0;
        *height = 0;
        return 1;
    }
    camera = ram_span(ram, read32(ram + 0x64564u), 20);
    if (!camera) return 0;
    difference = read32(camera + 16) - (uint32_t)special;
    if (difference & UINT32_C(0x80000000)) difference = 0u - difference;
    /* SH-2 060138c4..060138ea compares the wrapped signed difference
     * with 0x3333. The minimum signed word remains negative on negation. */
    if (signed_longword(difference) < 0x3333) {
        *active = 1;
        *height = special;
    } else {
        *active = 0;
        *height = 0;
    }
    return 1;
}

int nexus_v1_floor_texture_node_position_slope(const uint8_t *dm, size_t size,
    const uint8_t node[24], unsigned grid_x, unsigned grid_z,
    const uint8_t cell[8], const uint8_t bound[48], int32_t xyz[3], uint16_t *angle)
{
    int32_t xz[2], cosine, sine, result[3];
    int64_t tangent, product, shifted;
    uint16_t rotation;
    unsigned axis;
    if (!xyz || !angle ||
        !nexus_v1_floor_texture_node_position_xz(node, grid_x, grid_z, xz) ||
        !nexus_v1_floor_texture_slope_angle(dm, size, cell, bound, &rotation) ||
        !nexus_v1_sh2_trig(dm, size, rotation, &cosine, &sine) || !cosine) return 0;
    /* 06013a48..06013abe divides sine by cosine using the SH-2
     * divider, then multiplies the selected coordinate in 16.16. */
    tangent = (int64_t)sine * 65536 / cosine;
    if (tangent < INT32_MIN || tangent > INT32_MAX) return 0;
    axis = (cell[1] & 0x10u) ? 1u : 0u;
    /* The builder evaluates height before adding the grid translation. */
    product = tangent * (xz[axis] - (int32_t)(axis ? grid_z : grid_x) * 0x14000);
    shifted = product >= 0 ? product / 65536 : -((-product + 65535) / 65536);
    result[0] = xz[0];
    result[1] = signed_longword(read32(bound + 4) + (uint32_t)shifted);
    result[2] = xz[1];
    memcpy(xyz, result, sizeof(result));
    *angle = rotation;
    return 1;
}

int nexus_v1_floor_texture_position_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t size, int verified, uint32_t parent_address,
    const uint8_t node[24], unsigned grid_x, unsigned grid_z,
    Nexus_V1_FloorTexturePosition *output)
{
    Nexus_V1_FloorTexturePosition result = {{0}, 0, 0};
    const uint8_t *context, *cell;
    uint32_t origin_x, origin_z, width, rows, cell_address, index;
    uint8_t bound[48];
    int active;
    int32_t height, xz[2];
    if (!verified || !ram || size != 0x100000u || !output || !node ||
        grid_x >= 64u || grid_z >= 64u ||
        !(context = ram_span(ram, read32(ram + 0x6457cu), 24))) return 0;
    origin_x = read32(ram + 0x64640u);
    origin_z = read32(ram + 0x64644u);
    width = read32(ram + 0x64648u);
    rows = read32(ram + 0x6464cu);
    if (!context[2] || context[2] > 64u || grid_x >= context[2] ||
        origin_x >= 64u || origin_z >= 64u || !width || !rows ||
        width > 64u - origin_x || rows > 64u - origin_z ||
        grid_x < origin_x || grid_z < origin_z ||
        grid_x - origin_x >= width || grid_z - origin_z >= rows) return 0;
    /* 0601aba2 uses the terrain grid width. 0601adda uses the
     * scene window's origin and width to index the bound table. */
    index = (grid_z - origin_z) * width + grid_x - origin_x;
    {
        uint64_t address = (uint64_t)read32(context + 20) +
            ((uint64_t)grid_z * context[2] + grid_x) * 8u;
        if (address > UINT32_MAX || !(cell = ram_span(ram, (uint32_t)address, 8))) return 0;
        cell_address = (uint32_t)address;
    }
    if (!nexus_v1_floor_texture_bound_from_work_ram(ram, size, verified,
            parent_address, index, bound) ||
        !nexus_v1_floor_height_override(ram, size, verified, cell_address, &active, &height))
        return 0;
    if (active) {
        if (!nexus_v1_floor_texture_node_position_xz(node, grid_x, grid_z, xz)) return 0;
        result.xyz[0] = xz[0];
        result.xyz[1] = height;
        result.xyz[2] = xz[1];
    } else if (cell[1] & 0x20u) {
        if (!nexus_v1_floor_texture_node_position_slope(dm, dm_size, node, grid_x,
                grid_z, cell, bound, result.xyz, &result.rotation)) return 0;
        result.rotation_offset = (cell[1] & 0x10u) ? 4u : 8u;
    } else if (!nexus_v1_floor_texture_node_position_flat(node, grid_x, grid_z,
                   cell, bound, result.xyz)) return 0;
    *output = result;
    return 1;
}

int nexus_v1_structure1f12_position_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t size, int verified, uint32_t parent_address,
    const uint8_t node[24], unsigned grid_x, unsigned grid_z,
    Nexus_V1_FloorTexturePosition *output)
{
    uint8_t position_input[24];
    if (!node || read16(node + 4) > 3u) return 0;
    /* The position branches at 060139f8..06013afa use the same offsets
     * for procedural kinds 0, 1 and 2. The texture helper checks kind 2. */
    memcpy(position_input, node, sizeof(position_input));
    store16(position_input + 4, 2);
    return nexus_v1_floor_texture_position_from_work_ram(dm, dm_size, ram, size,
        verified, parent_address, position_input, grid_x, grid_z, output);
}

int nexus_v1_floor_texture_scene_node_fields(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, uint8_t fields[20])
{
    uint8_t result[20] = {0};
    unsigned i;
    if (!temporary || !position || !fields || read16(temporary + 4) != 2u ||
        (position->rotation_offset != 0u && position->rotation_offset != 4u &&
         position->rotation_offset != 8u) ||
        (!position->rotation_offset && position->rotation)) return 0;
    /* 06013a18..06013a70 retains the texture rotation at +6 and
     * writes the slope rotation at +4 or +8 when the ordinary path is used. */
    store16(result + 2, (uint16_t)read16(temporary + 10));
    if (position->rotation_offset)
        store16(result + position->rotation_offset - 4u, position->rotation);
    /* 06013b2e..06013b32 marks the type-two texture node. */
    store16(result + 6, 2u);
    for (i = 0; i < 3u; ++i) {
        uint32_t value = (uint32_t)position->xyz[i];
        uint8_t *dest = result + 8u + i * 4u;
        store16(dest, (uint16_t)(value >> 16));
        store16(dest + 2, (uint16_t)value);
    }
    memcpy(fields, result, sizeof(result));
    return 1;
}

int nexus_v1_structure1f12_scene_node_fields(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, uint8_t fields[20])
{
    uint8_t input[24], result[20];
    uint32_t kind;
    if (!temporary || !position || !fields || (kind = read16(temporary + 4)) > 3u)
        return 0;
    memcpy(input, temporary, sizeof(input));
    store16(input + 4, 2u);
    if (!nexus_v1_floor_texture_scene_node_fields(input, position, result)) return 0;
    /* SH-2 06013b26..06013b32 sets bit one only for kind two. */
    if (kind != 2u) store16(result + 6, 0u);
    memcpy(fields, result, sizeof(result));
    return 1;
}

int nexus_v1_floor_texture_geometry(const uint8_t temporary[24],
    Nexus_V1_FloorTextureGeometry *geometry)
{
    Nexus_V1_FloorTextureGeometry result = {0};
    int32_t width, height;
    if (!temporary || !geometry || read16(temporary + 4) != 2u) return 0;
    /* SH-2 0601aeda..0601afe8 scales width by 512 and height by
     * 1024. The lower edge is at the local origin. */
    width = (int32_t)signed_word(temporary + 12) * 512;
    height = (int32_t)signed_word(temporary + 14) * 1024;
    result.vertices[0][0] = -width;
    result.vertices[1][0] = width;
    result.vertices[2][0] = width;
    result.vertices[3][0] = -width;
    result.vertices[0][1] = result.vertices[1][1] = height;
    for (unsigned i = 0; i < 4u; ++i) result.face[i] = (uint16_t)i;
    result.face[4] = (uint16_t)read16(temporary + 8);
    result.face[5] = (uint16_t)read16(temporary + 6);
    *geometry = result;
    return 1;
}

int nexus_v1_floor_texture_cache(const uint8_t temporary[24],
    Nexus_V1_FloorTextureCache *cache)
{
    Nexus_V1_FloorTextureCache result = {0};
    if (!cache || !nexus_v1_floor_texture_geometry(temporary, &result.geometry)) return 0;
    /* 0601aeba..0601aec4 and 0601af56..0601af5e initialize
     * the descriptor and auxiliary vector for the type-two path. */
    result.flags = 0x0100u;
    result.vertex_count = 4u;
    result.face_count = 1u;
    result.auxiliary[2] = 0x10000;
    *cache = result;
    return 1;
}

int nexus_v1_structure1f12_ground_cache(const uint8_t temporary[24],
    Nexus_V1_FloorTextureCache *cache)
{
    Nexus_V1_FloorTextureCache result = {0};
    int32_t x, z;
    if (!temporary || !cache || read16(temporary + 4) != 0u) return 0;
    /* SH-2 060aec6..060af56 constructs the horizontal quad for kind zero. */
    x = (int32_t)signed_word(temporary + 12) * 512;
    z = (int32_t)signed_word(temporary + 14) * 512;
    result.flags = 0x100u;
    result.vertex_count = 4;
    result.face_count = 1;
    result.auxiliary[1] = 65536;
    result.geometry.vertices[0][0] = -x;
    result.geometry.vertices[0][2] = -z;
    result.geometry.vertices[1][0] = x;
    result.geometry.vertices[1][2] = -z;
    result.geometry.vertices[2][0] = x;
    result.geometry.vertices[2][2] = z;
    result.geometry.vertices[3][0] = -x;
    result.geometry.vertices[3][2] = z;
    for (unsigned i = 0; i < 4; ++i) result.geometry.face[i] = (uint16_t)i;
    result.geometry.face[4] = (uint16_t)read16(temporary + 8);
    result.geometry.face[5] = (uint16_t)read16(temporary + 6);
    *cache = result;
    return 1;
}

int nexus_v1_structure1f12_vertical_cache(const uint8_t temporary[24],
    Nexus_V1_FloorTextureCache *cache)
{
    Nexus_V1_FloorTextureCache result = {0};
    uint8_t quad[24];
    if (!temporary || !cache || read16(temporary + 4) != 1u) return 0;
    /* SH-2 0601af60..0601afee uses the same vertical quad as kind two. */
    memcpy(quad, temporary, sizeof(quad));
    store16(quad + 4, 2u);
    if (!nexus_v1_floor_texture_cache(quad, &result)) return 0;
    /* SH-2 0601aff2..0601b002 sets the kind-one descriptor flag. */
    result.flags |= 0x1000u;
    *cache = result;
    return 1;
}

int nexus_v1_floor_decoration_match(
    const uint8_t *dgn, size_t size, uint32_t mesh,
    const int32_t position[3], const uint16_t angles[3],
    Nexus_V1_FloorDecorationPlacement *output)
{
    const uint8_t *data, *grid;
    uint32_t count, meshes, i;
    int found = 0;
    Nexus_V1_FloorDecorationPlacement match, candidate;
    if (!position || !angles || !output ||
        !records(dgn, size, &data, &count, &meshes, &grid) || mesh >= meshes)
        return 0;
    for (i = 0; i < count; ++i) {
        unsigned j;
        if (!nexus_v1_floor_decoration_placement(dgn, size, i, &candidate) ||
            candidate.structure3_index != mesh) continue;
        for (j = 0; j < 3; ++j)
            if (candidate.position[j] != position[j] || candidate.angles[j] != angles[j])
                break;
        if (j != 3) continue;
        if (found) return 0;
        match = candidate;
        found = 1;
    }
    if (!found) return 0;
    *output = match;
    return 1;
}
