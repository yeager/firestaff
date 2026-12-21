#include "nexus_v1_title_scene_render.h"
#include "nexus_v1_title_scene_live_binding.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_scene_project_bound_node.h"
#include "nexus_v1_flat_scene_placement.h"
#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_floor_texture_project.h"
#include "nexus_v1_scene_texture_upload.h"
#include "nexus_v1_scene_placement_list.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[0x100000], dm[555144], dgn[280576];
static uint8_t level_data[321536];
static Nexus_V1_Level level;
static Nexus_V1_TitleSceneNode nodes[256];
static Nexus_V1_TitleSceneTransform transforms[256];
static Nexus_V1_SceneTransform live[257];
static Nexus_V1_DgnStructure3Vector vertices[4096], normals[4096], camera[4096], saved_camera[4096];
static Nexus_V1_DgnStructure3Face faces[4096];
static uint16_t screen[4096][2], saved_screen[4096][2];
static unsigned masks[4096], saved_masks[4096];
static uint32_t flags[4096], saved_flags[4096];

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static unsigned read_be16(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static int check_type12_catalog(const uint8_t *dgn_bytes, size_t size)
{
    size_t start, table, records, meshes;
    unsigned counts[3], mesh_count;
    if (size < 32u) return 0;
    start = (size_t)read_be16(dgn_bytes + 12) * 2048u;
    meshes = (size_t)read_be16(dgn_bytes + 28) * 2048u;
    if (start > size || size - start < 0x38u || meshes > size || size - meshes < 4u) return 0;
    table = start + read_be32(dgn_bytes + start + 0x34);
    if (table > size || size - table < 16u) return 0;
    for (unsigned i = 0; i < 3; ++i) counts[i] = read_be16(dgn_bytes + table + 4 + i * 2);
    records = table + 16u + counts[0] * 8u + counts[1] * 12u;
    mesh_count = read_be32(dgn_bytes + meshes);
    if (records > size || (size_t)counts[2] * 16u > size - records) return 0;
    for (unsigned i = 0; i < counts[2]; ++i) {
        const uint8_t *record = dgn_bytes + records + i * 16u;
        uint32_t index;
        if (record[0] != 0x12u) return 0;
        if ((record[9] & 0x60u) == 0x60u &&
            (!nexus_v1_structure1f12_mesh_index(record, mesh_count, &index) ||
             index != record[(record[9] & 8u) ? 7u : 6u])) return 0;
    }
    return 1;
}

static int check_projections(const uint32_t *addresses, size_t count, uint32_t directory)
{
    const int32_t identity[12] = {65536,0,0,0,0,65536,0,0,0,0,65536,0};
    const int32_t direction[3] = {0,0,0};
    Nexus_V1_SceneNodeProjectionBuffers b = {
        vertices, normals, faces, 4096, 4096, 4096, camera, screen, masks, 4096, flags, 4096
    };
    size_t walked = 0, accepted = 0;
    if (!nexus_v1_scene_node_transforms(ram, sizeof(ram), 0x06000000u, 0x06049b10u,
            dm, sizeof(dm), identity, live, 257, &walked) || walked != count + 1) return 0;
    for (size_t i = 1; i + 1 < count; ++i) {
        Nexus_V1_DgnStructure3MeshEntryReceipt bound, direct;
        size_t nv, nf;
        if (live[i + 1].address != addresses[i]) return 0;
        memset(camera, 0, sizeof(camera)); memset(screen, 0, sizeof(screen));
        if (!nexus_v1_scene_project_bound_node(&live[i + 1], ram, sizeof(ram), 0x06000000u,
                directory, &level, dgn, sizeof(dgn), direction, -0x140000, -0x1999,
                -0x3e800, -0x3e800, 256, 256, &b, &bound)) return 0;
        nv = (size_t)bound.vertex_count; nf = (size_t)bound.face_count;
        memcpy(saved_camera, camera, sizeof(camera)); memcpy(saved_screen, screen, sizeof(screen));
        memcpy(saved_masks, masks, sizeof(masks)); memcpy(saved_flags, flags, sizeof(flags));
        memset(camera, 0, sizeof(camera)); memset(screen, 0, sizeof(screen));
        if (!nexus_v1_scene_project_entry((int)bound.entry_index, live[i + 1].matrix, &level,
                dgn, sizeof(dgn), direction, -0x140000, -0x1999, -0x3e800, -0x3e800,
                256, 256, &b, &direct) || direct.vertex_count != bound.vertex_count ||
            direct.face_count != bound.face_count || memcmp(camera, saved_camera, nv * sizeof(*camera)) ||
            memcmp(screen, saved_screen, nv * sizeof(*screen)) ||
            memcmp(masks, saved_masks, nv * sizeof(*masks)) ||
            memcmp(flags, saved_flags, nf * sizeof(*flags))) return 0;
        ++accepted;
    }
    return accepted == count - 2;
}

static int read_exact(const char *path, uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(data, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static int verify_mesh12(uint32_t parent)
{
    uint32_t first, total, context = read_be32(ram + 0x6457c) - 0x06000000u;
    uint32_t slots = read_be32(ram + context + 0x28) - 0x06000000u, index;
    uint8_t temporary[24];
    int32_t identity[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    int32_t view[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const int32_t direction[3] = {0,0,65536};
    Nexus_V1_FloorTexturePosition position;
    Nexus_V1_FloorTextureLiveInput live = {0};
    Nexus_V1_DgnStructure3MeshEntryReceipt receipt;
    uint8_t *copy;
    int ok;
    Nexus_V1_SceneNodeProjectionBuffers p = {vertices,normals,faces,4096,4096,4096,
        camera,screen,masks,4096,flags,4096};
    if (nexus_v1_level_load(&level, dgn, sizeof(dgn), 1) ||
        !nexus_v1_scene_slot_layout(dgn, sizeof(dgn), &first, &total)) return 0;
    while (first < total && ram[slots + first * 20u] == 0x11u) ++first;
    if (first > 36u || total <= 36u || slots + 36u * 20u != 0x650a4u ||
        !nexus_v1_structure1f12_mesh_fields(ram + 0x650a4, (uint32_t)level.structure3_directory.entry_count,
            temporary, &index) || index != 39u) return 0;
    /* The captured kind-three slot is outside this frame's terrain window.
     * Move its grid coordinates to exercise projection against a live bound. */
    copy = malloc(sizeof(ram));
    if (!copy) return 0;
    memcpy(copy, ram, sizeof(ram));
    copy[0x650a4 + 2] = 24; copy[0x650a4 + 3] = 40;
    if (!nexus_v1_structure1f12_position_from_work_ram(dm, sizeof(dm), copy, sizeof(ram),
            1, parent, temporary, 24, 40, &position)) { free(copy); return 0; }
    view[3] = -position.xyz[0]; view[7] = -position.xyz[1]; view[11] = -position.xyz[2] - 0x50000;
    live.dgn = dgn; live.dgn_size = sizeof(dgn); live.dm = dm; live.dm_size = sizeof(dm);
    live.ram = copy; live.ram_size = sizeof(ram); live.verified = 1;
    live.parent_address = parent; live.record_index = 36u - first;
    live.parent_world = identity; live.camera_view = view; live.direction = direction;
    live.depth_min = -0x100000; live.depth_max = 0x200000;
    live.dividend_x = 160; live.dividend_y = 112;
    ok = nexus_v1_structure1f12_mesh_project_live(&live, &level, &p, &receipt) &&
        receipt.valid && receipt.source_identity_valid && receipt.entry_index == 39;
    free(copy);
    return ok;
}

int main(int argc, char **argv)
{
    uint32_t root = 0, directory = 0, addresses[256], walk[257];
    size_t count = 0, walked = 0;
    int moved = argc == 5 && !strcmp(argv[1], "--moved");
    int first = moved ? 2 : 1;
    Nexus_V1_TitleSceneRenderInput scene = {0};
    if (argc == 3 && !strcmp(argv[1], "--directory")) {
        FILE *f = fopen(argv[2], "rb");
        size_t size;
        uint32_t expected;
        if (!f) return 6;
        size = fread(level_data, 1, sizeof(level_data), f);
        if (ferror(f) || fgetc(f) != EOF) { fclose(f); return 6; }
        fclose(f);
        expected = 0x06010000u + ((uint32_t)level_data[0x10] << 24) +
            ((uint32_t)level_data[0x11] << 16) + ((uint32_t)level_data[0x12] << 8) +
            level_data[0x13];
        if (!nexus_v1_title_scene_directory_base(level_data, size, 0x06010000u, &directory) ||
            directory != expected || !check_type12_catalog(level_data, size)) return 7;
        /* LEV08 contains two references to a canonical cell without bit 7. */
        if (size == 303104u) {
            size_t start = (((size_t)level_data[12] << 8) | level_data[13]) * 2048u;
            size_t offset = ((size_t)level_data[start + 20] << 24) |
                ((size_t)level_data[start + 21] << 16) |
                ((size_t)level_data[start + 22] << 8) | level_data[start + 23];
            const uint8_t *grid = level_data + start + offset;
            Nexus_V1_FlatScenePlacement placement;
            uint16_t key;
            if (start + offset + 32768u > size || (grid[253u * 8u + 4u] & 0x80u) ||
                nexus_v1_flat_scene_placement_live(level_data, size, grid, 32768,
                    61, 3, &placement, &key) ||
                !nexus_v1_flat_scene_referenced_live(level_data, size, grid, 32768,
                    61, 3, &placement, &key) || placement.structure1a_index != 0) return 10;
        }
        level_data[0] ^= 1;
        if (nexus_v1_title_scene_directory_base(level_data, size, 0x06010000u, &directory) ||
            directory != expected) return 8;
        return 0;
    }
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--position12")) {
        uint8_t temporary[24] = {0};
        uint8_t live_temporary[24] = {0};
        Nexus_V1_FloorTexturePosition position;
        Nexus_V1_FloorTextureCache cache;
        uint32_t parent, mesh_index;
        if (!read_exact(argv[2], ram, sizeof(ram)) || !read_exact(argv[3], dm, sizeof(dm)) ||
            !nexus_v1_floor_texture_default_parent(dm, sizeof(dm), ram, sizeof(ram), 1, &parent) ||
            !nexus_v1_structure1f12_initialize(ram + 0x650b8, 0x14c, 9, temporary) ||
            !nexus_v1_structure1f12_from_work_ram(ram, sizeof(ram), 1, 0x060650b8u, live_temporary) ||
            memcmp(temporary, live_temporary, sizeof(temporary)) ||
            nexus_v1_structure1f12_from_work_ram(ram, sizeof(ram), 0, 0x060650b8u, live_temporary) ||
            nexus_v1_structure1f12_from_work_ram(ram, sizeof(ram), 1, 0x060ffffcu, live_temporary) ||
            memcmp(temporary, live_temporary, sizeof(temporary)) ||
            !nexus_v1_structure1f12_position_from_work_ram(dm, sizeof(dm), ram, sizeof(ram),
                1, parent, temporary, 24, 40, &position)) return 14;
        for (unsigned j = 0; j < 3; ++j)
            if ((uint32_t)position.xyz[j] != read_be32(ram + 0x6769c + 12 + j * 4)) return 15;
        if (!nexus_v1_structure1f12_mesh_index(ram + 0x650a4, 65, &mesh_index) ||
            mesh_index != 39u || read_be32(ram + 0x6769c + 24) != 0x0606a564u ||
            !nexus_v1_structure1f12_ground_cache(temporary, &cache) ||
            read_be32(ram + 0x6a56c) != 0x0606a58cu ||
            read_be32(ram + 0x6a574) != 0x0606a5bcu ||
            read_be32(ram + 0x6a578) != 0x0606a5c8u) return 16;
        for (unsigned j = 0; j < 12; ++j)
            if ((uint32_t)cache.geometry.vertices[j / 3][j % 3] !=
                read_be32(ram + 0x6a58c + j * 4)) return 17;
        for (unsigned j = 0; j < 6; ++j)
            if (cache.geometry.face[j] != ((unsigned)ram[0x6a5bc + j * 2] << 8 |
                    ram[0x6a5bd + j * 2])) return 18;
        for (unsigned j = 0; j < 3; ++j)
            if ((uint32_t)cache.auxiliary[j] != read_be32(ram + 0x6a5c8 + j * 4)) return 19;
        {
            Nexus_V1_FloorTextureCache vertical, texture, unchanged;
            uint8_t controlled[24];
            memcpy(controlled, temporary, sizeof(controlled));
            controlled[5] = 1;
            if (!nexus_v1_structure1f12_vertical_cache(controlled, &vertical)) return 20;
            controlled[5] = 2;
            if (!nexus_v1_floor_texture_cache(controlled, &texture) ||
                vertical.flags != (texture.flags | 0x1000u) ||
                vertical.vertex_count != texture.vertex_count ||
                vertical.face_count != texture.face_count ||
                memcmp(vertical.auxiliary, texture.auxiliary, sizeof(texture.auxiliary)) ||
                memcmp(&vertical.geometry, &texture.geometry, sizeof(texture.geometry))) return 21;
            unchanged = vertical;
            if (nexus_v1_structure1f12_vertical_cache(controlled, &vertical) ||
                memcmp(&unchanged, &vertical, sizeof(vertical))) return 22;
            {
                Nexus_V1_DgnStructure3Vector v[4], n[1], cam[4];
                Nexus_V1_DgnStructure3Face f[1];
                uint16_t screen[4][2], saved_screen[4][2];
                unsigned masks[4];
                uint32_t flags[1], saved_flags[1];
                const int32_t matrix[12] = {65536,0,0,0, 0,65536,0,0, 0,0,-65536,0x50000};
                const int32_t direction[3] = {0,0,65536};
                Nexus_V1_SceneNodeProjectionBuffers p = {v,n,f,4,1,1,cam,screen,masks,4,flags,1};
                controlled[5] = 2;
                if (!nexus_v1_floor_texture_project(controlled, matrix, direction, 1,
                        0x200000, 0, 0, 160, 112, &p)) return 23;
                memcpy(saved_screen, screen, sizeof(screen));
                memcpy(saved_flags, flags, sizeof(flags));
                controlled[5] = 1;
                if (!nexus_v1_structure1f12_project(controlled, matrix, direction, 1,
                        0x200000, 0, 0, 160, 112, &p) ||
                    memcmp(saved_screen, screen, sizeof(screen)) ||
                    memcmp(saved_flags, flags, sizeof(flags)) || n[0].z != 65536) return 24;
                controlled[5] = 0;
                if (!nexus_v1_structure1f12_project(controlled, matrix, direction, 1,
                        0x200000, 0, 0, 160, 112, &p) || n[0].y != 65536 || n[0].z) return 25;
                controlled[5] = 3;
                if (nexus_v1_structure1f12_project(controlled, matrix, direction, 1,
                        0x200000, 0, 0, 160, 112, &p)) return 26;
            }
        }
        if (argc == 5) {
            Nexus_V1_DgnStructure3Vector v[4], n[1], cam[4];
            Nexus_V1_DgnStructure3Face f[1];
            uint16_t screen[4][2];
            unsigned masks[4];
            uint32_t flags[1];
            Nexus_V1_SceneNodeProjectionBuffers p = {v,n,f,4,1,1,cam,screen,masks,4,flags,1};
            Nexus_V1_SceneBankCandidateState state = {0};
            Nexus_V1_SceneDrawQueue queue = {0};
            Nexus_V1_SceneQueuedFace queued[4];
            int16_t heads[8], tails[8], links[4];
            uint8_t descriptor[10], *vram = calloc(1, 0x80000);
            const int32_t vertical[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,-0x50000};
            const int32_t horizontal[12] = {65536,0,0,0, 0,0,65536,0, 0,65536,0,-0x50000};
            const int32_t direction[3] = {0,0,65536};
            if (!vram || !read_exact(argv[4], dgn, sizeof(dgn)) ||
                !nexus_v1_scene_texture_upload(dgn, sizeof(dgn), 1, 22, 0x10000,
                    0x70000, 0, vram, 0x80000, descriptor)) { free(vram); return 27; }
            if (!verify_mesh12(parent)) { free(vram); return 43; }
            state.bounds = (Nexus_V1_SceneClipBounds){-160,160,-112,112};
            state.bank.descriptors = descriptor;
            state.bank.count = 1; state.bank.first = 22; state.bank.colour_base = 0xe000u;
            {
                Nexus_V1_SceneWindow window = {24,40,11,11};
                Nexus_V1_Structure1F12Order order[256];
                uint32_t walk[257];
                size_t graph_count, order_count, walked, model = 0, procedural = 0;
                if (!nexus_v1_title_scene_graph_from_work_ram(dgn, sizeof(dgn), ram, sizeof(ram),
                        1, 29, 45, 5, nodes, 256, &graph_count) ||
                    !nexus_v1_scene_node_walk(ram, sizeof(ram), 0x06000000u, 0x06049b10u,
                        walk, 257, &walked)) { free(vram); return 34; }
                for (size_t i = 0; i < graph_count; ++i) transforms[i].node = nodes[i];
                if (!nexus_v1_structure1f12_schedule_from_work_ram(dgn, sizeof(dgn), ram,
                        sizeof(ram), 1, &window, transforms, graph_count, order, 256, &order_count)) {
                    free(vram); return 35;
                }
                {
                    uint32_t first, total;
                    uint32_t context = read_be32(ram + 0x6457c) - 0x06000000u;
                    const uint8_t *slots = ram + (read_be32(ram + context + 0x28) - 0x06000000u);
                    const uint8_t *rows = ram + (read_be32(ram + context + 0x24) - 0x06000000u);
                    const uint8_t *grid = ram + (read_be32(ram + context + 0x14) - 0x06000000u);
                    Nexus_V1_ScenePlacement *placements = NULL;
                    size_t n = 0, textures = 0, k = 0, nodes_seen = 1;
                    if (!nexus_v1_scene_slot_layout(dgn, sizeof(dgn), &first, &total) ||
                        !nexus_v1_scene_placement_list_live_with_procedural(dgn, sizeof(dgn),
                            window.x, window.z, window.x + window.width - 1u,
                            window.z + window.height - 1u, slots, rows, grid, NULL, 0, &n) ||
                        !(placements = malloc(n * sizeof(*placements))) ||
                        !nexus_v1_scene_placement_list_live_with_procedural(dgn, sizeof(dgn),
                            window.x, window.z, window.x + window.width - 1u,
                            window.z + window.height - 1u, slots, rows, grid, placements, n, &n)) {
                        free(placements); free(vram); return 44;
                    }
                    for (size_t j = 0; j < n; ++j) {
                        const Nexus_V1_ScenePlacement *p = &placements[j];
                        if (p->family == NEXUS_V1_PLACEMENT_FLOOR_TEXTURE) ++textures;
                        else if (p->family == NEXUS_V1_PLACEMENT_STRUCTURE1F12) {
                            if (k >= order_count || order[k].record_index != p->source_index ||
                                order[k].kind != p->mesh_index || order[k].before_node != nodes_seen ||
                                order[k].before_texture != textures) {
                                free(placements); free(vram); return 45;
                            }
                            ++k;
                        } else ++nodes_seen;
                    }
                    free(placements);
                    if (k != order_count || nodes_seen != graph_count - 1u) { free(vram); return 46; }
                }
                for (size_t i = 1; i < walked; ++i) {
                    const uint8_t *raw = ram + (walk[i] - 0x06000000u);
                    if (read_be32(raw + 24) == 0x0606a564u) {
                        uint32_t first, total, context = read_be32(ram + 0x6457c) - 0x06000000u;
                        uint32_t slots = read_be32(ram + context + 0x28);
                        uint8_t temporary[24] = {0}, fields[20];
                        Nexus_V1_FloorTexturePosition position;
                        if (procedural >= order_count || order[procedural].before_node != model) {
                            free(vram); return 36;
                        }
                        if (!nexus_v1_scene_slot_layout(dgn, sizeof(dgn), &first, &total)) {
                            free(vram); return 40;
                        }
                        while (first < total && ram[(slots - 0x06000000u) + first * 20u] == 0x11u) ++first;
                        if (order[procedural].record_index >= total - first) { free(vram); return 41; }
                        {
                            uint32_t slot = slots + (first + order[procedural].record_index) * 20u;
                            const uint8_t *source = ram + (slot - 0x06000000u);
                            if (!nexus_v1_structure1f12_from_work_ram(ram, sizeof(ram), 1, slot, temporary) ||
                                !nexus_v1_structure1f12_position_from_work_ram(dm, sizeof(dm), ram,
                                    sizeof(ram), 1, parent, temporary, source[2], source[3], &position) ||
                                !nexus_v1_structure1f12_scene_node_fields(temporary, &position, fields) ||
                                memcmp(fields, raw + 4, sizeof(fields))) { free(vram); return 42; }
                        }
                        ++procedural;
                    } else {
                        if (model >= graph_count) { free(vram); return 38; }
                        if (model && model + 1u < graph_count) {
                            for (unsigned j = 0; j < 3; ++j)
                                if (read_be32(raw + 12u + j * 4u) !=
                                    (uint32_t)nodes[model].placement.position[j]) {
                                    free(vram); return 39;
                                }
                        }
                        ++model;
                    }
                }
                if (!procedural || procedural != order_count || model != graph_count) {
                    free(vram); return 37;
                }
            }
            /* The captured selector is special. Bind a retail image explicitly
             * to exercise the generated geometry and queue independently. */
            temporary[6] = 0; temporary[7] = 22;
            for (unsigned kind = 0; kind < 2; ++kind) {
                temporary[5] = (uint8_t)kind;
                if (!nexus_v1_structure1f12_project(temporary, kind ? vertical : horizontal,
                        direction, -0x100000, 0x200000, 0, 0, 160, 112, &p) ||
                    !nexus_v1_scene_draw_queue_init(&queue, heads, tails, 8, links, queued, 4) ||
                    !nexus_v1_structure1f12_queue_append(&queue, 3, temporary, 0, 22,
                        &p, &state, 1, 0, -0x60000, 16) || queue.count != 1 ||
                    !queued[0].floor_texture || queued[0].face.fill_selector != 22) {
                    fprintf(stderr, "Procedural queue failed for kind %u, count %zu\n", kind, queue.count);
                    free(vram); return 28;
                }
            }
            {
                uint32_t first, total, context = read_be32(ram + 0x6457c) - 0x06000000u;
                uint32_t slots = read_be32(ram + context + 0x28) - 0x06000000u;
                uint32_t index = (0x650b8u - slots) / 20u;
                uint8_t node[24] = {0};
                int32_t identity[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
                int32_t view[12] = {65536,0,0,0, 0,0,65536,0, 0,65536,0,0};
                Nexus_V1_FloorTexturePosition position;
                Nexus_V1_FloorTextureLiveInput live = {0};
                if (!nexus_v1_scene_slot_layout(dgn, sizeof(dgn), &first, &total)) {
                    free(vram); return 29;
                }
                while (first < total && ram[slots + first * 20u] == 0x11u) ++first;
                if (index < first || index >= total) { free(vram); return 30; }
                live.dgn = dgn; live.dgn_size = sizeof(dgn); live.dm = dm; live.dm_size = sizeof(dm);
                live.ram = ram; live.ram_size = sizeof(ram); live.verified = 1;
                live.parent_address = parent; live.record_index = index - first; live.node_index = 3;
                live.parent_world = identity; live.camera_view = view; live.direction = direction;
                live.depth_min = -0x100000; live.depth_max = 0x200000;
                live.dividend_x = 160; live.dividend_y = 112; live.backfaces_enabled = 1;
                live.near_depth = -0x60000; live.shift = 16;
                if (ram[0x650b8 + 6] != 255 ||
                    !nexus_v1_structure1f12_from_work_ram(ram, sizeof(ram), 1, 0x060650b8u, node) ||
                    !nexus_v1_structure1f12_position_from_work_ram(dm, sizeof(dm), ram, sizeof(ram),
                        1, parent, node, 24, 40, &position)) { free(vram); return 32; }
                view[3] = -position.xyz[0]; view[7] = -position.xyz[2];
                view[11] = -position.xyz[1] - 0x50000;
                state.bank.first = (uint16_t)(((unsigned)node[6] << 8) | node[7]);
                state.bank.descriptors = ram + 0x4be44u + (size_t)state.bank.first * 10u;
                if (!nexus_v1_scene_draw_queue_init(&queue, heads, tails, 8, links, queued, 4) ||
                    !nexus_v1_structure1f12_enqueue_live(&live, &p, &state, &queue) ||
                    queue.count != 1 || queued[0].face.fill_selector != 0 ||
                    queued[0].texture.descriptor_index != state.bank.first) {
                    free(vram); return 33;
                }
            }
            free(vram);
        }
        puts("Captured type-0x12 position verified");
        return 0;
    }
    if ((!moved && argc != 4) || !read_exact(argv[first], ram, sizeof(ram)) ||
        !read_exact(argv[first + 1], dm, sizeof(dm)) || !read_exact(argv[first + 2], dgn, sizeof(dgn)) ||
        nexus_v1_level_load(&level, dgn, sizeof(dgn), 1) ||
        !nexus_v1_title_scene_graph_from_work_ram(dgn, sizeof(dgn), ram, sizeof(ram),
            1, 29, moved ? 46 : 47, 5, nodes, 256, &count) || count != (moved ? 18u : 17u) ||
        !nexus_v1_scene_node_walk(ram, sizeof(ram), 0x06000000u, 0x06049b10u,
            walk, 257, &walked) || walked != count + 1 ||
        !nexus_v1_title_scene_resolve_live_nodes(nodes, count, ram, sizeof(ram), 1,
            dm, sizeof(dm), &level, dgn, sizeof(dgn), &root, &directory) ||
        root != 0x06049b10u || (!moved && directory != 0x060d2288u) ||
        !nexus_v1_title_scene_bind_live_nodes(nodes, count, ram, sizeof(ram), 1,
            root, directory, &level, dgn, sizeof(dgn), addresses, 256)) return 1;
    for (size_t i = 0; i < count; ++i) {
        if (addresses[i] != walk[i + 1]) return 2;
        transforms[i].node = nodes[i];
    }
    if (moved) {
        /* Captured slot 37, checked against the SH-2 initializer. */
        static const uint8_t expected[24] = {
            0,0,0,0,0,0,1,0x4c, 0x60,0xa8,0,0,0,0x50,0,0x50,
            0,0,0,0,0,0,0xff,0xff
        };
        uint8_t temporary[24] = {0};
        Nexus_V1_Structure1F12Placement placements[4];
        size_t found = 0;
        uint32_t context = read_be32(ram + 0x6457c) - 0x06000000u;
        const uint8_t *slots = ram + (read_be32(ram + context + 0x28) - 0x06000000u);
        const uint8_t *rows = ram + (read_be32(ram + context + 0x24) - 0x06000000u);
        const uint8_t *grid = ram + (read_be32(ram + context + 0x14) - 0x06000000u);
        if (!nexus_v1_structure1f12_initialize(ram + 0x650b8, 0x14c, 9, temporary) ||
            memcmp(temporary, expected, sizeof(expected))) return 11;
        temporary[20] = 1;
        if (nexus_v1_structure1f12_initialize(ram + 0x650b8, 0x14c, 9, temporary)) return 12;
        if (!nexus_v1_structure1f12_list_live(dgn, sizeof(dgn), 0, 0, 63, 63,
                slots, rows, grid, placements, 4, &found) || found != 4 ||
            !nexus_v1_structure1f12_list_live(dgn, sizeof(dgn), 24, 40, 24, 40,
                slots, rows, grid, placements, 4, &found) || found != 1 ||
            placements[0].slot_index != 37 || placements[0].source_index != 1 ||
            placements[0].kind != 0 || memcmp(placements[0].record, ram + 0x650b8, 16)) return 13;
    }
    if (!check_projections(addresses, count, directory)) return 9;
    scene.nodes = transforms;
    scene.node_count = count;
    scene.work_ram_high = ram;
    scene.work_ram_size = sizeof(ram);
    scene.work_ram_scene_verified = 1;
    scene.level = &level;
    scene.dgn = dgn;
    scene.dgn_size = sizeof(dgn);
    nexus_v1_scene_resolve_render_binding(&scene, dm, sizeof(dm));
    if (scene.live_scene_root != root || scene.live_scene_directory != directory) return 3;
    scene.live_scene_root = scene.live_scene_directory = 0;
    transforms[1].node.placement.position[0] ^= 1;
    nexus_v1_scene_resolve_render_binding(&scene, dm, sizeof(dm));
    if (scene.live_scene_root || scene.live_scene_directory) return 4;
    transforms[1].node.placement.position[0] ^= 1;
    ram[directory - 0x06000000u + 4] ^= 1;
    nexus_v1_scene_resolve_render_binding(&scene, dm, sizeof(dm));
    if (scene.live_scene_root || scene.live_scene_directory) return 5;
    printf("%zu live gameplay nodes and relocated LEV01 directory verified\n", count);
    return 0;
}
