#include "nexus_v1_title_scene_graph.h"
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

static int check_texture_level(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_SLOT_LEVEL08");
    uint8_t *dgn;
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
    dgn[floor] ^= 1u;
    if (nexus_v1_scene_slot_layout(dgn, 303104, &first, &count)) goto done;
    ok = 1;
done:
    free(dgn);
    return ok;
}

int main(void)
{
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
