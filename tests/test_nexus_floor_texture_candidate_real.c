#include "nexus_v1_floor_texture_project.h"
#include "nexus_v1_scene_texture_upload.h"
#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_scene_placement_list.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t read_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static void write_long(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24); p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8); p[3] = (uint8_t)value;
}

static uint8_t *read_verified(const char *path, size_t size, uint64_t expected)
{
    FILE *f = fopen(path, "rb");
    uint8_t *data = malloc(size);
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!f || !data || fread(data, 1, size, f) != size || fgetc(f) != EOF) {
        if (f) fclose(f);
        free(data);
        return NULL;
    }
    fclose(f);
    for (size_t i = 0; i < size; ++i) hash = (hash ^ data[i]) * UINT64_C(1099511628211);
    if (hash != expected) { free(data); return NULL; }
    return data;
}

int main(void)
{
    const char *rp = getenv("FIRESTAFF_NEXUS_SLOT_LEVEL08_RAM");
    const char *dp = getenv("FIRESTAFF_NEXUS_SLOT_LEVEL08");
    const char *mp = getenv("FIRESTAFF_NEXUS_DM_BIN");
    uint8_t *ram, *dgn, *dm, *vram;
    int ok = 0;
    if (!rp || !dp || !mp) return 77;
    ram = read_verified(rp, 0x100000, UINT64_C(0x771b5f84d4f78f6e));
    dgn = read_verified(dp, 303104, UINT64_C(0x48eb598f0abaa771));
    dm = read_verified(mp, 555144, UINT64_C(0x8d82bb551f4c5b67));
    vram = calloc(1, 0x80000);
    if (!ram || !dgn || !dm || !vram) goto done;
    {
        uint32_t context = read_long(ram + 0x6457c);
        const uint8_t *ctx, *slots, *rows, *grid;
        Nexus_V1_ScenePlacement ordinary[64], ordered[64];
        size_t a, b, j = 0, textures = 0;
        if (context < 0x06000000u || context > 0x060fffd4u) goto done;
        ctx = ram + context - 0x06000000u;
        if (read_long(ctx + 0x28) != 0x06064dd4u ||
            read_long(ctx + 0x24) != 0x060d6808u ||
            read_long(ctx + 0x14) != 0x060ce7b8u) goto done;
        slots = ram + 0x64dd4; rows = ram + 0xd6808; grid = ram + 0xce7b8;
        if (!nexus_v1_scene_placement_list_live(dgn, 303104, 41, 21, 41, 22,
                slots, rows, grid, ordinary, 64, &a) ||
            !nexus_v1_scene_placement_list_live_with_textures(dgn, 303104, 41, 21, 41, 22,
                slots, rows, grid, ordered, 64, &b) || b != a + 2u) goto done;
        for (size_t i = 0; i < b; ++i) {
            if (ordered[i].family == NEXUS_V1_PLACEMENT_FLOOR_TEXTURE) {
                if (ordered[i].source_index != 4u + textures || ordered[i].mesh_index != 22u)
                    goto done;
                ++textures;
            } else {
                if (j >= a || ordered[i].family != ordinary[j].family ||
                    ordered[i].source_index != ordinary[j].source_index) goto done;
                ++j;
            }
        }
        if (j != a || textures != 2u) goto done;
        {
            Nexus_V1_TitleSceneNode graph[64];
            Nexus_V1_TitleSceneTransform transforms[64] = {0};
            Nexus_V1_FloorTextureOrder schedule[2], saved[2];
            Nexus_V1_SceneWindow window = {40, 21, 3, 3};
            size_t graph_count, ordered_count, schedule_count;
            if (!nexus_v1_scene_placement_list_live_with_textures(dgn, 303104,
                    40, 21, 42, 23, slots, rows, grid, ordered, 64, &ordered_count) ||
                !nexus_v1_title_scene_graph_from_work_ram(dgn, 303104, ram, 0x100000, 1,
                    41, 22, 1, graph, 64, &graph_count)) goto done;
            for (size_t i = 0; i < graph_count; ++i) transforms[i].node = graph[i];
            if (!nexus_v1_floor_texture_schedule(ordered, ordered_count, transforms,
                    graph_count, NULL, 0, &schedule_count) || schedule_count != 2u ||
                !nexus_v1_floor_texture_schedule(ordered, ordered_count, transforms,
                    graph_count, schedule, 2, &schedule_count) ||
                schedule[0].record_index != 4u || schedule[1].record_index != 5u ||
                schedule[0].before_node > schedule[1].before_node ||
                schedule[1].before_node >= graph_count) goto done;
            memcpy(saved, schedule, sizeof(saved));
            if (!nexus_v1_floor_texture_schedule_from_work_ram(dgn, 303104, ram, 0x100000,
                    1, &window, transforms, graph_count, schedule, 2, &schedule_count) ||
                schedule_count != 2u || memcmp(saved, schedule, sizeof(saved))) goto done;
            if (nexus_v1_floor_texture_schedule(ordered, ordered_count, transforms,
                    graph_count, schedule, 1, &schedule_count) ||
                memcmp(saved, schedule, sizeof(saved))) goto done;
            {
                Nexus_V1_FloorTextureBinding binding;
                Nexus_V1_SceneCamera previous, camera;
                Nexus_V1_SceneWindow selected;
                int32_t identity[12], position[3] = {41 * 0x14000 + 0xa000, 0,
                    22 * 0x14000 + 0xa000};
                size_t transformed_count;
                nexus_v1_scene_initial_parent(identity);
                if (!nexus_v1_scene_camera_decode(ram + 0x9707c, 0x100000 - 0x9707c, &previous) ||
                    !nexus_v1_scene_live_transforms_from_work_ram(dgn, 303104, ram, 0x100000,
                        1, 1, &previous, position, previous.angles, 0, 0, dm, 555144,
                        identity, identity, &camera, &selected, transforms, 64, &transformed_count) ||
                    !nexus_v1_floor_texture_bind(dgn, 303104, dm, 555144, ram, 0x100000, 1,
                        &selected, transforms, transformed_count, &camera, identity, identity,
                        schedule, 2, &binding) || binding.render.count != 2u ||
                    binding.render.live.parent_world != binding.parent_world ||
                    binding.render.live.camera_view != binding.camera_view) goto done;
                transforms[0].world[0] ^= 1;
                if (nexus_v1_floor_texture_bind(dgn, 303104, dm, 555144, ram, 0x100000, 1,
                        &selected, transforms, transformed_count, &camera, identity, identity,
                        schedule, 2, &binding)) goto done;
            }
        }
    }
    for (unsigned slot = 23; slot <= 24; ++slot) {
        const uint8_t *s = ram + 0x64dd4 + 20u * slot;
        uint8_t temp[24] = {0}, descriptor[10];
        uint16_t selector, base;
        Nexus_V1_FloorTexturePlacement placement;
        Nexus_V1_DgnStructure3Vector vertices[4], normals[1], camera[4];
        Nexus_V1_DgnStructure3Face faces[1];
        uint16_t screen[4][2] = {{0}};
        unsigned masks[4];
        uint32_t flags[1];
        Nexus_V1_SceneNodeProjectionBuffers p = {vertices, normals, faces, 4, 1, 1,
            camera, screen, masks, 4, flags, 1};
        Nexus_V1_SceneBankCandidateState state = {0};
        Nexus_V1_FloorTextureCandidate candidate, saved;
        const int32_t matrix[12] = {65536,0,0,0, 0,65536,0,0, 0,0,-65536,0x50000};
        const int32_t direction[3] = {0,0,65536};
        if (!nexus_v1_floor_texture_live(dgn, 303104, slot-19u, s, &placement) ||
            !nexus_v1_floor_texture_node_from_work_ram(ram, 0x100000, 1,
                0x06064dd4u + 20u*slot, temp)) goto done;
        selector = (uint16_t)((temp[6] << 8) | temp[7]);
        base = (uint16_t)(selector - placement.image_id);
        if (!nexus_v1_scene_texture_upload(dgn, 303104, 1, placement.image_id,
                0x10000, 0x70000, 0, vram, 0x80000, descriptor)) goto done;
        state.bounds = (Nexus_V1_SceneClipBounds){-160,160,-112,112};
        state.bank.descriptors = descriptor;
        state.bank.count = 1;
        state.bank.first = selector;
        state.bank.colour_base = 0xe000u;
        if (!nexus_v1_floor_texture_project(temp, matrix, direction, 1, 0x200000,
                0, 0, 160, 112, &p) ||
            !nexus_v1_floor_texture_candidate(temp, &placement, base, &p, &state, &candidate) ||
            !candidate.source_face_valid || candidate.source_face.fill_selector != placement.image_id ||
            candidate.candidate.texture.descriptor_index != selector) goto done;
        saved = candidate;
        if (nexus_v1_floor_texture_candidate(temp, &placement, (uint16_t)(base+1u), &p,
                &state, &candidate) || memcmp(&saved, &candidate, sizeof(candidate))) goto done;
        {
            const int32_t negative_view[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,-0x50000};
            int16_t heads[8], tails[8], links[4];
            Nexus_V1_SceneQueuedFace queued[4];
            Nexus_V1_SceneDrawQueue queue;
            if (!nexus_v1_floor_texture_project(temp, negative_view, direction, -0x100000,
                    0x200000, 0, 0, 160, 112, &p) ||
                !nexus_v1_scene_draw_queue_init(&queue, heads, tails, 8, links, queued, 4) ||
                !nexus_v1_floor_texture_queue_append(&queue, 3, temp, &placement, base, &p,
                    &state, 1, 0, -0x60000, 16) || queue.count != 1 ||
                !queued[0].floor_texture || queued[0].face.fill_selector != placement.image_id ||
                queued[0].texture.descriptor_index != selector) goto done;
            {
                Nexus_V1_SceneVdp1WordSurface *a = calloc(1, sizeof(*a));
                Nexus_V1_SceneVdp1WordSurface *b = calloc(1, sizeof(*b));
                Nexus_V1_SceneVdp1WordSurface *scratch = calloc(1, sizeof(*scratch));
                uint8_t *bank_bytes = calloc((size_t)selector + 1u, 10u);
                uint8_t *pixels = malloc(0x80000), *packed = malloc(0x80000);
                uint8_t *vram_le = calloc(1, 0x80000);
                Nexus_V1_SceneVdp1RasterWorkspace ws = {pixels, 0x80000, packed, 0x80000};
                Nexus_V1_SceneVdp1RasterState rs = {0};
                Nexus_V1_SceneVdp1PacketState ps = {0};
                Nexus_V1_SceneVdp1RasterReceipt single;
                Nexus_V1_SceneVdp1BatchReceipt batch;
                Nexus_V1_SceneVdp1Bank bank, local;
                int rendered = 0;
                if (a && b && scratch && bank_bytes && pixels && packed && vram_le) {
                    memcpy(bank_bytes + (size_t)selector * 10u, descriptor, 10);
                    bank = (Nexus_V1_SceneVdp1Bank){bank_bytes, (size_t)selector + 1u, 0,
                        0x70000, vram, 0x80000};
                    local = bank;
                    local.descriptors += (size_t)base * 10u;
                    local.count -= base;
                    local.first = base;
                    rs.state_verified = rs.source_palette_active = rs.single_density = 1;
                    rs.local_x = 160; rs.local_y = 112;
                    rs.sys_clip_h = rs.user_clip_x1 = 319;
                    rs.sys_clip_v = rs.user_clip_y1 = 223;
                    rs.user_clip_verified = rs.even_odd_verified = rs.vram_verified = 1;
                    rs.vram_le = vram_le; rs.vram_size = 0x80000;
                    memset(a->command_owner, 0xff, sizeof(a->command_owner));
                    memset(b->command_owner, 0xff, sizeof(b->command_owner));
                    rendered = nexus_v1_scene_vdp1_rasterize_bank_words(b, dgn, 303104, 1,
                        &queued[0].face, &queued[0].texture, &local, &ps, &rs, &ws, &single) &&
                        single.pixels_written > 0 &&
                        nexus_v1_scene_vdp1_rasterize_queue(a, scratch, dgn, 303104, 1,
                            &bank, &queue, 3, 0, 0, &ps, &rs, &ws, &batch) &&
                        batch.commands == 1 && !memcmp(a, b, sizeof(*a));
                }
                free(vram_le); free(packed); free(pixels); free(bank_bytes);
                free(scratch); free(b); free(a);
                if (!rendered) goto done;
            }
        }
        {
            /* The captured slots lie outside the captured window. Select a
             * controlled window and flat bounds around the real slot data. */
            uint8_t *controlled = malloc(0x100000);
            Nexus_V1_FloorTexturePosition position;
            Nexus_V1_FloorTextureLiveInput input = {0};
            int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
            const int32_t camera_view[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
            int16_t heads[8], tails[8], links[4];
            Nexus_V1_SceneQueuedFace queued[4];
            Nexus_V1_SceneDrawQueue queue;
            int admitted = 0;
            if (controlled) {
                uint32_t grid;
                memcpy(controlled, ram, 0x100000);
                grid = read_long(controlled + 0xc8014);
                if (grid >= 0x06000000u && grid <= 0x060f8000u) {
                    for (unsigned z = 21; z <= 22; ++z) {
                        uint8_t *cell = controlled + (grid - 0x06000000u) + (z*64u+41u)*8u;
                        cell[1] &= (uint8_t)~0x20u;
                        cell[4] &= (uint8_t)~0x40u;
                    }
                    write_long(controlled + 0x64640, 41);
                    write_long(controlled + 0x64644, 21);
                    write_long(controlled + 0x64648, 1);
                    write_long(controlled + 0x6464c, 2);
                    write_long(controlled + 0xfd018, 0x060fd100);
                    write_long(controlled + 0xfd108, 0x060fd200);
                    memset(controlled + 0xfd200, 0, 96);
                    if (nexus_v1_floor_texture_position_from_work_ram(
                            dm, 555144, controlled, 0x100000, 1, 0x060fd000,
                            temp, placement.grid_x, placement.grid_z, &position)) {
                        parent[3] = -position.xyz[0];
                        parent[7] = -position.xyz[1];
                        parent[11] = -position.xyz[2] - 0x50000;
                        input.dgn = dgn; input.dgn_size = 303104;
                        input.dm = dm; input.dm_size = 555144;
                        input.ram = controlled; input.ram_size = 0x100000; input.verified = 1;
                        input.parent_address = 0x060fd000; input.record_index = slot - 19u;
                        input.node_index = 3; input.parent_world = parent;
                        input.camera_view = camera_view; input.direction = direction;
                        input.depth_min = -0x100000; input.depth_max = 0x200000;
                        input.dividend_x = 160; input.dividend_y = 112;
                        input.backfaces_enabled = 1; input.near_depth = -0x60000; input.shift = 16;
                        admitted = nexus_v1_scene_draw_queue_init(&queue, heads, tails, 8,
                            links, queued, 4) && nexus_v1_floor_texture_enqueue_live(&input,
                            &p, &state, &queue) && queue.count == 1 && queued[0].floor_texture &&
                            queued[0].face.fill_selector == placement.image_id;
                    }
                }
            }
            free(controlled);
            if (!admitted) goto done;
        }
    }
    ok = 1;
done:
    free(vram);
    free(dm);
    free(dgn);
    free(ram);
    if (!ok) fprintf(stderr, "Floor texture candidate verification failed\n");
    return ok ? 0 : 1;
}
