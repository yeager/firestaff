#include "nexus_v1_title_session.h"
#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_texture_restore.h"
#include "nexus_v1_title_cg.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_title_scene_state.h"
#include "nexus_v1_title_camera_seed.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_scene_resources.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_scene_bounds_walk.h"
#include "nexus_v1_scene_packet_plan.h"
#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_title_vdp1_bank.h"
#include "nexus_v1_title_menu_publication.h"
#include "nexus_v1_scene_light.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_memory_arenas.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_saturn_position.h"
#include <limits.h>

#include <stdlib.h>
#include <string.h>

static uint32_t title_session_read_long(const uint8_t *p);
static int title_session_render_scene(const Nexus_TitleScreen *title,
    struct Nexus_V1_TitleSession *session, Nexus_V1_TitleHostBinding *host,
    uint8_t *rgba, size_t capacity);
static int title_session_compose_recorded(const Nexus_TitleScreen *title,
    const Nexus_V1_TitleMenuPublication *menu, uint8_t *rgba, size_t capacity);

struct Nexus_V1_TitleSession {
    Nexus_V1_TitleHostBinding host;
    Nexus_V1_TitleSceneBinding scene;
    Nexus_V1_TitleSceneMenuInput menu;
    Nexus_V1_SceneVdp1RasterState menu_raster;
    Nexus_V1_SceneBankCandidateState candidates;
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster;
    Nexus_V1_SceneVdp1PacketState packet;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_SceneVdp1WordSurface display_surface;
    Nexus_V1_SceneTextureResources *textures;
    Nexus_V1_Level *owned_level;
    uint8_t *owned_dgn, *owned_dm;
    uint8_t display_vram[0x80000], display_cram[0x1000], registers[0x120];
    uint8_t title_bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES];
    uint8_t title_nbg1_map[NEXUS_V1_TITLE_NBG1_MAP_BYTES];
    uint8_t title_nbg2_map[NEXUS_V1_TITLE_NBG2_MAP_BYTES];
    Nexus_V1_GameplayWorkspace *workspace;
    uint8_t *ram;
    int32_t camera_parent[12], scene_parent[12];
    int menu_frame_valid, cached_region;
    int source_bootstrap_menu;
    Nexus_V1_RetailTitleMenuState cached_menu;
    Nexus_V1_SceneCamera cached_camera, cached_next_camera;
    Nexus_V1_SceneWindow cached_window;
    Nexus_V1_TitleMenuPublication cached_publication;
    int32_t cached_position[3], cached_height;
    uint16_t cached_angles[3];
    int16_t cached_step;
    const uint8_t *cached_title_bytes, *cached_cg, *cached_bitmap;
    size_t cached_title_size, cached_cg_size;
    uint8_t menu_frame[NEXUS_FB_W * NEXUS_FB_H * 4U];
};

static int title_menu_matches(const Nexus_V1_RetailTitleMenuState *a,
                              const Nexus_V1_RetailTitleMenuState *b)
{
    /* The marker timer affects the next tick, not the current image. */
    return a->menu_active == b->menu_active && a->selection == b->selection &&
        a->configuration_active == b->configuration_active &&
        a->configuration_row == b->configuration_row &&
        a->music_enabled == b->music_enabled && a->stereo_enabled == b->stereo_enabled &&
        a->easy_level_enabled == b->easy_level_enabled &&
        a->monster_gauge_enabled == b->monster_gauge_enabled &&
        a->marker_clock.frame == b->marker_clock.frame;
}

static int title_camera_matches(const Nexus_V1_SceneCamera *a,
                                const Nexus_V1_SceneCamera *b)
{
    return a->order == b->order &&
        !memcmp(a->first_translation, b->first_translation, sizeof(a->first_translation)) &&
        !memcmp(a->origin_translation, b->origin_translation, sizeof(a->origin_translation)) &&
        !memcmp(a->angles, b->angles, sizeof(a->angles));
}

int nexus_v1_title_session_render_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity)
{
    struct Nexus_V1_TitleSession *s = title ? title->owned_scene_session : NULL;
    size_t bytes = (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U;
    Nexus_V1_SceneCamera input_camera;
    int ok;
    if (!title || !state || !rgba || capacity < bytes) return 0;
    if (!s || title->scene_binding != &s->host || !s->host.native_menu) {
        return state->configuration_active
            ? nexus_v1_title_host_render_configuration(title, state, rgba, capacity)
            : nexus_v1_title_host_render_menu(title, state, rgba, capacity);
    }
    if (s->menu_frame_valid && title_menu_matches(state, &s->cached_menu) &&
        title_camera_matches(&s->host.camera, &s->cached_camera) &&
        !memcmp(s->host.position, s->cached_position, sizeof(s->cached_position)) &&
        !memcmp(s->host.angles, s->cached_angles, sizeof(s->cached_angles)) &&
        s->host.height_offset == s->cached_height && s->host.vertical_step == s->cached_step &&
        title->retail_menu_source_region == s->cached_region &&
        title->retail_menu_source_bytes == s->cached_title_bytes &&
        title->retail_menu_source_size == s->cached_title_size &&
        title->retail_title_cg == s->cached_cg &&
        title->retail_title_cg_size == s->cached_cg_size &&
        title->retail_menu_nbg0_bitmap == s->cached_bitmap) {
        memcpy(rgba, s->menu_frame, bytes);
        /* A cached frame has the same output state as a successful render. */
        s->host.camera = s->cached_next_camera;
        s->host.window = s->cached_window;
        s->host.native_publication = s->cached_publication;
        return 1;
    }
    s->menu_frame_valid = 0;
    input_camera = s->host.camera;
    if (s->source_bootstrap_menu) {
        /* The platform bootstrap has no published menu descriptor table yet.
         * Draw the authenticated source sprites over the source-owned scene. */
        Nexus_V1_SceneWindow input_window = s->host.window;
        ok = title_session_render_scene(title, s, &s->host, s->menu_frame,
                sizeof(s->menu_frame)) &&
            nexus_v1_retail_title_menu_overlay_rgba(title, state, 0, s->menu_frame,
                sizeof(s->menu_frame));
        if (ok) memcpy(rgba, s->menu_frame, bytes);
        else {
            s->host.camera = input_camera;
            s->host.window = input_window;
        }
    } else {
        ok = state->configuration_active
            ? nexus_v1_title_host_render_configuration(title, state, rgba, capacity)
            : nexus_v1_title_host_render_menu(title, state, rgba, capacity);
        if (ok && !state->configuration_active)
            title_session_compose_recorded(title, &s->host.native_publication, rgba, capacity);
    }
    if (!ok) return 0;
    memcpy(s->menu_frame, rgba, bytes);
    s->cached_menu = *state;
    /* Rendering consumes the previous camera and publishes the next one.
     * Key the frame by its input, and retain the output for cache hits. */
    s->cached_camera = input_camera;
    s->cached_next_camera = s->host.camera;
    s->cached_window = s->host.window;
    s->cached_publication = s->host.native_publication;
    memcpy(s->cached_position, s->host.position, sizeof(s->cached_position));
    memcpy(s->cached_angles, s->host.angles, sizeof(s->cached_angles));
    s->cached_height = s->host.height_offset;
    s->cached_step = s->host.vertical_step;
    s->cached_title_bytes = title->retail_menu_source_bytes;
    s->cached_title_size = title->retail_menu_source_size;
    s->cached_cg = title->retail_title_cg;
    s->cached_cg_size = title->retail_title_cg_size;
    s->cached_bitmap = title->retail_menu_nbg0_bitmap;
    s->cached_region = title->retail_menu_source_region;
    s->menu_frame_valid = 1;
    return 1;
}

static void title_session_destroy(struct Nexus_V1_TitleSession *session)
{
    if (!session) return;
    nexus_v1_gameplay_workspace_destroy(session->workspace);
    nexus_v1_scene_texture_resources_destroy(session->textures);
    free(session->owned_level);
    free(session->owned_dgn);
    free(session->owned_dm);
    free(session->ram);
    free(session);
}

/* Render the scene before menu sprites are published. Rebuild the same
 * source-owned VDP2 memory used by the menu, retaining the VDP1 scene draws. */
static int title_session_render_scene(const Nexus_TitleScreen *title,
    struct Nexus_V1_TitleSession *session, Nexus_V1_TitleHostBinding *host,
    uint8_t *rgba, size_t capacity)
{
    Nexus_V1_TitleSceneBinding *binding = NULL;
    Nexus_V1_SceneVdp1WordSurface *blank = NULL;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_TitleHostBinding staged_host;
    Nexus_TitleScreen staged_title;
    uint8_t registers[0x120] = {0}, *memory = NULL;
    int ok = 0;
    if (!title || !session || !host || !host->verified_scene || !host->scene ||
        !host->scene->display || !rgba) return 0;
    binding = malloc(sizeof(*binding));
    blank = calloc(1, sizeof(*blank));
    memory = calloc(1, 0x81000U);
    if (!binding || !blank || !memory) goto done;
    if (!session->menu.source_nbg0_bitmap ||
        session->menu.source_nbg0_bitmap_size != sizeof(session->title_bitmap)) goto done;
    if (!nexus_v1_title_maps_initialize(host->dm, host->dm_size,
            host->scene->work_ram_high, host->scene->work_ram_size,
            host->scene->work_ram_scene_verified, memory, 0x80000U)) goto done;
    memcpy(memory, session->menu.source_nbg0_bitmap, sizeof(session->title_bitmap));
    if (!nexus_v1_title_cg_upload(session->menu.title_cg, session->menu.title_cg_size,
            memory, 0x80000U) ||
        !nexus_v1_title_nbg0_build_palette(session->menu.title_bin, session->menu.title_size,
            memory + 0x80000U, 0x1000U) ||
        session->menu.title_size < 0xe278u ||
        !nexus_v1_title_mapd_palette(session->menu.title_bin + 0xe278u,
            session->menu.title_size - 0xe278u, memory + 0x80000U, 0x1000U) ||
        !nexus_v1_title_build_back_table(host->dm, host->dm_size, memory, 0x80000U))
        goto done;
    if (session->menu.source_nbg1_map)
        memcpy(memory + 0x5c000U, session->menu.source_nbg1_map, sizeof(session->title_nbg1_map));
    if (session->menu.source_nbg2_map)
        memcpy(memory + 0x60000U, session->menu.source_nbg2_map, sizeof(session->title_nbg2_map));
    memset(blank->command_owner, 0xff, sizeof(blank->command_owner));
    memcpy(binding, host->verified_scene, sizeof(*binding));
    display = *host->scene->display;
    if (display.registers) {
        if (display.registers_size < sizeof(registers)) goto done;
        memcpy(registers, display.registers, sizeof(registers));
    }
    display.display = blank;
    display.vram = memory;
    display.vram_size = 0x80000U;
    display.cram = memory + 0x80000U;
    display.cram_size = 0x1000U;
    display.registers = registers;
    display.registers_size = sizeof(registers);
    binding->scene.display = &display;
    staged_host = *host;
    staged_host.verified_scene = binding;
    staged_host.scene = nexus_v1_title_scene_binding_apply(binding);
    staged_title = *title;
    staged_title.scene_binding = &staged_host;
    ok = nexus_v1_title_host_render(&staged_title, NEXUS_V1_TITLE_PRESENTATION_SCENE,
        rgba, capacity);
    if (ok) {
        host->camera = staged_host.camera;
        host->window = staged_host.window;
        /* The host render advances the camera. The recorded composition uses
         * the owned work-RAM snapshot for this frame and publishes only on
         * success, leaving the host result available if a packet cannot bind. */
        if (host == &session->host && title->scene_binding == host)
            nexus_v1_title_session_render_recorded_preview(title, rgba, capacity);
    }
done:
    free(memory);
    free(blank);
    free(binding);
    return ok;
}

static int title_session_validate(const Nexus_TitleScreen *title,
    struct Nexus_V1_TitleSession *session, Nexus_V1_TitleHostBinding *host,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity)
{
    if (!state->menu_active)
        return title_session_render_scene(title, session, host, rgba, capacity);
    if (session->source_bootstrap_menu)
        return title_session_render_scene(title, session, host, rgba, capacity) &&
            nexus_v1_retail_title_menu_overlay_rgba(title, state, 0, rgba, capacity);
    if (state->configuration_active)
        return nexus_v1_title_host_render_configuration(title, state, rgba, capacity);
    return nexus_v1_title_host_render_menu(title, state, rgba, capacity);
}

int nexus_v1_title_session_render_scene(const Nexus_TitleScreen *title,
    uint8_t *rgba, size_t capacity)
{
    struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host) return 0;
    return title_session_render_scene(title, session, &session->host, rgba, capacity);
}

static int title_session_render_recorded_packets(const Nexus_TitleScreen *title,
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1BatchReceipt *receipt,
    int prepare_frame)
{
    struct Nexus_V1_TitleSession *session;
    const Nexus_V1_TitleSceneRenderInput *scene;
    Nexus_V1_ScenePacketOrigin *origins = NULL;
    Nexus_V1_SceneVdp1WordSurface *scratch = NULL;
    Nexus_V1_SceneVdp1RasterWorkspace workspace = {0};
    uint8_t *ram = NULL, *frame_vram = NULL, *frame_le = NULL;
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster;
    uint32_t directory;
    size_t processed = 0, count = 0;
    int ok = 0;
    if (!title || !(session = title->owned_scene_session) || title->scene_binding != &session->host ||
        !(scene = session->host.scene) || !scene->source_hash_verified || !scene->dgn ||
        scene->dgn_size <= 0 || !session->host.dm || !session->ram || !output || !receipt ||
        !nexus_v1_title_scene_directory_base(scene->dgn, (size_t)scene->dgn_size,
            title_session_read_long(session->ram + 0x6457c), &directory)) return 0;
    ram = malloc(0x100000u);
    origins = malloc(65534u * sizeof(*origins));
    scratch = malloc(sizeof(*scratch));
    workspace.decoded_capacity = workspace.packed_capacity = 504u * 255u * 2u;
    workspace.decoded_pixels = malloc(workspace.decoded_capacity);
    workspace.packed_image = malloc(workspace.packed_capacity);
    if (!ram || !origins || !scratch || !workspace.decoded_pixels || !workspace.packed_image) goto done;
    memcpy(ram, session->ram, 0x100000u);
    bank = session->bank;
    raster = session->raster;
    if (prepare_frame) {
        /* 06011076 calls 0601128E, which switches the render pool before
         * the title update. Keep this diagnostic frame private. */
        frame_vram = malloc(0x80000u);
        frame_le = malloc(0x80000u);
        if (!frame_vram || !frame_le || !bank.vram_bus || bank.vram_size != 0x80000u) goto done;
        memcpy(frame_vram, bank.vram_bus, 0x80000u);
        if (!nexus_v1_scene_select_render_pool(ram, 0x100000u, frame_vram,
                0x80000u, 1, 1)) goto done;
        for (size_t i = 0; i < 0x80000u; i += 2) {
            frame_le[i] = frame_vram[i + 1];
            frame_le[i + 1] = frame_vram[i];
        }
        bank.vram_bus = frame_vram;
        raster.vram_le = frame_le;
        raster.vram_size = 0x80000;
        raster.vram_verified = 1;
    }
    if (!nexus_v1_scene_render_prepare_shade(ram, 0x100000u, 1) ||
        !nexus_v1_scene_depth_begin(ram, 0x100000u, 1) ||
        !nexus_v1_scene_bounds_render_frame_recorded(ram, 0x100000u, 1,
            session->host.dm, session->host.dm_size, UINT32_C(0x06049b10),
            session->camera_parent, session->scene_parent, nexus_v1_scene_bounds_title_callback_idle,
            NULL, &processed, origins, 65534u, &count) || !processed ||
        !nexus_v1_title_rasterize_recorded_packets(output, scratch, ram, 0x100000u, 1,
            directory, scene->dgn, (size_t)scene->dgn_size, session->host.dm, session->host.dm_size,
            origins, count, &bank, &raster, &workspace, receipt)) goto done;
    ok = 1;
done:
    free(frame_le);
    free(frame_vram);
    free(workspace.packed_image);
    free(workspace.decoded_pixels);
    free(scratch);
    free(origins);
    free(ram);
    return ok;
}

int nexus_v1_title_session_render_recorded_packets(const Nexus_TitleScreen *title,
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    return title_session_render_recorded_packets(title, output, receipt, 0);
}

static int title_session_compose_recorded(const Nexus_TitleScreen *title,
    const Nexus_V1_TitleMenuPublication *menu, uint8_t *rgba, size_t capacity)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_SceneVdp1WordSurface *surface = NULL;
    Nexus_V1_Vdp2SceneFrame *frame = NULL;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_SceneVdp1BatchReceipt packets;
    Nexus_V1_Vdp2SceneReceipt composition;
    uint8_t registers[0x120] = {0}, *memory = NULL;
    int ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !rgba ||
        capacity < (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U ||
        !session->menu.source_nbg0_bitmap ||
        session->menu.source_nbg0_bitmap_size != sizeof(session->title_bitmap)) return 0;
    surface = calloc(1, sizeof(*surface));
    frame = malloc(sizeof(*frame));
    memory = calloc(1, 0x81000U);
    if (!surface || !frame || !memory) goto done;
    memset(surface->command_owner, 0xff, sizeof(surface->command_owner));
    if (!title_session_render_recorded_packets(title, surface, &packets, 1) ||
        !nexus_v1_title_maps_initialize(session->host.dm, session->host.dm_size,
            session->host.scene->work_ram_high, session->host.scene->work_ram_size,
            session->host.scene->work_ram_scene_verified, memory, 0x80000U)) goto done;
    memcpy(memory, session->menu.source_nbg0_bitmap, sizeof(session->title_bitmap));
    if (!nexus_v1_title_cg_upload(session->menu.title_cg, session->menu.title_cg_size,
            memory, 0x80000U) ||
        !nexus_v1_title_nbg0_build_palette(session->menu.title_bin, session->menu.title_size,
            memory + 0x80000U, 0x1000U) ||
        session->menu.title_size < 0xe278u ||
        !nexus_v1_title_mapd_palette(session->menu.title_bin + 0xe278u,
            session->menu.title_size - 0xe278u, memory + 0x80000U, 0x1000U) ||
        !nexus_v1_title_build_back_table(session->host.dm, session->host.dm_size,
            memory, 0x80000U)) goto done;
    if (session->menu.source_nbg1_map)
        memcpy(memory + 0x5c000U, session->menu.source_nbg1_map, sizeof(session->title_nbg1_map));
    if (session->menu.source_nbg2_map)
        memcpy(memory + 0x60000U, session->menu.source_nbg2_map, sizeof(session->title_nbg2_map));
    display = session->display;
    if (display.registers) {
        if (display.registers_size < sizeof(registers)) goto done;
        memcpy(registers, display.registers, sizeof(registers));
    }
    if (!nexus_v1_vdp2_scene_registers_from_shadow(session->ram, 0x100000U, 1,
            registers, sizeof(registers))) goto done;
    display.display = surface;
    display.vram = memory;
    display.vram_size = 0x80000U;
    display.cram = memory + 0x80000U;
    display.cram_size = 0x1000U;
    display.registers = registers;
    display.registers_size = sizeof(registers);
    if (menu) {
        Nexus_V1_TitleMenuPublicationSnapshot snapshot;
        Nexus_V1_SceneVdp1RasterState raster;
        Nexus_V1_SceneVdp1BatchReceipt sprites;
        if (!session->menu.raster || !nexus_v1_title_menu_publication_display(menu, &snapshot) ||
            packets.commands > (size_t)(UINT16_MAX - session->menu.raster->command_index)) goto done;
        raster = *session->menu.raster;
        raster.command_index = (uint16_t)(raster.command_index + packets.commands);
        for (size_t i = 0; i < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++i) {
            const uint8_t *descriptor = snapshot.descriptors + i * 10u;
            unsigned colour = ((unsigned)descriptor[6] << 8) | descriptor[7];
            Nexus_V1_TitleMenuSource source;
            if ((size_t)(colour & 0x03f0u) * 2u < NEXUS_V1_TITLE_NBG0_PALETTE_BYTES ||
                !nexus_v1_title_menu_sprite_source(snapshot.layout[i].sprite_id, &source) ||
                !nexus_v1_title_menu_upload_palette(snapshot.layout[i].sprite_id,
                    descriptor, 10u, 1, session->menu.title_bin,
                    session->menu.title_size, memory + 0x80000U, 0x1000U)) goto done;
            for (size_t j = 0; j < i; ++j) {
                const uint8_t *prior = snapshot.descriptors + j * 10u;
                unsigned prior_colour = ((unsigned)prior[6] << 8) | prior[7];
                Nexus_V1_TitleMenuSource other;
                if ((colour & 0x03f0u) == (prior_colour & 0x03f0u) &&
                    (!nexus_v1_title_menu_sprite_source(snapshot.layout[j].sprite_id, &other) ||
                     memcmp(session->menu.title_bin + source.palette_offset,
                         session->menu.title_bin + other.palette_offset, 32u))) goto done;
            }
        }
        if (!nexus_v1_title_menu_vdp1_draw_words(surface, snapshot.layout,
                NEXUS_V1_TITLE_MENU_SPRITE_COUNT, snapshot.descriptors,
                sizeof(snapshot.descriptors), 1, session->menu.title_bin,
                session->menu.title_size, memory + 0x80000U, 0x1000U, &raster, &sprites)) goto done;
    }
    if (registers[0x20] == 0 && registers[0x21] <= 7 && registers[0x21] != 1) {
        if (!nexus_v1_vdp2_scene_compose_title_nbg1(frame, &display, &composition)) goto done;
    } else if (!nexus_v1_vdp2_scene_compose_title(frame, &display, &composition)) {
        if (registers[0x20] || registers[0x21] != 1 ||
            !nexus_v1_vdp2_scene_compose_title_nbg1(frame, &display, &composition)) goto done;
    }
    ok = nexus_v1_vdp2_scene_rgba_bytes(frame, rgba, capacity);
done:
    free(memory);
    free(frame);
    free(surface);
    return ok;
}

int nexus_v1_title_session_render_recorded_preview(const Nexus_TitleScreen *title,
    uint8_t *rgba, size_t capacity)
{
    return title_session_compose_recorded(title, NULL, rgba, capacity);
}

int nexus_v1_title_session_render_recorded_menu_preview(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_TitleMenuPublication publication = {0};
    if (!title || !(session = title->owned_scene_session) || title->scene_binding != &session->host ||
        !state || !state->menu_active || state->configuration_active ||
        state->selection < NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME ||
        state->selection > NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION ||
        !nexus_v1_title_menu_publication_capture_selection(&publication,
            session->host.dm, session->host.dm_size, session->ram, 0x100000u, 1,
            (unsigned)state->selection, state->marker_clock.frame) ||
        !nexus_v1_title_menu_publication_publish(&publication)) return 0;
    return title_session_compose_recorded(title, &publication, rgba, capacity);
}

void nexus_v1_title_session_clear(Nexus_TitleScreen *title)
{
    struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session)) return;
    if (title->scene_binding == &session->host) title->scene_binding = NULL;
    title->owned_scene_session = NULL;
    title_session_destroy(session);
}

/* Restore source-owned textures and copy the remaining hardware inputs. */
static int title_session_copy_scene(struct Nexus_V1_TitleSession *s,
    const Nexus_V1_TitleSceneRenderInput *source, Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *ram, size_t ram_size, const uint8_t *dm, size_t dm_size)
{
    const Nexus_V1_GridTextureFlags *flags;
    const Nexus_V1_LoaderBases *bases;
    size_t i;
    if (!source->bank || !source->raster || !source->packet || !source->display ||
        !source->candidates || !source->grid_flags || !source->bank->vram_bus ||
        source->bank->vram_size != 0x80000u || !source->raster->vram_le ||
        source->raster->vram_size != 0x80000) return 0;
    for (i = 0; i < 0x80000u; i += 2)
        if (source->raster->vram_le[i] != source->bank->vram_bus[i + 1] ||
            source->raster->vram_le[i + 1] != source->bank->vram_bus[i]) return 0;
    s->textures = nexus_v1_title_texture_restore(source->dgn, (size_t)source->dgn_size,
        dm, dm_size, ram, ram_size, 1, source->bank->vram_bus, source->bank->vram_size);
    if (!s->textures) return 0;
    s->candidates = *source->candidates;
    s->raster = *source->raster;
    if (!nexus_v1_scene_texture_resources_bind(s->textures, &s->candidates,
            &s->bank, &s->raster, &flags, &bases) ||
        s->bank.first != source->bank->first || s->bank.count != source->bank->count ||
        s->bank.palette_vram_base != source->bank->palette_vram_base ||
        memcmp(flags->flags, source->grid_flags, sizeof(flags->flags))) return 0;
    /* The restored bank and shading tables establish these independently of
     * the command-derived clipping and display mode. */
    s->raster.source_palette_active = 1;
    s->raster.vram_verified = 1;
    s->packet = *source->packet;
    s->display = *source->display;
    if (s->display.display) {
        memcpy(&s->display_surface, s->display.display, sizeof(s->display_surface));
        s->display.display = &s->display_surface;
    }
    if (s->display.vram) {
        if (s->display.vram_size != sizeof(s->display_vram)) return 0;
        memcpy(s->display_vram, s->display.vram, sizeof(s->display_vram));
        s->display.vram = s->display_vram;
    }
    if (s->display.cram) {
        if (s->display.cram_size != sizeof(s->display_cram)) return 0;
        memcpy(s->display_cram, s->display.cram, sizeof(s->display_cram));
        s->display.cram = s->display_cram;
    }
    if (s->display.registers) {
        if (s->display.registers_size < sizeof(s->registers)) return 0;
        memcpy(s->registers, s->display.registers, sizeof(s->registers));
        s->display.registers = s->registers;
        s->display.registers_size = sizeof(s->registers);
    }
    *scene = *source;
    scene->candidates = &s->candidates;
    scene->bank = &s->bank;
    scene->raster = &s->raster;
    scene->packet = &s->packet;
    scene->display = &s->display;
    scene->grid_flags = flags->flags;
    return 1;
}

int nexus_v1_title_session_install(Nexus_TitleScreen *title,
    const Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_TitleSceneMenuInput *menu,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_TitleScreen staged;
    Nexus_V1_TitleSceneRenderInput owned_scene;
    Nexus_V1_TitleHostBinding initial_host;
    uint8_t *frame = NULL;
    int ok = 0;
    if (!title || !scene || !ram || ram_size != 0x100000u || !verified ||
        !dm || !camera_parent || !scene_parent || !menu ||
        !menu->source_display_only || !state ||
        (title->scene_binding && (!title->owned_scene_session ||
            title->scene_binding != &title->owned_scene_session->host))) return 0;
    session = calloc(1, sizeof(*session));
    if (!session) return 0;
    session->ram = malloc(ram_size);
    session->workspace = nexus_v1_gameplay_workspace_create(capacity);
    frame = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * 4u);
    if (!session->ram || !session->workspace || !frame) goto done;
    memcpy(session->ram, ram, ram_size);
    memcpy(session->camera_parent, camera_parent, sizeof(session->camera_parent));
    memcpy(session->scene_parent, scene_parent, sizeof(session->scene_parent));
    session->menu = *menu;
    if (menu->source_nbg0_bitmap) {
        if (menu->source_nbg0_bitmap_size != sizeof(session->title_bitmap)) goto done;
        memcpy(session->title_bitmap, menu->source_nbg0_bitmap, sizeof(session->title_bitmap));
    } else if (!nexus_v1_title_nbg0_build_bitmap(menu->title_bin, menu->title_size,
            session->title_bitmap, sizeof(session->title_bitmap))) goto done;
    session->menu.source_nbg0_bitmap = session->title_bitmap;
    session->menu.source_nbg0_bitmap_size = sizeof(session->title_bitmap);
    if (menu->source_nbg1_map) {
        if (menu->source_nbg1_map_size != sizeof(session->title_nbg1_map)) goto done;
        memcpy(session->title_nbg1_map, menu->source_nbg1_map, sizeof(session->title_nbg1_map));
        session->menu.source_nbg1_map = session->title_nbg1_map;
    } else {
        if (menu->source_nbg1_map_size ||
            !nexus_v1_title_nbg1_map_initialize(dm, dm_size, ram, ram_size,
                verified, session->title_nbg1_map, sizeof(session->title_nbg1_map)))
            goto done;
        /* 06037BD8 initializes layer one before the title state machine.
         * State three later repeats the same source transfer. */
        session->menu.source_nbg1_map = session->title_nbg1_map;
        session->menu.source_nbg1_map_size = sizeof(session->title_nbg1_map);
    }
    if (menu->source_nbg2_map) {
        if (menu->source_nbg2_map_size != sizeof(session->title_nbg2_map)) goto done;
        memcpy(session->title_nbg2_map, menu->source_nbg2_map, sizeof(session->title_nbg2_map));
    } else {
        uint8_t *vram = calloc(1, 0x80000U);
        int initialized = vram && !menu->source_nbg2_map_size &&
            nexus_v1_title_normal_map_initialize(dm, dm_size, ram, ram_size, verified, 2, vram, 0x80000U);
        if (initialized) memcpy(session->title_nbg2_map, vram + 0x60000U, sizeof(session->title_nbg2_map));
        free(vram);
        if (!initialized) goto done;
    }
    session->menu.source_nbg2_map = session->title_nbg2_map;
    session->menu.source_nbg2_map_size = sizeof(session->title_nbg2_map);
    if (menu->raster) {
        session->menu_raster = *menu->raster;
        /* The menu's source sprites do not read Gouraud tables. */
        session->menu_raster.vram_le = session->raster.vram_le;
        session->menu_raster.vram_size = session->raster.vram_size;
        session->menu.raster = &session->menu_raster;
    }
    session->menu.publication = NULL;
    if (!title_session_copy_scene(session, scene, &owned_scene,
            session->ram, ram_size, dm, dm_size)) goto done;
    session->host.scene = &owned_scene;
    session->host.workspace = nexus_v1_gameplay_workspace_render(session->workspace);
    session->host.workspace->clear_projection_per_node = 0;
    session->host.workspace->clear_projection_per_frame = 1;
    session->host.dm = dm;
    session->host.dm_size = dm_size;
    session->host.camera_parent = session->camera_parent;
    session->host.scene_parent = session->scene_parent;
    session->host.transforms = nexus_v1_gameplay_workspace_nodes(session->workspace,
        &session->host.transform_capacity);
    session->host.menu = &session->menu;
    staged = *title;
    if (!nexus_v1_title_host_bind_from_work_ram(&staged, &session->host,
            &session->scene, session->ram, ram_size, verified) ||
        !nexus_v1_title_host_pose_from_work_ram(&session->host)) goto done;
    initial_host = session->host;
    if (!title_session_validate(&staged, session, &session->host, state, frame,
            (size_t)NEXUS_FB_W * NEXUS_FB_H * 4u)) goto done;
    /* Validation must not consume the first source pose or publication. */
    session->host = initial_host;
    nexus_v1_title_session_clear(title);
    title->owned_scene_session = session;
    title->scene_binding = &session->host;
    ok = 1;
done:
    free(frame);
    if (!ok) title_session_destroy(session);
    return ok;
}

int nexus_v1_title_session_update_from_work_ram(Nexus_TitleScreen *title,
    const uint8_t *ram, size_t ram_size, int verified,
    const Nexus_V1_RetailTitleMenuState *state)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_TitleSceneBinding *prepared = NULL;
    Nexus_V1_TitleHostBinding host;
    Nexus_TitleScreen staged;
    uint8_t *copy = NULL, *frame = NULL, *old;
    size_t frame_size = (size_t)NEXUS_FB_W * NEXUS_FB_H * 4u;
    int ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !ram || ram_size != 0x100000u ||
        !verified || !state) return 0;
    prepared = malloc(sizeof(*prepared));
    copy = malloc(ram_size);
    frame = malloc(frame_size);
    if (!prepared || !copy || !frame) goto done;
    memcpy(copy, ram, ram_size);
    host = session->host;
    staged = *title;
    if (!nexus_v1_title_host_bind_from_work_ram(&staged, &host, prepared,
            copy, ram_size, verified) ||
        prepared->state.palette_base != session->bank.palette_vram_base ||
        prepared->state.shading.table_base != session->scene.state.shading.table_base ||
        prepared->state.root_child != session->scene.state.root_child ||
        !nexus_v1_title_host_pose_from_work_ram(&host)) goto done;
    /* Render against a staged host so validation cannot advance the live pose. */
    {
        Nexus_V1_TitleHostBinding initial = host;
        if (!title_session_validate(&staged, session, &host, state, frame, frame_size)) goto done;
        host = initial;
    }
    old = session->ram;
    session->ram = copy;
    copy = NULL;
    session->scene = *prepared;
    host.scene = nexus_v1_title_scene_binding_apply(&session->scene);
    host.verified_scene = &session->scene;
    session->host = host;
    session->menu_frame_valid = 0;
    free(old);
    ok = 1;
done:
    free(frame);
    free(copy);
    free(prepared);
    return ok;
}

int nexus_v1_title_session_step_zoom(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks,
    int16_t camera_word, int *processed)
{
    struct Nexus_V1_TitleSession *session;
    uint8_t *staged;
    int ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !processed ||
        !session->host.dm || !session->ram) return 0;
    if (camera_word > 36) {
        *processed = 0;
        return 1;
    }
    staged = malloc(0x100000u);
    if (!staged) return 0;
    memcpy(staged, session->ram, 0x100000u);
    if (nexus_v1_title_zoom_step_apply(session->host.dm, session->host.dm_size,
            staged, 0x100000u, 1, ticks, camera_word) &&
        nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state)) {
        *processed = 1;
        ok = 1;
    }
    free(staged);
    return ok;
}

static int title_session_apply_state2(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, uint32_t ticks, uint32_t mask, Nexus_V1_TitleState2Result *output)
{
    if (!ram[0x82d18] && !ram[0x82d19] && !ram[0x82d1a] &&
        ram[0x82d1b] == 2 && (ram[0x80af6] || ram[0x80af7]) &&
        (!nexus_v1_title_fade_advance(dm, dm_size, ram, 0x100000u, 1) ||
         !nexus_v1_title_sprite_tick(dm, dm_size, ram, 0x100000u, 1))) return 0;
    return nexus_v1_title_state2_apply(dm, dm_size, ram, 0x100000u, 1,
        ticks, mask, output);
}

static int title_session_apply_state2_with_calls(struct Nexus_V1_TitleSession *session,
    uint8_t *staged, uint32_t ticks, uint32_t mask, Nexus_V1_TitleState0ApplyCall call,
    void *context, Nexus_V1_TitleState2Result *output, uint8_t *map, int *map_updated)
{
    uint8_t counter[4], timer[4], next_counter[4], next_timer[4];
    memcpy(counter, staged + 0x82d28, sizeof(counter));
    memcpy(timer, staged + 0x82d64, sizeof(timer));
    if (!title_session_apply_state2(session->host.dm, session->host.dm_size,
            staged, ticks, mask, output)) return 0;
    if (output->map_pending) {
        Nexus_V1_TitleMapTransfer transfer;
        if (!nexus_v1_title_map_transfer(session->host.dm, session->host.dm_size,
                staged, 0x100000u, 1, output->map_index, &transfer) ||
            transfer.size != 0x1c00u || transfer.destination != 0x25e5c000u)
            return 0;
        Nexus_V1_TitleState0Event event = {NEXUS_V1_TITLE_STATE2_MAP_UPLOAD,
            (uint32_t)output->map_index, 0, 0, 1};
        uint32_t remaining = (((uint32_t)timer[0] << 24) | ((uint32_t)timer[1] << 16) |
            ((uint32_t)timer[2] << 8) | timer[3]) - ticks;
        memcpy(next_counter, staged + 0x82d28, sizeof(next_counter));
        memcpy(next_timer, staged + 0x82d64, sizeof(next_timer));
        /* The subtraction precedes the map upload. The replacement timer
         * and selection are stored after it. */
        memcpy(staged + 0x82d28, counter, sizeof(counter));
        staged[0x82d64] = (uint8_t)(remaining >> 24);
        staged[0x82d65] = (uint8_t)(remaining >> 16);
        staged[0x82d66] = (uint8_t)(remaining >> 8);
        staged[0x82d67] = (uint8_t)remaining;
        memcpy(map, transfer.bytes, transfer.size);
        *map_updated = 1;
        if (call && !call(context, &event, staged, 0x100000u)) return 0;
        memcpy(staged + 0x82d28, next_counter, sizeof(next_counter));
        memcpy(staged + 0x82d64, next_timer, sizeof(next_timer));
        output->map_pending = 0;
    }
    return 1;
}

/* Publish a staged NBG1 upload together with the work-RAM frame. */
static int title_session_publish_map(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, const uint8_t *ram,
    const uint8_t *map, int map_updated)
{
    struct Nexus_V1_TitleSession *session = title->owned_scene_session;
    const uint8_t *previous = session->menu.source_nbg1_map;
    size_t previous_size = session->menu.source_nbg1_map_size;
    int ok;
    if (map_updated) {
        session->menu.source_nbg1_map = map;
        session->menu.source_nbg1_map_size = sizeof(session->title_nbg1_map);
    }
    ok = nexus_v1_title_session_update_from_work_ram(title, ram, 0x100000u, 1, state);
    session->menu.source_nbg1_map = previous;
    session->menu.source_nbg1_map_size = previous_size;
    if (ok && map_updated) {
        memcpy(session->title_nbg1_map, map, sizeof(session->title_nbg1_map));
        session->menu.source_nbg1_map = session->title_nbg1_map;
        session->menu.source_nbg1_map_size = sizeof(session->title_nbg1_map);
    }
    return ok;
}

typedef struct {
    const uint8_t *dm;
    size_t dm_size;
    Nexus_V1_TitleState0ApplyCall call;
    void *context;
    struct Nexus_V1_TitleSession *session;
    uint8_t *vram;
} TitleState0SessionCalls;

static int title_session_live_titl(const struct Nexus_V1_TitleSession *session,
    const uint8_t *ram, size_t size, unsigned id)
{
    uint32_t address;
    size_t offset;
    if (!nexus_v1_title_resource_lookup(ram, size, 1, UINT32_C(0x5449544c),
            id, 4, &address) || address < 0x06000008u) return 0;
    /* The lookup returns the data following the eight-byte TITL header. */
    offset = address - 0x06000008u;
    return offset < size &&
        nexus_v1_title_nbg0_titl_record_matches(session->menu.title_bin,
            session->menu.title_size, id, ram + offset, size - offset);
}

static int title_session_initial_palette(const struct Nexus_V1_TitleSession *session,
    const uint8_t *ram, size_t size)
{
    uint8_t palette[NEXUS_V1_TITLE_NBG0_PALETTE_BYTES];
    uint32_t address;
    if (!title_session_live_titl(session, ram, size, 0) ||
        !nexus_v1_title_resource_lookup(ram, size, 1, UINT32_C(0x5449544c),
            0, 4, &address) || address < 0x06000000u ||
        (uint64_t)address + 6u + sizeof(palette) > UINT64_C(0x06100000) ||
        !nexus_v1_title_nbg0_build_palette(session->menu.title_bin,
            session->menu.title_size, palette, sizeof(palette))) return 0;
    /* 0603F644 uploads 256 words from TITL data + 6 to CRAM bank zero.
     * The retained display builds that bank from the same source. */
    return !memcmp(ram + (address - 0x06000000u) + 6, palette, sizeof(palette));
}

static int title_session_state0_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    TitleState0SessionCalls *calls = context;
    switch (event->call) {
    case 0x06024248:
        if (!nexus_v1_title_event_queue_reset(calls->dm, calls->dm_size, ram, size, 1))
            return 0;
        /* 06023CD8 returns immediately when the sound service is disabled. */
        if (!(ram[0x4be24] || ram[0x4be25] || ram[0x4be26] || ram[0x4be27])) return 1;
        return calls->call && calls->call(calls->context, event, ram, size);
    case 0x06023080: {
        static const uint8_t descriptor[20] = {
            0x25,0xe0,0x00,0x00, 0x00,0x00,0x02,0x00,
            0x00,0x00,0x01,0x40, 0x00,0x00,0x00,0xe0,
            0x00,0x00,0x00,0x00
        };
        uint32_t pointer = ((uint32_t)ram[0x795b0] << 24) |
            ((uint32_t)ram[0x795b1] << 16) | ((uint32_t)ram[0x795b2] << 8) | ram[0x795b3];
        /* This session retains the observed NBG0 rectangle. Other hardware
         * profiles require a larger persistent VRAM owner. */
        return pointer >= 0x06000000U && pointer <= 0x060fffecU &&
            !(pointer & 3U) && !memcmp(ram + (pointer - 0x06000000U), descriptor, sizeof(descriptor)) &&
            nexus_v1_title_initial_vram_clear(calls->dm, calls->dm_size,
                ram, size, 1, calls->vram, 0x80000U) &&
            (!calls->call || calls->call(calls->context, event, ram, size));
    }
    case 0x0603f644:
        /* The resource and its palette are owned by the session. */
        return title_session_initial_palette(calls->session, ram, size) &&
            (!calls->call || calls->call(calls->context, event, ram, size)) &&
            title_session_initial_palette(calls->session, ram, size) &&
            nexus_v1_title_initial_titl_load(calls->dm, calls->dm_size,
                calls->session->menu.title_bin, calls->session->menu.title_size,
                ram, size, 1, calls->vram, 0x80000U);
    case 0x0603f690: {
        int slot;
        const Nexus_V1_TitleState0Event error = {0x06024084,0x06046a64,0x2b3,0,3};
        if (!nexus_v1_title_initial_sound_record(calls->dm, calls->dm_size,
                ram, size, 1, event->r4, event->r5) ||
            !nexus_v1_title_initial_sound_enqueue(calls->dm, calls->dm_size,
                ram, size, 1, &slot)) return 0;
        return slot >= 0 || (calls->call && calls->call(calls->context, &error, ram, size));
    }
    case 0x06038d60:
        return nexus_v1_title_state2_fade(calls->dm, calls->dm_size, ram, size,
            1, event->r4, event->r5);
    case 0x06038794:
        return nexus_v1_title_state2_normal_display(calls->dm, calls->dm_size,
            ram, size, 1, NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, event->r4);
    case 0x06038b30:
        /* State zero initializes the transform without advancing its scale. */
        return nexus_v1_title_zoom_tick_apply(calls->dm, calls->dm_size,
            ram, size, 1, 0, 0);
    case 0x06085e94:
        return nexus_v1_title_initial_color_ratio(calls->dm, calls->dm_size,
            ram, size, 1);
    default:
        return calls->call && calls->call(calls->context, event, ram, size);
    }
}

int nexus_v1_title_session_step_state0(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_TitleState0ApplyCall call, void *context, int *processed)
{
    struct Nexus_V1_TitleSession *session;
    TitleState0SessionCalls calls;
    uint8_t *staged, *vram;
    int result, ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !processed ||
        !session->host.dm || !session->ram) return 0;
    staged = malloc(0x100000u);
    vram = calloc(1, 0x80000u);
    if (!staged || !vram) { free(staged); free(vram); return 0; }
    memcpy(staged, session->ram, 0x100000u);
    memcpy(vram, session->title_bitmap, sizeof(session->title_bitmap));
    calls = (TitleState0SessionCalls){session->host.dm, session->host.dm_size,
        call, context, session, vram};
    if (!nexus_v1_title_state0_apply(calls.dm, calls.dm_size, staged, 0x100000u,
            1, title_session_state0_call, &calls, &result)) goto done;
    if (result) {
        const uint8_t *previous = session->menu.source_nbg0_bitmap;
        int published;
        session->menu.source_nbg0_bitmap = vram;
        published = nexus_v1_title_session_update_from_work_ram(title, staged,
            0x100000u, 1, state);
        session->menu.source_nbg0_bitmap = previous;
        if (!published) goto done;
        memcpy(session->title_bitmap, vram, sizeof(session->title_bitmap));
    }
    *processed = result;
    ok = 1;
done:
    free(vram);
    free(staged);
    return ok;
}

static int title_session_step_state2_with_calls(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    Nexus_V1_TitleState0ApplyCall call, void *context, Nexus_V1_TitleState2Result *result)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_TitleState2Result output;
    uint8_t *staged, map[NEXUS_V1_TITLE_NBG1_MAP_BYTES];
    int ok = 0, map_updated = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !result ||
        !session->host.dm || !session->ram) return 0;
    staged = malloc(0x100000u);
    if (!staged) return 0;
    memcpy(staged, session->ram, 0x100000u);
    memcpy(map, session->title_nbg1_map, sizeof(map));
    /* A newly initialized fade starts on the next frame. */
    if (!title_session_apply_state2_with_calls(session, staged, ticks, mask,
            call, context, &output, map, &map_updated)) goto done;
    if (output.processed &&
        !title_session_publish_map(title, state, staged, map, map_updated))
        goto done;
    *result = output;
    ok = 1;
done:
    free(staged);
    return ok;
}

int nexus_v1_title_session_step_state2(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    Nexus_V1_TitleState2Result *result)
{
    return title_session_step_state2_with_calls(title, state, ticks, mask, NULL, NULL, result);
}

int nexus_v1_title_session_copy_nbg1_map(const Nexus_TitleScreen *title,
    uint8_t *map, size_t map_size)
{
    const struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !map ||
        map_size != sizeof(session->title_nbg1_map) ||
        !session->menu.source_nbg1_map ||
        session->menu.source_nbg1_map_size != map_size ||
        map == session->menu.source_nbg1_map) return 0;
    memmove(map, session->menu.source_nbg1_map, map_size);
    return 1;
}

int nexus_v1_title_session_map_transfer(const Nexus_TitleScreen *title,
    int32_t command, Nexus_V1_TitleMapTransfer *transfer)
{
    const struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->host.dm || !session->ram)
        return 0;
    /* Reject output inside owned RAM before delegating the source validation. */
    if (!transfer || ((uintptr_t)transfer >= (uintptr_t)session->ram &&
        (uintptr_t)transfer - (uintptr_t)session->ram < 0x100000u) ||
        ((uintptr_t)transfer < (uintptr_t)session->ram &&
         (uintptr_t)session->ram - (uintptr_t)transfer < sizeof(*transfer))) return 0;
    return nexus_v1_title_map_transfer(session->host.dm, session->host.dm_size,
        session->ram, 0x100000u, 1, command, transfer);
}

static int title_session_step_state3_with_calls(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, Nexus_V1_TitleState0ApplyCall call,
    void *context, Nexus_V1_TitleState3Plan *remaining)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_TitleState3Plan plan;
    uint8_t *ram = NULL, *bitmap = NULL, *map = NULL;
    const uint8_t *previous_bitmap, *previous_map;
    int ok = 0, effects_applied = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !remaining ||
        !session->host.dm || !session->ram) return 0;
    ram = malloc(0x100000u);
    bitmap = malloc(sizeof(session->title_bitmap));
    map = malloc(sizeof(session->title_nbg1_map));
    if (!ram || !bitmap || !map) goto done;
    if (session->menu.source_nbg1_map)
        memcpy(map, session->title_nbg1_map, sizeof(session->title_nbg1_map));
    memcpy(ram, session->ram, 0x100000u);
    memcpy(bitmap, session->title_bitmap, sizeof(session->title_bitmap));
    if (!nexus_v1_title_state3_step(session->host.dm, session->host.dm_size,
            ram, 0x100000u, 1, &plan)) goto done;
    /* State three waits for the fade. Advance it once on this frame and
     * enter the resource transition on the following call. */
    if (plan.processed && !plan.count && (ram[0x80af6] || ram[0x80af7])) {
        if (!nexus_v1_title_fade_advance(session->host.dm, session->host.dm_size,
                ram, 0x100000u, 1) ||
            !nexus_v1_title_sprite_tick(session->host.dm, session->host.dm_size,
                ram, 0x100000u, 1)) goto done;
    }
    if (plan.count) {
        effects_applied = 1;
        if (plan.count != 13) goto done;
        for (size_t i = 0; i < 3; ++i) {
            Nexus_V1_TitleState3Event event = plan.events[i];
            if (event.call != 0x5449544cU ||
                !title_session_live_titl(session, ram, 0x100000u, event.r4) ||
                !nexus_v1_title_nbg0_copy_titl(session->menu.title_bin,
                    session->menu.title_size, event.r4, event.r5, event.r6,
                    bitmap, sizeof(session->title_bitmap))) goto done;
        }
        memmove(plan.events, plan.events + 3, 10 * sizeof(plan.events[0]));
        plan.count = 10;
        {
            int slot;
            if (plan.events[0].call != 0x0603f690U ||
                !nexus_v1_title_state3_sound(session->host.dm, session->host.dm_size,
                    ram, 0x100000u, 1, &slot)) goto done;
            if (slot < 0) {
                plan.events[0] = (Nexus_V1_TitleState3Event){0x06024084U,0x06046a64U,0x2b3U,0};
                if (call) {
                    Nexus_V1_TitleState0Event event = {0x06024084U, 0x06046a64U, 0x2b3U, 0, 3};
                    if (!call(context, &event, ram, 0x100000u)) goto done;
                    memmove(plan.events, plan.events + 1, 9 * sizeof(plan.events[0]));
                    plan.count = 9;
                }
            } else {
                memmove(plan.events, plan.events + 1, 9 * sizeof(plan.events[0]));
                plan.count = 9;
            }
        }
        /* A full sound queue leaves a diagnostic call pending before the
         * display effects. Preserve it in the returned plan. */
        {
            size_t first = plan.events[0].call == 0x06024084U ? 1u : 0u;
            if (plan.count < first + 3 ||
                plan.events[first].call != 0x060388ccU ||
                plan.events[first + 1].call != 0x06038794U || plan.events[first + 1].r4 != 0 ||
                plan.events[first + 2].call != 0x060387f4U || plan.events[first + 2].r4 != 1 ||
                !nexus_v1_title_state2_sprite_priorities(session->host.dm,
                    session->host.dm_size, ram, 0x100000u, 1,
                    NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES) ||
                !nexus_v1_title_state2_normal_display(session->host.dm,
                    session->host.dm_size, ram, 0x100000u, 1,
                    NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, 0) ||
                !nexus_v1_title_state2_normal_display(session->host.dm,
                    session->host.dm_size, ram, 0x100000u, 1,
                    NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL, 1)) goto done;
            memmove(plan.events + first, plan.events + first + 3,
                    (plan.count - first - 3) * sizeof(plan.events[0]));
            plan.count -= 3;
            if (plan.events[first].call != 0x06038b30U ||
                plan.events[first].r4 != 0 || plan.events[first].r5 != 0x10000U ||
                plan.events[first].r6 != 0x10000U ||
                !nexus_v1_title_state3_nbg0_zoom(session->host.dm,
                    session->host.dm_size, ram, 0x100000u, 1)) goto done;
            memmove(plan.events + first, plan.events + first + 1,
                    (plan.count - first - 1) * sizeof(plan.events[0]));
            --plan.count;
            if (plan.events[first].call != 0x06038910U ||
                plan.events[first].r4 || plan.events[first].r5 || plan.events[first].r6 ||
                !nexus_v1_title_state3_nbg0_scroll_reset(session->host.dm,
                    session->host.dm_size, ram, 0x100000u, 1)) goto done;
            memmove(plan.events + first, plan.events + first + 1,
                    (plan.count - first - 1) * sizeof(plan.events[0]));
            --plan.count;
            if (plan.events[first].call != 0x060380bcU ||
                plan.events[first].r4 != 1 || plan.events[first].r5 || plan.events[first].r6 ||
                !nexus_v1_title_state3_nbg1_map(session->host.dm, session->host.dm_size,
                    ram, 0x100000u, 1, map, sizeof(session->title_nbg1_map))) goto done;
            memmove(plan.events + first, plan.events + first + 1,
                    (plan.count - first - 1) * sizeof(plan.events[0]));
            --plan.count;
            if (plan.events[first].call != 0x06085e94U ||
                plan.events[first].r4 != 0x104U || plan.events[first].r5 ||
                plan.events[first].r6 ||
                !nexus_v1_title_state3_color_control(session->host.dm,
                    session->host.dm_size, ram, 0x100000u, 1)) goto done;
            memmove(plan.events + first, plan.events + first + 1,
                    (plan.count - first - 1) * sizeof(plan.events[0]));
            --plan.count;
            if (plan.events[first].call != 0x0602da98U ||
                plan.events[first].r4 != 0xffffff85U || plan.events[first].r5 ||
                plan.events[first].r6 ||
                !nexus_v1_title_state3_sound_stop(session->host.dm,
                    session->host.dm_size, ram, 0x100000u, 1)) goto done;
            memmove(plan.events + first, plan.events + first + 1,
                    (plan.count - first - 1) * sizeof(plan.events[0]));
            --plan.count;
            if (plan.events[first].call != 0x06038d60U ||
                plan.events[first].r4 != 3 || plan.events[first].r5 != 4 ||
                plan.events[first].r6 ||
                !nexus_v1_title_state2_fade(session->host.dm, session->host.dm_size,
                    ram, 0x100000u, 1, 3, 4)) goto done;
            memmove(plan.events + first, plan.events + first + 1,
                    (plan.count - first - 1) * sizeof(plan.events[0]));
            --plan.count;
        }
    }
    if (plan.processed) {
        size_t previous_map_size = session->menu.source_nbg1_map_size;
        previous_bitmap = session->menu.source_nbg0_bitmap;
        previous_map = session->menu.source_nbg1_map;
        session->menu.source_nbg0_bitmap = bitmap;
        if (effects_applied) {
            session->menu.source_nbg1_map = map;
            session->menu.source_nbg1_map_size = sizeof(session->title_nbg1_map);
        }
        ok = nexus_v1_title_session_update_from_work_ram(title, ram, 0x100000u, 1, state);
        session->menu.source_nbg0_bitmap = previous_bitmap;
        session->menu.source_nbg1_map = previous_map;
        session->menu.source_nbg1_map_size = previous_map_size;
        if (!ok) goto done;
        memcpy(session->title_bitmap, bitmap, sizeof(session->title_bitmap));
        if (effects_applied) {
            memcpy(session->title_nbg1_map, map, sizeof(session->title_nbg1_map));
            session->menu.source_nbg1_map = session->title_nbg1_map;
            session->menu.source_nbg1_map_size = sizeof(session->title_nbg1_map);
        }
    }
    *remaining = plan;
    ok = 1;
done:
    free(map);
    free(bitmap);
    free(ram);
    return ok;
}

int nexus_v1_title_session_step_state3(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, Nexus_V1_TitleState3Plan *remaining)
{
    return title_session_step_state3_with_calls(title, state, NULL, NULL, remaining);
}

int nexus_v1_title_session_advance_fade(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, int *processed)
{
    struct Nexus_V1_TitleSession *session;
    uint8_t *staged;
    int ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !processed ||
        !session->host.dm || !session->ram) return 0;
    if (!session->ram[0x80af6] && !session->ram[0x80af7]) {
        *processed = 0;
        return 1;
    }
    staged = malloc(0x100000u);
    if (!staged) return 0;
    memcpy(staged, session->ram, 0x100000u);
    if (!nexus_v1_title_fade_advance(session->host.dm, session->host.dm_size,
            staged, 0x100000u, 1) ||
        !nexus_v1_title_sprite_tick(session->host.dm, session->host.dm_size,
            staged, 0x100000u, 1) ||
        !nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state))
        goto done;
    *processed = 1;
    ok = 1;
done:
    free(staged);
    return ok;
}

int nexus_v1_title_session_step_state4(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, int *processed)
{
    struct Nexus_V1_TitleSession *session;
    uint8_t *staged;
    int active, ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !processed ||
        !session->host.dm || !session->ram) return 0;
    staged = malloc(0x100000u);
    if (!staged) return 0;
    memcpy(staged, session->ram, 0x100000u);
    if (!staged[0x82d18] && !staged[0x82d19] && !staged[0x82d1a] &&
        staged[0x82d1b] == 4 && (staged[0x80af6] || staged[0x80af7]) &&
        (!nexus_v1_title_fade_advance(session->host.dm, session->host.dm_size,
             staged, 0x100000u, 1) ||
         !nexus_v1_title_sprite_tick(session->host.dm, session->host.dm_size,
             staged, 0x100000u, 1))) goto done;
    if (!nexus_v1_title_state4_step(session->host.dm, session->host.dm_size,
            staged, 0x100000u, 1, ticks, &active)) goto done;
    if (active &&
        !nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state))
        goto done;
    *processed = active;
    ok = 1;
done:
    free(staged);
    return ok;
}

static int title_session_step_state12_with_calls(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint16_t buttons,
    int probe_result, Nexus_V1_TitleState0ApplyCall call, void *context,
    Nexus_V1_TitleState12Plan *plan)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_TitleState12Plan output;
    uint8_t *staged;
    int ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !plan ||
        !session->host.dm || !session->ram) return 0;
    staged = malloc(0x100000u);
    if (!staged) return 0;
    memcpy(staged, session->ram, 0x100000u);
    if (!staged[0x82d18] && !staged[0x82d19] && !staged[0x82d1a] &&
        staged[0x82d1b] == 12 && (staged[0x80af6] || staged[0x80af7]) &&
        (!nexus_v1_title_fade_advance(session->host.dm, session->host.dm_size,
             staged, 0x100000u, 1) ||
         !nexus_v1_title_sprite_tick(session->host.dm, session->host.dm_size,
             staged, 0x100000u, 1))) goto done;
    if (!nexus_v1_title_state12_step(session->host.dm, session->host.dm_size,
            staged, 0x100000u, 1, ticks, buttons, probe_result, &output)) goto done;
    if (call) {
        /* Execute the ordered effects on the staged image. The two local
         * operations are the bounded 06024B44(18) and 06024226 paths. */
        for (size_t i = 0; i < output.count; ++i) {
            Nexus_V1_TitleState12Event event = output.events[i];
            if (!((event.call == 0x06024b44U || event.call == 0x06024226U) &&
                nexus_v1_title_state12_local_effect(session->host.dm, session->host.dm_size,
                    staged, 0x100000u, 1, event.call, event.r4))) {
                Nexus_V1_TitleState0Event external = {event.call, event.r4, 0, 0,
                    event.call == 0x06024b44U ? 1U : 0U};
                if (!call(context, &external, staged, 0x100000u)) goto done;
            }
        }
        output.count = 0;
    }
    if (output.processed &&
        !nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state))
        goto done;
    *plan = output;
    ok = 1;
done:
    free(staged);
    return ok;
}

int nexus_v1_title_session_step_state12(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint16_t buttons,
    int probe_result, Nexus_V1_TitleState12Plan *plan)
{
    return title_session_step_state12_with_calls(title, state, ticks, buttons,
        probe_result, NULL, NULL, plan);
}

/* State four and twelve request the outer transition without changing the
 * inner state. Once requested, the inner dispatcher must not tick it again. */
static int title_session_outer_handoff(const struct Nexus_V1_TitleSession *session,
    Nexus_V1_TitleFrameResult *result)
{
    const uint8_t *ram = session->ram;
    result->outer_handoff = ram[0x64634] == 0 && ram[0x64635] == 0 &&
        ram[0x64636] == 0 && ram[0x64637] == 8;
    if (result->outer_handoff)
        (void)nexus_v1_title_outer_dispatch_call(session->host.dm, session->host.dm_size,
            8, &result->outer_call);
    return result->outer_handoff;
}

static int title_session_step_zoom_frame_with_calls(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    int16_t camera_word, Nexus_V1_TitleState0ApplyCall call, void *context,
    Nexus_V1_TitleFrameResult *result)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_TitleFrameResult output = {0};
    uint8_t *ram, map[NEXUS_V1_TITLE_NBG1_MAP_BYTES];
    const uint8_t *p;
    int ok = 0, map_updated = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->ram ||
        !session->host.dm || !state || !result) return 0;
    p = session->ram + 0x82d18;
    output.source_state = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
    if (title_session_outer_handoff(session, &output)) {
        *result = output;
        return 1;
    }
    ram = malloc(0x100000u);
    if (!ram) return 0;
    memcpy(ram, session->ram, 0x100000u);
    memcpy(map, session->title_nbg1_map, sizeof(map));
    p = ram + 0x82d18;
    output.source_state = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
    if (camera_word <= 36) {
        if (!nexus_v1_title_zoom_step_apply(session->host.dm, session->host.dm_size,
                ram, 0x100000u, 1, ticks, camera_word)) goto done;
        output.zoom_processed = 1;
    }
    /* The source falls through to the state-two test even if zoom was skipped. */
    if (!title_session_apply_state2_with_calls(session, ram, ticks, mask,
            call, context, &output.state2, map, &map_updated)) goto done;
    output.processed = output.zoom_processed || output.state2.processed;
    if (output.processed && !title_session_publish_map(title, state, ram, map, map_updated))
        goto done;
    title_session_outer_handoff(session, &output);
    *result = output;
    ok = 1;
done:
    free(ram);
    return ok;
}

int nexus_v1_title_session_step_zoom_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    int16_t camera_word, Nexus_V1_TitleFrameResult *result)
{
    return title_session_step_zoom_frame_with_calls(title, state, ticks, mask,
        camera_word, NULL, NULL, result);
}

int nexus_v1_title_session_step_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleFrameResult *result)
{
    return nexus_v1_title_session_step_frame_with_calls(title, state, ticks, mask,
        buttons, probe_result, NULL, NULL, result);
}

static int title_session_tick_active_fade(const uint8_t *dm, size_t dm_size, uint8_t *ram)
{
    if (!ram[0x80af6] && !ram[0x80af7]) return 1;
    return nexus_v1_title_fade_advance(dm, dm_size, ram, 0x100000u, 1) &&
        nexus_v1_title_sprite_tick(dm, dm_size, ram, 0x100000u, 1);
}

int nexus_v1_title_session_step_frame_with_calls(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState0ApplyCall call,
    void *context, Nexus_V1_TitleFrameResult *result)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_TitleFrameResult output = {0};
    const uint8_t *p;
    int ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->ram || !state || !result)
        return 0;
    p = session->ram + 0x82d18;
    output.source_state = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
    if (title_session_outer_handoff(session, &output)) {
        *result = output;
        return 1;
    }
    switch (output.source_state) {
    case 0:
        ok = nexus_v1_title_session_step_state0(title, state, call, context,
            &output.processed);
        break;
    case 1: {
        int16_t camera_word;
        if (!nexus_v1_title_zoom_camera_word_from_work_ram(session->ram, 0x100000u,
                &camera_word)) return 0;
        return title_session_step_zoom_frame_with_calls(title, state, ticks, mask,
            camera_word, call, context, result);
    }
    case 2:
        ok = title_session_step_state2_with_calls(title, state, ticks, mask, call, context,
            &output.state2);
        output.processed = output.state2.processed;
        break;
    case 3:
        ok = title_session_step_state3_with_calls(title, state, call, context, &output.state3);
        output.processed = output.state3.processed;
        break;
    case 4:
        ok = nexus_v1_title_session_step_state4(title, state, ticks, &output.processed);
        break;
    case 5: {
        uint8_t *staged = malloc(0x100000u);
        if (!staged) return 0;
        memcpy(staged, session->ram, 0x100000u);
        ok = title_session_tick_active_fade(session->host.dm, session->host.dm_size, staged) &&
            nexus_v1_title_state5_step(session->host.dm, session->host.dm_size,
                staged, 0x100000u, 1, &output.processed, call, context);
        if (ok && output.processed)
            ok = nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state);
        free(staged);
        break;
    }
    case 6: {
        uint8_t *staged = malloc(0x100000u);
        if (!staged) return 0;
        memcpy(staged, session->ram, 0x100000u);
        ok = title_session_tick_active_fade(session->host.dm, session->host.dm_size, staged) &&
            nexus_v1_title_state6_step(session->host.dm, session->host.dm_size,
                staged, 0x100000u, 1, &output.processed);
        if (ok && output.processed)
            ok = nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state);
        free(staged);
        break;
    }
    case 7: {
        uint8_t *staged = malloc(0x100000u);
        if (!staged) return 0;
        memcpy(staged, session->ram, 0x100000u);
        ok = title_session_tick_active_fade(session->host.dm, session->host.dm_size, staged) &&
            nexus_v1_title_state7_step(session->host.dm, session->host.dm_size,
                staged, 0x100000u, 1, &output.processed);
        if (ok && output.processed)
            ok = nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state);
        free(staged);
        break;
    }
    case 9:
    case 10:
    case 11: {
        uint8_t *staged = malloc(0x100000u);
        if (!staged) return 0;
        memcpy(staged, session->ram, 0x100000u);
        ok = output.source_state == 9
            ? nexus_v1_title_state9_step(session->host.dm, session->host.dm_size,
                staged, 0x100000u, 1, &output.processed)
            : output.source_state == 10
                ? nexus_v1_title_state10_step(session->host.dm, session->host.dm_size,
                    staged, 0x100000u, 1, &output.processed, call, context)
                : nexus_v1_title_state11_step(session->host.dm, session->host.dm_size,
                    staged, 0x100000u, 1, &output.processed, call, context);
        if (ok && output.processed)
            ok = nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state);
        free(staged);
        break;
    }
    case 12:
        ok = title_session_step_state12_with_calls(title, state, ticks, buttons,
            probe_result, call, context, &output.state12);
        output.processed = output.state12.processed;
        break;
    default:
        return 0;
    }
    if (!ok) return 0;
    title_session_outer_handoff(session, &output);
    *result = output;
    return 1;
}

int nexus_v1_title_session_step_frame_with_input(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    int16_t camera_word, uint16_t buttons, int probe_result,
    Nexus_V1_TitleState0ApplyCall call, void *context, Nexus_V1_TitleFrameResult *result)
{
    struct Nexus_V1_TitleSession *session;
    const uint8_t *p;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->ram || !state || !result) return 0;
    p = session->ram + 0x82d18;
    if (!p[0] && !p[1] && !p[2] && p[3] == 1)
        return title_session_step_zoom_frame_with_calls(title, state, ticks, mask,
            camera_word, call, context, result);
    return nexus_v1_title_session_step_frame_with_calls(title, state, ticks, mask,
        buttons, probe_result, call, context, result);
}

int nexus_v1_title_session_step_frame_from_work_ram(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState0ApplyCall call,
    void *context, Nexus_V1_TitleFrameResult *result)
{
    struct Nexus_V1_TitleSession *session;
    int16_t camera_word = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->ram) return 0;
    if (state && result) {
        Nexus_V1_TitleFrameResult pending = {0};
        const uint8_t *p = session->ram + 0x82d18;
        pending.source_state = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
            ((uint32_t)p[2] << 8) | p[3];
        if (title_session_outer_handoff(session, &pending)) {
            *result = pending;
            return 1;
        }
    }
    if (!session->ram[0x82d18] && !session->ram[0x82d19] &&
        !session->ram[0x82d1a] && session->ram[0x82d1b] == 1 &&
        !nexus_v1_title_zoom_camera_word_from_work_ram(session->ram, 0x100000u,
            &camera_word)) return 0;
    return nexus_v1_title_session_step_frame_with_input(title, state, ticks, mask,
        camera_word, buttons, probe_result, call, context, result);
}

int nexus_v1_title_session_step_outer_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState0ApplyCall call,
    void *context, int *triggered, Nexus_V1_TitleFrameResult *result)
{
    struct Nexus_V1_TitleSession *session, *saved;
    Nexus_V1_TitleFrameResult frame;
    uint8_t *staged;
    int trigger, ok = 0;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->ram || !state ||
        !triggered || !result) return 0;
    /* Before the zoom gate opens, state one performs no writes. A prefix
     * without service calls only changes the timer, so the existing scene
     * and its presentation remain valid without rebinding or rendering. */
    if (title_session_read_long(session->ram + 0x82d18) == 1) {
        int16_t camera_word;
        Nexus_V1_TitleFrameResult quiet = {0};
        int quiet_trigger;
        quiet.source_state = 1;
        if (!title_session_outer_handoff(session, &quiet) &&
            nexus_v1_title_zoom_camera_word_from_work_ram(session->ram, 0x100000u,
                &camera_word) && camera_word > 36 &&
            nexus_v1_title_outer_prelude_apply(session->host.dm, session->host.dm_size,
                session->ram, 0x100000u, 1, ticks, probe_result, NULL, NULL,
                &quiet_trigger)) {
            *triggered = quiet_trigger;
            *result = quiet;
            return 1;
        }
    }
    saved = malloc(sizeof(*saved));
    staged = malloc(0x100000u);
    if (!saved || !staged) {
        free(staged);
        free(saved);
        return 0;
    }
    *saved = *session;
    memcpy(staged, session->ram, 0x100000u);
    if (!nexus_v1_title_outer_prelude_apply(session->host.dm, session->host.dm_size,
            staged, 0x100000u, 1, ticks, probe_result, call, context, &trigger))
        goto done;
    /* Retain the original RAM until both publications succeed. The update
     * routine owns and frees the temporary RAM pointer supplied here. */
    session->ram = staged;
    staged = NULL;
    if (!nexus_v1_title_session_update_from_work_ram(title, session->ram,
            0x100000u, 1, state) ||
        !nexus_v1_title_session_step_frame_from_work_ram(title, state, ticks,
            mask, buttons, probe_result, call, context, &frame)) {
        free(session->ram);
        *session = *saved;
        goto done;
    }
    free(saved->ram);
    *triggered = trigger;
    *result = frame;
    ok = 1;
done:
    free(staged);
    free(saved);
    return ok;
}

static int title_session_idle_sound_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    (void)context;
    if (!event || !ram || size != 0x100000u) return 0;
    /* The session handles the VRAM clear and TITL palette upload.
     * 0601EC24 returns zero immediately when 0607921C is clear. */
    if (event->call == 0x06023080U || event->call == 0x0603f644U)
        return 1;
    return event->call == 0x0601ec24U &&
        !(ram[0x7921c] || ram[0x7921d] || ram[0x7921e] || ram[0x7921f]);
}

int nexus_v1_title_session_step_outer_idle_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int *triggered, Nexus_V1_TitleFrameResult *result)
{
    struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->ram) return 0;
    return nexus_v1_title_session_step_outer_frame(title, state, ticks, mask,
        buttons, 0, title_session_idle_sound_call, NULL, triggered, result);
}

static uint32_t title_session_read_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

int nexus_v1_title_session_move(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint16_t angle, int32_t scale,
    int32_t probe_scale, const uint16_t retained_secondary[5], uint16_t scratch,
    uint32_t *response)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_SaturnLevelProbes probes;
    Nexus_V1_SaturnProbeResolution resolution;
    const Nexus_V1_TitleSceneRenderInput *scene;
    uint8_t placement[16], *staged;
    uint32_t slot, address;
    int ok = -1;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !state || !response ||
        !retained_secondary || scale < 0 || probe_scale < 0 ||
        !session->owned_level || !session->owned_dgn || !session->owned_dm ||
        !session->ram || !(scene = session->host.scene) ||
        scene->level != session->owned_level || scene->dgn != session->owned_dgn ||
        scene->dgn_size <= 0 || scene->level->width != 64 || scene->level->height != 64)
        return -1;
    slot = title_session_read_long(session->ram + 0x64568);
    address = title_session_read_long(session->ram + 0x64564);
    if (slot < 0x06000000u || slot > 0x060fffc4u || (slot & 3u) ||
        address != slot + 40u) return -1;
    const uint8_t *origin = session->ram + (address - 0x06000000u);
    if (!nexus_v1_level_saturn_collision_probes(scene->level, origin, 16,
            session->host.dm, session->host.dm_size, angle, scale, probe_scale, &probes) ||
        !nexus_v1_saturn_resolve_level_probes(&probes, retained_secondary,
            angle, scratch, &resolution)) return -1;
    if (nexus_v1_saturn_collision_probe_mask(probes.hits, 5)) {
        *response = resolution.response;
        return 0;
    }
    if (nexus_v1_saturn_move_scaled_placement(origin, 16, 64, 64,
            session->host.dm, session->host.dm_size, angle, scale,
            placement, sizeof(placement)) < 0) return -1;
    staged = malloc(0x100000u);
    if (!staged) return -1;
    memcpy(staged, session->ram, 0x100000u);
    memcpy(staged + (address - 0x06000000u), placement, sizeof(placement));
    if (nexus_v1_title_slot_resolve_height(session->host.dm, session->host.dm_size,
            session->owned_dgn, (size_t)scene->dgn_size, staged, 0x100000u, 1, slot) &&
        nexus_v1_title_placement_xz_apply(session->host.dm, session->host.dm_size,
            staged, 0x100000u, 1) &&
        nexus_v1_title_pose_apply(staged, 0x100000u, 1) &&
        nexus_v1_title_camera_apply(staged, 0x100000u, 1) &&
        nexus_v1_title_session_update_from_work_ram(title, staged, 0x100000u, 1, state)) {
        *response = resolution.response;
        ok = 1;
    }
    free(staged);
    return ok;
}

int nexus_v1_title_session_retry_move(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t collision_response,
    int32_t scale, const uint16_t retained_secondary[5], uint16_t scratch,
    uint32_t *response)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_V1_SaturnCollisionRetryCall call;
    uint32_t slot, placement;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host || !session->ram ||
        !state || !retained_secondary || !response || scale < 0) return -1;
    slot = title_session_read_long(session->ram + 0x64568);
    placement = title_session_read_long(session->ram + 0x64564);
    if (slot < 0x06000000u || slot > 0x060fffc4u || (slot & 3u) ||
        placement != slot + 40u) return -1;
    if (!nexus_v1_saturn_collision_retry_call(collision_response,
            session->ram + (slot - 0x06000000u), 60, scale, &call)) return 0;
    return nexus_v1_title_session_move(title, state, call.angle, call.scale,
        call.probe_scale, retained_secondary, scratch, response);
}

int nexus_v1_title_session_travel(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint16_t angle,
    int32_t remaining, int32_t rate, int32_t ticks, int32_t probe_scale,
    const uint16_t retained_secondary[5], uint16_t scratch,
    Nexus_V1_SaturnTravelStep *travel, uint32_t *response)
{
    Nexus_V1_SaturnTravelStep step;
    uint32_t result;
    int status;
    if (!travel || !response || !nexus_v1_saturn_travel_step(remaining, rate, ticks, &step) ||
        step.scale < 0) return -1;
    status = nexus_v1_title_session_move(title, state, angle, step.scale,
        probe_scale, retained_secondary, scratch, &result);
    if (status >= 0) {
        *travel = step;
        *response = result;
    }
    return status;
}

static int title_session_resource_overlap(uint32_t a, size_t an, uint32_t b, size_t bn)
{
    return (uint64_t)a < (uint64_t)b + bn && (uint64_t)b < (uint64_t)a + an;
}

/* 0603F838 calls 060284EC with category four and arena one.
 * The work-RAM allocator owns the eight-byte header and the directory slot
 * receives the loaded RES* address. Both images are private staging buffers. */
static int title_session_load_resource(const Nexus_TitleScreen *title,
    uint8_t *ram, const uint8_t *low_seed, uint32_t level, size_t level_size,
    uint32_t directory, uint32_t directory_size, uint32_t pool, uint32_t position)
{
    uint8_t *low;
    uint32_t address;
    size_t size;
    if (!title || !ram || !low_seed || level_size < 0x24 ||
        !nexus_v1_title_nbg0_source_valid(title->retail_menu_source_bytes,
            title->retail_menu_source_size) || title_session_read_long(ram + 0x798d4))
        return 0;
    size = title->retail_menu_source_size;
    low = malloc(0x100000u);
    if (!low) return 0;
    memcpy(low, low_seed, 0x100000u);
    address = nexus_v1_memory_arena_allocate(low, 0x100000u, ram, 0x100000u, 1, (uint32_t)size);
    free(low);
    if (address < 0x06000008u || address > 0x06100000u - size ||
        title_session_resource_overlap(address - 8u, size + 8u, level, level_size) ||
        title_session_resource_overlap(address - 8u, size + 8u, directory, directory_size) ||
        title_session_resource_overlap(address - 8u, size + 8u, pool, 256u * 0x34u) ||
        title_session_resource_overlap(address - 8u, size + 8u, position, 64u)) return 0;
    uint8_t *record = ram + (address - 0x06000000u);
    memcpy(record, title->retail_menu_source_bytes, size);
    record[10] = 0;
    record[11] = 1;
    /* MAPD is relocated in the loaded TITLE.BIN allocation. The retained
     * title frame places the record at 060B7FF8 within that allocation. */
    if (size < 0xe278u + 0x8c74u ||
        !nexus_v1_title_mapd_load_transfer_table(title->retail_menu_source_bytes + 0xe278u,
            size - 0xe278u, ram, 0x100000u, address + 0xe278u)) return 0;
    record = ram + 0x798d4;
    record[0] = (uint8_t)(address >> 24);
    record[1] = (uint8_t)(address >> 16);
    record[2] = (uint8_t)(address >> 8);
    record[3] = (uint8_t)address;
    return 1;
}

static int title_session_install_bootstrap(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram_seed, size_t ram_size,
    const uint8_t *vram_seed, size_t vram_size, uint32_t level_address,
    uint32_t position_address, uint32_t pool_base, uint32_t directory_base,
    const Nexus_V1_TitleGridMeshLayout *layout,
    const Nexus_V1_TitleDepthBounds *depth,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity,
    int use_platform, Nexus_V1_PlatformPhase phase, const uint8_t *low_seed)
{
    Nexus_V1_TitleSceneHardware bound;
    Nexus_V1_TitleSceneState scene_state;
    Nexus_V1_TitleDepthBounds derived;
    int32_t direction[3];
    uint8_t *ram = NULL, *vram = NULL;
    int ok = 0;
    if (!title || !dgn || !dm || !ram_seed || ram_size != 0x100000u ||
        !vram_seed || vram_size != 0x80000u || (!depth && !(use_platform && low_seed)) ||
        (depth && depth->minimum > depth->maximum) || !hardware ||
        !camera_parent || !scene_parent || !state) return 0;
    ram = malloc(ram_size);
    vram = malloc(vram_size);
    if (!ram || !vram) goto done;
    memcpy(ram, ram_seed, ram_size);
    memcpy(vram, vram_seed, vram_size);
    if (use_platform) {
        if (!nexus_v1_title_scene_bootstrap_loaded_from_platform(phase, dm, dm_size,
                dgn, dgn_size, entry_state, ram, ram_size, vram, vram_size,
                level_address, position_address, pool_base, directory_base, layout)) goto done;
    } else if (!nexus_v1_title_scene_bootstrap_loaded(dm, dm_size, dgn, dgn_size,
            entry_state, ram, ram_size, vram, vram_size, level_address,
            position_address, pool_base, directory_base, layout)) goto done;
    if (low_seed) {
        uint32_t directory = directory_base, pool = pool_base;
        if (dgn_size < 0x24 ||
            (!directory && !nexus_v1_title_scene_directory_base(dgn, dgn_size,
                level_address, &directory)) ||
            (!pool && !nexus_v1_title_scene_pool_base(dm, dm_size, &pool)) ||
            !title_session_load_resource(title, ram, low_seed, level_address,
                title_session_read_long(dgn + 0x10), directory,
                title_session_read_long(dgn + 0x20), pool, position_address) ||
            !nexus_v1_title_initial_sound_queue(dm, dm_size, ram, ram_size, 1) ||
            (!title_session_read_long(ram + 0x795b0) &&
             !nexus_v1_title_initial_vram_descriptor(dm, dm_size, ram, ram_size, 1))) goto done;
    }
    /* Program loading replaces the shadow area. Restore the caller's
     * initialized VDP2 state at the title boundary before rendering. */
    memcpy(ram + 0x95274, ram_seed + 0x95274, 0x04);
    memcpy(ram + 0x95278, ram_seed + 0x95278, 0x04);
    memcpy(ram + 0x95286, ram_seed + 0x95286, 0xd2);
    memcpy(ram + 0x96164, ram_seed + 0x96164, 0x1e);
    memcpy(ram + 0x96182, ram_seed + 0x96182, 0x20);
    memcpy(ram + 0x9740c, ram_seed + 0x9740c, 0x04);
    memcpy(ram + 0x97418, ram_seed + 0x97418, 0x04);
    {
        uint8_t registers[0x120] = {0};
        if (!nexus_v1_vdp2_scene_registers_from_shadow(ram, ram_size, 1,
                registers, sizeof(registers))) goto done;
    }
    /* The two Gouraud tables occupy separate pool allocations. Populate them
     * from the retail program before the texture bank is restored. */
    if (!nexus_v1_scene_shade_tables_load_pair(dm + 0x3a180u, 32, 1,
            (uint16_t)(((unsigned)ram[0x95234] << 8) | ram[0x95235]),
            (uint16_t)(((unsigned)ram[0x95244] << 8) | ram[0x95245]),
            vram, vram_size)) goto done;
    if (!depth) {
        uint8_t *walk = malloc(ram_size);
        size_t processed = 0;
        uint32_t minimum, maximum;
        if (!walk) goto done;
        memcpy(walk, ram, ram_size);
        if (!nexus_v1_scene_depth_begin(walk, ram_size, 1) ||
            !nexus_v1_scene_bounds_render_frame(walk, ram_size, 1, dm, dm_size,
                UINT32_C(0x06049b10), camera_parent, scene_parent,
                nexus_v1_scene_bounds_title_callback_idle, NULL, &processed) || !processed) {
            free(walk);
            goto done;
        }
        minimum = title_session_read_long(walk + 0x970c0);
        maximum = title_session_read_long(walk + 0x970c4);
        free(walk);
        derived.minimum = minimum <= INT32_MAX ? (int32_t)minimum : -1 - (int32_t)(UINT32_MAX - minimum);
        derived.maximum = maximum <= INT32_MAX ? (int32_t)maximum : -1 - (int32_t)(UINT32_MAX - maximum);
        if (derived.minimum > derived.maximum) goto done;
        depth = &derived;
    }
    /* The traversal supplies these endpoints before the renderer context
     * is published at 06089968..06089A40. */
    if (!nexus_v1_scene_depth_store_endpoints(ram, ram_size, 1,
            depth->minimum, depth->minimum, depth->maximum, depth->maximum) ||
        !nexus_v1_scene_context_finalize(ram, ram_size, 1) ||
        !nexus_v1_title_scene_state_decode(ram, ram_size, 1, dm, dm_size, &scene_state) ||
        !nexus_v1_scene_light_direction(&scene_state.light, &scene_state.camera,
            dm, dm_size, camera_parent, direction)) goto done;
    /* Publish the camera-space light direction used by the renderer. */
    for (size_t i = 0; i < 3; ++i) {
        uint32_t v = (uint32_t)direction[i];
        ram[0x97070 + i * 4] = (uint8_t)(v >> 24);
        ram[0x97071 + i * 4] = (uint8_t)(v >> 16);
        ram[0x97072 + i * 4] = (uint8_t)(v >> 8);
        ram[0x97073 + i * 4] = (uint8_t)v;
    }
    bound = *hardware;
    bound.vdp1_vram = vram;
    bound.vdp1_vram_size = vram_size;
    /* Installation restores and owns the texture bank before these copies
     * are freed. The caller retains the earlier allocation state. */
    ok = nexus_v1_title_session_install_from_source(title, dgn, dgn_size,
        dm, dm_size, ram, ram_size, 1, &bound, camera_parent, scene_parent,
        state, capacity);
done:
    free(vram);
    free(ram);
    return ok;
}

int nexus_v1_title_session_install_bootstrap_loaded(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram_seed, size_t ram_size,
    const uint8_t *vram_seed, size_t vram_size, uint32_t level_address,
    uint32_t position_address, uint32_t pool_base, uint32_t directory_base,
    const Nexus_V1_TitleGridMeshLayout *layout,
    const Nexus_V1_TitleDepthBounds *depth,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    return title_session_install_bootstrap(title, dgn, dgn_size, dm, dm_size, entry_state, ram_seed, ram_size,
        vram_seed, vram_size, level_address, position_address, pool_base, directory_base,
        layout, depth, hardware, camera_parent, scene_parent, state, capacity, 0, NEXUS_PLATFORM_START, NULL);
}

int nexus_v1_title_session_install_from_bootstrap(
    const Nexus_V1_PlatformBootstrap *boot, Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, uint32_t level_address, uint32_t position_address,
    const Nexus_V1_TitleDepthBounds *depth, const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state, Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    Nexus_V1_PlatformBootstrapView view;
    Nexus_V1_TitleSceneHardware bound;
    uint8_t display_registers[0x120] = {0};
    uint16_t tvmr, fbcr, tvmd;
    if (!hardware || !nexus_v1_platform_bootstrap_view(boot, &view)) return 0;
    if (!nexus_v1_vdp2_scene_registers_from_shadow(view.high, 0x100000U, 1,
            display_registers, sizeof(display_registers))) return 0;
    bound = *hardware;
    bound.vdp1_vram = view.vdp1;
    bound.vdp1_vram_size = 0x80000U;
    /* Bind the display to the same completed platform state as the scene.
     * The session copies these spans before the bootstrap can be destroyed. */
    bound.display = (Nexus_V1_Vdp2SceneInput){
        NULL, view.vdp2, view.aperture, display_registers,
        0x80000U, 0x1000U, sizeof(display_registers), 1
    };
    tvmr = (uint16_t)(((unsigned)view.high[0x972bc] << 8) | view.high[0x972bd]);
    fbcr = (uint16_t)((((unsigned)view.high[0x972be] << 8) | view.high[0x972bf]) | 3U);
    tvmd = (uint16_t)(((unsigned)view.high[0x95278] << 8) | view.high[0x95279]);
    if (!nexus_v1_title_raster_from_work_ram(dm, dm_size, view.high, 0x100000U,
            1, tvmr, fbcr, tvmd, 0, &bound.raster)) return 0;
    return title_session_install_bootstrap(title, dgn, dgn_size, dm, dm_size, entry_state, view.high, 0x100000U,
        view.vdp1, 0x80000U, level_address, position_address, 0, 0, NULL,
        depth, &bound, camera_parent, scene_parent, state, capacity, 1,
        NEXUS_PLATFORM_BOOTSTRAP_READY, view.low);
}

int nexus_v1_title_session_install_from_bootstrap_engine(
    const Nexus_V1_PlatformBootstrap *boot, Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, uint32_t entry_state, uint32_t level_address,
    uint32_t position_address, const Nexus_V1_TitleDepthBounds *depth,
    const Nexus_V1_TitleSceneHardware *hardware, const int32_t camera_parent[12],
    const int32_t scene_parent[12], const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    Nexus_V1_PlatformBootstrapView view;
    const uint8_t *dm;
    uint8_t *dgn;
    size_t dm_size;
    int dgn_size = 0, ok;
    if (!title || !engine || !hardware || !camera_parent ||
        !scene_parent || !state || !nexus_v1_platform_bootstrap_view(boot, &view)) return 0;
    dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!dm) return 0;
    dgn = nexus_v1_read_file(engine, "LEV00.DGN", &dgn_size);
    if (!dgn || dgn_size <= 0) { free(dgn); return 0; }
    ok = nexus_v1_title_session_install_from_bootstrap(boot, title, dgn, (size_t)dgn_size,
        dm, dm_size, entry_state, level_address, position_address, depth, hardware,
        camera_parent, scene_parent, state, capacity);
    free(dgn);
    return ok;
}

int nexus_v1_title_session_use_source_menu(Nexus_TitleScreen *title)
{
    struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session) ||
        title->scene_binding != &session->host) return 0;
    session->source_bootstrap_menu = 1;
    session->menu_frame_valid = 0;
    return 1;
}

int nexus_v1_title_session_install_from_platform(Nexus_V1_PlatformPhase phase,
    Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram_seed, size_t ram_size,
    const uint8_t *vram_seed, size_t vram_size, uint32_t level_address,
    uint32_t position_address, uint32_t pool_base, uint32_t directory_base,
    const Nexus_V1_TitleGridMeshLayout *layout,
    const Nexus_V1_TitleDepthBounds *depth,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    return title_session_install_bootstrap(title, dgn, dgn_size, dm, dm_size, entry_state, ram_seed, ram_size,
        vram_seed, vram_size, level_address, position_address, pool_base, directory_base,
        layout, depth, hardware, camera_parent, scene_parent, state, capacity, 1, phase, NULL);
}

int nexus_v1_title_session_install_from_source(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    Nexus_V1_TitleSceneState decoded;
    Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
    Nexus_V1_TitleSceneRenderInput scene = {0};
    Nexus_V1_SceneBankCandidateState candidates = {0};
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster;
    Nexus_V1_TitleSceneMenuInput menu = {0};
    Nexus_V1_Level *level = NULL;
    uint8_t *dgn_copy = NULL, *dm_copy = NULL, *little = NULL;
    size_t offset, i;
    const char *hash = nexus_v1_known_file_md5("LEV00.DGN");
    int ok = 0;
    if (!title || !dgn || dgn_size > INT_MAX || !hash ||
        !nexus_v1_dgn_bytes_match_canonical_md5(dgn, (int)dgn_size, hash) ||
        !nexus_v1_title_scene_state_decode(ram, ram_size, verified, dm, dm_size, &decoded) ||
        !hardware || !hardware->vdp1_vram || hardware->vdp1_vram_size != 0x80000u ||
        !title->retail_menu_source_bytes || !title->retail_menu_nbg0_bitmap ||
        !title->retail_title_cg || !camera_parent || !scene_parent || !state ||
        !nexus_v1_scene_grid_texture_flags(dgn, dgn_size, &flags) ||
        flags.descriptor_count != decoded.descriptor_count ||
        decoded.material_base > 0x7ffu ||
        decoded.descriptor_count > 0x800u - decoded.material_base) return 0;
    offset = 0x4be44u + (size_t)decoded.material_base * 10u;
    if (offset > ram_size || (size_t)decoded.descriptor_count * 10u > ram_size - offset)
        return 0;
    level = calloc(1, sizeof(*level));
    dgn_copy = malloc(dgn_size);
    dm_copy = malloc(dm_size);
    little = malloc(0x80000u);
    if (!level || !dgn_copy || !dm_copy || !little) goto done;
    memcpy(dgn_copy, dgn, dgn_size);
    memcpy(dm_copy, dm, dm_size);
    if (nexus_v1_level_load(level, dgn_copy, (int)dgn_size, 0)) goto done;
    for (i = 0; i < 0x80000u; i += 2) {
        little[i] = hardware->vdp1_vram[i + 1];
        little[i + 1] = hardware->vdp1_vram[i];
    }
    bank = (Nexus_V1_SceneVdp1Bank){ram + offset, decoded.descriptor_count,
        decoded.material_base, decoded.palette_base, hardware->vdp1_vram, 0x80000u};
    candidates.bank = (Nexus_V1_SceneBankView){ram + offset, decoded.descriptor_count,
        decoded.material_base, hardware->context_pmod, decoded.palette_base / 8u,
        hardware->context_mode};
    candidates.node_override = hardware->node_override;
    candidates.flat_enabled = hardware->flat_enabled;
    raster = hardware->raster;
    raster.vram_le = little;
    raster.vram_size = 0x80000;
    scene.level = level;
    scene.dgn = dgn_copy;
    scene.dgn_size = (int)dgn_size;
    scene.source_hash_verified = 1;
    scene.grid_flags = flags.flags;
    scene.candidates = &candidates;
    scene.bank = &bank;
    scene.raster = &raster;
    scene.packet = &hardware->packet;
    scene.display = &hardware->display;
    scene.backfaces_enabled = hardware->backfaces_enabled;
    scene.depth_mode = hardware->depth_mode;
    scene.descending_buckets = hardware->descending_buckets;
    menu.raster = &hardware->menu_raster;
    menu.title_bin = title->retail_menu_source_bytes;
    menu.title_size = title->retail_menu_source_size;
    menu.title_cg = title->retail_title_cg;
    menu.title_cg_size = title->retail_title_cg_size;
    menu.back_table_dm = dm_copy;
    menu.back_table_dm_size = dm_size;
    menu.source_nbg0 = menu.source_menu_palettes = menu.source_display_only = 1;
    if (!nexus_v1_title_session_install(title, &scene, ram, ram_size, verified,
            dm_copy, dm_size, camera_parent, scene_parent, &menu, state, capacity)) goto done;
    title->owned_scene_session->owned_level = level;
    title->owned_scene_session->owned_dgn = dgn_copy;
    title->owned_scene_session->owned_dm = dm_copy;
    level = NULL;
    dgn_copy = dm_copy = NULL;
    ok = 1;
done:
    free(little);
    free(level);
    free(dgn_copy);
    free(dm_copy);
    return ok;
}

static int title_session_install_initialized(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram, size_t ram_size, int verified,
    uint32_t position_address, int from_start,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    uint8_t *staged;
    Nexus_V1_SceneTextureResources *textures = NULL;
    Nexus_V1_TitleSceneHardware bound;
    Nexus_V1_SceneBankCandidateState candidates = {0};
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster = {0};
    const Nexus_V1_GridTextureFlags *flags;
    const Nexus_V1_LoaderBases *bases;
    int ok;
    if (!title || !ram || ram_size != 0x100000u || !verified || !hardware || !state)
        return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    bound = *hardware;
    if (from_start) {
        ok = nexus_v1_title_scene_initialize_from_start(dm, dm_size, dgn, dgn_size,
            entry_state, staged, ram_size, verified, position_address);
    } else {
        uint32_t slot = ((uint32_t)staged[0x64568] << 24) |
            ((uint32_t)staged[0x64569] << 16) |
            ((uint32_t)staged[0x6456a] << 8) | staged[0x6456b];
        ok = nexus_v1_title_slot_resolve_height(dm, dm_size, dgn, dgn_size,
            staged, ram_size, verified, slot) &&
            nexus_v1_title_scene_initialize(dm, dm_size, entry_state, staged, ram_size, verified);
    }
    if (ok && !bound.vdp1_vram && !bound.vdp1_vram_size) {
        textures = nexus_v1_title_texture_build(dgn, dgn_size, dm, dm_size, staged, ram_size, verified);
        ok = textures && nexus_v1_scene_texture_resources_bind(textures, &candidates, &bank,
            &raster, &flags, &bases);
        if (ok) {
            bound.vdp1_vram = bank.vram_bus;
            bound.vdp1_vram_size = bank.vram_size;
        }
    }
    if (ok) ok = nexus_v1_title_session_install_from_source(title, dgn, dgn_size, dm, dm_size,
        staged, ram_size, verified, &bound, camera_parent, scene_parent, state, capacity);
    nexus_v1_scene_texture_resources_destroy(textures);
    free(staged);
    return ok;
}

int nexus_v1_title_session_install_initial_from_source(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram, size_t ram_size, int verified,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    return title_session_install_initialized(title, dgn, dgn_size, dm, dm_size,
        entry_state, ram, ram_size, verified, 0, 0, hardware, camera_parent,
        scene_parent, state, capacity);
}

int nexus_v1_title_session_install_start_from_source(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram, size_t ram_size, int verified,
    uint32_t position_address, const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    return title_session_install_initialized(title, dgn, dgn_size, dm, dm_size,
        entry_state, ram, ram_size, verified, position_address, 1, hardware,
        camera_parent, scene_parent, state, capacity);
}

int nexus_v1_title_session_install_from_engine(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, const uint8_t *ram, size_t ram_size, int verified,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    const uint8_t *dm;
    uint8_t *dgn;
    size_t dm_size;
    int dgn_size = 0, ok;
    if (!title || !engine || !verified || !ram || ram_size != 0x100000u ||
        !hardware || !camera_parent || !scene_parent || !state) return 0;
    dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!dm) return 0;
    dgn = nexus_v1_read_file(engine, "LEV00.DGN", &dgn_size);
    if (!dgn || dgn_size <= 0) { free(dgn); return 0; }
    ok = nexus_v1_title_session_install_from_source(title, dgn, (size_t)dgn_size,
        dm, dm_size, ram, ram_size, verified, hardware, camera_parent, scene_parent,
        state, capacity);
    free(dgn);
    return ok;
}

int nexus_v1_title_session_install_initial_from_engine(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, uint32_t entry_state, const uint8_t *ram, size_t ram_size,
    int verified, const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    const uint8_t *dm;
    uint8_t *dgn;
    size_t dm_size;
    int dgn_size = 0, ok;
    if (!title || !engine || !verified || !ram || ram_size != 0x100000u ||
        !hardware || !camera_parent || !scene_parent || !state) return 0;
    dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!dm) return 0;
    dgn = nexus_v1_read_file(engine, "LEV00.DGN", &dgn_size);
    if (!dgn || dgn_size <= 0) { free(dgn); return 0; }
    ok = nexus_v1_title_session_install_initial_from_source(title, dgn, (size_t)dgn_size,
        dm, dm_size, entry_state, ram, ram_size, verified, hardware,
        camera_parent, scene_parent, state, capacity);
    free(dgn);
    return ok;
}
