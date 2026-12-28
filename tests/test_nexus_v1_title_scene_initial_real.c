#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_scene_projection.h"
#include "nexus_v1_title_camera_seed.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_scene_light.h"
#include "nexus_v1_scene_load.h"
#include "nexus_v1_scene_vram_pool.h"
#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_flat_scene_placement.h"
#include "nexus_v1_structure1e_placement.h"
#include "nexus_v1_relocated_scene_directory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t longword(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static void store_longword(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static int verify_title_light(const uint8_t *dm, const uint8_t *captured)
{
    uint8_t *ram = calloc(1, 0x100000), *before = malloc(0x100000);
    int ok = 0;
    if (!ram || !before ||
        !nexus_v1_title_initial_boot_program(dm, 555144, ram, 0x100000)) goto done;
    /* Supply the live angle record from the independently captured title.
     * The matrix, vector and control record are generated from retail code. */
    memcpy(ram + 0x4be30, captured + 0x4be30, 8);
    memset(ram + 0x96a04, 0xa5, 48);
    memset(ram + 0x9705c, 0xa5, 20);
    memcpy(before, ram, 0x100000);
    if (nexus_v1_scene_light_title_apply(dm, 555143, ram, 0x100000, 1) ||
        nexus_v1_scene_light_title_apply(dm, 555144, ram, 0x100000, 0) ||
        nexus_v1_scene_light_title_apply(ram, 555144, ram, 0x100000, 1) ||
        memcmp(before, ram, 0x100000)) goto done;
    ram[0x89240] ^= 1;
    memcpy(before, ram, 0x100000);
    if (nexus_v1_scene_light_title_apply(dm, 555144, ram, 0x100000, 1) ||
        memcmp(before, ram, 0x100000)) goto done;
    ram[0x89240] ^= 1;
    if (!nexus_v1_scene_light_title_apply(dm, 555144, ram, 0x100000, 1) ||
        memcmp(ram + 0x97040, captured + 0x97040, 12) ||
        memcmp(ram + 0x9705c, captured + 0x9705c, 20) ||
        memcmp(ram + 0x96a04, captured + 0x96a04, 48)) goto done;
    {
        uint32_t slot = longword(captured + 0x64568);
        if (slot < 0x06000000u || slot > 0x060fffeeu || (slot & 1u)) goto done;
        store_longword(ram + 0x64568, slot);
        memcpy(ram + (slot - 0x06000000u) + 16,
               captured + (slot - 0x06000000u) + 16, 2);
        memcpy(ram + 0x494e4, captured + 0x494e4, 2);
        ram[0x4be32] = ram[0x4be33] = 0;
        if (!nexus_v1_scene_light_title_update(dm, 555144, ram, 0x100000, 1) ||
            memcmp(ram + 0x4be32, captured + 0x4be32, 2) ||
            memcmp(ram + 0x9705c, captured + 0x9705c, 20) ||
            memcmp(ram + 0x96a04, captured + 0x96a04, 48)) goto done;
        {
            Nexus_V1_SceneCamera camera;
            Nexus_V1_SceneLight light = {{0x2000, 0x8000, 0}, {0, 0, -65536}};
            int32_t parent[12], direction[3], expected[3];
            uint16_t slot_angle = (uint16_t)(((unsigned)captured[slot - 0x06000000u + 16] << 8) |
                captured[slot - 0x06000000u + 17]);
            nexus_v1_scene_initial_parent(parent);
            if (!nexus_v1_scene_camera_decode(captured + 0x9707c, 36, &camera) ||
                !nexus_v1_scene_light_title_direction(&light, slot_angle, ram, 0x100000,
                    &camera, dm, 555144, parent, direction)) goto done;
            for (size_t i = 0; i < 3; ++i)
                if ((uint32_t)direction[i] != longword(captured + 0x97070 + i*4)) goto done;
            ram[0x494e4] = 0x80;
            ram[0x494e5] = 1;
            light.angles[1] = (uint16_t)(slot_angle + 0x8001u);
            if (!nexus_v1_scene_light_direction(&light, &camera, dm, 555144, parent, expected) ||
                !nexus_v1_scene_light_title_direction(&light, slot_angle, ram, 0x100000,
                    &camera, dm, 555144, parent, direction) ||
                memcmp(direction, expected, sizeof(expected))) goto done;
        }
        ram[0x494e4] = 0x80;
        ram[0x494e5] = 1;
        if (!nexus_v1_scene_light_title_update(dm, 555144, ram, 0x100000, 1) ||
            (((unsigned)ram[0x4be32] << 8) | ram[0x4be33]) != 1) goto done;
        store_longword(ram + 0x64568, 0x060fffffu);
        memcpy(before, ram, 0x100000);
        if (nexus_v1_scene_light_title_update(dm, 555144, ram, 0x100000, 1) ||
            memcmp(before, ram, 0x100000)) goto done;
    }
    ok = 1;
done:
    free(before);
    free(ram);
    return ok;
}

static int verify_boot_program(uint8_t *dm, const uint8_t *captured)
{
    uint8_t *ram = malloc(0x100000), *expected = malloc(0x100000);
    int ok = 0;
    if (!ram || !expected) goto done;
    memset(ram, 0x5a, 0x100000);
    memset(expected, 0x5a, 0x100000);
    memcpy(expected + 0x10000, dm, 555144);
    memset(expected + 0x4be1c, 0, 0x830a8 - 0x4be1c);
    memset(expected + 0x82ea8, 0, 2);
    if (nexus_v1_title_initial_boot_program(dm, 555143, ram, 0x100000) ||
        nexus_v1_title_initial_boot_program(dm, 555144, ram, 0xfffff) ||
        nexus_v1_title_initial_boot_program(ram, 555144, ram, 0x100000)) goto done;
    for (size_t i = 0; i < 0x100000; ++i) if (ram[i] != 0x5a) goto done;
    if (!nexus_v1_title_initial_boot_program(dm, 555144, ram, 0x100000) ||
        memcmp(ram, expected, 0x100000) ||
        memcmp(ram + 0x110e2, captured + 0x110e2, 0x3e) ||
        memcmp(ram + 0x873b0, captured + 0x873b0, 0x12)) goto done;
    dm[0] ^= 1;
    ok = !nexus_v1_title_initial_boot_program(dm, 555144, ram, 0x100000) &&
        !memcmp(ram, expected, 0x100000);
    dm[0] ^= 1;
done:
    free(expected);
    free(ram);
    return ok;
}

static int verify_title_pool(const uint8_t *dm, const uint8_t *captured)
{
    static const unsigned offsets[] = {
        0x951b4, 0x951b8, 0x95208, 0x9520c, 0x95210, 0x95214,
        0x95218, 0x95220, 0x95224, 0x95228, 0x95230, 0x95238, 0x95240
    };
    uint8_t *ram = malloc(0x100000), *before = malloc(0x100000);
    Nexus_V1_ScenePoolLayout layout;
    int ok = 0;
    if (!ram || !before) goto done;
    memset(ram, 0xa5, 0x100000);
    memcpy(ram + 0x95200, captured + 0x95200, 4);
    memcpy(before, ram, 0x100000);
    if (nexus_v1_scene_title_pool_layout_initialize(dm, 555144, ram, 0x100000, 0) ||
        nexus_v1_scene_title_pool_layout_initialize(dm, 555143, ram, 0x100000, 1) ||
        memcmp(ram, before, 0x100000) ||
        !nexus_v1_scene_title_pool_layout_initialize(dm, 555144, ram, 0x100000, 1) ||
        !nexus_v1_scene_pool_layout_from_work_ram(ram, 0x100000, 1, &layout)) goto done;
    for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        unsigned off = offsets[i];
        size_t size = off == 0x9520c ? 12 : off == 0x95224 ? 2 : 4;
        if (memcmp(ram + off, captured + off, size)) goto done;
    }
    {
        static const unsigned longs[] = {0x951bc, 0x951d4, 0x951d8,
            0x951e0, 0x951e4, 0x951f0, 0x951f4};
        static const unsigned words[] = {0x9522c, 0x95234, 0x9523c, 0x95244};
        for (size_t i = 0; i < sizeof(longs) / sizeof(longs[0]); ++i)
            if (memcmp(ram + longs[i], captured + longs[i], 4)) goto done;
        for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
            if (memcmp(ram + words[i], captured + words[i], 2)) goto done;
        if (longword(ram + 0x951c4) != 0 || ram[0x9522e] != 0xa5) goto done;
    }
    ok = ram[0x95226] == 0xa5 && ram[0x95248] == 0xa5;
done:
    free(before);
    free(ram);
    return ok;
}

static int verify_title_texture_load(const uint8_t *dgn, const uint8_t *captured)
{
    uint8_t *ram = malloc(0x100000), *vram = calloc(1, 0x80000);
    uint8_t *before = malloc(0x100000);
    Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
    uint32_t head, first, end, allocation;
    size_t offset, bytes;
    int ok = 0;
    if (!ram || !vram || !before ||
        !nexus_v1_scene_grid_texture_flags(dgn, 147456, &flags) ||
        !nexus_v1_scene_pool_initialize_from_work_ram(captured, 0x100000, 1,
            vram, 0x80000, &head)) goto done;
    offset = 0x4be44u + (size_t)(((unsigned)captured[0x49b0a] << 8) | captured[0x49b0b]) * 10u;
    bytes = (size_t)flags.descriptor_count * 10u;
    if (offset > 0x100000u || bytes > 0x100000u - offset) goto done;
    first = (uint32_t)(((unsigned)captured[offset] << 8) | captured[offset + 1]) * 8u;
    end = first + (uint32_t)(((unsigned)captured[offset + 8] << 8) | captured[offset + 9]) * 32u;
    if (end > 0x80000u || (end & 31u) ||
        !nexus_v1_scene_vram_allocate(vram, 0x80000, &head,
            (uint16_t)((0x80000u - end) / 32u), &allocation) || allocation != end) goto done;
    memcpy(ram, captured, 0x100000);
    store_longword(ram + 0x95248, head);
    memset(ram + offset, 0xa5, bytes);
    memcpy(before, ram, 0x100000);
    if (nexus_v1_scene_load_work_ram(dgn, 147456, 0, ram, 0x100000, vram, 0x80000) ||
        nexus_v1_scene_load_work_ram(dgn, 147456, 1, ram, 0x100000, ram, 0x80000) ||
        memcmp(ram, before, 0x100000) ||
        !nexus_v1_scene_load_work_ram(dgn, 147456, 1, ram, 0x100000, vram, 0x80000) ||
        memcmp(ram + offset, captured + offset, bytes) ||
        memcmp(ram + 0x49b08, captured + 0x49b08, 6) ||
        memcmp(ram + 0x739dc, captured + 0x739dc, 2) ||
        memcmp(ram + 0x64622, captured + 0x64622, 2) ||
        (((unsigned)ram[0x49b08] << 8) | ram[0x49b09]) != flags.allocated_count ||
        (((unsigned)ram[0x49b0c] << 8) | ram[0x49b0d]) != flags.descriptor_count) goto done;
    for (unsigned i = 0; i < 32; ++i)
        if ((flags.written_mask & (UINT32_C(1) << i)) &&
            ((((unsigned)ram[0x64588 + i*2] << 8) | ram[0x64589 + i*2]) != flags.flags[i] ||
             memcmp(ram + 0x64588 + i*2, captured + 0x64588 + i*2, 2))) goto done;
    ok = 1;
done:
    free(before);
    free(vram);
    free(ram);
    return ok;
}

static int verify_retail_ceiling(const uint8_t *dgn, const uint8_t *captured)
{
    const char *path = getenv("FIRESTAFF_NEXUS_CEILING_LEVEL");
    const Nexus_V1_TitleGridMeshLayout layout = {0x0606a514, 0x0606a53c,
        0x0606ce38, 0x0606ee48, 0x060700b4, 0x06071320, 0x0607267c};
    Nexus_V1_GridVertex vertices[484];
    Nexus_V1_GridFace faces[121];
    uint8_t *level = NULL, *ram = NULL;
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t start, grid, count = 0;
    FILE *f;
    int ok = 0;
    if (!path) return 1;
    f = fopen(path, "rb");
    if (!f) return 0;
    level = malloc(272384); ram = malloc(0x100000);
    if (!level || !ram || fread(level, 1, 272384, f) != 272384 || fgetc(f) != EOF) {
        fclose(f); goto done;
    }
    fclose(f);
    for (size_t i = 0; i < 272384; ++i) { hash ^= level[i]; hash *= UINT64_C(1099511628211); }
    if (hash != UINT64_C(0xb821ceec23676e93)) goto done;
    start = (((unsigned)level[12] << 8) | level[13]) * 2048u;
    if (start > 272384u - 0x38u) goto done;
    grid = start + longword(level + start + 0x14);
    if (grid > 272384u - 32768u ||
        !nexus_v1_grid_geometry(level, 272384, 27, 26, 11, 11, vertices, 484, faces, 121)) goto done;
    memcpy(ram, captured, 0x100000);
    memcpy(ram + 0xc8008, level + start + 8, 4);
    memcpy(ram + 0xc8308, level + grid, 32768);
    if (!nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31,
            &layout, ram, 0x100000)) goto done;
    for (size_t i = 0; i < 121; ++i) {
        size_t cell = (26u + i / 11u) * 64u + 27u + i % 11u;
        unsigned texture = level[start + 8u + ((level[grid + cell * 8u + 1u] >> 1) & 3u)];
        const uint8_t *face, *normal;
        if (!texture || texture == 0xffu) continue;
        if (texture >= 32u) goto done;
        face = ram + 0x71320 + count * 12u;
        normal = ram + 0x7267c + count * 12u;
        for (size_t j = 0; j < 4; ++j)
            if ((((unsigned)face[j*2] << 8) | face[j*2+1]) != 4u*i + ((4u-j)&3u)) goto done;
        if ((((unsigned)face[8] << 8) | face[9]) !=
                (((unsigned)ram[0x64588 + texture*2] << 8) | ram[0x64589 + texture*2]) ||
            (((unsigned)face[10] << 8) | face[11]) !=
                ((((unsigned)ram[0x49b0a] << 8) | ram[0x49b0b]) + texture)) goto done;
        for (size_t j = 0; j < 3; ++j)
            if (longword(normal + j*4) != 0u - (uint32_t)faces[i].normal[j]) goto done;
        ++count;
    }
    ok = count == 121 && (((unsigned)ram[0x6a53c + 6] << 8) | ram[0x6a53c + 7]) == count;
done:
    free(ram); free(level);
    return ok;
}

static int verify_live_placements(const uint8_t *dgn, const uint8_t *captured)
{
    uint8_t *ram = malloc(0x100000), *grid;
    uint32_t level, address;
    unsigned flat_count = 0, pair_count = 0;
    int ok = 0;
    size_t count = 0;
    if (!ram) return 0;
    memcpy(ram, captured, 0x100000);
    level = longword(ram + 0x6457c);
    if (level < 0x06000000u || level > 0x060fffc8u) goto done;
    address = longword(ram + (level - 0x06000000u) + 0x14);
    if (address < 0x06000000u || address > 0x060f8000u) goto done;
    grid = ram + (address - 0x06000000u);
    if (nexus_v1_title_scene_graph_from_work_ram(dgn, 147456, ram, 0x100000, 0,
            32, 31, 5, NULL, 0, &count) ||
        !nexus_v1_title_scene_graph_from_work_ram(dgn, 147456, ram, 0x100000, 1,
            32, 31, 5, NULL, 0, &count) || count != 61) goto done;
    {
        int32_t a[3], b[3];
        uint8_t *cell = grid + (31u * 64u + 32u) * 8u;
        if (!nexus_v1_grid_center_position_live(grid, 32768, 32, 31, 0, a)) goto done;
        cell[3] ^= 1u;
        if (!nexus_v1_grid_center_position_live(grid, 32768, 32, 31, 0, b) ||
            a[0] != b[0] || a[2] != b[2] || a[1] == b[1]) goto done;
        cell[3] ^= 1u;
        if (nexus_v1_grid_center_position_live(grid, 32767, 32, 31, 0, b)) goto done;
    }
    for (unsigned z = 0; z < 64; ++z) for (unsigned x = 0; x < 64; ++x) {
        uint8_t *cell = grid + (z * 64u + x) * 8u;
        Nexus_V1_FlatScenePlacement a, b;
        Nexus_V1_Structure1EPlacement p[2], q[2];
        uint16_t ka, kb;
        if (nexus_v1_flat_scene_placement_live(dgn, 147456, grid, 32768,
                x, z, &a, &ka)) {
            ++flat_count;
            cell[3] ^= 1u;
            if (!nexus_v1_flat_scene_placement_live(dgn, 147456, grid, 32768,
                    x, z, &b, &kb) || ka != kb || a.position[1] == b.position[1])
                goto done;
            cell[3] ^= 1u;
            if (nexus_v1_flat_scene_placement_live(dgn, 147456, grid, 32767,
                    x, z, &b, &kb)) goto done;
        }
        if (nexus_v1_structure1e_placement_live(dgn, 147456, grid, 32768, x, z, p)) {
            ++pair_count;
            cell[3] ^= 1u;
            if (!nexus_v1_structure1e_placement_live(dgn, 147456, grid, 32768,
                    x, z, q) || p[0].position[1] == q[0].position[1] ||
                    p[1].position[1] == q[1].position[1]) goto done;
            cell[3] ^= 1u;
            if (nexus_v1_structure1e_placement_live(dgn, 147456, grid, 32767, x, z, q))
                goto done;
        }
    }
    ok = flat_count && pair_count;
done:
    free(ram);
    return ok;
}

static int verify_title_graph(const uint8_t *dm, const uint8_t *dgn, const uint8_t *captured)
{
    const uint32_t builtin[2] = {UINT32_C(0x0606a514), UINT32_C(0x0606a53c)};
    const Nexus_V1_TitleGridMeshLayout layout = {0x0606a514, 0x0606a53c,
        0x0606ce38, 0x0606ee48, 0x060700b4, 0x06071320, 0x0607267c};
    Nexus_V1_TitleGridMeshLayout invalid = layout;
    uint8_t *ram = malloc(0x100000), *before = malloc(0x100000);
    int ok = 0;
    if (!ram || !before || !verify_retail_ceiling(dgn, captured) ||
        !verify_live_placements(dgn, captured)) goto done;
    memcpy(ram, captured, 0x100000);
    memset(ram + 0x67634, 0xa5, 61 * 0x34);
    memset(ram + 0x49b10, 0xa5, 36);
    memcpy(before, ram, 0x100000);
    if (nexus_v1_title_scene_publish_graph(dgn, 147456, dm, 555144, 0, 32, 31,
            0x06067634, 0x060d0564, builtin, ram, 0x100000) ||
        nexus_v1_title_scene_publish_graph(dgn, 147456, dm, 555144, 1, 32, 31,
            0x06067634, 0x06067634, builtin, ram, 0x100000) ||
        nexus_v1_title_scene_publish_graph(dgn, 147456, dm, 555144, 1, 32, 31,
            0x06064dd4, 0x060d0564, builtin, ram, 0x100000) ||
        memcmp(ram, before, 0x100000) ||
        !nexus_v1_title_scene_publish_graph(dgn, 147456, dm, 555144, 1, 32, 31,
            0x06067634, 0x060d0564, builtin, ram, 0x100000) ||
        memcmp(ram + 0x49b10, captured + 0x49b10, 36)) goto done;
    for (size_t i = 0; i < 61; ++i)
        if (memcmp(ram + 0x67634 + i * 0x34, captured + 0x67634 + i * 0x34, 36)) goto done;
    {
        uint8_t pool[61 * 0x34];
        size_t changed = 0;
        memcpy(pool, ram + 0x67634, sizeof(pool));
        ram[0x64dd4 + 4] ^= 1;
        if (!nexus_v1_title_scene_publish_graph(dgn, 147456, dm, 555144, 1, 32, 31,
                0x06067634, 0x060d0564, builtin, ram, 0x100000)) goto done;
        for (size_t i = 0; i < 61; ++i)
            changed += memcmp(pool + i * 0x34, ram + 0x67634 + i * 0x34, 36) != 0;
        if (changed != 1) goto done;
        ram[0x64dd4 + 4] ^= 1;
        ram[0x64dd4 + 16] = ram[0x64dd4 + 17] = 0;
        memcpy(before, ram, 0x100000);
        if (nexus_v1_title_scene_publish_graph(dgn, 147456, dm, 555144, 1, 32, 31,
                0x06067634, 0x060d0564, builtin, ram, 0x100000) ||
            memcmp(before, ram, 0x100000)) goto done;
        memcpy(ram + 0x64dd4, captured + 0x64dd4, 20);
        if (!nexus_v1_title_scene_publish_graph(dgn, 147456, dm, 555144, 1, 32, 31,
                0x06067634, 0x060d0564, builtin, ram, 0x100000) ||
            memcmp(pool, ram + 0x67634, sizeof(pool))) goto done;
    }
    memset(ram + 0x6a514, 0xa5, 24);
    memset(ram + 0x6a53c, 0xa5, 24);
    memset(ram + 0x6ce38, 0xa5, 484 * 12);
    memset(ram + 0x6ee48, 0xa5, 121 * 12);
    memset(ram + 0x700b4, 0xa5, 121 * 12);
    memcpy(before, ram, 0x100000);
    invalid.faces = invalid.vertices;
    if (nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 0, 32, 31, &layout, ram, 0x100000) ||
        nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31, &invalid, ram, 0x100000) ||
        memcmp(ram, before, 0x100000) ||
        !nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31, &layout, ram, 0x100000) ||
        memcmp(ram + 0x6a514, captured + 0x6a514, 24) ||
        memcmp(ram + 0x6a53c, captured + 0x6a53c, 24) ||
        memcmp(ram + 0x6ce38, captured + 0x6ce38, 484 * 12) ||
        memcmp(ram + 0x6ee48, captured + 0x6ee48, 121 * 12) ||
        memcmp(ram + 0x700b4, captured + 0x700b4, 121 * 12)) goto done;
    {
        size_t cell = 0xc8308u + (31u * 64u + 32u) * 8u;
        size_t index = 5u * 11u + 5u;
        uint32_t old_y = longword(ram + 0x6ce38 + index * 48u + 4u);
        uint16_t old_selector = (uint16_t)(((unsigned)ram[0x6ee48 + index * 12u + 10u] << 8) |
            ram[0x6ee48 + index * 12u + 11u]);
        ram[cell + 3] ^= 1u;
        ram[cell] ^= 1u;
        if (!nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31,
                &layout, ram, 0x100000)) goto done;
        {
            uint32_t new_y = longword(ram + 0x6ce38 + index * 48u + 4u);
            uint16_t selector = (uint16_t)(((unsigned)ram[0x6ee48 + index * 12u + 10u] << 8) |
                ram[0x6ee48 + index * 12u + 11u]);
            if ((new_y != old_y + 4096u && new_y != old_y - 4096u) || selector == old_selector)
                goto done;
        }
        ram[cell + 3] ^= 1u;
        ram[cell] ^= 1u;
        memset(ram + 0xc8008, 1, 4);
        {
            Nexus_V1_TitleGridMeshLayout overlap = layout;
            overlap.ceiling_faces = layout.faces;
            if (nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31,
                    &overlap, ram, 0x100000)) goto done;
        }
        if (!nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31,
                &layout, ram, 0x100000) ||
            (((unsigned)ram[0x6a53c + 6] << 8) | ram[0x6a53c + 7]) != 121u ||
            ram[0x71320 + 1] != 0 || ram[0x71320 + 3] != 3 ||
            ram[0x71320 + 5] != 2 || ram[0x71320 + 7] != 1 ||
            longword(ram + 0x7267c + 4) != 0xffff0000u) goto done;
        memset(ram + 0xc8008, 32, 4);
        if (nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31,
                &layout, ram, 0x100000)) goto done;
        memcpy(ram + 0xc8008, captured + 0xc8008, 4);
        if (!nexus_v1_title_scene_publish_grid_meshes(dgn, 147456, 1, 32, 31,
                &layout, ram, 0x100000)) goto done;
    }
    memcpy(ram, before, 0x100000);
    invalid = layout;
    invalid.normals = 0x06067634;
    if (nexus_v1_title_scene_publish_live_graph(dgn, 147456, dm, 555144, 1,
            0x06067634, 0x060d0564, &invalid, ram, 0x100000) ||
        memcmp(ram, before, 0x100000) ||
        !nexus_v1_title_scene_publish_live_graph(dgn, 147456, dm, 555144, 1,
            0x06067634, 0x060d0564, &layout, ram, 0x100000) ||
        memcmp(ram + 0x49b10, captured + 0x49b10, 36) ||
        memcmp(ram + 0x6ce38, captured + 0x6ce38, 484 * 12) ||
        memcmp(ram + 0x6ee48, captured + 0x6ee48, 121 * 12)) {
        goto done;
    }
    for (size_t i = 0; i < 61; ++i)
        if (memcmp(ram + 0x67634 + i * 0x34, captured + 0x67634 + i * 0x34, 36)) goto done;
    {
        size_t payload = (((unsigned)dgn[0x1c] << 8) | dgn[0x1d]) * 2048u;
        size_t bytes = longword(dgn + 0x20);
        uint32_t count = longword(dgn + payload);
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t h = longword(dgn + payload + 4 + i*4u);
            uint32_t f = longword(dgn + payload + h + 16);
            unsigned faces = ((unsigned)dgn[payload + h + 6] << 8) | dgn[payload + h + 7];
            if (memcmp(ram + 0xd0564 + h, captured + 0xd0564 + h, 24) ||
                memcmp(ram + 0xd0564 + f, captured + 0xd0564 + f, faces * 12u)) goto done;
        }
        {
            uint8_t *bad = malloc(bytes), *output = malloc(bytes);
            int rejected;
            if (!bad || !output) { free(output); free(bad); goto done; }
            memcpy(bad, dgn + payload, bytes);
            memset(output, 0x5a, bytes);
            {
                uint32_t h = longword(bad + 4);
                bad[h + 6] = bad[h + 7] = 0xff;
            }
            rejected = !nexus_v1_scene_directory_relocate_materials(bad, bytes,
                0x060d0564, 0x2000, 0x14c, output, bytes);
            for (size_t i = 0; i < bytes; ++i) if (output[i] != 0x5a) rejected = 0;
            free(output); free(bad);
            if (!rejected) goto done;
        }
    }
    ok = 1;
done:
    free(before);
    free(ram);
    return ok;
}

static int verify_boot_terrain(const uint8_t *dm, const uint8_t *level,
                               const uint8_t *captured)
{
    uint8_t *ram = calloc(1, 0x100000), *before = malloc(0x100000);
    uint32_t header = (((uint32_t)level[12] << 8) | level[13]) * 2048u;
    uint32_t grid = header + longword(level + header + 0x14);
    Nexus_V1_ScenePoolLayout pool;
    int ok = 0;
    if (!ram || !before || !nexus_v1_title_initial_boot_program(dm, 555144, ram, 0x100000))
        goto done;
    memcpy(before, ram, 0x100000);
    if (nexus_v1_title_initial_viewport(dm, 555144, ram, 0x100000, 0) ||
        memcmp(ram, before, 0x100000)) goto done;
    ram[0x97450] ^= 1;
    if (nexus_v1_title_initial_viewport(dm, 555144, ram, 0x100000, 1)) goto done;
    ram[0x97450] ^= 1;
    if (!nexus_v1_title_initial_viewport(dm, 555144, ram, 0x100000, 1) ||
        memcmp(ram + 0x645c8, captured + 0x645c8, 16) ||
        ram[0x645fc] != 0xff || ram[0x645ff] != 0 ||
        !nexus_v1_title_initial_dispatch(dm, 555144, ram, 0x100000, 1, 0) ||
        longword(ram + 0x4be28) != 1 || longword(ram + 0x494d4) != 1 ||
        longword(ram + 0x4be2c) != 0) goto done;
    store_longword(ram + 0x95200, 0x25c00000);
    if (!nexus_v1_scene_title_pool_layout_initialize(dm, 555144, ram, 0x100000, 1) ||
        !nexus_v1_scene_pool_layout_from_work_ram(ram, 0x100000, 1, &pool) ||
        memcmp(ram + 0x9520c, captured + 0x9520c, 16)) goto done;
    memcpy(before, ram, 0x100000);
    if (nexus_v1_title_initial_stage_terrain(dm, 555144, level, 147456, ram, 0x100000, 0x06080000) ||
        nexus_v1_title_initial_stage_terrain(dm, 555144, level, 147455, ram, 0x100000, 0x060c8000) ||
        nexus_v1_title_initial_stage_terrain(dm, 555144, level, 147456, ram, 0x100000, 0x060c8001) ||
        memcmp(ram, before, 0x100000) ||
        !nexus_v1_title_initial_stage_terrain(dm, 555144, level, 147456, ram, 0x100000, 0x060c8000))
        goto done;
    if (memcmp(ram + 0xc8000, captured + 0xc8000, 56) ||
        memcmp(ram + 0xc8308, captured + 0xc8308, 32768) ||
        memcmp(ram + 0xd030c, captured + 0xd030c, 128) ||
        memcmp(ram + 0x64dd4, captured + 0x64dd4, 34 * 20) ||
        memcmp(ram + 0xd038c, level + 0x800 + 0x838c, 0x8564 - 0x838c) ||
        longword(ram + 0x6457c) != 0x060c8000 ||
        !nexus_v1_title_initial_pose_setup(dm, 555144, level, 147456, ram, 0x100000,
                                           1, 0x060ff200)) goto done;
    if (!(longword(ram + 0x64568) == longword(captured + 0x64568) &&
        !memcmp(ram + (longword(ram + 0x64568) - 0x06000000u) + 40,
                ram + 0xff200, 4) &&
        nexus_v1_title_scene_initialize(dm, 555144, 0, ram, 0x100000, 1) &&
        nexus_v1_scene_depth_begin(ram, 0x100000, 1) &&
        nexus_v1_scene_bounds_context_initialize(ram, 0x100000, 1) &&
        ram[0x970d0] == captured[0x970d0] && ram[0x970d1] == captured[0x970d1] &&
        longword(ram + 0x970d8) == longword(captured + 0x970d8) &&
        nexus_v1_title_initial_projection_matches_ram(dm, 555144, ram, 0x100000, 1)))
        goto done;
    memset(before, 0, 0x100000);
    if (nexus_v1_title_scene_bootstrap(dm, 555144, level, 147456, 2, before,
            0x100000, 0x060c8000, 0x060ff200) ||
        nexus_v1_title_scene_bootstrap(before, 555144, level, 147456, 0, before,
            0x100000, 0x060c8000, 0x060ff200)) goto done;
    for (size_t i = 0; i < 0x100000; ++i) if (before[i]) goto done;
    if (!nexus_v1_title_scene_bootstrap(dm, 555144, level, 147456, 0, before,
            0x100000, 0x060c8000, 0x060ff200) || memcmp(before, ram, 0x100000))
        goto done;
    /* Entry states zero and one take the same source branch. The
     * dispatcher retains the actual caller-supplied state. */
    store_longword(ram + 0x4be2c, 1);
    memset(before, 0, 0x100000);
    ok = nexus_v1_title_scene_bootstrap(dm, 555144, level, 147456, 1, before,
            0x100000, 0x060c8000, 0x060ff200) && !memcmp(before, ram, 0x100000);
done:
    free(before);
    free(ram);
    return ok;
}

static int verify_loaded_bootstrap(const uint8_t *dm, const uint8_t *dgn,
    const uint8_t *captured)
{
    const Nexus_V1_TitleGridMeshLayout layout = {0x0606a514, 0x0606a53c,
        0x0606ce38, 0x0606ee48, 0x060700b4, 0x06071320, 0x0607267c};
    uint8_t *ram = calloc(1, 0x100000), *vram = calloc(1, 0x80000);
    uint8_t *saved_ram = malloc(0x100000), *saved_vram = malloc(0x80000);
    uint8_t *expected = malloc(0x100000);
    uint32_t head, first, end, allocation;
    size_t offset, bytes;
    int ok = 0;
    if (!ram || !vram || !saved_ram || !saved_vram || !expected ||
        !nexus_v1_scene_pool_initialize_from_work_ram(captured, 0x100000, 1,
            vram, 0x80000, &head)) goto done;
    offset = 0x4be44u + (size_t)(((unsigned)captured[0x49b0a] << 8) | captured[0x49b0b]) * 10u;
    bytes = (size_t)(((unsigned)captured[0x49b0c] << 8) | captured[0x49b0d]) * 10u;
    if (offset > 0x100000u || bytes > 0x100000u - offset) goto done;
    first = (uint32_t)(((unsigned)captured[offset] << 8) | captured[offset + 1]) * 8u;
    end = first + (uint32_t)(((unsigned)captured[offset + 8] << 8) | captured[offset + 9]) * 32u;
    if (end > 0x80000u || (end & 31u) ||
        !nexus_v1_scene_vram_allocate(vram, 0x80000, &head,
            (uint16_t)((0x80000u - end) / 32u), &allocation) || allocation != end) goto done;
    memcpy(ram + 0x49b06, captured + 0x49b06, 2);
    memcpy(ram + 0x49b0a, captured + 0x49b0a, 2);
    memcpy(ram + 0x4be44, captured + 0x4be44,
        (size_t)(((unsigned)captured[0x49b0a] << 8) | captured[0x49b0b]) * 10u);
    memcpy(ram + 0x64588, captured + 0x64588, 64);
    store_longword(ram + 0x95248, head);
    memcpy(saved_ram, ram, 0x100000);
    memcpy(saved_vram, vram, 0x80000);
    {
        Nexus_V1_TitleGridMeshLayout invalid = layout;
        invalid.faces = invalid.vertices;
        if (nexus_v1_title_scene_bootstrap_loaded(dm, 555144, dgn, 147456, 0,
                ram, 0x100000, vram, 0x80000, 0x060c8000, 0x060ff200,
                0x06067634, 0x060d0564, &invalid) ||
            memcmp(ram, saved_ram, 0x100000) || memcmp(vram, saved_vram, 0x80000)) goto done;
    }
    /* The captured graph uses a different live position from the initial
     * pose. Compare the composed result with the independently run stages. */
    if (!nexus_v1_title_scene_bootstrap(dm, 555144, dgn, 147456, 0,
            ram, 0x100000, 0x060c8000, 0x060ff200)) goto done;
    memcpy(ram + 0x49b06, saved_ram + 0x49b06, 2);
    memcpy(ram + 0x49b0a, saved_ram + 0x49b0a, 2);
    memcpy(ram + 0x95248, saved_ram + 0x95248, 4);
    memcpy(ram + 0x4be44, saved_ram + 0x4be44,
        (size_t)(((unsigned)captured[0x49b0a] << 8) | captured[0x49b0b]) * 10u);
    memcpy(ram + 0x64588, saved_ram + 0x64588, 64);
    memcpy(expected, ram, 0x100000);
    {
        Nexus_V1_TitleGridMeshLayout overlapping = layout;
        overlapping.normals = 0x060d038c;
        if (nexus_v1_title_scene_publish_live_graph(dgn, 147456, dm, 555144, 1,
                0x060d030c, 0x060d0564, &layout, ram, 0x100000) ||
            nexus_v1_title_scene_publish_live_graph(dgn, 147456, dm, 555144, 1,
                0x06067634, 0x060d030c, &layout, ram, 0x100000) ||
            nexus_v1_title_scene_publish_live_graph(dgn, 147456, dm, 555144, 1,
                0x06067634, 0x060d0564, &overlapping, ram, 0x100000) ||
            memcmp(expected, ram, 0x100000)) goto done;
    }
    if (!nexus_v1_scene_load_work_ram(dgn, 147456, 1, ram, 0x100000, vram, 0x80000) ||
        !nexus_v1_title_scene_publish_live_graph(dgn, 147456, dm, 555144, 1,
            0x06067634, 0x060d0564, &layout, ram, 0x100000)) goto done;
    memcpy(expected, ram, 0x100000);
    memcpy(saved_vram, vram, 0x80000);
    /* Restore only the initial inputs before running the composed path. */
    memcpy(ram, saved_ram, 0x100000);
    memset(vram, 0, 0x80000);
    {
        uint32_t initial_head;
        if (!nexus_v1_scene_pool_initialize_from_work_ram(captured, 0x100000, 1,
                vram, 0x80000, &initial_head) ||
            !nexus_v1_scene_vram_allocate(vram, 0x80000, &initial_head,
                (uint16_t)((0x80000u - end) / 32u), &allocation) || initial_head != head) goto done;
    }
    if (!nexus_v1_title_scene_bootstrap_loaded(dm, 555144, dgn, 147456, 0,
            ram, 0x100000, vram, 0x80000, 0x060c8000, 0x060ff200,
            0x06067634, 0x060d0564, &layout) ||
        memcmp(ram, expected, 0x100000) || memcmp(vram, saved_vram, 0x80000) ||
        memcmp(ram + offset, captured + offset, bytes) ||
        memcmp(ram + 0x49b08, captured + 0x49b08, 6)) goto done;
    ok = 1;
done:
    free(expected);
    free(saved_vram);
    free(saved_ram);
    free(vram);
    free(ram);
    return ok;
}

/* Resolve an SH-2 MOV.L @(disp,PC) instruction in the retail binary. */
static uint32_t literal(const uint8_t *dm, size_t offset)
{
    if ((dm[offset] >> 4) != 0xd) return 0;
    size_t addr = ((offset + 4) & ~(size_t)3) + dm[offset+1] * 4u;
    return addr + 4 <= 555144 ? longword(dm + addr) : 0;
}

static int verify_state2(const uint8_t *dm, const uint8_t *ram)
{
    static const struct {
        uint32_t state, timer, ticks, counter, mask;
        uint16_t word;
        size_t count;
        Nexus_V1_TitleState2Call calls[5];
    } cases[] = {
        {1, 9, 2, 1, 1, 4, 0, {0}},
        {2, 9, 2, 1, 1, 4, 0, {0}},
        {2, 0, 1, 1, 1, 4, 1, {NEXUS_V1_TITLE_STATE2_FADE}},
        {2, 0, 1, 1, 1, 2, 3, {NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES,
            NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL}},
        {2, 0, 1, 2, 1, 2, 5, {NEXUS_V1_TITLE_STATE2_FADE,
            NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES, NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL,
            NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, NEXUS_V1_TITLE_STATE2_MAP_UPLOAD}},
        {2, 0, 1, 0, 0, 0x7fff, 5, {NEXUS_V1_TITLE_STATE2_FADE,
            NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES, NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL,
            NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, NEXUS_V1_TITLE_STATE2_MAP_UPLOAD}},
        {2, 0, 1, 0, 0, 0xffff, 5, {NEXUS_V1_TITLE_STATE2_FADE,
            NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES, NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL,
            NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, NEXUS_V1_TITLE_STATE2_MAP_UPLOAD}},
        {2, 0x80000000U, 1, 0, 0, 0xffff, 0, {0}}
    };
    uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
    Nexus_V1_TitleState2Plan plan, saved;
    int ok = 0;
    if (!owned || !expected) goto done;
    for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
        memcpy(owned, ram, 0x100000);
        store_longword(owned + 0x82d18, cases[i].state);
        store_longword(owned + 0x82d64, cases[i].timer);
        store_longword(owned + 0x82d28, cases[i].counter);
        owned[0x82d2e] = (uint8_t)(cases[i].word >> 8);
        owned[0x82d2f] = (uint8_t)cases[i].word;
        memcpy(expected, owned, 0x100000);
        memset(&plan, 0x5a, sizeof(plan));
        memcpy(&saved, &plan, sizeof(plan));
        if (nexus_v1_title_state2_step(dm,555143,owned,0x100000,1,
                cases[i].ticks,cases[i].mask,&plan) ||
            memcmp(&plan,&saved,sizeof(plan)) || memcmp(owned,expected,0x100000))
            goto done;
        if (cases[i].state == 2) {
            uint32_t remaining = cases[i].timer - cases[i].ticks;
            store_longword(expected + 0x82d64, remaining);
            if (!remaining || remaining > INT32_MAX) {
                if (cases[i].counter & cases[i].mask) {
                    store_longword(expected + 0x82d64, 30);
                    if (cases[i].word == 4) store_longword(expected + 0x82d18, 3);
                    else store_longword(expected + 0x82d28, cases[i].counter ^ cases[i].mask);
                } else {
                    uint16_t word = (uint16_t)(cases[i].word + 1U);
                    expected[0x82d2e] = (uint8_t)(word >> 8);
                    expected[0x82d2f] = (uint8_t)word;
                    store_longword(expected + 0x82d64, 10);
                    store_longword(expected + 0x82d28, cases[i].counter ^ cases[i].mask);
                }
            }
        }
        if (!nexus_v1_title_state2_step(dm,555144,owned,0x100000,1,
                cases[i].ticks,cases[i].mask,&plan) ||
            memcmp(owned,expected,0x100000) || plan.count != cases[i].count ||
            plan.processed != (cases[i].state == 2)) goto done;
        for (size_t j = 0; j < plan.count; ++j)
            if (plan.events[j].call != cases[i].calls[j]) goto done;
        if (plan.count == 1 && (plan.events[0].r4 != 4 || plan.events[0].r5 != 8))
            goto done;
        if (plan.count == 5 && (plan.events[0].r4 != 3 || plan.events[0].r5 != 32 ||
            plan.events[2].r4 != 0 || plan.events[3].r4 != 1 ||
            plan.events[4].r4 != ((uint16_t)(cases[i].word + 1U) < 0x8000U ?
                (uint16_t)(cases[i].word + 1U) :
                ((uint32_t)(uint16_t)(cases[i].word + 1U) | 0xffff0000U)))) goto done;
    }
    ok = 1;
done:
    free(owned); free(expected);
    return ok;
}

static int verify_state2_apply(const uint8_t *dm, const uint8_t *ram)
{
    uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
    Nexus_V1_TitleState2Result result, saved;
    Nexus_V1_TitleState2Plan plan;
    int ok = 0;
    if (!owned || !expected) goto done;
    for (unsigned i = 0; i < 4; ++i) {
        memcpy(owned,ram,0x100000);
        owned[0x96148] = owned[0x96149] = 0;
        store_longword(owned + 0x4b94c,4);
        store_longword(owned + 0x4b950,4);
        store_longword(owned + 0x82d18,2);
        store_longword(owned + 0x82d64,i == 0 ? 9 : 0);
        store_longword(owned + 0x82d28,i == 3 ? 0 : 1);
        owned[0x82d2e] = i == 2 ? 0 : 0x7f;
        owned[0x82d2f] = i == 2 ? 4 : 0xff;
        memcpy(expected,owned,0x100000);
        memset(&result,0x5a,sizeof(result));
        memcpy(&saved,&result,sizeof(saved));
        if (nexus_v1_title_state2_apply(dm,555143,owned,0x100000,1,1,1,&result) ||
            memcmp(&result,&saved,sizeof(result)) || memcmp(owned,expected,0x100000)) goto done;
        if (!nexus_v1_title_state2_step(dm,555144,expected,0x100000,1,1,1,&plan)) goto done;
        for (size_t j = 0; j < plan.count; ++j) {
            Nexus_V1_TitleState2Event e = plan.events[j];
            if (e.call == NEXUS_V1_TITLE_STATE2_FADE) {
                if (!nexus_v1_title_state2_fade(dm,555144,expected,0x100000,1,e.r4,e.r5)) goto done;
            } else if (e.call == NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES ||
                       e.call == NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES) {
                if (!nexus_v1_title_state2_sprite_priorities(dm,555144,expected,0x100000,1,e.call)) goto done;
            } else if (e.call == NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL ||
                       e.call == NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL) {
                if (!nexus_v1_title_state2_normal_display(dm,555144,expected,0x100000,1,e.call,e.r4)) goto done;
            } else if (e.call != NEXUS_V1_TITLE_STATE2_MAP_UPLOAD) goto done;
        }
        if (!nexus_v1_title_state2_apply(dm,555144,owned,0x100000,1,1,1,&result) ||
            memcmp(owned,expected,0x100000) || result.processed != 1 ||
            result.map_pending != (i == 3) ||
            (i == 3 && result.map_index != -32768)) goto done;
    }
    /* Reject an unsupported second layer after the earlier fade and clear. */
    memcpy(expected,owned,0x100000);
    store_longword(owned + 0x82d18,2);
    store_longword(owned + 0x82d64,0);
    store_longword(owned + 0x82d28,0);
    owned[0x80b45] ^= 0x80;
    memcpy(expected,owned,0x100000);
    memcpy(&saved,&result,sizeof(saved));
    if (nexus_v1_title_state2_apply(dm,555144,owned,0x100000,1,1,1,&result) ||
        memcmp(&result,&saved,sizeof(result)) || memcmp(owned,expected,0x100000)) goto done;
    ok = 1;
done:
    free(owned); free(expected);
    return ok;
}

int main(int argc, char **argv)
{
    FILE *f;
    uint8_t *dm, *ram;
    uint16_t root_word;
    uint64_t hash = UINT64_C(1469598103934665603);
    Nexus_V1_TitleSceneInitialConstants result, saved;
    Nexus_V1_TitleInitialProjection projection, previous, static_projection;
    Nexus_V1_TitleInitialPosePointers pointers, saved_pointers;
    const char *dm_path = argc == 3 ? argv[1] : getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    const char *ram_path = argc == 3 ? argv[2] : getenv("FIRESTAFF_NEXUS_TITLE_WORK_RAM");
    if (!dm_path || !ram_path) return 77;
    if (!(f = fopen(dm_path,"rb"))) return 2;
    dm = malloc(555144);
    if (!dm || fread(dm,1,555144,f) != 555144 || fgetc(f) != EOF) return 3;
    fclose(f);
    if (literal(dm,0x0fb8) != 0x06097450 ||
        literal(dm,0x7a2b2) != 0x06097440 ||
        literal(dm,0x7f2d8) != 0x00080000 ||
        !nexus_v1_title_scene_initial_constants(dm,555144,&result)) return 4;
    if (result.bounds.left != -160 || result.bounds.right != 160 ||
        result.bounds.top != -112 || result.bounds.bottom != 112 ||
        result.light_vector[0] || result.light_vector[1] ||
        result.light_vector[2] != -65536 || result.depth_bias != 0x80000) return 5;
    f = fopen(ram_path,"rb");
    ram = malloc(0x100000);
    if (!f || !ram || fread(ram,1,0x100000,f) != 0x100000 || fgetc(f) != EOF) return 9;
    fclose(f);
    for (size_t i = 0; i < 0x100000; ++i) {
        hash ^= ram[i]; hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x351444e068527d47)) return 10;
    {
        int16_t camera_word;
        /* The pinned Ymir title snapshot points to the pose at 060746E8. */
        if (longword(ram + 0x64564) != 0x060746e8U ||
            !nexus_v1_title_zoom_camera_word_from_work_ram(ram, 0x100000, &camera_word) ||
            camera_word != 31) return 93;
    }
    if (!verify_boot_program(dm, ram)) return 111;
    if (!verify_title_light(dm, ram)) return 113;
    if (!verify_title_pool(dm, ram)) return 113;
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        static const uint8_t seed[8] = {0xab,0xcd,0xef,0x12,0x34,0x56,0x78,0x9a};
        static const uint8_t reset[8] = {0xa1,0xc2,0xe3,0x10,0x35,0x54,0x77,0x96};
        static const uint8_t clear[8] = {0xa0,0xc0,0xe0,0x10,0x30,0x50,0x70,0x90};
        if (!owned || !expected) return 91;
        for (unsigned i = 0; i < 2; ++i) {
            Nexus_V1_TitleState2Call call = i ? NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES :
                NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES;
            memcpy(owned,ram,0x100000);
            memcpy(owned + 0x96174,seed,8);
            owned[0x961a4] = 1;
            memcpy(expected,owned,0x100000);
            if (nexus_v1_title_state2_sprite_priorities(dm,555144,owned,0x100000,1,
                    NEXUS_V1_TITLE_STATE2_FADE) ||
                nexus_v1_title_state2_sprite_priorities(dm,555143,owned,0x100000,1,call) ||
                memcmp(owned,expected,0x100000)) return 92;
            memcpy(expected + 0x96174,i ? clear : reset,8);
            expected[0x961a4] = 0x41;
            if (!nexus_v1_title_state2_sprite_priorities(dm,555144,owned,0x100000,1,call) ||
                memcmp(owned,expected,0x100000)) return 93;
        }
        free(owned); free(expected);
    }
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 94;
        for (unsigned layer = 0; layer < 2; ++layer) {
            for (unsigned format = 0; format < (layer ? 2U : 1U); ++format) {
                for (unsigned enabled = 0; enabled < 2; ++enabled) {
                    Nexus_V1_TitleState2Call call = enabled ? NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL :
                        NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL;
                    size_t cfg = 0x80af8 + layer * 0x4c;
                    memcpy(owned,ram,0x100000);
                    if (layer) owned[cfg + 5] = (uint8_t)format;
                    owned[cfg] = (uint8_t)!enabled;
                    memset(owned + 0x95286,0x5a,128);
                    owned[0x96148] = owned[0x96149] = 0;
                    owned[0x9617d - layer] = 0x55;
                    owned[0x961a4] = 1;
                    store_longword(owned + 0x4b94c + layer*4,4);
                    memcpy(expected,owned,0x100000);
                    if (nexus_v1_title_state2_normal_display(dm,555144,owned,0x100000,1,
                            call,3) || memcmp(owned,expected,0x100000)) return 95;
                    expected[cfg] = (uint8_t)enabled;
                    if (enabled) expected[0x95299] |= (uint8_t)(1U << layer);
                    else expected[0x95299] &= (uint8_t)~(1U << layer);
                    expected[0x952a1 - layer] = layer ? (uint8_t)(0x40 | (format << 4)) : 0x13;
                    memset(expected + 0x952a8 + layer*2,0,2);
                    expected[0x952b3] = layer ? 0x52 : 0x58;
                    expected[0x952b5] = layer ? 0x0a : 0x50;
                    memset(expected + 0x952b8 + layer*4,layer ? 0x17 : 0,4);
                    expected[0x9617d - layer] = enabled ? 4 : 0;
                    expected[0x961a4] |= 0x20;
                    if (!layer && !expected[0x97404] && !expected[0x97405])
                        expected[0x97405] = 1;
                    if (!nexus_v1_title_state2_normal_display(dm,555144,owned,0x100000,1,
                            call,layer) || memcmp(owned,expected,0x100000)) {
                        for (size_t j = 0; j < 0x100000; ++j)
                            if (owned[j] != expected[j]) {
                                fprintf(stderr, "normal layer %u enabled %u offset %zx got %02x expected %02x\n",
                                    layer, enabled, j, owned[j], expected[j]);
                                break;
                            }
                        return 96;
                    }
                    owned[cfg + 1] ^= 0x80;
                    memcpy(expected,owned,0x100000);
                    if (nexus_v1_title_state2_normal_display(dm,555144,owned,0x100000,1,
                            call,layer) || memcmp(owned,expected,0x100000)) return 97;
                    if (layer) {
                        owned[cfg + 1] ^= 0x80;
                        owned[cfg + 5] = 2;
                        memcpy(expected, owned, 0x100000);
                        if (nexus_v1_title_state2_normal_display(dm,555144,owned,0x100000,1,
                                call,layer) || memcmp(owned,expected,0x100000)) return 216;
                    }
                }
            }
        }
        free(owned); free(expected);
    }
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        static const uint8_t descriptors[3][8] = {
            {0,0xe0,0,0,0xff,0xe0,0,3}, {0,7,0,0xff,0,8,0,4},
            {0xff,2,0,0,0,2,0,1}
        };
        if (!owned || !expected) return 98;
        for (unsigned i = 0; i < 3; ++i) {
            unsigned mode = i == 2 ? 1 : i ? 4 : 3;
            unsigned duration = i == 2 ? 2 : i ? 8 : 32;
            memcpy(owned,ram,0x100000);
            memset(owned + 0x80af0,0x5a,8);
            memset(owned + 0x96192,0xab,16);
            owned[0x961a4] = 0x81;
            memcpy(expected,owned,0x100000);
            if (nexus_v1_title_state2_fade(dm,555144,owned,0x100000,1,mode,0) ||
                nexus_v1_title_state2_fade(dm,555143,owned,0x100000,1,mode,duration) ||
                memcmp(owned,expected,0x100000)) return 99;
            memcpy(expected + 0x80af0,descriptors[i],8);
            expected[0x96193] |= 0x47;
            expected[0x96195] &= 0xf8;
            for (unsigned j = 0; j < 3; ++j) {
                expected[0x96196 + j*2] = i == 2 ? 0xff : 0;
                expected[0x96197 + j*2] = i == 2 ? 1 : i ? 0 : 0xff;
            }
            expected[0x961a4] |= 4;
            if (!nexus_v1_title_state2_fade(dm,555144,owned,0x100000,1,mode,duration) ||
                memcmp(owned,expected,0x100000)) return 100;
        }
        free(owned); free(expected);
    }
    {
        static const unsigned cases[10][5] = {
            {3,224,0,0xffe0,192}, {3,32,0,0xffe0,0},
            {4,7,255,8,15}, {4,247,255,8,255},
            {1,0xff02,0,2,0xff04}, {1,0xfffe,0,2,0},
            {1,0xff04,0,4,0xff08}, {1,0xfffc,0,4,0},
            {2,0xfff9,0xff01,0xfff8,0xfff1}, {2,0xff09,0xff01,0xfff8,0xff01}
        };
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 101;
        for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            unsigned mode = cases[i][0], next = cases[i][4];
            memcpy(owned,ram,0x100000);
            store_longword(owned + 0x80c6c,0);
            store_longword(owned + 0x80c5c,0);
            for (unsigned j = 0; j < 4; ++j) {
                unsigned v = cases[i][j == 3 ? 0 : j + 1];
                owned[0x80af0 + j*2] = (uint8_t)(v >> 8);
                owned[0x80af1 + j*2] = (uint8_t)v;
            }
            memset(owned + 0x96192,0xab,16);
            owned[0x961a4] = 0x81;
            memcpy(expected,owned,0x100000);
            if (nexus_v1_title_fade_advance(dm,555143,owned,0x100000,1) ||
                memcmp(owned,expected,0x100000)) return 102;
            expected[0x80af0] = (uint8_t)(next >> 8);
            expected[0x80af1] = (uint8_t)next;
            if (next == cases[i][2]) expected[0x80af6] = expected[0x80af7] = 0;
            expected[0x96193] |= 0x47;
            expected[0x96195] &= 0xf8;
            for (unsigned j = 0; j < 3; ++j) {
                expected[0x96196 + j*2] = (uint8_t)(next >> 8);
                expected[0x96197 + j*2] = (uint8_t)next;
            }
            expected[0x961a4] |= 4;
            if (!nexus_v1_title_fade_advance(dm,555144,owned,0x100000,1) ||
                memcmp(owned,expected,0x100000)) return 103;
            owned[0x80af5] ^= 1;
            memcpy(expected,owned,0x100000);
            if (nexus_v1_title_fade_advance(dm,555144,owned,0x100000,1) ||
                memcmp(owned,expected,0x100000)) return 104;
        }
        free(owned); free(expected);
    }
    if (!verify_state2(dm, ram)) return 90;
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 120;
        for (unsigned dirty = 0; dirty < 4; ++dirty) {
            memcpy(owned, ram, 0x100000);
            memset(owned + 0x952e8, 0x5a, 16);
            owned[0x95311] = 0xa5;
            owned[0x97404] = 0;
            owned[0x97405] = (uint8_t)dirty;
            memcpy(expected, owned, 0x100000);
            if (nexus_v1_title_state3_nbg0_zoom(dm,555143,owned,0x100000,1) ||
                nexus_v1_title_state3_nbg0_zoom(dm,555144,owned,0x100000,0) ||
                memcmp(owned,expected,0x100000)) return 121;
            store_longword(expected + 0x952f0,0x10000);
            store_longword(expected + 0x952f4,0x10000);
            expected[0x95311] &= 0xfe;
            store_longword(expected + 0x97400,4);
            if (dirty <= 1) expected[0x97405] = 1;
            if (!nexus_v1_title_state3_nbg0_zoom(dm,555144,owned,0x100000,1) ||
                memcmp(owned,expected,0x100000)) return 122;
            memcpy(expected, owned, 0x100000);
            memset(expected + 0x952e8, 0, 8);
            if (nexus_v1_title_state3_nbg0_scroll_reset(dm,555143,owned,0x100000,1) ||
                !nexus_v1_title_state3_nbg0_scroll_reset(dm,555144,owned,0x100000,1) ||
                memcmp(owned,expected,0x100000)) return 123;
        }
        free(owned); free(expected);
    }
    {
        uint8_t *map = malloc(NEXUS_V1_TITLE_NBG1_MAP_BYTES);
        uint8_t *owned = malloc(0x100000);
        if (!map || !owned) return 124;
        memcpy(owned, ram, 0x100000);
        memset(map, 0x5a, NEXUS_V1_TITLE_NBG1_MAP_BYTES);
        if (nexus_v1_title_state3_nbg1_map(dm,555143,owned,0x100000,1,map,
                NEXUS_V1_TITLE_NBG1_MAP_BYTES) ||
            nexus_v1_title_state3_nbg1_map(dm,555144,owned,0x100000,1,map,
                NEXUS_V1_TITLE_NBG1_MAP_BYTES - 1)) return 125;
        owned[0x4b918] ^= 1;
        if (nexus_v1_title_state3_nbg1_map(dm,555144,owned,0x100000,1,map,
                NEXUS_V1_TITLE_NBG1_MAP_BYTES)) return 126;
        for (size_t j = 0; j < NEXUS_V1_TITLE_NBG1_MAP_BYTES; ++j)
            if (map[j] != 0x5a) return 127;
        owned[0x4b918] ^= 1;
        if (!nexus_v1_title_state3_nbg1_map(dm,555144,owned,0x100000,1,map,
                NEXUS_V1_TITLE_NBG1_MAP_BYTES)) return 128;
        for (size_t j = 0; j < NEXUS_V1_TITLE_NBG1_MAP_BYTES; j += 4)
            if (longword(map + j) != 0x1000U) return 129;
        free(owned); free(map);
    }
    {
        uint8_t *vram = malloc(0x80000), *expected = malloc(0x80000);
        static const size_t base[] = {0x3f000, 0x5c000, 0x60000};
        static const size_t clear[] = {0, 0x20000, 0x64000};
        static const uint32_t value[] = {0, 0x1000, 0x3200};
        if (!vram || !expected) return 131;
        memset(vram, 0x5a, 0x80000);
        memcpy(expected, vram, 0x80000);
        if (nexus_v1_title_normal_map_initialize(dm,555144,ram,0x100000,1,3,vram,0x80000) ||
            nexus_v1_title_normal_map_initialize(dm,555144,ram,0x100000,0,1,vram,0x80000) ||
            memcmp(vram,expected,0x80000)) return 132;
        for (unsigned layer = 0; layer < 3; ++layer) {
            memset(vram, 0x5a, 0x80000);
            memset(expected, 0x5a, 0x80000);
            memset(expected + clear[layer], 0, layer ? 64 : 256);
            for (size_t j = 0; j < (layer ? 0x4000U : 0x1000U); j += 4)
                store_longword(expected + base[layer] + j, value[layer]);
            if (!nexus_v1_title_normal_map_initialize(dm,555144,ram,0x100000,1,layer,vram,0x80000) ||
                memcmp(vram,expected,0x80000)) return 133;
        }
        memset(vram, 0x5a, 0x80000);
        memcpy(expected, vram, 0x80000);
        if (nexus_v1_title_maps_initialize(dm,555144,ram,0x100000,0,vram,0x80000) ||
            memcmp(vram,expected,0x80000)) return 134;
        {
            uint8_t *invalid = malloc(0x100000);
            static const size_t config_offsets[] = {0x4b904, 0x4b914, 0x4b940};
            if (!invalid) return 137;
            for (unsigned layer = 0; layer < 3; ++layer) {
                for (unsigned field = 0; field < 3; ++field) {
                    memcpy(invalid, ram, 0x100000);
                    invalid[config_offsets[field] + 4U * layer] ^= 1U;
                    if (nexus_v1_title_maps_initialize(dm,555144,invalid,0x100000,1,vram,0x80000) ||
                        memcmp(vram,expected,0x80000)) return 138;
                }
            }
            free(invalid);
        }
        for (unsigned layer = 0; layer < 3; ++layer)
            if (!nexus_v1_title_normal_map_initialize(dm,555144,ram,0x100000,1,layer,
                    expected,0x80000)) return 135;
        memset(expected + 0x7e000, 0, 32);
        for (size_t j = 0; j < 0x1000; j += 2) {
            expected[0x7c000 + j] = 0x0f;
            expected[0x7c001 + j] = 0;
        }
        if (!nexus_v1_title_maps_initialize(dm,555144,ram,0x100000,1,vram,0x80000) ||
            memcmp(vram,expected,0x80000)) return 136;
        free(expected); free(vram);
    }
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 130;
        for (unsigned seed = 0; seed < 3; ++seed) {
            unsigned value = seed == 0 ? 0 : seed == 1 ? 0xffff : 0x5aa5;
            memcpy(owned, ram, 0x100000);
            owned[0x96170] = owned[0x96182] = (uint8_t)(value >> 8);
            owned[0x96171] = owned[0x96183] = (uint8_t)value;
            memcpy(expected, owned, 0x100000);
            if (nexus_v1_title_state3_color_control(dm,555143,owned,0x100000,1) ||
                memcmp(owned, expected, 0x100000)) return 131;
            value = (value & ~0x0340U) | 0x0041U;
            expected[0x96170] = (uint8_t)(value >> 8);
            expected[0x96171] = (uint8_t)value;
            expected[0x96183] = 0;
            expected[0x9618b] = 0;
            expected[0x961a4] |= 0x98;
            if (!nexus_v1_title_state3_color_control(dm,555144,owned,0x100000,1) ||
                memcmp(owned, expected, 0x100000)) return 132;
        }
        free(owned); free(expected);
    }
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 133;
        memcpy(owned, ram, 0x100000);
        for (size_t j = 0; j < 64; ++j) {
            memset(owned + 0x79b50 + 8*j, 0x85, 8);
            if (j % 2) owned[0x79b50 + 8*j] = 0x42;
        }
        memcpy(expected, owned, 0x100000);
        if (nexus_v1_title_state3_sound_stop(dm,555143,owned,0x100000,1) ||
            memcmp(owned, expected, 0x100000)) return 134;
        for (size_t j = 0; j < 64; j += 2) expected[0x79b50 + 8*j] = 0;
        if (!nexus_v1_title_state3_sound_stop(dm,555144,owned,0x100000,1) ||
            memcmp(owned, expected, 0x100000)) return 135;
        free(owned); free(expected);
    }
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 136;
        memcpy(owned, ram, 0x100000);
        memset(owned + 0x82694, 0, 48);
        owned[0x82694] = 1;
        owned[0x82697] = 1;
        store_longword(owned + 0x82698, 0x06098000);
        store_longword(owned + 0x8269c, 0x06098100);
        for (size_t j = 0; j < 8; ++j) owned[0x98000+j] = (uint8_t)j;
        memcpy(expected, owned, 0x100000);
        owned[0x82698] = 0;
        memcpy(expected, owned, 0x100000);
        if (nexus_v1_title_sprite_tick(dm,555144,owned,0x100000,1) ||
            memcmp(owned, expected, 0x100000)) return 137;
        store_longword(owned + 0x82698, 0x06098000);
        memcpy(expected, owned, 0x100000);
        memcpy(expected + 0x98100, expected + 0x98000, 8);
        store_longword(expected + 0x82698, 0x06098008);
        expected[0x82697] = 3;
        expected[0x82695] = 4;
        if (!nexus_v1_title_sprite_tick(dm,555144,owned,0x100000,1) ||
            memcmp(owned, expected, 0x100000)) return 138;
        free(owned); free(expected);
    }
    if (!verify_state2_apply(dm, ram)) return 105;
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        Nexus_V1_TitleState3Plan plan, saved;
        static const uint32_t ids[3] = {1,2,3}, xs[3] = {80,8,32}, ys[3] = {123,104,192};
        if (!owned || !expected) return 111;
        memcpy(owned,ram,0x100000);
        store_longword(owned + 0x82d18,3);
        owned[0x80af6] = 0; owned[0x80af7] = 4;
        store_longword(owned + 0x82d24,42);
        memcpy(expected,owned,0x100000);
        memset(&plan,0x5a,sizeof(plan));
        memcpy(&saved,&plan,sizeof(plan));
        if (nexus_v1_title_state3_step(dm,555143,owned,0x100000,1,&plan) ||
            memcmp(&plan,&saved,sizeof(plan)) || memcmp(owned,expected,0x100000)) return 112;
        if (!nexus_v1_title_state3_step(dm,555144,owned,0x100000,1,&plan) ||
            !plan.processed || plan.count || memcmp(owned,expected,0x100000)) return 113;
        owned[0x80af7] = expected[0x80af7] = 0;
        store_longword(expected + 0x82d18,12);
        store_longword(expected + 0x82d24,0);
        if (!nexus_v1_title_state3_step(dm,555144,owned,0x100000,1,&plan) ||
            !plan.processed || plan.count != 13 || memcmp(owned,expected,0x100000)) return 114;
        for (unsigned i = 0; i < 3; ++i)
            if (plan.events[i].call != 0x5449544cU || plan.events[i].r4 != ids[i] ||
                plan.events[i].r5 != xs[i] || plan.events[i].r6 != ys[i]) return 115;
        if (plan.events[12].call != 0x06038d60U || plan.events[12].r4 != 3 ||
            plan.events[12].r5 != 4) return 116;
        if (!nexus_v1_title_state2_fade(dm,555144,owned,0x100000,1,3,4) ||
            owned[0x80af1] != 252 || owned[0x80af5] != 0xfc) return 117;
        store_longword(owned + 0x80c6c,0);
        store_longword(owned + 0x80c5c,0);
        if (!nexus_v1_title_fade_advance(dm,555144,owned,0x100000,1) ||
            owned[0x80af1] != 248) return 118;
        free(owned); free(expected);
    }

    {
        static const int slots[] = {0, 7, 63, -1};
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 128;
        for (size_t i = 0; i < sizeof(slots)/sizeof(slots[0]); ++i) {
            int slot = -2;
            memcpy(owned,ram,0x100000);
            for (unsigned j = 0; j < 64; ++j) {
                store_longword(owned + 0x792ec + j*8,0x11112222U);
                store_longword(owned + 0x792f0 + j*8,0x11112222U);
            }
            if (slots[i] >= 0) {
                owned[0x792ec + slots[i]*8] = 0xff;
                owned[0x792ed + slots[i]*8] = 0xff;
            }
            memcpy(expected,owned,0x100000);
            if (nexus_v1_title_state3_sound(dm,555143,owned,0x100000,1,&slot) ||
                slot != -2 || memcmp(owned,expected,0x100000)) return 129;
            store_longword(expected + 0x82d3c,32);
            store_longword(expected + 0x82d40,31);
            store_longword(expected + 0x82d44,UINT32_MAX);
            store_longword(expected + 0x82d48,UINT32_MAX);
            store_longword(expected + 0x82d4c,0);
            store_longword(expected + 0x82d50,0);
            if (slots[i] >= 0) {
                static const uint8_t message[8] = {0,0,3,0x33,32,31,0xff,0xff};
                memcpy(expected + 0x792ec + slots[i]*8,message,8);
            }
            if (!nexus_v1_title_state3_sound(dm,555144,owned,0x100000,1,&slot) ||
                slot != slots[i] || memcmp(owned,expected,0x100000)) return 130;
        }
        free(owned); free(expected);
    }
    {
        static const struct {
            uint32_t state, timer, ticks, timeout;
        } cases[] = {{4,0,1,0},{4,1799,1,0},{4,1800,1,8},
                     {4,UINT32_MAX,1,0},{4,0x80000000U,0,0},{12,1800,1,0}};
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 125;
        for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
            int processed = -1;
            memcpy(owned,ram,0x100000);
            store_longword(owned + 0x82d18,cases[i].state);
            store_longword(owned + 0x82d24,cases[i].timer);
            store_longword(owned + 0x64634,0);
            memcpy(expected,owned,0x100000);
            if (nexus_v1_title_state4_step(dm,555143,owned,0x100000,1,
                cases[i].ticks,&processed) || processed != -1 ||
                memcmp(owned,expected,0x100000)) return 126;
            if (cases[i].state == 4) {
                store_longword(expected + 0x82d24,cases[i].timer + cases[i].ticks);
                store_longword(expected + 0x64634,cases[i].timeout);
            }
            if (!nexus_v1_title_state4_step(dm,555144,owned,0x100000,1,
                cases[i].ticks,&processed) || processed != (cases[i].state == 4) ||
                memcmp(owned,expected,0x100000)) return 127;
        }
        free(owned); free(expected);
    }
    {
        static const struct {
            uint32_t timer, ticks, pending;
            uint16_t buttons;
            int probe;
            size_t count;
            uint32_t state, timeout;
        } cases[] = {
            {0,1,0,0,0,0,12,0}, {1799,1,0,0x800,0,3,4,0},
            {0,1,0,0x800,1,4,4,0}, {0,1,1,0x800,1,2,4,0},
            {1800,1,0,0x800,1,0,12,8}, {UINT32_MAX,1,0,0,0,0,12,0},
            {0x80000000U,0,0,0x800,0,3,4,0}
        };
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        Nexus_V1_TitleState12Plan plan, saved;
        if (!owned || !expected) return 119;
        for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
            memcpy(owned,ram,0x100000);
            store_longword(owned + 0x82d18,12);
            store_longword(owned + 0x82d24,cases[i].timer);
            store_longword(owned + 0x82d54,cases[i].pending);
            store_longword(owned + 0x64634,0);
            memcpy(expected,owned,0x100000);
            memset(&plan,0x5a,sizeof(plan)); memcpy(&saved,&plan,sizeof(plan));
            if (nexus_v1_title_state12_step(dm,555143,owned,0x100000,1,
                cases[i].ticks,cases[i].buttons,cases[i].probe,&plan) ||
                memcmp(&plan,&saved,sizeof(plan)) || memcmp(owned,expected,0x100000)) return 120;
            store_longword(expected + 0x82d24,cases[i].timer + cases[i].ticks);
            store_longword(expected + 0x82d18,cases[i].state);
            store_longword(expected + 0x64634,cases[i].timeout);
            if (!nexus_v1_title_state12_step(dm,555144,owned,0x100000,1,
                cases[i].ticks,cases[i].buttons,cases[i].probe,&plan) ||
                !plan.processed || plan.count != cases[i].count ||
                memcmp(owned,expected,0x100000)) return 121;
            if (plan.count) {
                size_t n = 0;
                if (!cases[i].pending) {
                    if (plan.events[n++].call != 0x0601ec24U) return 122;
                    if (cases[i].probe && plan.events[n++].call != 0x0601ebceU) return 123;
                }
                if (plan.events[n].call != 0x06024b44U || plan.events[n++].r4 != 18 ||
                    plan.events[n].call != 0x06024226U) return 124;
            }
        }
        free(owned); free(expected);
    }

    {
        static const uint32_t offsets[5] = {0xb803c,0xb9c40,0xbb844,0xbd448,0xbf04c};
        Nexus_V1_TitleMapTransfer transfer, saved_transfer;
        uint8_t *owned = malloc(0x100000);
        if (!owned) return 106;
        for (int32_t command = 0; command < 5; ++command) {
            if (!nexus_v1_title_map_transfer(dm,555144,ram,0x100000,1,command,&transfer) ||
                transfer.bytes != ram + offsets[command] || transfer.size != 0x1c00 ||
                transfer.destination != 0x25e5c000U) return 107;
        }
        saved_transfer = transfer;
        memcpy(owned,ram,0x100000);
        if (nexus_v1_title_map_transfer(dm,555144,owned,0x100000,1,-1,&transfer) ||
            nexus_v1_title_map_transfer(dm,555144,owned,0x100000,1,5,&transfer) ||
            nexus_v1_title_map_transfer(dm,555143,owned,0x100000,1,0,&transfer) ||
            transfer.bytes != saved_transfer.bytes || transfer.size != saved_transfer.size ||
            transfer.destination != saved_transfer.destination) return 108;
        owned[0xb8039] ^= 1;
        if (nexus_v1_title_map_transfer(dm,555144,owned,0x100000,1,0,&transfer)) return 109;
        store_longword(owned + 0x82d08,0x060ffffc);
        if (nexus_v1_title_map_transfer(dm,555144,owned,0x100000,1,0,&transfer)) return 110;
        free(owned);
    }

    {
        uint8_t registers[0x120], expected[0x120];
        memset(registers, 0x5a, sizeof(registers));
        registers[0x99] = 0xa5;
        memcpy(expected, registers, sizeof(expected));
        if (nexus_v1_title_initial_nbg0_zoom(dm,555143,registers,sizeof(registers)) ||
            nexus_v1_title_initial_nbg0_zoom(dm,555144,registers,0x11f) ||
            memcmp(registers,expected,sizeof(registers))) return 77;
        store_longword(expected + 0x78, 0xa9c8);
        store_longword(expected + 0x7c, 0xa9c8);
        expected[0x99] &= (uint8_t)~1U;
        if (!nexus_v1_title_initial_nbg0_zoom(dm,555144,registers,sizeof(registers)) ||
            memcmp(registers,expected,sizeof(registers))) return 78;
    }
    {
        uint8_t registers[0x120], expected[0x120];
        uint32_t next = 0xdeadbeefU;
        memset(registers, 0x5a, sizeof(registers));
        memcpy(expected, registers, sizeof(expected));
        if (nexus_v1_title_zoom_tick(dm,555143,0x18200,1,registers,sizeof(registers),&next) ||
            nexus_v1_title_zoom_tick(dm,555144,0xffff,1,registers,sizeof(registers),&next) ||
            nexus_v1_title_zoom_tick(dm,555144,0x18201,1,registers,sizeof(registers),&next) ||
            nexus_v1_title_zoom_tick(dm,555144,0x18200,UINT32_MAX,registers,sizeof(registers),&next) ||
            nexus_v1_title_zoom_tick(dm,555144,0x18200,1,registers,sizeof(registers),(uint32_t *)(void *)registers) ||
            next != 0xdeadbeefU || memcmp(registers,expected,sizeof(registers))) return 79;
        store_longword(expected + 0x70, 0x0035e2d1);
        store_longword(expected + 0x74, 0x0014350e);
        store_longword(expected + 0x78, 0xa9c8);
        store_longword(expected + 0x7c, 0xa9c8);
        expected[0x99] &= (uint8_t)~1U;
        if (!nexus_v1_title_zoom_tick(dm,555144,0x18200,1,registers,sizeof(registers),&next) ||
            next != 0x181d0 || memcmp(registers,expected,sizeof(registers))) return 80;
        if (!nexus_v1_title_zoom_tick(dm,555144,0x18200,2000,registers,sizeof(registers),&next) ||
            next != 0x10000 || memcmp(registers,expected,sizeof(registers))) return 81;
        if (!nexus_v1_title_zoom_tick(dm,555144,next,1,registers,sizeof(registers),&next) ||
            next != 0x10000 || longword(registers + 0x70) || longword(registers + 0x74) ||
            longword(registers + 0x78) != 0x10000 || longword(registers + 0x7c) != 0x10000)
            return 82;
    }
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 83;
        memcpy(owned, ram, 0x100000);
        {
            int16_t word = 123;
            store_longword(owned + 0x64564, 0x060ffffc);
            owned[0xffffe] = 0xff; owned[0xfffff] = 0x80;
            if (!nexus_v1_title_zoom_camera_word_from_work_ram(owned, 0x100000, &word) ||
                word != -128) return 90;
            store_longword(owned + 0x64564, 0x060ffffe);
            if (nexus_v1_title_zoom_camera_word_from_work_ram(owned, 0x100000, &word) ||
                word != -128) return 91;
            store_longword(owned + 0x64564, 0x06000001);
            if (nexus_v1_title_zoom_camera_word_from_work_ram(owned, 0x100000, &word) ||
                nexus_v1_title_zoom_camera_word_from_work_ram(owned, 0xfffff, &word) ||
                word != -128) return 92;
            memcpy(owned, ram, 0x100000);
        }
        store_longword(owned + 0x82d38, 0x18200);
        owned[0x95311] |= 1;
        owned[0x97404] = 0; owned[0x97405] = 0;
        memcpy(expected, owned, 0x100000);
        if (nexus_v1_title_zoom_tick_apply(dm,555144,owned,0x100000,0,1,0) ||
            nexus_v1_title_zoom_tick_apply(dm,555143,owned,0x100000,1,1,0) ||
            nexus_v1_title_zoom_tick_apply(dm,555144,owned,0x100000,1,1,37) ||
            memcmp(owned,expected,0x100000)) return 84;
        store_longword(expected + 0x82d38, 0x181d0);
        store_longword(expected + 0x952e8, 0x0035e2d1);
        store_longword(expected + 0x952ec, 0x0014350e);
        store_longword(expected + 0x952f0, 0xa9c8);
        store_longword(expected + 0x952f4, 0xa9c8);
        expected[0x95311] &= (uint8_t)~1U;
        store_longword(expected + 0x97400, 4);
        expected[0x97405] = 1;
        if (!nexus_v1_title_zoom_tick_apply(dm,555144,owned,0x100000,1,1,36) ||
            memcmp(owned,expected,0x100000)) return 85;
        free(owned); free(expected);
    }
    {
        uint8_t *owned = malloc(0x100000), *expected = malloc(0x100000);
        if (!owned || !expected) return 86;
        memcpy(owned, ram, 0x100000);
        store_longword(owned + 0x82d38, 0x18200);
        store_longword(owned + 0x82d18, 1);
        owned[0x97404] = owned[0x97405] = 0;
        memcpy(expected, owned, 0x100000);
        if (nexus_v1_title_zoom_step_apply(dm,555144,owned,0x100000,1,1,37) ||
            memcmp(owned,expected,0x100000)) return 87;
        store_longword(expected + 0x82d38, 0x181d0);
        store_longword(expected + 0x952e8, 0x0035e2d1);
        store_longword(expected + 0x952ec, 0x0014350e);
        store_longword(expected + 0x952f0, 0xa9c8);
        store_longword(expected + 0x952f4, 0xa9c8);
        expected[0x95311] &= (uint8_t)~1U;
        store_longword(expected + 0x97400, 4);
        expected[0x97404] = 0; expected[0x97405] = 1;
        store_longword(expected + 0x82d18, 2);
        expected[0x82d2e] = expected[0x82d2f] = 0xff;
        store_longword(expected + 0x82d64, 0);
        store_longword(expected + 0x82d28, 0);
        if (!nexus_v1_title_zoom_step_apply(dm,555144,owned,0x100000,1,1,32) ||
            memcmp(owned,expected,0x100000)) return 88;
        memcpy(owned, ram, 0x100000);
        store_longword(owned + 0x82d38, 0x18200);
        store_longword(owned + 0x82d18, 2);
        memcpy(expected, owned, 0x100000);
        if (!nexus_v1_title_zoom_tick_apply(dm,555144,expected,0x100000,1,1,32) ||
            !nexus_v1_title_zoom_step_apply(dm,555144,owned,0x100000,1,1,32) ||
            memcmp(owned,expected,0x100000)) return 89;
        free(owned); free(expected);
    }
    {
        uint8_t control[20], position[20], before[20];
        memset(control, 0x5a, sizeof(control));
        memset(position, 0xa5, sizeof(position));
        memcpy(before, control, sizeof(before));
        if (nexus_v1_title_initial_control(dm,555143,control,sizeof(control)) ||
            memcmp(control,before,sizeof(control)) ||
            !nexus_v1_title_initial_control(dm,555144,control,sizeof(control)) ||
            control[0] || control[1] || control[2] != 0x80 || control[3] ||
            control[4] || control[5] != 0x20 || control[6] || control[7] != 0x27 ||
            control[8] || control[9] != 0x5a || control[10] != 0x5a || control[11] != 0x5a)
            return 67;
        memcpy(before, position, sizeof(before));
        if (nexus_v1_title_initial_position(dm,555144,position,20,position,20) ||
            nexus_v1_title_initial_position(dm,555143,control,20,position,20) ||
            memcmp(position,before,20) ||
            !nexus_v1_title_initial_position(dm,555144,control,20,position,20) ||
            memcmp(position,control+4,4) || position[4] ||
            position[5] != 0xa5 || position[6] != 0xa5 || position[7] != 0xa5 ||
            memcmp(position+8,control+12,8) || memcmp(position+16,dm+0x11128,4))
            return 68;
    }
    if (!nexus_v1_title_initial_pose_pointers(dm,555144,&pointers) ||
        pointers.source != longword(ram + 0x64568) ||
        pointers.pose != longword(ram + 0x6455c) ||
        pointers.angle_target != longword(ram + 0x64560) ||
        pointers.height != longword(ram + 0x64564)) return 12;
    saved_pointers = pointers;
    {
        uint8_t control[20] = {0}, position[20] = {0};
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        size_t slot = pointers.source - 0x06000000u;
        if (!staged || !expected ||
            !nexus_v1_title_initial_control(dm,555144,control,sizeof(control)) ||
            !nexus_v1_title_initial_position(dm,555144,control,sizeof(control),
                position,sizeof(position))) return 69;
        memcpy(staged,ram,0x100000);
        memcpy(staged + slot + 40,position,20);
        memcpy(expected,staged,0x100000);
        position[4] = 1;
        if (nexus_v1_title_initial_pose_publish(dm,555144,staged,0x100000,1,
                pointers.source,position,20,0x8000) ||
            memcmp(staged,expected,0x100000)) return 70;
        position[4] = 0;
        staged[0x873b0] ^= 1;
        expected[0x873b0] ^= 1;
        if (nexus_v1_title_initial_pose_publish(dm,555144,staged,0x100000,1,
                pointers.source,position,20,0x8000) ||
            memcmp(staged,expected,0x100000)) return 71;
        staged[0x873b0] ^= 1;
        if (!nexus_v1_title_initial_pose_publish(dm,555144,staged,0x100000,1,
                pointers.source,position,20,0x8000) ||
            longword(staged + 0x792b0) != 0x28a000 ||
            longword(staged + 0x792b4) != 0xe666 ||
            longword(staged + 0x792b8) != 0x316000 ||
            longword(staged + 0x6456c) != UINT32_MAX ||
            staged[0x792be] != 0x80 || staged[0x792bf] ||
            staged[0x64571]) return 72;
        free(expected);
        free(staged);
    }
    {
        static const struct {
            uint32_t pending, operation, check;
            uint16_t edsr;
            int read, written, waiting;
        } cases[] = {
            {1,0,1,0,1,0,1}, {1,0,1,2,1,1,0}, {1,0,0,0,0,1,0},
            {0,0,1,2,0,0,0}, {0,2,1,0,1,0,1}, {0,2,1,2,1,1,0}
        };
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        Nexus_V1_TitleFramebufferTransition result, saved;
        if (!staged || !expected) return 43;
        for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
            memcpy(staged, ram, 0x100000);
            staged[0x97424] = 0; staged[0x97425] = 2;
            staged[0x972c0] = staged[0x972c1] = 0;
            staged[0x972be] = 0; staged[0x972bf] = 0x10;
            store_longword(staged + 0x97434, cases[i].pending);
            store_longword(staged + 0x967fc, cases[i].operation);
            store_longword(staged + 0x9747c, cases[i].check);
            store_longword(staged + 0x97438, 0x1234);
            memcpy(expected, staged, 0x100000);
            if (cases[i].pending) store_longword(expected + 0x967fc, 2);
            if (cases[i].waiting || cases[i].written) {
                store_longword(expected + 0x97434, 0);
                store_longword(expected + 0x97438, cases[i].waiting ? 1 : 0);
                if (cases[i].written) store_longword(expected + 0x967fc, 0);
            }
            memset(&result, 0x5a, sizeof(result));
            memcpy(&saved, &result, sizeof(saved));
            if (nexus_v1_title_framebuffer_transition(dm,555144,staged,0x100000,0,
                    cases[i].edsr,&result) || memcmp(&result,&saved,sizeof(result)) ||
                nexus_v1_title_framebuffer_transition(dm,555143,staged,0x100000,1,
                    cases[i].edsr,&result) || memcmp(&result,&saved,sizeof(result)) ||
                !nexus_v1_title_framebuffer_transition(dm,555144,staged,0x100000,1,
                    cases[i].edsr,&result) ||
                result.status_read != cases[i].read ||
                result.framebuffer_written != cases[i].written ||
                result.framebuffer_control != (cases[i].written ? 0x13 : 0) ||
                memcmp(staged,expected,0x100000)) return 44;
        }
        staged[0x97425] = 3;
        memcpy(expected, staged, 0x100000);
        memcpy(&saved, &result, sizeof(saved));
        if (nexus_v1_title_framebuffer_transition(dm,555144,staged,0x100000,1,2,&result) ||
            memcmp(staged,expected,0x100000) || memcmp(&result,&saved,sizeof(result))) return 45;
        free(expected); free(staged);
    }
    {
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        uint8_t registers[32], saved[32];
        static const uint8_t words[12] = {0,0, 0,0, 0,2, 0x80,0, 0,0, 0xff,0xff};
        if (!staged || !expected || literal(dm,0x7d3b8) != 0x25d00004 ||
            literal(dm,0x7d3be) != 0x25d00002 ||
            literal(dm,0x7d420) != 0x25d00000) return 40;
        memcpy(staged, ram, 0x100000);
        memcpy(expected, ram, 0x100000);
        memset(registers, 0x5a, sizeof(registers));
        memcpy(saved, registers, sizeof(saved));
        if (nexus_v1_title_vdp1_registers_initialize(dm,555144,staged,0x100000,0,0,
                registers,sizeof(registers)) ||
            nexus_v1_title_vdp1_registers_initialize(dm,555143,staged,0x100000,1,0,
                registers,sizeof(registers)) ||
            nexus_v1_title_vdp1_registers_initialize(dm,555144,staged,0x100000,1,0,
                registers,11) || memcmp(staged,expected,0x100000) ||
            memcmp(registers,saved,sizeof(saved))) return 41;
        expected[0x972bc] = 0; expected[0x972bd] = 5;
        expected[0x972be] = expected[0x972bf] = 0;
        saved[0] = 0; saved[1] = 5;
        memcpy(saved + 2, words + 2, 10);
        if (!nexus_v1_title_vdp1_registers_initialize(dm,555144,staged,0x100000,1,0x105,
                registers,sizeof(registers)) || memcmp(staged,expected,0x100000) ||
            memcmp(registers,saved,sizeof(saved))) return 42;
        free(expected); free(staged);
    }
    {
        uint8_t *staged = malloc(0x100000), *before = malloc(0x100000);
        size_t pose_offset = pointers.pose - 0x06000000u;
        if (!staged || !before) return 36;
        memcpy(staged, ram, 0x100000);
        memset(staged + 0x970a0, 0x5a, 20);
        memset(staged + 0x970e0, 0x5a, 4);
        memset(staged + 0x970ec, 0x5a, 24);
        memset(staged + 0x4be30, 0x5a, 2);
        memset(staged + 0x4be34, 0x5a, 2);
        memset(staged + 0x6460c, 0x5a, 4);
        memset(staged + pose_offset + 12, 0x5a, 4);
        memset(staged + 0x4be38, 0x5a, 12);
        memset(staged + 0x97088, 0x5a, 18);
        memset(staged + 0x9709c, 0x5a, 4);
        memcpy(before, staged, 0x100000);
        if (nexus_v1_title_scene_initialize(dm,555144,1,staged,0x100000,0) ||
            nexus_v1_title_scene_initialize(dm,555143,1,staged,0x100000,1) ||
            nexus_v1_title_scene_initialize(dm,555144,2,staged,0x100000,1) ||
            memcmp(staged,before,0x100000)) return 37;
        staged[0x4950c] ^= 1u;
        memcpy(before, staged, 0x100000);
        if (nexus_v1_title_scene_initialize(dm,555144,1,staged,0x100000,1) ||
            memcmp(staged,before,0x100000)) return 46;
        staged[0x4950c] ^= 1u;
        if (!nexus_v1_title_scene_initialize(dm,555144,1,staged,0x100000,1)) return 38;
        if (memcmp(staged,ram,0x100000)) {
            for (size_t i = 0; i < 0x100000; ++i) if (staged[i] != ram[i]) {
                fprintf(stderr,"Title initialization mismatch at %zx: %02x vs %02x\n", i, staged[i], ram[i]);
                break;
            }
            return 39;
        }
        free(before); free(staged);
    }
    {
        uint8_t *staged = malloc(0x100000), *before = malloc(0x100000);
        if (!staged || !before) return 32;
        memcpy(staged, ram, 0x100000);
        memcpy(before, staged, 0x100000);
        if (nexus_v1_title_pose_apply(staged,0x100000,0) ||
            nexus_v1_title_pose_apply(staged,0xfffff,1) ||
            memcmp(staged,before,0x100000)) return 33;
        /* An overlapping source cannot use the bounded copy path. */
        memcpy(staged + 0x64568, staged + 0x6455c, 4);
        memcpy(before, staged, 0x100000);
        if (nexus_v1_title_pose_apply(staged,0x100000,1) ||
            memcmp(staged,before,0x100000)) return 34;
        staged[0x64560] ^= 1u;
        memcpy(before, staged, 0x100000);
        if (nexus_v1_title_camera_apply(staged,0x100000,1) ||
            nexus_v1_title_camera_apply(staged,0xfffff,1) ||
            nexus_v1_title_camera_apply(staged,0x100000,0) ||
            memcmp(staged,before,0x100000)) return 35;
        free(before); free(staged);
    }
    {
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        static const uint8_t prefix[20] = {
            0x5a,0x78,0x5a,0,0,0,0,0,0,0,0,0,0,0,0x5a,0x5a,0xab,0xcd,0,0
        };
        uint32_t slot = longword(ram + 0x64568);
        if (!staged || !expected) return 29;
        memcpy(staged, ram, 0x100000);
        memset(staged + (slot - 0x06000000u), 0x5a, sizeof(prefix));
        memcpy(expected, staged, 0x100000);
        if (nexus_v1_title_slot_initialize_prefix(dm,555144,staged,0x100000,1,slot+1,0,0) ||
            nexus_v1_title_slot_initialize_prefix(dm,555143,staged,0x100000,1,slot,0,0) ||
            memcmp(staged,expected,0x100000)) return 30;
        memcpy(expected + (slot - 0x06000000u), prefix, sizeof(prefix));
        if (!nexus_v1_title_slot_initialize_prefix(dm,555144,staged,0x100000,1,
                slot,0x5678,0x1234abcdu) || memcmp(staged,expected,0x100000)) return 31;
        free(expected); free(staged);
    }
    {
        uint8_t *staged = malloc(0x100000), *before = malloc(0x100000);
        uint32_t slot = longword(ram + 0x64568);
        if (!staged || !before || slot != pointers.source) return 25;
        memcpy(staged, ram, 0x100000);
        memset(staged + 0x6455c, 0x5a, 16);
        memcpy(before, staged, 0x100000);
        if (nexus_v1_title_initial_pose_pointers_apply(dm,555144,staged,0x100000,0,slot) ||
            nexus_v1_title_initial_pose_pointers_apply(dm,555143,staged,0x100000,1,slot) ||
            nexus_v1_title_initial_pose_pointers_apply(dm,555144,staged,0x100000,1,slot+1) ||
            nexus_v1_title_initial_pose_pointers_apply(dm,555144,staged,0x100000,1,0x060ffffcu) ||
            memcmp(staged,before,0x100000)) return 26;
        if (!nexus_v1_title_initial_pose_pointers_apply(dm,555144,staged,0x100000,1,slot) ||
            memcmp(staged,ram,0x100000)) return 27;
        if (!nexus_v1_title_initial_pose_pointers_apply(dm,555144,staged,0x100000,1,slot+4) ||
            longword(staged + 0x64568) != slot+4 ||
            longword(staged + 0x64564) != slot+44 ||
            longword(staged + 0x6455c) != pointers.pose) return 28;
        free(before); free(staged);
    }
    {
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        uint32_t slot = 0, original = longword(ram + 0x64568);
        if (!staged || !expected) return 46;
        memcpy(staged, ram, 0x100000);
        memset(staged + (original - 0x06000000u), 0x5a, 20);
        memcpy(expected, staged, 0x100000);
        if (nexus_v1_title_zero_slot_prepare(dm,555144,staged,0x100000,0,0xabcd,&slot) ||
            nexus_v1_title_zero_slot_prepare(dm,555143,staged,0x100000,1,0xabcd,&slot) ||
            slot || memcmp(staged,expected,0x100000)) return 47;
        staged[0x18920] ^= 1;
        if (nexus_v1_title_zero_slot_prepare(dm,555144,staged,0x100000,1,0xabcd,&slot) ||
            slot) return 48;
        staged[0x18920] ^= 1;
        if (!nexus_v1_title_slot_initialize_prefix(dm,555144,expected,0x100000,1,
                original,0,0xabcd) ||
            !nexus_v1_title_zero_slot_prepare(dm,555144,staged,0x100000,1,0xabcd,&slot) ||
            slot != original || memcmp(staged,expected,0x100000)) return 49;
        free(expected); free(staged);
    }
    {
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        uint32_t slot = longword(ram + 0x64568), source = longword(ram + 0x6455c);
        if (!staged || !expected) return 50;
        memcpy(staged, ram, 0x100000);
        memcpy(expected, ram, 0x100000);
        if (nexus_v1_title_slot_copy_position(dm,555144,staged,0x100000,0,slot,source) ||
            nexus_v1_title_slot_copy_position(dm,555143,staged,0x100000,1,slot,source) ||
            nexus_v1_title_slot_copy_position(dm,555144,staged,0x100000,1,slot,slot+40) ||
            nexus_v1_title_slot_copy_position(dm,555144,staged,0x100000,1,slot,source+1) ||
            memcmp(staged,expected,0x100000)) return 51;
        staged[0x18968] ^= 1;
        if (nexus_v1_title_slot_copy_position(dm,555144,staged,0x100000,1,slot,source)) return 52;
        staged[0x18968] ^= 1;
        memcpy(expected + (slot - 0x06000000u) + 40, ram + (source - 0x06000000u), 20);
        if (!nexus_v1_title_slot_copy_position(dm,555144,staged,0x100000,1,slot,source) ||
            memcmp(staged,expected,0x100000)) return 53;
        free(expected); free(staged);
    }
    {
        const char *level_path = getenv("FIRESTAFF_NEXUS_TITLE_DGN");
        if (level_path) {
            uint8_t *level = malloc(147456), *staged = malloc(0x100000), *expected = malloc(0x100000);
            uint32_t slot = longword(ram + 0x64568);
            uint32_t pointer = longword(ram + 0x1ac18) - 0x06000000u;
            uint32_t header, grid, disk_header, disk_grid, index = 0;
            int32_t height;
            if (!level || !staged || !expected || pointer > 0xffffc ||
                !(f = fopen(level_path,"rb")) || fread(level,1,147456,f) != 147456 ||
                fgetc(f) != EOF) return 54;
            fclose(f);
            if (!verify_title_graph(dm, level, ram)) return 114;
            if (!verify_title_texture_load(level, ram)) return 113;
            if (!verify_boot_terrain(dm, level, ram)) return 112;
            if (!verify_loaded_bootstrap(dm, level, ram)) return 215;
            header = longword(ram + pointer) - 0x06000000u;
            if (header > 0xfffe8) return 55;
            grid = longword(ram + header + 0x14) - 0x06000000u;
            disk_header = (((uint32_t)level[12] << 8) | level[13]) * 2048u;
            disk_grid = disk_header + longword(level + disk_header + 0x14);
            if (grid > 0xf8000 || disk_grid > 147456u - 32768u) return 56;
            memcpy(staged, ram, 0x100000);
            memcpy(expected, ram, 0x100000);
            memset(staged + (slot - 0x06000000u) + 56, 0x5a, 4);
            if (nexus_v1_title_slot_resolve_height(dm,555144,level,147456,staged,0x100000,0,slot) ||
                nexus_v1_title_slot_resolve_height(dm,555144,level,147455,staged,0x100000,1,slot) ||
                !nexus_v1_title_slot_resolve_height(dm,555144,level,147456,staged,0x100000,1,slot) ||
                memcmp(staged,expected,0x100000)) return 57;
            /* The retail title level has a flat grid. */
            for (index = 0; index < 4096; ++index)
                if ((level[disk_grid + index*8 + 1] & 0x20u) ||
                    (level[disk_grid + index*8 + 2] & 3u) ||
                    level[disk_grid + index*8 + 3]) return 58;
            index = 0;
            memcpy(staged, ram, 0x100000);
            staged[slot - 0x06000000u + 40] = 0;
            staged[slot - 0x06000000u + 41] = (uint8_t)(index % 64u);
            staged[slot - 0x06000000u + 42] = 0;
            staged[slot - 0x06000000u + 43] = (uint8_t)(index / 64u);
            store_longword(staged + (slot - 0x06000000u) + 48, 0x100000);
            store_longword(staged + (slot - 0x06000000u) + 52, 0x100000);
            staged[grid + 1] ^= 0x40u;
            memcpy(expected, staged, 0x100000);
            if (!nexus_v1_grid_placement_height(level,147456,staged + (slot - 0x06000000u) + 40,16,&height))
                return 59;
            store_longword(expected + (slot - 0x06000000u) + 56, (uint32_t)height);
            if (!nexus_v1_title_slot_resolve_height(dm,555144,level,147456,staged,0x100000,1,slot) ||
                memcmp(staged,expected,0x100000)) return 60;
            staged[grid + index*8 + 3] ^= 1;
            memcpy(expected, staged, 0x100000);
            if (nexus_v1_title_slot_resolve_height(dm,555144,level,147456,staged,0x100000,1,slot) ||
                memcmp(staged,expected,0x100000)) return 61;
            {
                uint32_t prepared = 0, combined = 0;
                const uint32_t source = UINT32_C(0x060ff200);
                memcpy(staged, ram, 0x100000);
                /* Relocate the authentic position as an explicit caller input. */
                memcpy(staged + 0xff200, ram + (slot - 0x06000000u) + 40, 20);
                memcpy(expected, staged, 0x100000);
                if (nexus_v1_title_slot_initialize_zero(dm,555144,level,147456,staged,0x100000,
                        1,source+1,0x2000,&combined) || combined ||
                    memcmp(staged,expected,0x100000)) return 65;
                if (!nexus_v1_title_zero_slot_prepare(dm,555144,expected,0x100000,1,0x2000,&prepared) ||
                    !nexus_v1_title_slot_copy_position(dm,555144,expected,0x100000,1,prepared,source) ||
                    !nexus_v1_title_slot_resolve_height(dm,555144,level,147456,expected,0x100000,1,prepared) ||
                    !nexus_v1_title_slot_finish_zero(dm,555144,expected,0x100000,1,prepared) ||
                    !nexus_v1_title_slot_initialize_zero(dm,555144,level,147456,staged,0x100000,
                        1,source,0x2000,&combined) || combined != prepared ||
                    memcmp(staged,expected,0x100000)) return 66;
            }
            {
                uint32_t prepared = 0;
                const uint32_t stack = UINT32_C(0x060ff200);
                uint8_t position[20];
                memcpy(staged,ram,0x100000);
                memcpy(expected,ram,0x100000);
                if (nexus_v1_title_initial_pose_setup(dm,555144,level,147456,
                        staged,0x100000,1,stack+1) ||
                    nexus_v1_title_initial_pose_setup(dm,555144,level,147455,
                        staged,0x100000,1,stack) ||
                    memcmp(staged,expected,0x100000)) return 73;
                if (!nexus_v1_title_initial_control(dm,555144,expected + 0x64544,20) ||
                    !nexus_v1_title_initial_position(dm,555144,expected + 0x64544,20,
                        expected + 0xff200,20)) return 74;
                memcpy(position,expected + 0xff200,20);
                if (!nexus_v1_title_slot_initialize_zero(dm,555144,level,147456,
                        expected,0x100000,1,stack,0x8000,&prepared) ||
                    !nexus_v1_title_initial_pose_publish(dm,555144,expected,0x100000,
                        1,prepared,position,20,0x8000) ||
                    !nexus_v1_title_initial_pose_setup(dm,555144,level,147456,
                        staged,0x100000,1,stack) ||
                    memcmp(staged,expected,0x100000)) return 75;
                memcpy(staged,ram,0x100000);
                memcpy(expected,ram,0x100000);
                if (nexus_v1_title_scene_initialize_from_start(dm,555144,level,147456,
                        2,staged,0x100000,1,stack) ||
                    memcmp(staged,expected,0x100000) ||
                    !nexus_v1_title_initial_pose_setup(dm,555144,level,147456,
                        expected,0x100000,1,stack) ||
                    !nexus_v1_title_scene_initialize(dm,555144,1,expected,0x100000,1) ||
                    !nexus_v1_title_scene_initialize_from_start(dm,555144,level,147456,
                        1,staged,0x100000,1,stack) ||
                    memcmp(staged,expected,0x100000)) return 76;
            }
            free(expected); free(staged); free(level);
        }
    }
    {
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        uint32_t slot = longword(ram + 0x64568);
        size_t offset = slot - 0x06000000u;
        if (!staged || !expected || offset > 0xfffc0u) return 62;
        memcpy(staged, ram, 0x100000);
        memset(staged + offset, 0x5a, 40);
        staged[offset + 44] = 0x5a;
        staged[offset + 46] = staged[offset + 47] = 0x5a;
        memcpy(expected, staged, 0x100000);
        if (nexus_v1_title_slot_finish_zero(dm,555144,staged,0x100000,0,slot) ||
            nexus_v1_title_slot_finish_zero(dm,555143,staged,0x100000,1,slot) ||
            nexus_v1_title_slot_finish_zero(dm,555144,staged,0x100000,1,slot+1) ||
            memcmp(staged,expected,0x100000)) return 63;
        expected[offset] = 2; expected[offset + 2] = 0;
        expected[offset + 14] = 0; expected[offset + 15] = 0x24;
        memset(expected + offset + 0x14, 0, 12);
        store_longword(expected + offset + 0x20, longword(dm + 0x8a44));
        expected[offset + 44] = 0;
        expected[offset + 46] = expected[offset + 47] = 0xff;
        if (!nexus_v1_title_slot_finish_zero(dm,555144,staged,0x100000,1,slot) ||
            memcmp(staged,expected,0x100000)) return 64;
        free(expected); free(staged);
    }
    root_word = (uint16_t)(((unsigned)ram[0x49b04] << 8) | ram[0x49b05]);
    if (!nexus_v1_title_initial_projection(dm,555144,root_word,&projection) ||
        projection.depth_min != -0x140000 || projection.depth_max != -0x1999 ||
        projection.scale_x != -0x3e800 || projection.scale_y != -0x3e800 ||
        projection.dividend_x != 0x100 || projection.dividend_y != 0x100 ||
        projection.mode != 2) return 7;
    if (projection.mode != longword(ram + 0x970e0) ||
        (uint32_t)projection.depth_min != longword(ram + 0x970fc) ||
        (uint32_t)projection.depth_max != longword(ram + 0x97100) ||
        (uint32_t)projection.dividend_x != longword(ram + 0x970ec) ||
        (uint32_t)projection.dividend_y != longword(ram + 0x970f0) ||
        (uint32_t)projection.scale_x != longword(ram + 0x970f4) ||
        (uint32_t)projection.scale_y != longword(ram + 0x970f8)) return 19;
    if (!nexus_v1_title_initial_projection_matches_ram(dm,555144,ram,0x100000,1) ||
        nexus_v1_title_initial_projection_matches_ram(dm,555144,ram,0xfffff,1) ||
        nexus_v1_title_initial_projection_matches_ram(dm,555144,ram,0x100000,0)) return 20;
    {
        static const size_t globals[] = {0x970e0,0x970ec,0x970f0,0x970f4,
                                         0x970f8,0x970fc,0x97100};
        for (size_t i = 0; i < sizeof(globals)/sizeof(globals[0]); ++i) {
            ram[globals[i] + 3] ^= 1u;
            if (nexus_v1_title_initial_projection_matches_ram(dm,555144,ram,0x100000,1)) return 21;
            ram[globals[i] + 3] ^= 1u;
        }
    }
    {
        uint8_t *staged = malloc(0x100000), *expected = malloc(0x100000);
        static const size_t globals[] = {0x970e0,0x970ec,0x970f0,0x970f4,
                                         0x970f8,0x970fc,0x97100};
        if (!staged || !expected) return 22;
        memcpy(staged, ram, 0x100000);
        for (size_t i = 0; i < sizeof(globals)/sizeof(globals[0]); ++i)
            memset(staged + globals[i], 0x5a, 4);
        memcpy(expected, staged, 0x100000);
        if (nexus_v1_title_initial_projection_apply(dm,555144,staged,0x100000,0) ||
            nexus_v1_title_initial_projection_apply(dm,555143,staged,0x100000,1) ||
            nexus_v1_title_initial_projection_apply(dm,555144,staged,0xfffff,1) ||
            memcmp(staged,expected,0x100000)) return 23;
        if (!nexus_v1_title_initial_projection_apply(dm,555144,staged,0x100000,1) ||
            memcmp(staged,ram,0x100000) ||
            !nexus_v1_title_initial_projection_matches_ram(dm,555144,staged,0x100000,1)) return 24;
        free(expected); free(staged);
    }
    if (!nexus_v1_title_initial_projection_from_dm(dm,555144,&static_projection) ||
        static_projection.depth_min != projection.depth_min ||
        static_projection.depth_max != projection.depth_max ||
        static_projection.scale_x != projection.scale_x ||
        static_projection.scale_y != projection.scale_y ||
        static_projection.dividend_x != projection.dividend_x ||
        static_projection.dividend_y != projection.dividend_y ||
        static_projection.mode != projection.mode) return 11;
    previous = projection;
    if (nexus_v1_title_initial_projection(dm,555144,0,&projection) ||
        memcmp(&previous,&projection,sizeof(projection))) return 8;
    {
        Nexus_V1_SceneProjectionAxes axes = {0}, saved_axes;
        Nexus_V1_SceneProjectionMode configured, saved_mode;
        uint16_t x = (uint16_t)longword(ram + 0x970ec);
        uint16_t y = (uint16_t)longword(ram + 0x970f0);
        int32_t mode = (int32_t)longword(ram + 0x970e0);
        if (mode < 2 || !nexus_v1_scene_projection_axes(dm, 555144, mode, x, y, NULL, &axes) ||
            axes.dividend_x != x || axes.dividend_y != y ||
            (uint32_t)axes.scale_x != longword(ram + 0x970f4) ||
            (uint32_t)axes.scale_y != longword(ram + 0x970f8)) return 13;
        saved_axes = axes;
        if (!nexus_v1_scene_projection_axes(dm, 555144, 1, 0, y, &axes, &axes) ||
            axes.dividend_x || axes.dividend_y != y || axes.scale_x != saved_axes.scale_x ||
            axes.scale_y != saved_axes.scale_y) return 14;
        saved_axes = axes;
        if (nexus_v1_scene_projection_axes(dm, 555144, 2, 0, y, NULL, &axes) ||
            memcmp(&axes, &saved_axes, sizeof(axes)) ||
            nexus_v1_scene_projection_axes(dm, 555143, 2, x, y, NULL, &axes)) return 15;
        /* Signed divisor boundary after the SHLL16 in 060873dc. */
        if (!nexus_v1_scene_projection_axes(dm, 555144, 2, 0x8000, 0xffff, NULL, &axes) ||
            axes.scale_x != 2000 || axes.scale_y != 65536000) return 16;
        if (!nexus_v1_scene_projection_mode(dm, 555144, 0, -123, -1, NULL, &configured) ||
            configured.mode || configured.depth_min != INT32_MIN ||
            configured.depth_max != INT32_MAX || configured.scale_x || configured.scale_y ||
            !nexus_v1_scene_projection_mode(dm, 555144, 1, -123, -1, NULL, &configured) ||
            configured.depth_min != -123 || configured.depth_max != -1 ||
            configured.scale_x || configured.scale_y ||
            !nexus_v1_scene_projection_mode(dm, 555144, 2, projection.depth_min,
                projection.depth_max, &axes, &configured) ||
            configured.scale_x != axes.scale_x || configured.scale_y != axes.scale_y) return 17;
        saved_mode = configured;
        if (nexus_v1_scene_projection_mode(dm, 555144, 2, 0, 0, NULL, &configured) ||
            configured.mode != saved_mode.mode || configured.scale_x != saved_mode.scale_x ||
            configured.scale_y != saved_mode.scale_y) return 18;
    }
    saved = result;
    dm[0x87450] ^= 1;
    if (nexus_v1_title_scene_initial_constants(dm,555144,&result) ||
        nexus_v1_title_scene_initial_constants(dm,555143,&result) ||
        nexus_v1_title_initial_pose_pointers(dm,555144,&pointers) ||
        memcmp(&saved_pointers,&pointers,sizeof(pointers)) ||
        memcmp(&saved,&result,sizeof(result))) return 6;
    free(ram); free(dm);
    puts("PASS: authenticated title initial constants and SH-2 literal references");
    return 0;
}
