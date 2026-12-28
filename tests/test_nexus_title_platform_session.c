/* Retail platform-to-session integration probe. Input is supplied by the
 * verification script after the platform bootstrap has completed. */
#include "nexus_v1_title_session.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_title_camera_seed.h"
#include "nexus_v1_title_capture_source.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_scene_bounds_walk.h"
#include "nexus_v1_scene_camera.h"
#include "nexus_v1_scene_flush_plan.h"
#include "nexus_v1_relocated_scene_directory.h"
#include "nexus_v1_scene_packet_plan.h"
#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_title_menu_layout.h"
#include "asset_find_by_hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned count; int fail; } OuterPrefixProbe;

static int title_outer_prefix_probe(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    OuterPrefixProbe *probe = context;
    (void)ram;
    /* The session owns these transfers and also reports them to the host. */
    if (size == 0x100000u &&
        (event->call == 0x06023080U || event->call == 0x0603f644U))
        return !(probe->fail == 2 && event->call == 0x06023080U);
    if (size != 0x100000u || probe->count >= 2 ||
        event->call != (probe->count ? 0x0601ebceU : 0x0601ec24U)) return 0;
    ++probe->count;
    return probe->fail != 1 || probe->count != 2;
}

static int verify_title_outer_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state)
{
    const uint8_t *current = title->scene_binding->scene->work_ram_high;
    uint8_t *original = malloc(0x100000u), *seed = malloc(0x100000u);
    Nexus_V1_TitleFrameResult frame;
    OuterPrefixProbe probe = {0, 1};
    int triggered = -1, ok = 0;
    if (!original || !seed) goto done;
    memcpy(original, current, 0x100000u);
    memcpy(seed, original, 0x100000u);
    memset(seed + 0x80c8c, 0, 4);
    memset(seed + 0x82d54, 0, 4);
    memset(seed + 0x82d58, 0, 4);
    seed[0x82d5a] = 5;
    seed[0x82d5b] = 0x27;
    if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, state))
        goto done;
    if (nexus_v1_title_session_step_outer_frame(title, state, 1, 0, 0, 1,
            title_outer_prefix_probe, &probe, &triggered, &frame) ||
        probe.count != 2 || triggered != -1 ||
        memcmp(title->scene_binding->scene->work_ram_high, seed, 0x100000u)) goto restore;
    /* Failure in the state handler must roll back the completed prefix too. */
    probe = (OuterPrefixProbe){0, 2};
    if (nexus_v1_title_session_step_outer_frame(title, state, 1, 0, 0, 1,
            title_outer_prefix_probe, &probe, &triggered, &frame) ||
        probe.count != 2 || triggered != -1 ||
        memcmp(title->scene_binding->scene->work_ram_high, seed, 0x100000u)) goto restore;
    probe = (OuterPrefixProbe){0, 0};
    if (!nexus_v1_title_session_step_outer_frame(title, state, 1, 0, 0, 1,
            title_outer_prefix_probe, &probe, &triggered, &frame) ||
        triggered != 1 || probe.count != 2 || frame.source_state != 0 ||
        !frame.processed) goto restore;
    current = title->scene_binding->scene->work_ram_high;
    if (current[0x82d57] != 1 || current[0x82d5a] != 5 ||
        current[0x82d5b] != 0x28 || current[0x82d1b] != 1) goto restore;
    if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, state))
        goto restore;
    triggered = -1;
    if (!nexus_v1_title_session_step_outer_idle_frame(title, state, 1, 0, 0,
            &triggered, &frame) || triggered != 1 || !frame.processed ||
        title->scene_binding->scene->work_ram_high[0x82d57] != 1) goto restore;
    ok = 1;
restore:
    if (!nexus_v1_title_session_update_from_work_ram(title, original, 0x100000u, 1, state))
        ok = 0;
done:
    free(seed);
    free(original);
    return ok;
}

typedef struct {
    int calls, accept, valid;
} TitleMapProbe;

/* Count requests handled by the retail callback's idle branch. */
static int observe_bounds_callback(void *context, uint8_t *ram, size_t size,
    const Nexus_V1_SceneBoundsDispatch *dispatch)
{
    size_t *calls = context;
    if (!nexus_v1_scene_bounds_title_callback_idle(NULL, ram, size, dispatch))
        return 0;
    ++*calls;
    return 1;
}

static int title_session_test_signed_bounds(const uint8_t *minimum, const uint8_t *maximum)
{
    uint32_t a = ((uint32_t)minimum[0] << 24) | ((uint32_t)minimum[1] << 16) |
        ((uint32_t)minimum[2] << 8) | minimum[3];
    uint32_t b = ((uint32_t)maximum[0] << 24) | ((uint32_t)maximum[1] << 16) |
        ((uint32_t)maximum[2] << 8) | maximum[3];
    return (a ^ UINT32_C(0x80000000)) < (b ^ UINT32_C(0x80000000));
}

static Nexus_V1_SceneVdp1WordSurface title_reference_surface, title_plan_surface, title_plan_scratch;

static int title_test_packet_row(const uint8_t *packet, const uint8_t *row,
    const uint8_t *dgn, size_t dgn_size,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1RasterState *state,
    uint32_t colour_base, size_t *pixels)
{
    static uint8_t decoded[504 * 255 * 2], packed[504 * 255 * 2];
    Nexus_V1_SceneVdp1RasterWorkspace workspace = {decoded, sizeof(decoded), packed, sizeof(packed)};
    Nexus_V1_DgnStructure3Face face = {0};
    Nexus_V1_SceneVdp1RasterReceipt receipt;
    if (!packet || !row || !state) return 0;
    for (unsigned i = 0; i < 4; ++i)
        face.vertex_indexes[i] = (uint16_t)(((unsigned)row[i*2u] << 8) | row[i*2u+1u]);
    face.flags = row[8]; face.raw_byte_9 = row[9];
    face.fill_selector = (uint16_t)(((unsigned)row[10] << 8) | row[11]);
    face.triangle = face.vertex_indexes[2] == face.vertex_indexes[3];
    if (nexus_v1_scene_vdp1_rasterize_bank_relocated_packet_words(&title_reference_surface, dgn, (int)dgn_size,
            1, &face, packet, 32, colour_base + 1u,
            bank, state, &workspace, &receipt)) return 0;
    int ok = nexus_v1_scene_vdp1_rasterize_bank_relocated_packet_words(&title_reference_surface, dgn,
        (int)dgn_size, 1, &face, packet, 32, colour_base,
        bank, state, &workspace, &receipt);
    if (ok) *pixels += (size_t)receipt.pixels_written;
    return ok;
}

static int verify_title_bounds_walk(const uint8_t *high, const uint8_t *dm, size_t dm_size,
    const int32_t parent[12], const uint8_t *dgn, size_t dgn_size, uint32_t directory,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1RasterState *raster)
{
    Nexus_V1_SceneTransform nodes[256];
    Nexus_V1_SceneCamera camera;
    int32_t view[12];
    uint8_t *scene = malloc(0x100000u), *ordered = malloc(0x100000u), *frame = malloc(0x100000u);
    size_t count = 0, processed = 0, calls = 0, ordered_calls = 0, meshes = 0;
    size_t frame_count = 0, frame_calls = 0;
    int ok = 0;
    if (!scene || !ordered || !frame || !nexus_v1_scene_camera_decode(high + 0x9707c, 36, &camera) ||
        !nexus_v1_scene_camera_transform(&camera, dm, dm_size, parent, view) ||
        !nexus_v1_scene_node_transforms(high, 0x100000u, 0x06000000u, 0x06049b10u,
            dm, dm_size, parent, nodes, 256, &count)) goto done;
    memcpy(scene, high, 0x100000u);
    if (nexus_v1_scene_camera_publish_bounds(scene, 0x100000u, 0, dm, dm_size, parent) ||
        memcmp(scene, high, 0x100000u) ||
        !nexus_v1_scene_camera_publish_bounds(scene, 0x100000u, 1, dm, dm_size, parent)) goto done;
    for (size_t i = 0; i < 12; ++i) {
        uint32_t v = (uint32_t)view[i];
        const uint8_t *p = scene + 0x969d4 + 4*i;
        if (p[0] != (uint8_t)(v >> 24) || p[1] != (uint8_t)(v >> 16) ||
            p[2] != (uint8_t)(v >> 8) || p[3] != (uint8_t)v) goto done;
    }
    if (!nexus_v1_scene_depth_begin(scene, 0x100000u, 1)) goto done;
    memcpy(frame, scene, 0x100000u);
    frame_count = 99;
    if (nexus_v1_scene_bounds_render_frame(frame, 0x100000u, 1, dm, dm_size,
            0x060ffffcu, parent, parent, observe_bounds_callback, &frame_calls, &frame_count) ||
        frame_count != 99 || memcmp(frame, scene, 0x100000u)) goto done;
    frame_count = 0;
    if (!nexus_v1_scene_bounds_render_frame(frame, 0x100000u, 1, dm, dm_size,
            0x06049b10u, parent, parent, observe_bounds_callback, &frame_calls, &frame_count)) {
        fprintf(stderr, "Retail bounds frame setup failed\n");
        goto done;
    }
    {
        Nexus_V1_ScenePacketOrigin *origins = malloc(16384u * sizeof(*origins));
        size_t origin_count = 0, recorded_count = 0, recorded_calls = 0;
        if (!origins) goto done;
        memcpy(ordered, scene, 0x100000u);
        if (nexus_v1_scene_bounds_render_frame_recorded(ordered, 0x100000u, 1, dm,
                dm_size, 0x06049b10u, parent, parent, observe_bounds_callback,
                &recorded_calls, &recorded_count, origins, 0, &origin_count) ||
            memcmp(ordered, scene, 0x100000u) || origin_count || recorded_count ||
            !nexus_v1_scene_bounds_render_frame_recorded(ordered, 0x100000u, 1, dm,
                dm_size, 0x06049b10u, parent, parent, observe_bounds_callback,
                &recorded_calls, &recorded_count, origins, 16384u, &origin_count) ||
            !origin_count || recorded_count != frame_count || memcmp(ordered, frame, 0x100000u)) {
            free(origins);
            fprintf(stderr, "Retail title packet origin recording failed\n");
            goto done;
        }
        {
            size_t packets = 0;
            uint32_t *addresses = NULL;
            if (!nexus_v1_scene_bucket_sequence(ordered, 0x100000u, 1, NULL, 0, &packets) ||
                packets != origin_count || !(addresses = malloc(packets * sizeof(*addresses))) ||
                !nexus_v1_scene_bucket_sequence(ordered, 0x100000u, 1, addresses, packets, &packets)) {
                free(addresses);
                free(origins);
                goto done;
            }
            for (size_t i = 0; i < packets; ++i) {
                size_t matches = 0;
                for (size_t j = 0; j < origin_count; ++j)
                    matches += addresses[i] == origins[j].command_address;
                if (matches != 1) {
                    free(addresses);
                    free(origins);
                    goto done;
                }
            }
            free(addresses);
        }
        {
            size_t payload_offset = (size_t)(((unsigned)dgn[28] << 8) | dgn[29]) * 2048u;
            size_t payload_size = ((size_t)dgn[32] << 24) | ((size_t)dgn[33] << 16) |
                ((size_t)dgn[34] << 8) | dgn[35];
            uint16_t material_base = (uint16_t)(((unsigned)high[0x49b0a] << 8) | high[0x49b0b]);
            size_t bound = 0, relocated = 0;
            Nexus_V1_SceneBoundPacket *plan = malloc(origin_count * sizeof(*plan));
            size_t planned = 0, planned_bound = 0, external = 0, changed = 0, grid_bound = 0;
            size_t textured = 0, flat = 0, other = 0, raster_bound = 0, raster_grid = 0, pixels = 0;
            uint32_t colour_base = ((uint32_t)ordered[0x968bc] << 24) |
                ((uint32_t)ordered[0x968bd] << 16) | ((uint32_t)ordered[0x968be] << 8) | ordered[0x968bf];
            memset(&title_reference_surface, 0, sizeof(title_reference_surface));
            memset(title_reference_surface.command_owner, 0xff, sizeof(title_reference_surface.command_owner));
            title_plan_surface = title_reference_surface;
            if (payload_size < 12u || payload_offset > dgn_size || payload_size > dgn_size - payload_offset) {
                free(plan);
                free(origins);
                goto done;
            }
            if (!plan || !nexus_v1_scene_packet_plan(ordered, 0x100000u, 1, directory,
                    dgn + payload_offset, payload_size, material_base, origins, origin_count,
                    plan, origin_count, &planned) || planned != origin_count) {
                free(plan);
                free(origins);
                goto done;
            }
            for (size_t i = 0; i < planned; ++i) {
                uint32_t address = plan[i].origin.command_address;
                if (address < 0x06000000u || address > 0x060fffe0u ||
                    memcmp(plan[i].packet, ordered + (address - 0x06000000u), 32)) {
                    free(plan);
                    free(origins);
                    goto done;
                }
                planned_bound += plan[i].ownership == NEXUS_SCENE_DIRECTORY_BOUND;
                external += plan[i].ownership == NEXUS_SCENE_DIRECTORY_EXTERNAL;
                changed += plan[i].ownership == NEXUS_SCENE_DIRECTORY_INVALID;
                unsigned type = plan[i].packet[1] & 15u;
                textured += type == 2u;
                flat += type == 4u;
                other += type != 2u && type != 4u;
                if (type == 2u && plan[i].ownership == NEXUS_SCENE_DIRECTORY_BOUND) {
                    Nexus_V1_SceneVdp1RasterState draw_state = *raster;
                    draw_state.command_index = (uint16_t)i;
                    if (plan[i].owner.payload_face_offset <= payload_size - 12u)
                        raster_bound += title_test_packet_row(plan[i].packet,
                            dgn + payload_offset + plan[i].owner.payload_face_offset,
                            dgn, dgn_size, bank, &draw_state, colour_base, &pixels) != 0;
                }
                if (plan[i].ownership == NEXUS_SCENE_DIRECTORY_EXTERNAL) {
                    Nexus_V1_TitleGridFaceOwner grid;
                    if (nexus_v1_title_scene_grid_face_bind(dgn, dgn_size, dm, dm_size, 1,
                            ordered, 0x100000u, plan[i].origin.scene_node,
                            plan[i].origin.face_address, &grid)) {
                        if (!grid_bound) {
                            size_t offset = plan[i].origin.face_address - 0x06000000u;
                            ordered[offset + 11u] ^= 1u;
                            int accepted = nexus_v1_title_scene_grid_face_bind(dgn, dgn_size,
                                dm, dm_size, 1, ordered, 0x100000u, plan[i].origin.scene_node,
                                plan[i].origin.face_address, &grid);
                            ordered[offset + 11u] ^= 1u;
                            if (accepted) {
                                free(plan);
                                free(origins);
                                goto done;
                            }
                        }
                        if (nexus_v1_title_scene_grid_face_bind(dgn, dgn_size, dm, dm_size, 1,
                                ordered, 0x100000u, plan[i].origin.scene_node,
                                plan[i].origin.face_address + 1u, &grid)) {
                            free(plan);
                            free(origins);
                            goto done;
                        }
                        if (type == 2u && !(grid.selector & 0x3800u)) {
                            uint8_t row[12];
                            Nexus_V1_SceneVdp1RasterState draw_state = *raster;
                            memcpy(row, ordered + (plan[i].origin.face_address - 0x06000000u), 12);
                            row[10] = (uint8_t)((grid.selector & 0x7ffu) >> 8);
                            row[11] = (uint8_t)grid.selector;
                            draw_state.command_index = (uint16_t)i;
                            raster_grid += title_test_packet_row(plan[i].packet, row, dgn, dgn_size,
                                bank, &draw_state, colour_base, &pixels) != 0;
                        }
                        ++grid_bound;
                    }
                }
            }
            printf("Title packet owners: %zu bound, %zu external (%zu grid), %zu changed or invalid. "
                "Commands: %zu textured, %zu flat, %zu other. Bank raster: %zu + %zu grid, %zu writes\n",
                planned_bound, external, grid_bound, changed, textured, flat, other, raster_bound, raster_grid, pixels);
            if (grid_bound != external || raster_bound != planned_bound || raster_grid != grid_bound || !pixels) {
                free(plan);
                free(origins);
                goto done;
            }
            if (origin_count > 1u) {
                uint32_t saved_address = origins[1].command_address;
                size_t unchanged = 99;
                origins[1].command_address = origins[0].command_address;
                int accepted = nexus_v1_scene_packet_plan(ordered, 0x100000u, 1, directory,
                    dgn + payload_offset, payload_size, material_base, origins, origin_count,
                    plan, origin_count, &unchanged);
                origins[1].command_address = saved_address;
                if (accepted || unchanged != 99) {
                    free(plan);
                    free(origins);
                    goto done;
                }
            }
            {
                static uint8_t decoded[504 * 255 * 2], packed[504 * 255 * 2];
                Nexus_V1_SceneVdp1RasterWorkspace workspace = {decoded, sizeof(decoded), packed, sizeof(packed)};
                Nexus_V1_SceneVdp1RasterState draw = *raster;
                Nexus_V1_SceneVdp1BatchReceipt receipt = {0};
                draw.command_index = 0;
                if (nexus_v1_title_rasterize_recorded_packets(&title_plan_surface, &title_plan_scratch,
                        ordered, 0x100000u, 0, directory, dgn, dgn_size, dm, dm_size, origins,
                        origin_count, bank, &draw, &workspace, &receipt) || receipt.commands ||
                    !nexus_v1_title_rasterize_recorded_packets(&title_plan_surface, &title_plan_scratch,
                        ordered, 0x100000u, 1, directory, dgn, dgn_size, dm, dm_size, origins,
                        origin_count, bank, &draw, &workspace, &receipt) ||
                    receipt.commands != origin_count || receipt.pixels_written != pixels ||
                    memcmp(&title_plan_surface, &title_reference_surface, sizeof(title_plan_surface))) {
                    free(plan);
                    free(origins);
                    fprintf(stderr, "Recorded title raster differs from individual packet draws\n");
                    goto done;
                }
                {
                    Nexus_V1_SceneVdp1BatchReceipt saved = receipt;
                    uint32_t address = origins[origin_count - 1u].face_address;
                    origins[origin_count - 1u].face_address = address + 1u;
                    int accepted = nexus_v1_title_rasterize_recorded_packets(&title_plan_surface,
                        &title_plan_scratch, ordered, 0x100000u, 1, directory, dgn, dgn_size,
                        dm, dm_size, origins, origin_count, bank, &draw, &workspace, &receipt);
                    origins[origin_count - 1u].face_address = address;
                    if (accepted || memcmp(&receipt, &saved, sizeof(saved)) ||
                        memcmp(&title_plan_surface, &title_reference_surface, sizeof(title_plan_surface))) {
                        free(plan);
                        free(origins);
                        goto done;
                    }
                }
            }
            free(plan);
            for (size_t i = 0; i < origin_count; ++i) {
                Nexus_V1_RelocatedFaceOwner owner;
                Nexus_SceneDirectoryResult result = nexus_v1_relocated_scene_face_bind(ordered,
                    0x100000u, 0x06000000u, directory, dgn + payload_offset, payload_size,
                    origins[i].scene_node, origins[i].face_address, material_base, &owner);
                if (result == NEXUS_SCENE_DIRECTORY_BOUND) {
                    const uint8_t *source;
                    unsigned flags, selector;
                    if (owner.payload_face_offset > payload_size - 12u) {
                        free(origins);
                        goto done;
                    }
                    source = dgn + payload_offset + owner.payload_face_offset;
                    flags = ((unsigned)source[8] << 8) | source[9];
                    selector = ((unsigned)source[10] << 8) | source[11];
                    if ((flags & 0xc000u) == 0x4000u && !(selector & 0x0800u)) {
                        if (nexus_v1_relocated_scene_face_bind(ordered, 0x100000u, 0x06000000u,
                                directory, dgn + payload_offset, payload_size, origins[i].scene_node,
                                origins[i].face_address, (uint16_t)(material_base + 1u), &owner) !=
                                NEXUS_SCENE_DIRECTORY_INVALID) {
                            free(origins);
                            goto done;
                        }
                        ++relocated;
                    }
                    if (nexus_v1_relocated_scene_face_bind(ordered, 0x100000u, 0x06000000u,
                            directory, dgn + payload_offset, payload_size, origins[i].scene_node,
                            origins[i].face_address + 1u, material_base, &owner) != NEXUS_SCENE_DIRECTORY_INVALID) {
                        free(origins);
                        goto done;
                    }
                    ++bound;
                }
            }
            if (!bound || !relocated || planned_bound != bound) {
                free(origins);
                fprintf(stderr, "No retail packet faces bound to Structure3\n");
                goto done;
            }
        }
        for (size_t i = 0; i < origin_count; ++i) {
            if (origins[i].face_address < 0x06000000u || origins[i].face_address > 0x060ffff4u ||
                origins[i].command_address < 0x06000000u || origins[i].command_address > 0x060fffe0u) {
                free(origins);
                goto done;
            }
        }
        free(origins);
    }
    /* A provisional context exercises the graph and packet work. It does
     * not establish the original frame's depth bounds or pixel parity. */
    if (!nexus_v1_scene_context_finalize(scene, 0x100000u, 1)) goto done;
    memset(scene + 0x971d4, 0, 4);
    memset(scene + 0x971d8, 0, 4);
    memcpy(ordered, scene, 0x100000u);
    for (size_t i = 0; i < count; ++i) {
        if (!nodes[i].mesh_address) continue;
        ++meshes;
        if (!nexus_v1_scene_bounds_walk_node_render(ordered, 0x100000u, 1,
                &nodes[i], observe_bounds_callback, &ordered_calls)) goto done;
    }
    memcpy(ordered + 0x951dc, ordered + 0x96940, 4);
    memcpy(ordered + 0x951e8, ordered + 0x96970, 4);
    if (!meshes || !nexus_v1_scene_bounds_walk_render(scene, 0x100000u, 1,
            nodes, count, observe_bounds_callback, &calls, &processed) ||
        processed != meshes || calls != ordered_calls || memcmp(scene, ordered, 0x100000u) ||
        frame_count != processed || frame_calls != calls || memcmp(frame, scene, 0x100000u)) {
        for (size_t i = 0; i < 0x100000u; ++i) if (frame[i] != scene[i]) {
            fprintf(stderr, "Bounds frame differs at %zx, flag=%02x%02x%02x%02x\n", i,
                high[0x97058], high[0x97059], high[0x9705a], high[0x9705b]);
            break;
        }
        goto done;
    }
    {
        size_t packets = 0;
        uint32_t *order = NULL;
        Nexus_V1_SceneBucketLinks links;
        if (!nexus_v1_scene_bucket_sequence(scene, 0x100000u, 1, NULL, 0, &packets) ||
            !packets || !(order = malloc(packets * sizeof(*order))) ||
            !nexus_v1_scene_bucket_sequence(scene, 0x100000u, 1, order, packets, &packets)) {
            free(order);
            fprintf(stderr, "Retail title bucket sequence failed\n");
            goto done;
        }
        memcpy(frame, scene, 0x100000u);
        if (!nexus_v1_scene_bucket_link(frame, 0x100000u, 1, &links) ||
            links.count != packets || links.last_packet != order[packets - 1u]) {
            free(order);
            fprintf(stderr, "Retail title bucket linking failed, base=%02x%02x count=%02x%02x%02x%02x pools=%02x%02x%02x%02x/%02x%02x%02x%02x\n",
                scene[0x951d0], scene[0x951d1], scene[0x951c0], scene[0x951c1],
                scene[0x951c2], scene[0x951c3], scene[0x951dc], scene[0x951dd],
                scene[0x951de], scene[0x951df], scene[0x951e8], scene[0x951e9],
                scene[0x951ea], scene[0x951eb]);
            goto done;
        }
        free(order);
    }
    ok = 1;
done:
    free(frame);
    free(ordered);
    free(scene);
    return ok;
}

static int title_movement_test(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state)
{
    const Nexus_V1_TitleSceneRenderInput *scene = title->scene_binding->scene;
    const Nexus_V1_TitleHostBinding *host = title->scene_binding;
    const uint16_t retained[5] = {0xffff,0xffff,0xffff,0xffff,0xffff};
    uint8_t *expected = malloc(0x100000u);
    uint32_t slot = 0, address = 0, response;
    int moved = 0, ok = 0;
    if (!expected) return 0;
    memcpy(expected, scene->work_ram_high, 0x100000u);
    for (unsigned i = 0; i < 4; ++i) {
        slot = (slot << 8) | expected[0x64568 + i];
        address = (address << 8) | expected[0x64564 + i];
    }
    if (slot < 0x06000000u || slot > 0x060fffc4u || address != slot + 40u)
        goto done;
    response = 0x12345678u;
    if (nexus_v1_title_session_move(title, state, 0, -1, 0, retained, 0, &response) != -1 ||
        response != 0x12345678u || memcmp(expected, scene->work_ram_high, 0x100000u))
        goto done;
    {
        Nexus_V1_SaturnTravelStep travel = {-7, -8, -9};
        if (nexus_v1_title_session_travel(title, state, 0, -1, 0x400, 1, 0x400,
                retained, 0, &travel, &response) != -1 ||
            travel.remaining != -7 || travel.scale != -8 || travel.complete != -9 ||
            response != 0x12345678u || memcmp(expected, scene->work_ram_high, 0x100000u))
            goto done;
    }
    {
        Nexus_V1_SaturnCollisionRetryCall call;
        uint8_t *direct = malloc(0x100000u);
        uint32_t direct_response = 0x12345678u;
        int direct_status, retry_status;
        if (!direct) goto done;
        /* 0x3a is the response observed in the paired Ymir retry trace. */
        if (!nexus_v1_saturn_collision_retry_call(0x3au,
                expected + (slot - 0x06000000u), 60, 0x400, &call)) {
            free(direct);
            goto done;
        }
        if (nexus_v1_title_session_retry_move(title, state, 0x22u, 0x400,
                retained, 0, &response) != 0 || response != 0x12345678u ||
            memcmp(expected, scene->work_ram_high, 0x100000u)) {
            free(direct);
            goto done;
        }
        direct_status = nexus_v1_title_session_move(title, state, call.angle,
            call.scale, call.probe_scale, retained, 0, &direct_response);
        memcpy(direct, scene->work_ram_high, 0x100000u);
        if (!nexus_v1_title_session_update_from_work_ram(title, expected,
                0x100000u, 1, state)) {
            free(direct);
            goto done;
        }
        retry_status = nexus_v1_title_session_retry_move(title, state, 0x3au,
            0x400, retained, 0, &response);
        if (direct_status < 0 || retry_status != direct_status ||
            response != direct_response || memcmp(direct, scene->work_ram_high, 0x100000u) ||
            !nexus_v1_title_session_update_from_work_ram(title, expected,
                0x100000u, 1, state)) {
            free(direct);
            goto done;
        }
        free(direct);
    }
    for (unsigned i = 0; i < 4; ++i) {
        uint16_t angle = (uint16_t)(i * 0x4000u);
        const uint8_t *origin = expected + (address - 0x06000000u);
        Nexus_V1_SaturnLevelProbes probes;
        Nexus_V1_SaturnProbeResolution resolution;
        Nexus_V1_SaturnTravelStep travel = {-7, -8, -9};
        uint8_t placement[16];
        if (!nexus_v1_level_saturn_collision_probes(scene->level, origin, 16,
                host->dm, host->dm_size, angle, 0x10000, 0x10000, &probes) ||
            !nexus_v1_saturn_resolve_level_probes(&probes, retained, angle, 0, &resolution))
            goto done;
        response = 0x12345678u;
        if (nexus_v1_saturn_collision_probe_mask(probes.hits, 5)) {
            if (nexus_v1_title_session_travel(title, state, angle, 0x10000, 0x400,
                    64, 0x10000, retained, 0, &travel, &response) != 0 ||
                travel.remaining != 0 || travel.scale != 0x10000 || !travel.complete ||
                response != resolution.response ||
                memcmp(expected, scene->work_ram_high, 0x100000u)) goto done;
            continue;
        }
        if (nexus_v1_saturn_move_scaled_placement(origin, 16, 64, 64, host->dm,
                host->dm_size, angle, 0x10000, placement, sizeof(placement)) < 0)
            goto done;
        memcpy(expected + (address - 0x06000000u), placement, sizeof(placement));
        if (!nexus_v1_title_slot_resolve_height(host->dm, host->dm_size,
                scene->dgn, (size_t)scene->dgn_size, expected, 0x100000u, 1, slot) ||
            !nexus_v1_title_placement_xz_apply(host->dm, host->dm_size, expected, 0x100000u, 1) ||
            !nexus_v1_title_pose_apply(expected, 0x100000u, 1) ||
            !nexus_v1_title_camera_apply(expected, 0x100000u, 1) ||
            nexus_v1_title_session_travel(title, state, angle, 0x10000, 0x400,
                64, 0x10000, retained, 0, &travel, &response) != 1 ||
            travel.remaining != 0 || travel.scale != 0x10000 || !travel.complete ||
            response != resolution.response ||
            memcmp(expected, title->scene_binding->scene->work_ram_high, 0x100000u))
            goto done;
        moved = 1;
        break;
    }
    ok = moved;
done:
    free(expected);
    return ok;
}

static int title_map_probe(void *context, const Nexus_V1_TitleState0Event *event,
    uint8_t *ram, size_t size)
{
    TitleMapProbe *probe = context;
    ++probe->calls;
    probe->valid = size == 0x100000u && event->call == NEXUS_V1_TITLE_STATE2_MAP_UPLOAD &&
        event->r4 == 0 && ram[0x82d28] == 0 && ram[0x82d29] == 0 &&
        ram[0x82d2a] == 0 && ram[0x82d2b] == 0 &&
        ram[0x82d64] == 0xff && ram[0x82d65] == 0xff &&
        ram[0x82d66] == 0xff && ram[0x82d67] == 0xff;
    return probe->accept && probe->valid;
}

typedef struct {
    const uint8_t *dm;
    size_t dm_size;
    unsigned calls;
    int accept, valid;
    uint8_t payload[0x1c00];
} TitleSourceMapProbe;

static int title_source_map_probe(void *context, const Nexus_V1_TitleState0Event *event,
    uint8_t *ram, size_t size)
{
    TitleSourceMapProbe *probe = context;
    Nexus_V1_TitleMapTransfer transfer;
    ++probe->calls;
    probe->valid = event->call == NEXUS_V1_TITLE_STATE2_MAP_UPLOAD && !event->r5 &&
        nexus_v1_title_map_transfer(probe->dm, probe->dm_size, ram, size, 1,
            (int32_t)event->r4, &transfer) &&
        transfer.size == sizeof(probe->payload) && transfer.destination == 0x25e5c000u;
    if (!probe->valid || !probe->accept) return 0;
    memcpy(probe->payload, transfer.bytes, transfer.size);
    return 1;
}

static int title_source_idle_probe(void *context, const Nexus_V1_TitleState0Event *event,
    uint8_t *ram, size_t size)
{
    unsigned *calls = context;
    ++*calls;
    /* 0601EC24 returns immediately when its queue owner is null. */
    return size == 0x100000u && event->call == 0x0601ec24u &&
        !ram[0x7921c] && !ram[0x7921d] && !ram[0x7921e] && !ram[0x7921f];
}

typedef struct {
    unsigned calls;
    int reject_resource;
} TitleInitialProbe;

static int title_initial_probe(void *context, const Nexus_V1_TitleState0Event *event,
    uint8_t *ram, size_t size)
{
    TitleInitialProbe *probe = context;
    (void)ram;
    if (size != 0x100000u) return 0;
    ++probe->calls;
    if (event->call == 0x0603f644u) return !probe->reject_resource;
    return event->call == 0x06023080u || event->call == 0x06024248u ||
        (event->call == 0x06024084u && event->r4 == 0x06046a64u && event->r5 == 0x2b3u);
}

static int title_placement_capture_test(const uint8_t *dm, size_t dm_size, const char *path)
{
    uint8_t *ram = malloc(0x100000u), *expected = malloc(0x100000u);
    FILE *file = fopen(path, "rb");
    uint64_t hash = UINT64_C(1469598103934665603);
    int ok = 0;
    if (!ram || !expected || !file || fread(ram, 1, 0x100000u, file) != 0x100000u ||
        fgetc(file) != EOF) goto done;
    for (size_t i = 0; i < 0x100000u; ++i) {
        hash ^= ram[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x2ab782875d669800)) goto done;
    uint32_t pose = ((uint32_t)ram[0x6455c] << 24) | ((uint32_t)ram[0x6455d] << 16) |
        ((uint32_t)ram[0x6455e] << 8) | ram[0x6455f];
    if (pose < 0x06000000u || pose > 0x060fffecu) goto done;
    size_t offset = pose - 0x06000000u;
    memcpy(expected, ram, 0x100000u);
    memset(ram + offset, 0x55, 4);
    memset(ram + offset + 8, 0x55, 4);
    ok = nexus_v1_title_placement_xz_apply(dm, dm_size, ram, 0x100000u, 1) &&
        !memcmp(ram, expected, 0x100000u);
done:
    if (file) fclose(file);
    free(expected);
    free(ram);
    return ok;
}

/* Supply hardware responses to the owned platform bootstrap. */
static int bootstrap_title_platform(const uint8_t *dm, const uint8_t *rhi,
    const uint8_t *rlow, uint8_t *ram, uint8_t *vram, uint8_t *low,
    Nexus_V1_PlatformBootstrap **owner)
{
    Nexus_V1_PlatformBootstrap *boot = nexus_v1_platform_bootstrap_create(
        dm, 555144, rhi, 5448, rlow, 72332, 0x0020c000U);
    Nexus_V1_PlatformBootstrapView view;
    unsigned waits = 0;
    int ok = 0;
    uint8_t damaged_rhi[5448];
    Nexus_V1_PlatformCdStatus cd_before = {31, 47}, cd = cd_before;
    memcpy(damaged_rhi, rhi, sizeof(damaged_rhi));
    damaged_rhi[0] ^= 1U;
    Nexus_V1_PlatformBootstrap *invalid = nexus_v1_platform_bootstrap_create(
        dm, 555144, damaged_rhi, sizeof(damaged_rhi), rlow, 72332, 0x0020c000U);
    if (invalid) {
        nexus_v1_platform_bootstrap_destroy(invalid);
        goto done;
    }
    memset(&view, 0x5a, sizeof(view));
    Nexus_V1_PlatformBootstrapView untouched;
    memcpy(&untouched, &view, sizeof(view));
    if (!boot || nexus_v1_platform_bootstrap_view(boot, &view) ||
        memcmp(&view, &untouched, sizeof(view)) ||
        nexus_v1_platform_bootstrap_vblank(boot, 1) ||
        nexus_v1_platform_bootstrap_framebuffer(boot, 0) ||
        nexus_v1_platform_bootstrap_cd(boot, 0, 7, &cd) ||
        cd.first_status_error != cd_before.first_status_error ||
        cd.retry_required != cd_before.retry_required) goto done;
    for (unsigned step = 0; step < 32; ++step) {
        int result = nexus_v1_platform_bootstrap_advance(boot);
        if (result == 1) {
            if (waits != 10 || !nexus_v1_platform_bootstrap_view(boot, &view)) goto done;
            Nexus_V1_PlatformBootstrap *ready = nexus_v1_platform_bootstrap_create_ready(
                dm, 555144, rhi, 5448, rlow, 72332, 0x0020c000U);
            Nexus_V1_PlatformBootstrapView ready_view;
            int same = ready && nexus_v1_platform_bootstrap_view(ready, &ready_view) &&
                ready_view.system_control == view.system_control &&
                !memcmp(ready_view.high, view.high, 0x100000u) &&
                !memcmp(ready_view.low, view.low, 0x100000u) &&
                !memcmp(ready_view.vdp1, view.vdp1, 0x80000u) &&
                !memcmp(ready_view.vdp2, view.vdp2, 0x80000u) &&
                !memcmp(ready_view.aperture, view.aperture, 0x3000u) &&
                !memcmp(ready_view.vdp1_registers, view.vdp1_registers, 12u);
            Nexus_V1_PlatformBootstrap *invalid_ready = nexus_v1_platform_bootstrap_create_ready(
                dm, 555144, damaged_rhi, sizeof(damaged_rhi), rlow, 72332, 0x0020c000U);
            int rejected = !invalid_ready;
            nexus_v1_platform_bootstrap_destroy(invalid_ready);
            if (!same || !rejected) {
                nexus_v1_platform_bootstrap_destroy(ready);
                goto done;
            }
            memcpy(ram, view.high, 0x100000);
            memcpy(vram, view.vdp1, 0x80000);
            if (low) memcpy(low, view.low, 0x100000);
            if (owner) {
                *owner = ready;
            } else {
                nexus_v1_platform_bootstrap_destroy(ready);
            }
            ok = 1;
            break;
        }
        if (nexus_v1_platform_bootstrap_advance(boot) != result) goto done;
        if (result == 3) {
            Nexus_V1_PlatformCdStatus cd;
            if (!nexus_v1_platform_bootstrap_cd(boot, 0, 7, &cd) || cd.retry_required) goto done;
        } else if (result == 5) {
            if (nexus_v1_platform_bootstrap_vblank(boot, 0) ||
                !nexus_v1_platform_bootstrap_vblank(boot, 1)) goto done;
        } else if (result == 2) {
            /* Supply an end-of-draw status at each framebuffer boundary. */
            if (!nexus_v1_platform_bootstrap_framebuffer(boot, 2)) goto done;
            ++waits;
        } else goto done;
    }
done:
    nexus_v1_platform_bootstrap_destroy(boot);
    return ok;
}

int main(int argc, char **argv)
{
    static uint8_t ram[0x100000], saved[0x100000], vram[0x80000], saved_vram[0x80000];
    static uint8_t dm[555144], dgn[147456], title_bin[112216], title_cg[167968];
    static uint8_t rhi[5448], rlow[72332], low[0x100000];
    Nexus_V1_PlatformBootstrap *boot = NULL;
    if (argc == 2 && !strcmp(argv[1], "--bootstrap-ram")) {
        if (fread(dm, 1, sizeof(dm), stdin) != sizeof(dm) ||
            fread(rhi, 1, sizeof(rhi), stdin) != sizeof(rhi) ||
            fread(rlow, 1, sizeof(rlow), stdin) != sizeof(rlow) || fgetc(stdin) != EOF ||
            !bootstrap_title_platform(dm, rhi, rlow, ram, vram, low, NULL)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(low, 1, sizeof(low), stdout) == sizeof(low) ? 0 : 1;
    }
    int bootstrapped = argc == 2 && !strcmp(argv[1], "--bootstrapped");
    if (argc != 1 && !bootstrapped) return 1;
    static uint8_t bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES];
    static uint8_t bootstrap_high[0x100000u];
    static uint8_t pixels[NEXUS_FB_W * NEXUS_FB_H * 4U], previous_pixels[sizeof(pixels)];
    const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const Nexus_V1_TitleGridMeshLayout expected_layout = {0x0606a514, 0x0606a53c,
        0x0606ce38, 0x0606ee48, 0x060700b4, 0x06071320, 0x0607267c};
    Nexus_V1_TitleGridMeshLayout layout, saved_layout;
    /* Retained traversal bounds exercise composition. They do not establish
     * pixel parity for the newly bootstrapped pose. */
    const Nexus_V1_TitleDepthBounds depth = {-450677, -6553}, invalid = {0, -1};
    const Nexus_V1_GameplayWorkspaceCapacity capacity = {8192,8192,8192,512,128};
    Nexus_V1_TitleSceneHardware hw = {0};
    Nexus_V1_SceneVdp1RasterState saved_raster;
    Nexus_V1_RetailTitleMenuState state;
    Nexus_TitleScreen title = {0};
    struct Nexus_V1_TitleSession *previous;
    uint32_t head, pool_base, directory_base;
    int ok = 0;
    if ((bootstrapped ? (fread(dm, 1, sizeof(dm), stdin) != sizeof(dm) ||
                         fread(rhi, 1, sizeof(rhi), stdin) != sizeof(rhi) ||
                         fread(rlow, 1, sizeof(rlow), stdin) != sizeof(rlow))
                      : (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
                         fread(dm, 1, sizeof(dm), stdin) != sizeof(dm))) ||
        fread(dgn, 1, sizeof(dgn), stdin) != sizeof(dgn) ||
        fread(title_bin, 1, sizeof(title_bin), stdin) != sizeof(title_bin) ||
        fread(title_cg, 1, sizeof(title_cg), stdin) != sizeof(title_cg) ||
        fgetc(stdin) != EOF ||
        !(bootstrapped ? bootstrap_title_platform(dm, rhi, rlow, ram, vram, NULL, &boot) :
            nexus_v1_scene_pool_initialize_from_work_ram(ram, sizeof(ram), 1,
                vram, sizeof(vram), &head))) { fprintf(stderr, "Input or pool initialization failed\n"); return 1; }
    {
        static uint8_t map_ram[0x100000], saved_map_ram[0x100000];
        Nexus_V1_TitleMapTransfer transfer;
        memset(map_ram, 0x5a, sizeof(map_ram));
        memcpy(saved_map_ram, map_ram, sizeof(map_ram));
        if (nexus_v1_title_mapd_load_transfer_table(title_bin + 0xe278, sizeof(title_bin) - 0xe278,
                map_ram, sizeof(map_ram), 0x060ffffcu) ||
            nexus_v1_title_mapd_load_transfer_table(title_bin + 0xe278, sizeof(title_bin) - 0xe278,
                map_ram, sizeof(map_ram), 0x06082d08u) ||
            memcmp(map_ram, saved_map_ram, sizeof(map_ram))) return 1;
        if (!nexus_v1_title_mapd_load_transfer_table(title_bin + 0xe278, sizeof(title_bin) - 0xe278,
                map_ram, sizeof(map_ram), 0x060b7ff8u) ||
            (((uint32_t)map_ram[0x82d08] << 24) | ((uint32_t)map_ram[0x82d09] << 16) |
             ((uint32_t)map_ram[0x82d0a] << 8) | map_ram[0x82d0b]) != 0x060b8020u)
            return 1;
        /* Hash of the complete relocated MAPD in the retained retail frame. */
        uint64_t hash = UINT64_C(1469598103934665603);
        for (size_t i = 0; i < 0x8c74u; ++i) {
            hash ^= map_ram[0xb7ff8u + i];
            hash *= UINT64_C(1099511628211);
        }
        if (hash != UINT64_C(0x5461f5d79b188bb3)) return 1;
        {
            uint8_t cram[0x1000], original[sizeof(cram)];
            static uint8_t damaged[0x8c74];
            memset(cram, 0x5a, sizeof(cram));
            memcpy(original, cram, sizeof(cram));
            memcpy(damaged, title_bin + 0xe278u, sizeof(damaged));
            damaged[0x8c54] ^= 1;
            if (nexus_v1_title_mapd_palette(damaged, sizeof(damaged), cram, sizeof(cram)) ||
                memcmp(cram, original, sizeof(cram)) ||
                !nexus_v1_title_mapd_palette(title_bin + 0xe278u, sizeof(title_bin) - 0xe278u,
                    cram, sizeof(cram)) ||
                memcmp(cram, original, 0x400u) ||
                memcmp(cram + 0x420u, original + 0x420u, sizeof(cram) - 0x420u))
                return 1;
            hash = UINT64_C(1469598103934665603);
            for (size_t i = 0x400u; i < 0x420u; ++i) {
                hash ^= cram[i];
                hash *= UINT64_C(1099511628211);
            }
            /* CRAM bank two in the retained retail title frame. */
            if (hash != UINT64_C(0xd927cc3c347d5092)) return 1;
        }
        for (int32_t command = 0; command < 5; ++command) {
            if (!nexus_v1_title_map_transfer(dm, sizeof(dm), map_ram, sizeof(map_ram),
                    1, command, &transfer) ||
                transfer.bytes != map_ram + 0xb803c + command * 0x1c04 ||
                transfer.size != 0x1c00u || transfer.destination != 0x25e5c000u)
                return 1;
        }
    }
    if (getenv("FIRESTAFF_NEXUS_TITLE_PLACEMENT_CAPTURE") &&
        !title_placement_capture_test(dm, sizeof(dm),
            getenv("FIRESTAFF_NEXUS_TITLE_PLACEMENT_CAPTURE"))) {
        fprintf(stderr, "Captured title placement differs\n"); return 1;
    }
    if (!nexus_v1_title_grid_mesh_layout(dm, sizeof(dm), &layout) ||
        memcmp(&layout, &expected_layout, sizeof(layout)) ||
        !nexus_v1_title_scene_pool_base(dm, sizeof(dm), &pool_base) ||
        pool_base != 0x06067634 ||
        !nexus_v1_title_scene_directory_base(dgn, sizeof(dgn), 0x060c8000, &directory_base) ||
        directory_base != 0x060d0564) return 1;
    saved_layout = layout;
    dm[0] ^= 1;
    if (nexus_v1_title_grid_mesh_layout(dm, sizeof(dm), &layout) ||
        memcmp(&layout, &saved_layout, sizeof(layout)) ||
        nexus_v1_title_scene_pool_base(dm, sizeof(dm), &pool_base) ||
        pool_base != 0x06067634) return 1;
    dm[0] ^= 1;
    dgn[0] ^= 1;
    if (nexus_v1_title_scene_directory_base(dgn, sizeof(dgn), 0x060c8000, &directory_base) ||
        directory_base != 0x060d0564) return 1;
    dgn[0] ^= 1;
    if (nexus_v1_title_scene_directory_base(dgn, sizeof(dgn), 0x060ff000, &directory_base) ||
        directory_base != 0x060d0564) return 1;
    /* The platform's initial VDP1 command is an end command. */
    if (!bootstrapped) vram[0] = 0x80;
    memcpy(saved, ram, sizeof(ram));
    memcpy(saved_vram, vram, sizeof(vram));
    title.retail_menu_source_bytes = title_bin;
    title.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    title.retail_menu_source_size = sizeof(title_bin);
    title.retail_menu_nbg0_bitmap = bitmap;
    title.retail_title_cg = title_cg;
    title.retail_title_cg_size = sizeof(title_cg);
    /* Derive the command prefix from the live viewport and clip record. */
    if (!nexus_v1_title_raster_from_work_ram(dm, sizeof(dm), ram, sizeof(ram), 1,
            (uint16_t)((ram[0x972bc] << 8) | ram[0x972bd]),
            (uint16_t)(((ram[0x972be] << 8) | ram[0x972bf]) | 3),
            (uint16_t)((ram[0x95278] << 8) | ram[0x95279]), 0, &hw.raster)) return 1;
    saved_raster = hw.raster;
    ram[0x4b960] ^= 0x80;
    if (nexus_v1_title_raster_from_work_ram(dm, sizeof(dm), ram, sizeof(ram), 1,
            0, 3, 0x8000, 0, &hw.raster) ||
        memcmp(&saved_raster, &hw.raster, sizeof(hw.raster))) return 1;
    ram[0x4b960] ^= 0x80;
    hw.menu_raster.state_verified = hw.menu_raster.single_density = 1;
    hw.menu_raster.sys_clip_h = 319; hw.menu_raster.sys_clip_v = 223;
    hw.menu_raster.command_index = 50000;
    hw.display.display_state_verified = 1;
    /* A completed bootstrap supplies its own display state. */
    if (bootstrapped) hw.display = (Nexus_V1_Vdp2SceneInput){0};
    hw.flat_enabled = 1;
    nexus_v1_retail_title_menu_init(&state);
#define INSTALL_AT(phase, bounds, directory) nexus_v1_title_session_install_from_platform(phase, &title, \
    dgn, sizeof(dgn), dm, sizeof(dm), 0, ram, sizeof(ram), vram, sizeof(vram), \
    0x060c8000, 0x060ff200, 0, directory, NULL, bounds, &hw, \
    parent, parent, &state, capacity)
#define INSTALL(phase, bounds) INSTALL_AT(phase, bounds, 0)
    if (INSTALL(NEXUS_PLATFORM_WAIT_TITLE_VIDEO, &depth)) { fprintf(stderr, "Unexpected early admission\n"); goto done; }
    if (!(bootstrapped ? nexus_v1_title_session_install_from_bootstrap(boot, &title,
            dgn, sizeof(dgn), dm, sizeof(dm), 0, 0x060c8000, 0x060ff200,
            &depth, &hw, parent, parent, &state, capacity)
            : INSTALL(NEXUS_PLATFORM_BOOTSTRAP_READY, &depth))) {
        fprintf(stderr, "Platform session installation failed\n"); goto done;
    }
    if (bootstrapped && !nexus_v1_title_session_render_scene(&title,
            previous_pixels, sizeof(previous_pixels))) goto done;
    if (bootstrapped) {
        const uint8_t *high = title.scene_binding->scene->work_ram_high;
        const Nexus_V1_SceneVdp1Bank *bank = title.scene_binding->scene->bank;
        uint16_t first_shade_base = (uint16_t)(((unsigned)high[0x95234] << 8) | high[0x95235]);
        uint16_t second_shade_base = (uint16_t)(((unsigned)high[0x95244] << 8) | high[0x95245]);
        if (!bank || !nexus_v1_scene_shade_tables_match(dm + 0x3a180, 32, 1,
                first_shade_base, bank->vram_bus, bank->vram_size) ||
            !nexus_v1_scene_shade_tables_match(dm + 0x3a180, 32, 1,
                second_shade_base, bank->vram_bus, bank->vram_size)) {
            fprintf(stderr, "Title Gouraud buffers differ\n"); goto done;
        }
        {
            static uint8_t check[0x80000];
            memset(check, 0x5a, sizeof(check));
            if (nexus_v1_scene_shade_tables_load_pair(dm + 0x3a180, 32, 1,
                    first_shade_base, first_shade_base, check, sizeof(check))) goto done;
            for (size_t i = 0; i < sizeof(check); ++i) if (check[i] != 0x5a) goto done;
        }
        if (!verify_title_bounds_walk(high, dm, sizeof(dm), parent, dgn, sizeof(dgn), directory_base,
                title.scene_binding->scene->bank, title.scene_binding->scene->raster)) {
            fprintf(stderr, "Retail title bounds walk differs\n");
            goto done;
        }
        {
            static uint8_t preview[NEXUS_FB_W * NEXUS_FB_H * 4U], repeat[sizeof(preview)];
            Nexus_V1_SceneVdp1BatchReceipt receipt = {0};
            memset(preview, 0x5a, sizeof(preview));
            if (nexus_v1_title_session_render_recorded_preview(&title, preview, sizeof(preview) - 1) ||
                preview[0] != 0x5a || preview[sizeof(preview) - 1] != 0x5a ||
                !nexus_v1_title_session_render_recorded_preview(&title, preview, sizeof(preview)) ||
                !nexus_v1_title_session_render_recorded_preview(&title, repeat, sizeof(repeat)) ||
                memcmp(preview, repeat, sizeof(preview))) {
                fprintf(stderr, "Owned title composed preview failed\n");
                goto done;
            }
            {
                size_t visible = 0;
                for (size_t i = 0; i < sizeof(preview); i += 4) {
                    if (preview[i + 3] != 255) {
                        fprintf(stderr, "Owned title preview alpha differs\n"); goto done;
                    }
                    visible += (preview[i] | preview[i + 1] | preview[i + 2]) != 0;
                }
                /* This pinned bootstrap preview includes the source pool switch
                 * and both Gouraud buffers. This is a host regression count. */
                if (visible != 48710u) {
                    fprintf(stderr, "Owned title preview pixel count differs\n"); goto done;
                }
                printf("Recorded title preview: %zu visible pixels\n", visible);
            }
            memset(&title_plan_surface, 0, sizeof(title_plan_surface));
            memset(title_plan_surface.command_owner, 0xff, sizeof(title_plan_surface.command_owner));
            if (!nexus_v1_title_session_render_recorded_packets(&title, &title_plan_surface, &receipt) ||
                !receipt.commands || !receipt.pixels_written ||
                memcmp(&title_plan_surface, &title_reference_surface, sizeof(title_plan_surface))) {
                fprintf(stderr, "Owned title recorded raster differs\n");
                goto done;
            }
        }
        {
            Nexus_TitleScreen derived = {0};
            derived.retail_menu_source_bytes = title.retail_menu_source_bytes;
            derived.retail_menu_source_region = title.retail_menu_source_region;
            derived.retail_menu_source_size = title.retail_menu_source_size;
            derived.retail_menu_nbg0_bitmap = title.retail_menu_nbg0_bitmap;
            derived.retail_title_cg = title.retail_title_cg;
            derived.retail_title_cg_size = title.retail_title_cg_size;
            int installed = nexus_v1_title_session_install_from_bootstrap(boot, &derived,
                dgn, sizeof(dgn), dm, sizeof(dm), 0, 0x060c8000, 0x060ff200,
                NULL, &hw, parent, parent, &state, capacity);
            if (installed) {
                const uint8_t *work = derived.scene_binding->scene->work_ram_high;
                installed = work && !memcmp(work + 0x970c8, work + 0x96880, 4) &&
                    title_session_test_signed_bounds(work + 0x970c8, work + 0x970cc);
            }
            nexus_v1_title_session_clear(&derived);
            if (!installed) { fprintf(stderr, "Derived title bounds failed\n"); goto done; }
        }
        uint32_t first = ((uint32_t)high[0x49b30] << 24) |
            ((uint32_t)high[0x49b31] << 16) | ((uint32_t)high[0x49b32] << 8) | high[0x49b33];
        if (first < 0x06000000u || first > 0x060fffccu ||
            memcmp(high + (first - 0x06000000u) + 44, dm + 0x2cc0, 4)) {
            fprintf(stderr, "Retail first-node callback differs\n");
            goto done;
        }
        memcpy(bootstrap_high, high, sizeof(bootstrap_high));
        if (!title_movement_test(&title, &state) ||
            !nexus_v1_title_session_update_from_work_ram(&title, bootstrap_high,
                sizeof(bootstrap_high), 1, &state)) {
            fprintf(stderr, "Title movement publication differs\n");
            goto done;
        }
        {
            uint8_t *pose_test = malloc(sizeof(bootstrap_high));
            uint32_t pose = ((uint32_t)high[0x6455c] << 24) |
                ((uint32_t)high[0x6455d] << 16) | ((uint32_t)high[0x6455e] << 8) | high[0x6455f];
            int pose_ok = pose_test && pose >= 0x06000000u && pose <= 0x060fffecu;
            if (pose_ok) {
                size_t offset = pose - 0x06000000u;
                memcpy(pose_test, high, sizeof(bootstrap_high));
                memset(pose_test + offset, 0x55, 4);
                memset(pose_test + offset + 8, 0x55, 4);
                pose_ok = nexus_v1_title_placement_xz_apply(dm, sizeof(dm), pose_test,
                    sizeof(bootstrap_high), 1) && !memcmp(pose_test, high, sizeof(bootstrap_high));
                pose_test[0x1abc0] ^= 1;
                pose_ok = pose_ok && !nexus_v1_title_placement_xz_apply(dm, sizeof(dm),
                    pose_test, sizeof(bootstrap_high), 1);
            }
            free(pose_test);
            if (!pose_ok) { fprintf(stderr, "Title placement X/Z differs\n"); goto done; }
        }
        uint32_t resource = ((uint32_t)high[0x798d4] << 24) |
            ((uint32_t)high[0x798d5] << 16) | ((uint32_t)high[0x798d6] << 8) | high[0x798d7];
        if (resource < 0x06000008u || resource > 0x06100000u - sizeof(title_bin) ||
            high[resource - 0x06000000u + 10] != 0 ||
            high[resource - 0x06000000u + 11] != 1) {
            fprintf(stderr, "Missing title resource allocation\n"); goto done;
        }
        for (unsigned id = 0; id < 4; ++id) {
            uint32_t address;
            if (!nexus_v1_title_resource_lookup(high, 0x100000u, 1, 0x5449544cu,
                    id, 4, &address) || address < 0x06000008u || address > 0x06100000u ||
                !nexus_v1_title_nbg0_titl_record_matches(title_bin, sizeof(title_bin),
                    id, high + (address - 0x06000008u), 0x06100000u - address + 8u)) {
                fprintf(stderr, "Title resource lookup failed for TITL %u\n", id); goto done;
            }
        }
        struct Nexus_V1_TitleSession *prior = title.owned_scene_session;
        title_bin[0] ^= 1;
        int accepted = nexus_v1_title_session_install_from_bootstrap(boot, &title,
            dgn, sizeof(dgn), dm, sizeof(dm), 0, 0x060c8000, 0x060ff200,
            &depth, &hw, parent, parent, &state, capacity);
        title_bin[0] ^= 1;
        if (accepted || title.owned_scene_session != prior) {
            fprintf(stderr, "Corrupt title resource was admitted\n"); goto done;
        }
    }
    if (bootstrapped && getenv("FIRESTAFF_NEXUS_TITLE_ENGINE_FIXTURE_DIR")) {
        Nexus_V1_Engine *engine = calloc(1, sizeof(*engine));
        const char *root = getenv("FIRESTAFF_NEXUS_TITLE_ENGINE_FIXTURE_DIR");
        struct Nexus_V1_TitleSession *old = title.owned_scene_session;
        int initialized = engine && nexus_v1_init(engine, root) == 0;
        Nexus_V1_PlatformBootstrap *engine_boot = initialized ?
            nexus_v1_launcher_platform_bootstrap_ready(engine, 0x0020c000U) : NULL;
        Nexus_V1_PlatformBootstrapView engine_view, boot_view;
        int installed = initialized &&
            engine_boot && nexus_v1_platform_bootstrap_view(engine_boot, &engine_view) &&
            nexus_v1_platform_bootstrap_view(boot, &boot_view) &&
            !memcmp(engine_view.high, boot_view.high, 0x100000u) &&
            !memcmp(engine_view.vdp1, boot_view.vdp1, 0x80000u) &&
            !nexus_v1_title_session_install_from_bootstrap_engine(NULL, &title, engine,
                0, 0x060c8000, 0x060ff200, &depth, &hw, parent, parent, &state, capacity) &&
            title.owned_scene_session == old &&
            nexus_v1_title_session_install_from_bootstrap_engine(engine_boot, &title, engine,
                0, 0x060c8000, 0x060ff200, &depth, &hw, parent, parent, &state, capacity);
        nexus_v1_platform_bootstrap_destroy(engine_boot);
        if (installed)
            installed = nexus_v1_title_session_render_scene(&title, pixels, sizeof(pixels)) &&
                !memcmp(pixels, previous_pixels, sizeof(pixels));
        if (installed && getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR")) {
            Nexus_TitleScreen capture = {0};
            capture.retail_menu_source_bytes = title_bin;
            capture.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
            capture.retail_menu_source_size = sizeof(title_bin);
            capture.retail_menu_nbg0_bitmap = bitmap;
            capture.retail_title_cg = title_cg;
            capture.retail_title_cg_size = sizeof(title_cg);
            installed = nexus_v1_title_capture_install(&capture, engine,
                getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR")) &&
                nexus_v1_title_session_render_scene(&capture, pixels, sizeof(pixels));
            nexus_v1_title_session_clear(&capture);
        }
        if (installed) {
            Nexus_TitleScreen source_title = {0};
            installed = nexus_title_load(&source_title, engine) == 0 &&
                nexus_v1_title_bootstrap_install(&source_title, engine) &&
                nexus_v1_title_session_render_scene(&source_title, pixels, sizeof(pixels));
            if (installed) {
                Nexus_V1_RetailTitleMenuState initial;
                Nexus_V1_TitleFrameResult frame_result;
                int triggered = -1;
                nexus_v1_retail_title_menu_init(&initial);
                installed = verify_title_outer_frame(&source_title, &initial) &&
                    nexus_v1_title_session_step_outer_idle_frame(&source_title,
                    &initial, 1, 0, 0, &triggered, &frame_result) && triggered == 0 &&
                    frame_result.source_state == 0 && frame_result.processed &&
                    source_title.scene_binding->scene->work_ram_high[0x82d1b] == 1;
                if (!installed) fprintf(stderr, "Source bootstrap state zero failed\n");
                if (installed) {
                    int16_t word = 0;
                    int triggered = -1;
                    const uint8_t *ram = source_title.scene_binding->scene->work_ram_high;
                    uint8_t elapsed = ram[0x82d5b];
                    /* The first retail pose is outside the zoom threshold.
                     * Advancing the camera in work RAM is still a separate boundary. */
                    installed = nexus_v1_title_zoom_camera_word_from_work_ram(
                        source_title.scene_binding->scene->work_ram_high, 0x100000u, &word) &&
                        word == 39 &&
                        nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                            &initial, 1, 0, 0, 0, NULL, NULL, &frame_result) &&
                        frame_result.source_state == 1 && !frame_result.processed &&
                        nexus_v1_title_session_step_outer_idle_frame(&source_title,
                            &initial, 1, 0, 0, &triggered, &frame_result) &&
                        triggered == 0 && frame_result.source_state == 1 &&
                        !frame_result.processed &&
                        source_title.scene_binding->scene->work_ram_high[0x82d5b] ==
                            (uint8_t)(elapsed + 1U);
                }
                if (installed) {
                    /* Controlled northward steps exercise the real level and
                     * placement path until the source zoom gate opens. */
                    const uint16_t retained[5] = {0xffff,0xffff,0xffff,0xffff,0xffff};
                    int16_t gate = 39;
                    unsigned steps = 0;
                    while (installed && gate > 32 && steps < 16) {
                        uint32_t response = 0;
                        int16_t previous = gate;
                        installed = nexus_v1_title_session_move(&source_title, &initial,
                            0x8000, 0x10000, 0x10000, retained, 0, &response) == 1 &&
                            nexus_v1_title_zoom_camera_word_from_work_ram(
                                source_title.scene_binding->scene->work_ram_high,
                                0x100000u, &gate) && gate <= previous;
                        ++steps;
                    }
                    if (installed && gate == 32 && steps <= 16) {
                        static uint8_t prior_ram[0x100000];
                        TitleSourceMapProbe map_probe = {0};
                        map_probe.dm = dm;
                        map_probe.dm_size = sizeof(dm);
                        memcpy(prior_ram, source_title.scene_binding->scene->work_ram_high,
                            sizeof(prior_ram));
                        installed = !nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                            &initial, 1, 0, 0, 0, title_source_map_probe, &map_probe, &frame_result) &&
                            map_probe.calls == 1 && map_probe.valid &&
                            !memcmp(prior_ram, source_title.scene_binding->scene->work_ram_high,
                                sizeof(prior_ram));
                        map_probe.accept = 1;
                        installed = installed &&
                            nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                                &initial, 1, 0, 0, 0, title_source_map_probe, &map_probe, &frame_result) &&
                            map_probe.calls == 2 && map_probe.valid &&
                            frame_result.source_state == 1 && frame_result.zoom_processed &&
                            frame_result.state2.processed && !frame_result.state2.map_pending &&
                            !memcmp(map_probe.payload, title_bin + 0xe2bcu, sizeof(map_probe.payload));
                        /* Controlled timer and mask values exercise every source
                         * map selection and the state-two exit. */
                        unsigned frames = 0, commands = 1;
                        while (installed && source_title.scene_binding->scene->work_ram_high[0x82d1b] == 2 &&
                               frames < 16) {
                            unsigned previous_calls = map_probe.calls;
                            installed = nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                                &initial, 32, 1, 0, 0, title_source_map_probe, &map_probe, &frame_result) &&
                                frame_result.source_state == 2;
                            if (installed && map_probe.calls != previous_calls) {
                                installed = map_probe.calls == previous_calls + 1 && map_probe.valid &&
                                    commands < 5 && !memcmp(map_probe.payload,
                                        title_bin + 0xe2bcu + commands * 0x1c04u,
                                        sizeof(map_probe.payload));
                                ++commands;
                            }
                            ++frames;
                        }
                        installed = installed && commands == 5 &&
                            source_title.scene_binding->scene->work_ram_high[0x82d1b] == 3;
                        frames = 0;
                        while (installed && source_title.scene_binding->scene->work_ram_high[0x82d1b] == 3 &&
                               frames < 64) {
                            installed = nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                                &initial, 1, 0, 0, 0, NULL, NULL, &frame_result) &&
                                frame_result.source_state == 3 && !frame_result.state3.count;
                            ++frames;
                        }
                        installed = installed &&
                            source_title.scene_binding->scene->work_ram_high[0x82d1b] == 12;
                        if (!installed) fprintf(stderr, "Source state three: frame %u state %u fade %02x%02x plan %zu\n",
                            frames, source_title.scene_binding->scene->work_ram_high[0x82d1b],
                            source_title.scene_binding->scene->work_ram_high[0x80af6],
                            source_title.scene_binding->scene->work_ram_high[0x80af7],
                            frame_result.state3.count);
                        if (installed) {
                            unsigned idle_calls = 0;
                            installed = nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                                &initial, 1, 0, 0, 0, NULL, NULL, &frame_result) &&
                                frame_result.source_state == 12 && frame_result.processed &&
                                nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                                    &initial, 1, 0, 0x0800, 0, title_source_idle_probe,
                                    &idle_calls, &frame_result) && idle_calls == 1 &&
                                !frame_result.state12.count &&
                                source_title.scene_binding->scene->work_ram_high[0x82d1b] == 4;
                            if (installed) {
                                installed = nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                                    &initial, 1801, 0, 0, 0, NULL, NULL, &frame_result) &&
                                    frame_result.source_state == 4 && frame_result.processed &&
                                    frame_result.outer_handoff;
                                if (installed) {
                                    static uint8_t handoff_ram[0x100000];
                                    memcpy(handoff_ram, source_title.scene_binding->scene->work_ram_high,
                                        sizeof(handoff_ram));
                                    installed = nexus_v1_title_session_step_frame_from_work_ram(&source_title,
                                        &initial, 1, 0, 0, 0, NULL, NULL, &frame_result) &&
                                        frame_result.outer_handoff && !frame_result.processed &&
                                        frame_result.outer_call.call == 0x0601f3f8U &&
                                        frame_result.outer_call.arguments == 1 &&
                                        frame_result.outer_call.r4 == 1 &&
                                        !memcmp(handoff_ram, source_title.scene_binding->scene->work_ram_high,
                                            sizeof(handoff_ram));
                                }
                            }
                        }
                    } else {
                        installed = 0;
                    }
                    if (!installed) fprintf(stderr, "Source title gate failed at %d after %u steps\n",
                        gate, steps);
                }
                if (installed) {
                    static uint8_t before[sizeof(pixels)];
                    Nexus_V1_TitleHostBinding *host = source_title.scene_binding;
                    Nexus_V1_SceneCamera camera;
                    Nexus_V1_SceneWindow window;
                    initial.menu_active = 1;
                    installed = nexus_v1_title_session_render_menu(&source_title,
                        &initial, pixels, sizeof(pixels)) &&
                        nexus_v1_title_session_update_from_work_ram(&source_title,
                            host->scene->work_ram_high, 0x100000u, 1, &initial);
                    camera = host->camera;
                    window = host->window;
                    memset(pixels, 0x5a, sizeof(pixels));
                    memcpy(before, pixels, sizeof(before));
                    initial.selection = NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE;
                    source_title.retail_menu_layout_valid = 0;
                    installed = installed &&
                        !nexus_v1_title_session_render_menu(&source_title, &initial,
                            pixels, sizeof(pixels)) &&
                        !memcmp(before, pixels, sizeof(before)) &&
                        !memcmp(&camera, &host->camera, sizeof(camera)) &&
                        !memcmp(&window, &host->window, sizeof(window));
                    source_title.retail_menu_layout_valid = 1;
                }
            }
            nexus_title_free(&source_title);
            if (!installed) fprintf(stderr, "Retail title bootstrap helper failed\n");
        }
        if (initialized) nexus_v1_shutdown(engine);
        free(engine);
        if (installed) {
            Nexus_TitleScreen launcher_title = {0};
            Nexus_V1_LauncherBootReceipt receipt;
            installed = nexus_v1_launcher_boot_level0_startup(root, &launcher_title, &receipt) &&
                receipt.engine && receipt.engine->startup_title_source_scene_ready &&
                !receipt.engine->startup_title_vdp_capture_verified &&
                launcher_title.owned_scene_session &&
                nexus_v1_title_session_render_scene(&launcher_title, pixels, sizeof(pixels));
            nexus_title_free(&launcher_title);
            nexus_v1_launcher_shutdown();
            if (!installed) fprintf(stderr, "Retail launcher source title failed\n");
        }
        if (!installed) { fprintf(stderr, "Engine-backed bootstrap installation failed\n"); goto done; }
    }
    nexus_v1_platform_bootstrap_destroy(boot);
    boot = NULL;
    previous = title.owned_scene_session;
    if (!previous || !nexus_v1_title_session_render_scene(&title, pixels, sizeof(pixels))) goto done;
    if (bootstrapped && memcmp(pixels, previous_pixels, sizeof(pixels))) {
        fprintf(stderr, "Title changed after releasing bootstrap or engine\n"); goto done;
    }
    {
        size_t visible = 0;
        for (size_t i = 0; i < sizeof(pixels); i += 4)
            visible += (pixels[i] | pixels[i + 1] | pixels[i + 2]) != 0;
        if (!visible) { fprintf(stderr, "Title composition is entirely black\n"); goto done; }
        printf("Title composition: %zu nonblack pixels\n", visible);
    }
    memcpy(previous_pixels, pixels, sizeof(pixels));
    if (INSTALL_AT(NEXUS_PLATFORM_BOOTSTRAP_READY, &depth, 0x060c8308) ||
        INSTALL(NEXUS_PLATFORM_BOOTSTRAP_READY, &invalid) ||
        title.owned_scene_session != previous ||
        !nexus_v1_title_session_render_scene(&title, pixels, sizeof(pixels)) ||
        memcmp(pixels, previous_pixels, sizeof(pixels)) ||
        memcmp(ram, saved, sizeof(ram)) || memcmp(vram, saved_vram, sizeof(vram))) goto done;
    {
        uint8_t *before = malloc(0x100000u), *after = malloc(0x100000u);
        Nexus_V1_TitleFrameResult explicit_result, owned_result;
        int16_t camera_word;
        int good = before && after;
        if (good) {
            memcpy(before, title.scene_binding->scene->work_ram_high, 0x100000u);
            /* This controlled frame uses a separately installed MAPD record
             * when the platform-only seed has no title allocation. */
            if (!nexus_v1_title_mapd_load_transfer_table(title_bin + 0xe278,
                    sizeof(title_bin) - 0xe278, before, 0x100000u, 0x06001000u))
                good = 0;
            before[0x82d18] = before[0x82d19] = before[0x82d1a] = 0;
            before[0x82d1b] = 1;
            memset(before + 0x64634, 0, 4);
            before[0x82d38] = 0; before[0x82d39] = 1;
            before[0x82d3a] = 0x82; before[0x82d3b] = 0;
            memset(before + 0x80af0, 0, 8);
            memset(before + 0x80c6c, 0, 4);
            memset(before + 0x80c5c, 0, 4);
            memset(before + 0x82694, 0, 48);
            good = nexus_v1_title_zoom_camera_word_from_work_ram(before, 0x100000u,
                &camera_word) &&
                nexus_v1_title_session_update_from_work_ram(&title, before, 0x100000u, 1, &state) &&
                nexus_v1_title_session_step_frame_with_input(&title, &state, 1, 0,
                    camera_word, 0, 0, NULL, NULL, &explicit_result);
        }
        if (good) {
            memcpy(after, title.scene_binding->scene->work_ram_high, 0x100000u);
            good = nexus_v1_title_session_update_from_work_ram(&title, before, 0x100000u, 1, &state) &&
                nexus_v1_title_session_step_frame_from_work_ram(&title, &state, 1, 0,
                    0, 0, NULL, NULL, &owned_result) &&
                owned_result.source_state == explicit_result.source_state &&
                owned_result.zoom_processed == explicit_result.zoom_processed &&
                !memcmp(after, title.scene_binding->scene->work_ram_high, 0x100000u);
        }
        if (good) {
            good = nexus_v1_title_session_update_from_work_ram(&title, before, 0x100000u, 1, &state) &&
                nexus_v1_title_session_step_frame(&title, &state, 1, 0, 0, 0, &owned_result) &&
                owned_result.source_state == explicit_result.source_state &&
                owned_result.zoom_processed == explicit_result.zoom_processed &&
                !memcmp(after, title.scene_binding->scene->work_ram_high, 0x100000u);
        }
        if (good) {
            TitleMapProbe probe = {0, 0, 0};
            static uint8_t prior_map[NEXUS_V1_TITLE_NBG1_MAP_BYTES];
            static uint8_t next_map[NEXUS_V1_TITLE_NBG1_MAP_BYTES];
            Nexus_V1_TitleMapTransfer transfer;
            good = nexus_v1_title_session_copy_nbg1_map(&title, prior_map, sizeof(prior_map));
            /* The platform bootstrap supplies the retail normal-layer descriptors. */
            static const uint8_t configs[2][32] = {
                {[1]=1,[5]=1,[6]=1,[12]=0x25,[13]=0xe0,[16]=0x25,[17]=0xe0,
                 [20]=0x25,[21]=0xe0,[24]=0x25,[25]=0xe0},
                {[5]=1,[12]=0x25,[13]=0xe5,[14]=0xc0,[16]=0x25,[17]=0xe5,[18]=0xc0,
                 [20]=0x25,[21]=0xe5,[22]=0xc0,[24]=0x25,[25]=0xe5,[26]=0xc0}
            };
            for (unsigned layer = 0; layer < 2; ++layer) {
                if (memcmp(before + 0x80af9 + layer * 0x4c, configs[layer] + 1, 31))
                    good = 0;
            }
            good = good && nexus_v1_title_session_update_from_work_ram(&title, before, 0x100000u, 1, &state) &&
                !nexus_v1_title_session_step_frame_with_input(&title, &state, 1, 1, 32,
                    0, 0, title_map_probe, &probe, &owned_result) &&
                probe.calls == 1 && probe.valid &&
                !memcmp(before, title.scene_binding->scene->work_ram_high, 0x100000u) &&
                nexus_v1_title_session_copy_nbg1_map(&title, next_map, sizeof(next_map)) &&
                !memcmp(prior_map, next_map, sizeof(prior_map));
            probe.accept = 1;
            if (good) good = nexus_v1_title_session_step_frame_with_input(&title, &state, 1, 1, 32,
                    0, 0, title_map_probe, &probe, &owned_result) &&
                probe.calls == 2 && probe.valid && !owned_result.state2.map_pending &&
                nexus_v1_title_session_map_transfer(&title, 0, &transfer) &&
                nexus_v1_title_session_copy_nbg1_map(&title, next_map, sizeof(next_map)) &&
                !memcmp(next_map, transfer.bytes, transfer.size) &&
                !memcmp(next_map + transfer.size, prior_map + transfer.size,
                    sizeof(next_map) - transfer.size);
            if (!good) fprintf(stderr, "Zoom map probe calls=%d valid=%d\n", probe.calls, probe.valid);
        }
        free(before); free(after);
        if (!good) { fprintf(stderr, "Owned title camera dispatch differs\n"); goto done; }
    }
    {
        uint8_t *seed = malloc(0x100000u), *after = malloc(0x100000u);
        Nexus_V1_TitleFrameResult result;
        int good = seed && after;
        if (good) {
            memcpy(seed, title.scene_binding->scene->work_ram_high, 0x100000u);
            memset(seed + 0x64634, 0, 4);
            memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 4;
            memset(seed + 0x82d24, 0, 4); seed[0x82d26] = 7; seed[0x82d27] = 8;
            good = nexus_v1_title_session_update_from_work_ram(&title, seed, 0x100000u, 1, &state) &&
                nexus_v1_title_session_step_frame_from_work_ram(&title, &state, 1, 0, 0, 0,
                    NULL, NULL, &result) && result.processed && result.outer_handoff;
        }
        if (good) {
            memcpy(after, title.scene_binding->scene->work_ram_high, 0x100000u);
            good = nexus_v1_title_session_step_frame_from_work_ram(&title, &state, 1, 0, 0, 0,
                NULL, NULL, &result) && result.outer_handoff && !result.processed &&
                !memcmp(after, title.scene_binding->scene->work_ram_high, 0x100000u);
        }
        free(seed); free(after);
        if (!good) { fprintf(stderr, "Outer title handoff was not preserved\n"); goto done; }
    }
    if (bootstrapped) {
        uint8_t *seed = malloc(0x100000u);
        TitleInitialProbe probe = {0, 1};
        Nexus_V1_TitleFrameResult result;
        int good = seed != NULL;
        if (good) {
            memcpy(seed, bootstrap_high, 0x100000u);
            memset(seed + 0x82d18, 0, 4);
            memset(seed + 0x64634, 0, 4);
            int updated = nexus_v1_title_session_update_from_work_ram(&title, seed, 0x100000u, 1, &state);
            good = updated &&
                !nexus_v1_title_session_step_frame_from_work_ram(&title, &state, 1, 0, 0,
                    0, title_initial_probe, &probe, &result) && probe.calls >= 2 &&
                !memcmp(seed, title.scene_binding->scene->work_ram_high, 0x100000u);
            if (!updated) fprintf(stderr, "Initial seed publication failed\n");
        }
        if (good) {
            probe = (TitleInitialProbe){0, 0};
            good = nexus_v1_title_session_step_frame_from_work_ram(&title, &state, 1, 0, 0,
                0, title_initial_probe, &probe, &result) && result.processed &&
                result.source_state == 0;
            if (good) {
                static const uint8_t packet[8] = {0,0,3,0x33,32,39,0xff,0xff};
                const uint8_t *r = title.scene_binding->scene->work_ram_high;
                good = !memcmp(r + 0x792ec, packet, sizeof(packet)) &&
                    r[0x792f4] == 0xff && r[0x792f5] == 0xff && probe.calls == 2;
            }
        }
        if (good) {
            int16_t word = 0;
            good = nexus_v1_title_zoom_camera_word_from_work_ram(
                title.scene_binding->scene->work_ram_high, 0x100000u, &word) && word > 36 &&
                nexus_v1_title_session_step_frame_from_work_ram(&title, &state, 1, 0, 0,
                    0, title_initial_probe, &probe, &result) &&
                result.source_state == 1 && !result.processed;
        }
        if (good) {
            uint8_t *expected = malloc(0x100000u);
            good = expected != NULL;
            if (good) {
                memcpy(expected, title.scene_binding->scene->work_ram_high, 0x100000u);
                good = nexus_v1_title_session_update_from_work_ram(&title, seed,
                    0x100000u, 1, &state) &&
                    nexus_v1_title_session_step_frame_from_work_ram(&title, &state,
                        1, 0, 0, 0, NULL, NULL, &result) && result.processed &&
                    !memcmp(expected, title.scene_binding->scene->work_ram_high, 0x100000u);
            }
            free(expected);
        }
        if (good) {
            Nexus_V1_TitleState2Result display_result;
            static uint8_t composed[NEXUS_FB_W * NEXUS_FB_H * 4U];
            memcpy(seed, title.scene_binding->scene->work_ram_high, 0x100000u);
            memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 2;
            memset(seed + 0x82d64, 0, 4);
            memset(seed + 0x82d28, 0, 4); seed[0x82d2b] = 1;
            memset(seed + 0x82d2e, 0, 2);
            good = nexus_v1_title_session_update_from_work_ram(&title, seed, 0x100000u, 1, &state) &&
                nexus_v1_title_session_step_state2(&title, &state, 1, 1, &display_result) &&
                display_result.processed &&
                nexus_v1_title_session_render_recorded_preview(&title, composed, sizeof(composed));
            if (good) {
                const uint8_t *r = title.scene_binding->scene->work_ram_high;
                size_t visible = 0;
                good = (r[0x95299] & 1u) && !(r[0x95299] & 2u);
                for (size_t i = 0; i < sizeof(composed); i += 4)
                    visible += (composed[i] | composed[i+1] | composed[i+2]) != 0;
                printf("State-two initial fade: %zu visible pixels\n", visible);
                memcpy(seed, r, 0x100000u);
                unsigned ticks = 0;
                while (good && (seed[0x80af6] || seed[0x80af7]) && ticks < 128u) {
                    good = nexus_v1_title_fade_advance(dm, sizeof(dm), seed, 0x100000u, 1) &&
                        nexus_v1_title_sprite_tick(dm, sizeof(dm), seed, 0x100000u, 1);
                    ++ticks;
                }
                good = good && ticks && !seed[0x80af6] && !seed[0x80af7] &&
                    nexus_v1_title_session_update_from_work_ram(&title, seed, 0x100000u, 1, &state) &&
                    nexus_v1_title_session_render_recorded_preview(&title, composed, sizeof(composed));
                visible = 0;
                for (size_t i = 0; i < sizeof(composed); i += 4)
                    visible += (composed[i] | composed[i+1] | composed[i+2]) != 0;
                printf("State-two after %u fade ticks: %zu visible pixels\n", ticks, visible);
                /* State three transfers the title records and resets color ratios. */
                memcpy(seed, title.scene_binding->scene->work_ram_high, 0x100000u);
                memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 3;
                {
                    Nexus_V1_TitleState3Plan remaining;
                    good = good &&
                        nexus_v1_title_session_update_from_work_ram(&title, seed, 0x100000u, 1, &state) &&
                        nexus_v1_title_session_step_state3(&title, &state, &remaining) &&
                        nexus_v1_title_session_render_recorded_preview(&title, composed, sizeof(composed));
                }
                visible = 0;
                for (size_t i = 0; i < sizeof(composed); i += 4)
                    visible += (composed[i] | composed[i+1] | composed[i+2]) != 0;
                printf("State-three title preview: %zu visible pixels\n", visible);
                good = good && !title.scene_binding->scene->work_ram_high[0x9618b];
                memcpy(seed, title.scene_binding->scene->work_ram_high, 0x100000u);
                ticks = 0;
                while (good && (seed[0x80af6] || seed[0x80af7]) && ticks < 128u) {
                    good = nexus_v1_title_fade_advance(dm, sizeof(dm), seed, 0x100000u, 1) &&
                        nexus_v1_title_sprite_tick(dm, sizeof(dm), seed, 0x100000u, 1);
                    ++ticks;
                }
                good = good && ticks && !seed[0x80af6] && !seed[0x80af7] &&
                    nexus_v1_title_session_update_from_work_ram(&title, seed, 0x100000u, 1, &state) &&
                    nexus_v1_title_session_render_recorded_preview(&title, composed, sizeof(composed));
                visible = 0;
                for (size_t i = 0; i < sizeof(composed); i += 4)
                    visible += (composed[i] | composed[i+1] | composed[i+2]) != 0;
                good = good && visible > 1000u;
                if (good) {
                    static uint8_t presented[sizeof(composed)];
                    good = nexus_v1_title_session_render_scene(&title, presented, sizeof(presented)) &&
                        !memcmp(presented, composed, sizeof(composed));
                }
                printf("State-three after %u fade ticks: %zu visible pixels\n", ticks, visible);
                /* Join authentic menu descriptor records to the bootstrapped
                 * scene for this integration test. The mixed snapshot is
                 * not a captured display frame. */
                if (good && getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR")) {
                    static uint8_t capture[0x100000], presented[sizeof(composed)];
                    char path[4096];
                    const char *dir = getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR");
                    int n = snprintf(path, sizeof(path), "%s/wram-hi.bin", dir);
                    FILE *file = n > 0 && (size_t)n < sizeof(path) ? fopen(path, "rb") : NULL;
                    good = file && fread(capture, 1, sizeof(capture), file) == sizeof(capture) &&
                        fgetc(file) == EOF && asset_memory_matches_md5(capture, sizeof(capture),
                            "687c143e4ed87db501af74ec0d2b9737");
                    if (file) fclose(file);
                    for (unsigned row = 0; good && row < 3; ++row) {
                        for (unsigned frame = 0; good && frame < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++frame) {
                            Nexus_V1_TitleMenuLayoutSprite layout[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
                            good = nexus_v1_title_menu_layout(dm, sizeof(dm), row, frame,
                                layout, NEXUS_V1_TITLE_MENU_SPRITE_COUNT);
                            for (size_t i = 0; good && i < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++i) {
                                size_t offset = 0x4be44u + (size_t)layout[i].sprite_id * 10u;
                                if (offset > sizeof(capture) - 10u) { good = 0; break; }
                                memcpy(seed + offset, capture + offset, 10u);
                            }
                        }
                    }
                    if (good) {
                        Nexus_V1_RetailTitleMenuState menu = state;
                        menu.menu_active = 1; menu.configuration_active = 0;
                        menu.selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
                        good = nexus_v1_title_session_update_from_work_ram(&title, seed, 0x100000u, 1, &state) &&
                            nexus_v1_title_session_render_recorded_menu_preview(&title, &menu, composed, sizeof(composed)) &&
                            nexus_v1_title_session_render_menu(&title, &menu, presented, sizeof(presented)) &&
                            !memcmp(presented, composed, sizeof(composed));
                        menu.selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
                        good = good && nexus_v1_title_session_render_recorded_menu_preview(
                            &title, &menu, presented, sizeof(presented)) &&
                            memcmp(presented, composed, sizeof(composed));
                        if (!good) fprintf(stderr, "Recorded menu composition differs\n");
                    }
                }

            }
        }
        free(seed);
        if (!good) { fprintf(stderr, "Bootstrap title state zero failed after %u callbacks\n", probe.calls); goto done; }
    }
    ok = 1;
done:
    nexus_v1_platform_bootstrap_destroy(boot);
    nexus_v1_title_session_clear(&title);
    if (!ok) return 1;
    puts("PASS: platform title session renders and preserves seeds and prior session");
    return 0;
}
