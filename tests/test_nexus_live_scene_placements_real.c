#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_scene_texture_upload.h"
#include "nexus_v1_scene_placement_list.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t hash_bytes(const uint8_t *p, size_t n)
{
    uint64_t h = UINT64_C(1469598103934665603);
    for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * UINT64_C(1099511628211);
    return h;
}

static uint8_t *read_file(const char *path, size_t size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *p = malloc(size);
    if (!f || !p || fread(p, 1, size, f) != size || fgetc(f) != EOF) {
        if (f) fclose(f);
        free(p);
        return NULL;
    }
    fclose(f);
    return p;
}

static uint32_t word(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t longword(const uint8_t *p)
{
    return (word(p) << 16) | word(p + 2);
}

static int check_texture_slots_capture(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_SLOT_LEVEL08_RAM");
    const char *level_path = getenv("FIRESTAFF_NEXUS_SLOT_LEVEL08");
    uint8_t *ram = NULL, *dgn = NULL, *vram = NULL;
    uint32_t level, slots, records, first, count, section, rows, grid;
    int ok = 0;
    if (!path) return 1;
    if (!level_path || !(ram = read_file(path, 0x100000)) ||
        !(dgn = read_file(level_path, 303104)) ||
        hash_bytes(ram, 0x100000) != UINT64_C(0x771b5f84d4f78f6e) ||
        hash_bytes(dgn, 303104) != UINT64_C(0x48eb598f0abaa771) ||
        !nexus_v1_scene_slot_layout(dgn, 303104, &first, &count) ||
        first != 19 || count != 47) goto done;
    level = longword(ram + 0x6457c);
    if (level != 0x060c8000u) goto done;
    slots = longword(ram + (level - 0x06000000u) + 0x28);
    records = longword(ram + (level - 0x06000000u) + 0x34);
    if (slots != 0x06064dd4u || records != 0x060d6a78u) goto done;
    rows = longword(ram + (level - 0x06000000u) + 0x24);
    grid = longword(ram + (level - 0x06000000u) + 0x14);
    if (rows != 0x060d6808u || grid != 0x060ce7b8u) goto done;
    section = word(dgn + 0x14) * 2048u;
    {
        const uint8_t *s = ram + (slots - 0x06000000u);
        const uint8_t *r = ram + (rows - 0x06000000u);
        const uint8_t *g = ram + (grid - 0x06000000u);
        Nexus_V1_FloorTexturePlacement list[2], saved[2];
        size_t n = 0;
        memset(list, 0xa5, sizeof(list));
        memcpy(saved, list, sizeof(list));
        if (!nexus_v1_scene_floor_texture_list_live(dgn, 303104, 0, 0, 63, 63,
                s, r, g, NULL, 0, &n) || n != 2 ||
            nexus_v1_scene_floor_texture_list_live(dgn, 303104, 0, 0, 63, 63,
                s, r, g, list, 1, &n) || n != 2 || memcmp(list, saved, sizeof(list)) ||
            !nexus_v1_scene_floor_texture_list_live(dgn, 303104, 41, 21, 41, 22,
                s, r, g, list, 2, &n) || n != 2 ||
            list[0].record_index != 4 || list[1].record_index != 5 ||
            !nexus_v1_scene_floor_texture_list_live(dgn, 303104, 41, 22, 41, 22,
                s, r, g, list, 2, &n) || n != 1 || list[0].record_index != 5)
            goto done;
        {
            uint8_t *link = ram + (slots - 0x06000000u) + (first + 4u) * 20u + 16u;
            uint8_t old[2];
            memcpy(old, link, 2);
            link[0] = 0; link[1] = (uint8_t)(first + 4u);
            memcpy(saved, list, sizeof(list));
            if (nexus_v1_scene_floor_texture_list_live(dgn, 303104, 0, 0, 63, 63,
                    s, r, g, list, 2, &n) || memcmp(list, saved, sizeof(list))) goto done;
            memcpy(link, old, 2);
        }
    }
    for (unsigned i = 4; i <= 5; ++i) {
        const uint8_t *slot = ram + (slots - 0x06000000u) + (first + i) * 20u;
        Nexus_V1_FloorTexturePlacement p;
        uint8_t node[24] = {0}, from_ram[24] = {0};
        int32_t xz[2];
        if (!nexus_v1_floor_texture_live(dgn, 303104, i, slot, &p) ||
            p.grid_x != 41 || p.grid_z != 17 + i || p.image_id != 22 ||
            p.width != 28 || p.height != 28 || p.rotation ||
            p.offset_x || p.offset_z) goto done;
        if (!nexus_v1_floor_texture_node_initialize(slot, 0x14c, 0x0e, node) ||
            word(node + 4) != 2 || word(node + 6) != 0x170 ||
            word(node + 8) != 0x6088 || word(node + 12) != 28 ||
            word(node + 14) != 28 || word(node + 22) != 0xffff) goto done;
        if (!nexus_v1_floor_texture_node_from_work_ram(ram, 0x100000, 1,
                slots + (first + i) * 20u, from_ram) ||
            memcmp(node, from_ram, sizeof(node)) ||
            !nexus_v1_floor_texture_node_position_xz(from_ram, p.grid_x, p.grid_z, xz) ||
            xz[0] != 41 * 0x14000 + 0xa000 ||
            xz[1] != (int32_t)(17u + i) * 0x14000 + 0xa000) goto done;
    }
    {
        const uint8_t *slot = ram + (slots - 0x06000000u) + (first + 4u) * 20u;
        uint8_t descriptor[10], changed[20];
        Nexus_V1_FloorTexturePlacement p;
        memcpy(changed, slot, sizeof(changed));
        changed[6] = 21;
        vram = calloc(1, 0x80000u);
        if (!vram || !nexus_v1_floor_texture_upload_live(dgn, 303104, 1, 4,
                changed, 0x10000, 0x40000, 0, vram, 0x80000, descriptor, &p) ||
            p.image_id != 21 || word(descriptor + 6) != 16 ||
            memcmp(vram + 0x10000, dgn + section + 0x76bc, 512) ||
            memcmp(vram + 0x40200, dgn + section + 0x769c, 32)) goto done;
    }
    {
        uint8_t node[24] = {0}, before[24] = {0}, pointer[4];
        memcpy(pointer, ram + 0x64630, 4);
        memset(ram + 0x64630, 0xff, 4);
        if (nexus_v1_floor_texture_node_from_work_ram(ram, 0x100000, 1,
                slots + (first + 4u) * 20u, node) ||
            memcmp(node, before, sizeof(node))) goto done;
        memcpy(ram + 0x64630, pointer, 4);
        if (nexus_v1_floor_texture_node_from_work_ram(ram, 0x100000, 0,
                slots + (first + 4u) * 20u, node) ||
            nexus_v1_floor_texture_node_from_work_ram(ram, 0x100000, 1, 0, node) ||
            memcmp(node, before, sizeof(node))) goto done;
    }
    ok = 1;
done:
    free(vram);
    free(dgn);
    free(ram);
    return ok;
}

static int check_texture_level(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_SLOT_LEVEL08");
    uint8_t *dgn, *vram = NULL;
    uint32_t first, count, structure, table, floor;
    unsigned textures = 0;
    int ok = 0;
    if (!path) return 1;
    dgn = read_file(path, 303104);
    if (!dgn || hash_bytes(dgn, 303104) != UINT64_C(0x48eb598f0abaa771) ||
        !nexus_v1_scene_slot_layout(dgn, 303104, &first, &count) ||
        first != 19 || count != 47) goto done;
    structure = word(dgn + 12) * 2048u;
    table = structure + longword(dgn + structure + 0x34);
    floor = table + 16u + first * 8u;
    for (unsigned i = 0; i < 6; ++i)
        if (dgn[floor + i * 12u + 7u] == 0x82u) ++textures;
    if (textures != 2) goto done;
    for (unsigned i = 4; i <= 5; ++i) {
        Nexus_V1_FloorTexturePlacement p;
        Nexus_V1_FloorTexturePlacement live;
        const uint8_t *record = dgn + floor + i * 12u;
        uint8_t slot[20] = {0};
        if (!nexus_v1_floor_texture_placement(dgn, 303104, i, &p) ||
            p.record_index != i || p.grid_x != 41 || p.grid_z != 17u + i ||
            p.offset_x || p.offset_z || p.image_id != 22 || p.rotation ||
            p.width != 28 || p.height != 28) goto done;
        slot[0] = record[0]; slot[1] = record[7];
        slot[2] = record[1]; slot[3] = record[2];
        memcpy(slot + 4, record + 3, 4);
        slot[8] = record[8]; slot[9] = record[9];
        if (!nexus_v1_floor_texture_live(dgn, 303104, i, slot, &live) ||
            live.grid_x != p.grid_x || live.grid_z != p.grid_z ||
            live.image_id != p.image_id || live.rotation != p.rotation ||
            live.width != p.width || live.height != p.height) goto done;
        slot[4] = 7; slot[6] = 21; slot[8] = 24;
        if (!nexus_v1_floor_texture_live(dgn, 303104, i, slot, &live) ||
            live.offset_x != 7 || live.image_id != 21 || live.width != 24) goto done;
        slot[1] = 3;
        if (nexus_v1_floor_texture_live(dgn, 303104, i, slot, &live)) goto done;
        if (i == 4) {
            uint8_t descriptor[10];
            uint32_t section = word(dgn + 0x14) * 2048u;
            Nexus_V1_FloorTexturePlacement bound;
            if (!(vram = calloc(1, 0x80000u)) ||
                !nexus_v1_floor_texture_upload(dgn, 303104, 1, i,
                    0x10000, 0x40000, 0, vram, 0x80000, descriptor, &bound) ||
                bound.record_index != i || bound.image_id != p.image_id ||
                word(descriptor) != 0x2000 || word(descriptor + 2) != 0x420 ||
                word(descriptor + 4) != 8 || word(descriptor + 6) != 17 ||
                memcmp(vram + 0x10000, dgn + section + 0x78dc, 512) ||
                memcmp(vram + 0x40220, dgn + section + 0x78bc, 32)) goto done;
            slot[1] = record[7]; slot[4] = record[3]; slot[6] = record[5];
            slot[8] = record[8];
            memset(vram, 0, 0x80000u);
            if (!nexus_v1_floor_texture_upload_live(dgn, 303104, 1, i, slot,
                    0x10000, 0x40000, 0, vram, 0x80000, descriptor, &bound) ||
                bound.image_id != 22 || word(descriptor + 6) != 17 ||
                memcmp(vram + 0x10000, dgn + section + 0x78dc, 512) ||
                memcmp(vram + 0x40220, dgn + section + 0x78bc, 32)) goto done;
        }
    }
    {
        Nexus_V1_FloorTexturePlacement p, saved;
        uint8_t descriptor[10], saved_descriptor[10];
        memset(&p, 0xa5, sizeof(p));
        saved = p;
        memset(descriptor, 0xa5, sizeof(descriptor));
        memcpy(saved_descriptor, descriptor, sizeof(descriptor));
        if (nexus_v1_floor_texture_placement(dgn, 303104, 0, &p) ||
            nexus_v1_floor_texture_placement(dgn, 20, 4, &p) ||
            memcmp(&p, &saved, sizeof(p))) goto done;
        if (nexus_v1_floor_texture_upload(dgn, 303104, 0, 4, 0x10000,
                0x40000, 0, vram, 0x80000, descriptor, &p) ||
            memcmp(&p, &saved, sizeof(p)) ||
            memcmp(descriptor, saved_descriptor, sizeof(descriptor))) goto done;
    }
    dgn[floor] ^= 1u;
    if (nexus_v1_scene_slot_layout(dgn, 303104, &first, &count)) goto done;
    ok = 1;
done:
    free(vram);
    free(dgn);
    return ok;
}

int main(void)
{
    if (!check_texture_slots_capture()) return 1;
    const char *level_path = getenv("FIRESTAFF_NEXUS_LIVE_LEVEL01");
    const char *ram_path = getenv("FIRESTAFF_NEXUS_LIVE_LEVEL01_RAM");
    uint8_t *dgn, *ram;
    Nexus_V1_TitleSceneNode before[128], after[128], source[128];
    size_t count = 0, next_count = 0, source_count = 0;
    uint32_t offset, slots, level, rows;
    int ok = 0;
    if (!level_path || !ram_path) return 77;
    dgn = read_file(level_path, 280576);
    ram = read_file(ram_path, 0x100000);
    if (!dgn || !ram || !check_texture_level() ||
        hash_bytes(dgn, 280576) != UINT64_C(0xb408ce5cc58f003a) ||
        hash_bytes(ram, 0x100000) != UINT64_C(0xeb8d70d827c3bbf6) ||
        !nexus_v1_scene_slot_layout(dgn, 280576, &offset, &slots) ||
        offset != 8 || slots != 40) goto done;
    if (!nexus_v1_title_scene_graph_from_work_ram(dgn, 280576, ram, 0x100000, 1,
            32, 31, 5, before, 128, &count) || count != 28) goto done;
    if (!nexus_v1_title_scene_graph(dgn, 280576, 32, 31, 5,
            source, 128, &source_count) || source_count != count) goto done;
    for (size_t i = 1; i + 1 < count; ++i) {
        const Nexus_V1_ScenePlacement *a = &before[i].placement;
        size_t j;
        for (j = 1; j + 1 < source_count; ++j) {
            const Nexus_V1_ScenePlacement *b = &source[j].placement;
            if (a->family != b->family || a->source_index != b->source_index) continue;
            if (a->mesh_index != b->mesh_index || a->grid_x != b->grid_x ||
                a->grid_z != b->grid_z || memcmp(a->position, b->position, sizeof(a->position)) ||
                memcmp(a->angles, b->angles, sizeof(a->angles))) goto done;
            break;
        }
        if (j + 1 >= source_count) goto done;
    }
    level = longword(ram + 0x6457c) - 0x06000000u;
    slots = longword(ram + level + 0x28) - 0x06000000u;
    rows = longword(ram + level + 0x24) - 0x06000000u;
    for (size_t i = 1; i + 1 < count; ++i) {
        uint32_t index = before[i].placement.source_index;
        if (before[i].placement.family != NEXUS_V1_PLACEMENT_FLOOR_DECORATION) continue;
        ram[slots + (offset + index) * 20u + 7u] ^= 0x80u;
        if (!nexus_v1_title_scene_graph_from_work_ram(dgn, 280576, ram, 0x100000, 1,
                32, 31, 5, after, 128, &next_count) || next_count != count ||
            before[i].placement.angles[1] == after[i].placement.angles[1]) goto done;
        ram[slots + (offset + index) * 20u + 7u] ^= 0x80u;
        /* A texture-backed floor decoration is a valid slot type. It remains
         * outside the model-placement graph until its draw path is bound. */
        ram[slots + (offset + index) * 20u + 1u] = 0x82;
        if (!nexus_v1_title_scene_graph_from_work_ram(dgn, 280576, ram, 0x100000, 1,
                32, 31, 5, after, 128, &next_count) || next_count != count - 1) goto done;
        ram[slots + (offset + index) * 20u + 1u] = 3;
        ram[rows] = ram[rows + 1] = 0;
        if (nexus_v1_title_scene_graph_from_work_ram(dgn, 280576, ram, 0x100000, 1,
                32, 31, 5, after, 128, &next_count)) goto done;
        ok = 1;
        break;
    }
done:
    free(dgn);
    free(ram);
    if (ok) puts("PASS: mixed live placement slots and row validation");
    return ok ? 0 : 1;
}
