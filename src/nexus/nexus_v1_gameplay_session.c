#include "nexus_v1_gameplay_session.h"
#include "nexus_v1_scene_texture_resources.h"
#include "nexus_v1_scene_resources.h"
#include "nexus_v1_scene_light.h"
#include "nexus_v1_scene_projection.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_stabg_nbg2.h"
#include "nexus_v1_face_bin.h"
#include "asset_find_by_hash.h"
#include "nexus_v1_title_nbg0_source.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>

static uint16_t scene_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t scene_long(const uint8_t *p)
{
    return ((uint32_t)scene_word(p) << 16) | scene_word(p + 2);
}

static int32_t scene_signed_long(const uint8_t *p)
{
    uint32_t value = scene_long(p);
    return value <= INT32_MAX ? (int32_t)value : -1 - (int32_t)(UINT32_MAX - value);
}

int nexus_v1_gameplay_raster_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint16_t tvmd,
    Nexus_V1_SceneVdp1RasterState *output)
{
    Nexus_V1_GameplaySceneState state;
    Nexus_V1_SceneVdp1RasterState raster;
    if (!output || !ram || ram_size < 0x972c0u ||
        !nexus_v1_gameplay_scene_state_decode(ram, ram_size, verified, &state) ||
        !nexus_v1_title_raster_from_viewport(dm, dm_size, &state.bounds,
            scene_word(ram + 0x972bc), scene_word(ram + 0x972be), tvmd, 0, &raster))
        return 0;
    *output = raster;
    return 1;
}

static int gameplay_session_install(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *verified_ram,
    size_t ram_size, int reallocate);

int nexus_v1_gameplay_scene_state_decode(const uint8_t *ram, size_t size,
    int verified, Nexus_V1_GameplaySceneState *output)
{
    Nexus_V1_GameplaySceneState state = {0};
    int32_t bounds[4];
    uint32_t palette;
    size_t i;
    if (!verified || !ram || !output || size < 0x97460u ||
        !nexus_v1_scene_camera_decode(ram + 0x9707c, size - 0x9707c, &state.camera))
        return 0;
    for (i = 0; i < 3; ++i) {
        state.light.angles[i] = scene_word(ram + 0x9705c + i * 2u);
        state.light.vector[i] = scene_signed_long(ram + 0x97440 + i * 4u);
    }
    for (i = 0; i < 4; ++i) {
        bounds[i] = scene_signed_long(ram + 0x97450 + i * 4u);
        if (bounds[i] < INT16_MIN || bounds[i] > INT16_MAX) return 0;
    }
    if (bounds[0] >= bounds[1] || bounds[2] >= bounds[3]) return 0;
    state.bounds = (Nexus_V1_SceneClipBounds){
        (int16_t)bounds[0], (int16_t)bounds[1], (int16_t)bounds[2], (int16_t)bounds[3]};
    state.near_depth = scene_signed_long(ram + 0x96880);
    state.depth_shift = scene_signed_long(ram + 0x96884);
    state.depth_shift_base = scene_signed_long(ram + 0x970d8);
    state.bucket_count = scene_long(ram + 0x96888);
    /* The table pointer and its VDP1 address unit are retained together. */
    {
        uint32_t table = scene_long(ram + 0x95230);
        state.shading.table_base = scene_word(ram + 0x95234);
        state.shading.depth_bias = 0x80000; /* SH-2 literal at 0608f450. */
        if (table != UINT32_C(0x25c00000) + (uint32_t)state.shading.table_base * 8u ||
            (uint32_t)state.shading.table_base * 8u > 0x80000u - 256u) return 0;
    }
    /* SH-2 06089a0a..06089a22 passes pointers to these projection globals. */
    state.projection_mode = scene_signed_long(ram + 0x970e0);
    state.dividend_x = scene_signed_long(ram + 0x970ec);
    state.dividend_y = scene_signed_long(ram + 0x970f0);
    state.scale_x = scene_signed_long(ram + 0x970f4);
    state.scale_y = scene_signed_long(ram + 0x970f8);
    state.depth_min = scene_signed_long(ram + 0x970fc);
    state.depth_max = scene_signed_long(ram + 0x97100);
    palette = scene_long(ram + 0x95218);
    if (state.projection_mode < 0 || state.projection_mode > UINT16_MAX ||
        state.depth_shift < 0 || state.depth_shift > 31 ||
        state.depth_shift_base < 0 || state.depth_shift_base > 31 ||
        state.depth_min >= state.depth_max || state.depth_max >= 0 ||
        !state.scale_x || !state.scale_y || state.dividend_x <= 0 || state.dividend_y <= 0 ||
        !state.bucket_count || state.bucket_count > INT16_MAX ||
        palette < UINT32_C(0x25c00000) ||
        palette - UINT32_C(0x25c00000) >= 0x80000u || (palette & 7u)) return 0;
    state.palette_base = palette - UINT32_C(0x25c00000);
    state.palette_index_base = scene_word(ram + 0x49b06);
    state.material_base = scene_word(ram + 0x49b0a);
    state.descriptor_count = scene_word(ram + 0x49b0c);
    if (!state.descriptor_count || (uint32_t)state.material_base +
        state.descriptor_count > UINT16_MAX + 1u) return 0;
    /* Face material selectors address 16-byte entries with an 11-bit index. */
    state.remap = ram + 0x747a8;
    state.remap_size = 0x8000u;
    *output = state;
    return 1;
}

static int gameplay_projection_verified(const uint8_t *dm, size_t size,
    const Nexus_V1_GameplaySceneState *state)
{
    Nexus_V1_SceneProjectionAxes axes;
    /* Modes below two retain the preceding scales in 060896a0. */
    if (state->projection_mode < 2) return 1;
    if (state->dividend_x > UINT16_MAX || state->dividend_y > UINT16_MAX ||
        !nexus_v1_scene_projection_axes(dm, size, state->projection_mode,
            (uint16_t)state->dividend_x, (uint16_t)state->dividend_y, NULL, &axes)) return 0;
    return axes.scale_x == state->scale_x && axes.scale_y == state->scale_y;
}

static int gameplay_session_install_from_work_ram(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *ram, size_t size,
    int reallocate)
{
    Nexus_V1_GameplaySceneState state;
    Nexus_V1_ViewportSceneBinding binding;
    Nexus_V1_TitleSceneRenderInput scene;
    Nexus_V1_SceneVdp1RasterState raster, derived_raster;
    Nexus_V1_SceneBankCandidateState candidates;
    Nexus_V1_SceneLight gameplay_light;
    const uint8_t *dm;
    size_t dm_size;
    uint32_t floor_parent;
    Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
    size_t i;
    int gameplay_profile = 1;
    if (!source || !source->scene || !source->scene->candidates || !source->scene->raster || !seed ||
        !source->scene->display || !source->scene->display->display_state_verified ||
        !source->scene->display->registers || source->scene->display->registers_size < 2u ||
        !nexus_v1_vdp2_scene_registers_match_shadow(ram, size, 1,
            source->scene->display->registers, source->scene->display->registers_size) ||
        !seed->scene_state_verified || !seed->level_header || seed->level_header_size < 10 ||
        !nexus_v1_gameplay_scene_state_decode(ram, size, 1, &state) ||
        seed->palette_base != state.palette_base || seed->capacity.buckets != state.bucket_count ||
        scene_word(seed->level_header + 4) != state.palette_index_base ||
        scene_word(seed->level_header + 8) != state.material_base ||
        !source->scene->dgn || source->scene->dgn_size <= 0 ||
        !nexus_v1_scene_grid_texture_flags(source->scene->dgn,
            (size_t)source->scene->dgn_size, &flags) ||
        flags.descriptor_count != state.descriptor_count) return 0;
    dm = source->dm;
    dm_size = source->dm_size;
    if (!dm && !dm_size) dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!dm || dm_size < 0x3a1a0u || dm_size > INT_MAX ||
        !nexus_v1_dgn_bytes_match_canonical_md5(dm, (int)dm_size, nexus_v1_known_file_md5("DM.BIN")) ||
        !nexus_v1_floor_texture_root_from_work_ram(dm, dm_size, ram, size, 1, &floor_parent) ||
        !gameplay_projection_verified(dm, dm_size, &state) ||
        (!reallocate && !nexus_v1_scene_shade_tables_match(dm + 0x3a180u, 32, 1,
            state.shading.table_base, seed->vram, seed->vram_size))) return 0;
    /* The source viewport and register shadows own the origin and system
     * clip. Preserve the independently supplied palette and user clip state. */
    if (!nexus_v1_gameplay_raster_from_work_ram(dm, dm_size, ram, size, 1,
            scene_word(source->scene->display->registers), &derived_raster)) return 0;
    raster = *source->scene->raster;
    if (!raster.state_verified || !raster.single_density ||
        raster.local_x != derived_raster.local_x || raster.local_y != derived_raster.local_y ||
        raster.sys_clip_h != derived_raster.sys_clip_h ||
        raster.sys_clip_v != derived_raster.sys_clip_v || !raster.even_odd_verified ||
        raster.even_odd_coord_select != derived_raster.even_odd_coord_select) return 0;
    binding = *source;
    binding.dm = dm;
    binding.dm_size = dm_size;
    scene = *source->scene;
    scene.raster = &raster;
    candidates = *scene.candidates;
    candidates.bounds = state.bounds;
    candidates.remap = state.remap;
    candidates.remap_size = state.remap_size;
    scene.candidates = &candidates;
    scene.near_depth = state.near_depth;
    scene.depth_shift = state.depth_shift;
    scene.depth_shift_base = state.depth_shift_base;
    scene.shading = &state.shading;
    scene.depth_min = state.depth_min;
    scene.depth_max = state.depth_max;
    scene.scale_x = state.scale_x;
    scene.scale_y = state.scale_y;
    scene.dividend_x = state.dividend_x;
    scene.dividend_y = state.dividend_y;
    scene.work_ram_high = ram;
    scene.work_ram_size = size;
    scene.work_ram_scene_verified = 1;
    scene.live_grid_required = 1;
    scene.floor_textures = NULL;
    scene.bind_live_floor_textures = 1;
    binding.scene = &scene;
    binding.camera = state.camera;
    for (i = 0; i < 3; ++i) binding.tilt[i] = state.camera.angles[i];
    nexus_v1_scene_light_gameplay(state.camera.angles[1], &gameplay_light);
    for (i = 0; i < 3; ++i)
        if (state.light.angles[i] != gameplay_light.angles[i] ||
            state.light.vector[i] != gameplay_light.vector[i]) gameplay_profile = 0;
    /* The viewport updates the retail gameplay heading as the player turns. */
    binding.light = gameplay_profile ? NULL : &state.light;
    return gameplay_session_install(engine, &binding, seed, ram, size, reallocate);
}

int nexus_v1_gameplay_session_install_from_work_ram(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *ram, size_t size)
{
    return gameplay_session_install_from_work_ram(engine, source, seed, ram, size, 0);
}

static int gameplay_session_install_capture(Nexus_V1_Engine *engine,
    const Nexus_V1_GameplayCaptureProfile *profile,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *ram, size_t size,
    int reallocate)
{
    Nexus_V1_TitleSceneRenderInput scene = {0};
    Nexus_V1_ViewportSceneBinding binding = {0};
    Nexus_V1_SceneBankCandidateState candidates = {0};
    Nexus_V1_SceneVdp1Bank bank = {0};
    if (!engine || !profile || !profile->display || !profile->raster || !profile->packet ||
        !profile->hud || !profile->camera_parent || !profile->scene_parent ||
        !engine->level_loaded || !engine->current_level_dgn_data ||
        !engine->current_level_dgn_identity_data || engine->current_level_dgn_size <= 0 ||
        !engine->current_level_structure2_source.canonical_hash_verified ||
        !engine->current_level_structure2_source.materialization_bound ||
        !engine->current_level_structure2_source.loaded_bytes_bound ||
        memcmp(engine->current_level_dgn_data, engine->current_level_dgn_identity_data,
            (size_t)engine->current_level_dgn_size)) return 0;
    /* Installation replaces the temporary bank views with verified, owned
     * texture resources before rendering the first frame. */
    scene.level = &engine->current_level;
    scene.dgn = engine->current_level_dgn_data;
    scene.dgn_size = engine->current_level_dgn_size;
    scene.source_hash_verified = 1;
    /* Retail gameplay uses both textured sprites and mode-0 polygons. */
    candidates.flat_enabled = 1;
    scene.candidates = &candidates;
    scene.bank = &bank;
    scene.raster = profile->raster;
    scene.packet = profile->packet;
    scene.display = profile->display;
    scene.backfaces_enabled = profile->backfaces_enabled;
    scene.depth_mode = profile->depth_mode;
    scene.descending_buckets = profile->descending_buckets;
    binding.scene = &scene;
    binding.hud = profile->hud;
    binding.camera_parent = profile->camera_parent;
    binding.scene_parent = profile->scene_parent;
    binding.radius = profile->radius;
    binding.vertical_offset = profile->vertical_offset;
    binding.height_offset = profile->height_offset;
    binding.vertical_step = profile->vertical_step;
    return gameplay_session_install_from_work_ram(engine, &binding, seed, ram, size, reallocate);
}

int nexus_v1_gameplay_session_install_capture(Nexus_V1_Engine *engine,
    const Nexus_V1_GameplayCaptureProfile *profile,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *ram, size_t size)
{
    return gameplay_session_install_capture(engine, profile, seed, ram, size,
        profile && profile->reallocate_texture_bank);
}

int nexus_v1_gameplay_session_install_reallocated_capture(Nexus_V1_Engine *engine,
    const Nexus_V1_GameplayCaptureProfile *profile,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *ram, size_t size)
{
    return gameplay_session_install_capture(engine, profile, seed, ram, size, 1);
}

struct Nexus_V1_GameplaySession {
    Nexus_V1_ViewportSceneBinding binding;
    Nexus_V1_TitleSceneRenderInput scene;
    Nexus_V1_SceneBankCandidateState candidates;
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster;
    Nexus_V1_HudSceneInput hud;
    Nexus_V1_HudLeaderMarker marker;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_SceneVdp1WordSurface display_surface;
    uint8_t display_vram[0x80000], display_cram[4096], display_registers[0x120];
    Nexus_V1_SceneVdp1PacketState packet;
    Nexus_V1_SceneShadeState shading;
    Nexus_V1_SceneLight light;
    int32_t camera_parent[12], scene_parent[12];
    uint16_t palette_index_base;
    int initialize_back_table;
    uint8_t *remap;
    uint8_t *capture_descriptors;
    uint8_t *owned_lines;
    size_t capture_descriptor_size;
    Nexus_V1_GameplayWorkspace *workspace;
    Nexus_V1_SceneTextureResources *textures;
    Nexus_V1_MagicRingOverlay magic_ring;
    uint8_t *magic_menu;
    uint8_t *face_source;
    uint8_t *scene_ram;
    /* A successful join is reusable while the owned menu and display state
     * remain identical. Keep copies independent of the mutable display. */
    uint8_t magic_palette_cram[4096], magic_palette_registers[0x120];
    const uint8_t *magic_palette_menu;
    size_t magic_palette_menu_size;
    int magic_palette_valid;
};

static void session_destroy(Nexus_V1_GameplaySession *session)
{
    if (!session) return;
    nexus_v1_gameplay_workspace_destroy(session->workspace);
    nexus_v1_scene_texture_resources_destroy(session->textures);
    free(session->remap);
    free(session->capture_descriptors);
    free(session->owned_lines);
    free(session->magic_menu);
    free(session->face_source);
    free(session->scene_ram);
    free(session);
}

static int gameplay_back_table_profile(const uint8_t *registers)
{
    return registers && scene_word(registers + 0xacU) == 0x8003U &&
        scene_word(registers + 0xaeU) == 0xf800U;
}

static int gameplay_magic_palette(const Nexus_V1_MagicRingOverlay *ring,
    const uint8_t *cram, size_t cram_size, const uint8_t *registers, size_t registers_size)
{
    uint16_t palette[256];
    if (!ring || !ring->menu || ring->selection >= 6u || !ring->after_scene_verified) return 0;
    for (unsigned slot = 0; slot < 8u; ++slot)
        if (!nexus_v1_magic_ring_surface_palette(ring->menu, ring->menu_size, slot,
                cram, cram_size, registers, registers_size, palette, 256)) return 0;
    return 1;
}

static int gameplay_magic_palette_cached(Nexus_V1_GameplaySession *s,
    const Nexus_V1_MagicRingOverlay *ring, const uint8_t *cram, const uint8_t *registers)
{
    if (!s || !ring || !cram || !registers) return 0;
    if (s->magic_palette_valid && s->magic_palette_menu == ring->menu &&
        s->magic_palette_menu_size == ring->menu_size &&
        !memcmp(s->magic_palette_cram, cram, sizeof(s->magic_palette_cram)) &&
        !memcmp(s->magic_palette_registers, registers, sizeof(s->magic_palette_registers)))
        return 1;
    if (!gameplay_magic_palette(ring, cram, sizeof(s->magic_palette_cram),
            registers, sizeof(s->magic_palette_registers))) return 0;
    memcpy(s->magic_palette_cram, cram, sizeof(s->magic_palette_cram));
    memcpy(s->magic_palette_registers, registers, sizeof(s->magic_palette_registers));
    s->magic_palette_menu = ring->menu;
    s->magic_palette_menu_size = ring->menu_size;
    s->magic_palette_valid = 1;
    return 1;
}

int nexus_v1_gameplay_session_set_magic_ring(Nexus_V1_Engine *engine,
    int selection, int after_scene_verified)
{
    Nexus_V1_GameplaySession *s;
    Nexus_V1_MagicRingOverlay ring;
    uint8_t *loaded = NULL;
    int size = 0;
    if (!engine || !(s = engine->gameplay_session) || !engine->viewport ||
        engine->viewport->source_scene != &s->binding ||
        engine->viewport->source_scene_frame_valid < 0 || selection < -1 || selection >= 6)
        return 0;
    if (selection < 0) {
        s->scene.magic_ring = NULL;
        (void)nexus_viewport_request_gameplay_frame(engine->viewport);
        return 1;
    }
    if (after_scene_verified != 1) return 0;
    if (((s->scene.gameplay_line_registers || s->scene.gameplay_line_stride ||
          s->scene.gameplay_line_count || s->scene.gameplay_lines_verified) &&
         (!s->owned_lines || s->scene.gameplay_line_registers != s->owned_lines ||
          s->scene.gameplay_line_stride != 0x120U ||
          s->scene.gameplay_line_count != NEXUS_FB_H || !s->scene.gameplay_lines_verified)) ||
        s->hud.line_registers || s->hud.line_register_stride || s->hud.line_register_count ||
        s->hud.line_registers_verified || s->hud.nbg0_rows || s->hud.nbg0_row_count ||
        s->hud.nbg0_rows_verified || s->hud.nbg1_rows || s->hud.nbg1_row_count ||
        s->hud.nbg2_lines || s->hud.nbg2_line_count) return 0;
    if (!s->magic_menu) {
        loaded = nexus_v1_read_file(engine, "MENU.BPK", &size);
        if (!loaded || size <= 0) { free(loaded); return 0; }
    }
    ring.menu = loaded ? loaded : s->magic_menu;
    ring.menu_size = loaded ? (size_t)size : s->magic_ring.menu_size;
    ring.selection = (unsigned)selection;
    ring.after_scene_verified = 1;
    if (!gameplay_magic_palette_cached(s, &ring, s->display_cram, s->display_registers)) {
        free(loaded);
        return 0;
    }
    if (loaded) s->magic_menu = loaded;
    s->magic_ring = ring;
    s->scene.magic_ring = &s->magic_ring;
    (void)nexus_viewport_request_gameplay_frame(engine->viewport);
    return 1;
}

Nexus_V1_MagicComposerResult nexus_v1_gameplay_session_magic_input(
    Nexus_V1_Engine *engine, uint8_t *row, size_t row_size, int row_verified,
    const Nexus_V1_MagicRingInput *input, uint16_t mode_flags,
    int resource_bypass, int32_t *cost)
{
    Nexus_V1_GameplaySession *s;
    Nexus_V1_MagicComposerResult result;
    const uint8_t *dm;
    size_t dm_size;
    uint8_t next[0x131];
    unsigned selection = UINT_MAX;
    int32_t charged = 0;
    if (!engine || !(s = engine->gameplay_session) || !engine->viewport ||
        engine->viewport->source_scene != &s->binding || !s->scene.magic_ring ||
        !row || row_size < sizeof(next) || row_verified != 1 || !input || !cost)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!dm) return NEXUS_MAGIC_COMPOSER_INVALID;
    memcpy(next, row, sizeof(next));
    result = nexus_v1_magic_composer_row_input(next, sizeof(next), input, &selection,
        dm, dm_size, mode_flags, resource_bypass, &charged);
    if (result == NEXUS_MAGIC_COMPOSER_INVALID || selection >= 6u) {
        if (result == NEXUS_MAGIC_COMPOSER_REJECTED && selection == UINT_MAX)
            return result;
        return NEXUS_MAGIC_COMPOSER_INVALID;
    }
    if (!nexus_v1_gameplay_session_set_magic_ring(engine, (int)selection, 1))
        return NEXUS_MAGIC_COMPOSER_INVALID;
    memcpy(row, next, sizeof(next));
    *cost = charged;
    return result;
}

static uint8_t *gameplay_magic_owned_row(Nexus_V1_Engine *engine)
{
    Nexus_V1_GameplaySession *s;
    if (!engine || !(s = engine->gameplay_session) || !s->scene_ram ||
        !engine->viewport || engine->viewport->source_scene != &s->binding ||
        !s->scene.magic_ring ||
        s->scene.work_ram_high != s->scene_ram ||
        s->scene.work_ram_size != 0x100000u || !s->scene.work_ram_scene_verified) return NULL;
    return nexus_v1_magic_active_row(s->scene_ram, s->scene.work_ram_size, 1);
}

Nexus_V1_MagicComposerResult nexus_v1_gameplay_session_magic_owned_input(
    Nexus_V1_Engine *engine, const Nexus_V1_MagicRingInput *input,
    int resource_bypass, int32_t *cost)
{
    uint8_t *row = gameplay_magic_owned_row(engine);
    Nexus_V1_GameplaySession *s;
    if (!row) return NEXUS_MAGIC_COMPOSER_INVALID;
    s = engine->gameplay_session;
    return nexus_v1_gameplay_session_magic_input(engine, row, 0x13cu, 1, input,
        scene_word(s->scene_ram + 0x800f2u), resource_bypass, cost);
}

int nexus_v1_gameplay_session_magic_owned_submit(Nexus_V1_Engine *engine,
    Nexus_V1_SaturnEventQueue *queue, uint16_t previous_pad, uint16_t current_pad)
{
    uint8_t *row = gameplay_magic_owned_row(engine);
    int result;
    if (!row) return -1;
    result = nexus_v1_magic_composer_row_submit(row, 0x13cu, queue, previous_pad, current_pad);
    if (result >= 0 && (previous_pad & 0x0200u) && !(current_pad & 0x0200u))
        (void)nexus_viewport_request_gameplay_frame(engine->viewport);
    return result;
}

void nexus_v1_gameplay_session_clear(Nexus_V1_Engine *engine)
{
    Nexus_V1_GameplaySession *session;
    if (!engine || !(session = engine->gameplay_session)) return;
    if (engine->viewport && engine->viewport->source_scene == &session->binding)
        nexus_viewport_retire_gameplay_scene(engine->viewport);
    engine->gameplay_session = NULL;
    session_destroy(session);
}

static int gameplay_projection_matches(const Nexus_V1_GameplaySession *s,
    const Nexus_V1_GameplaySceneState *state)
{
    const Nexus_V1_TitleSceneRenderInput *scene = &s->scene;
    const Nexus_V1_SceneClipBounds *bounds = &s->candidates.bounds;
    return scene->near_depth == state->near_depth &&
        scene->depth_shift == state->depth_shift &&
        scene->depth_shift_base == state->depth_shift_base &&
        scene->depth_min == state->depth_min && scene->depth_max == state->depth_max &&
        scene->scale_x == state->scale_x && scene->scale_y == state->scale_y &&
        scene->dividend_x == state->dividend_x && scene->dividend_y == state->dividend_y &&
        bounds->left == state->bounds.left && bounds->right == state->bounds.right &&
        bounds->top == state->bounds.top && bounds->bottom == state->bounds.bottom;
}

static int32_t gameplay_signed_pitch(uint16_t pitch)
{
    return pitch < 0x8000u ? (int32_t)pitch : (int32_t)pitch - 0x10000;
}

static int gameplay_session_update(Nexus_V1_Engine *engine,
    const uint8_t *ram, size_t size, int verified, const Nexus_V1_Vdp2SceneInput *display,
    int replace_lines, const uint8_t *lines, size_t stride, size_t count, int lines_verified)
{
    Nexus_V1_GameplaySession *s;
    Nexus_V1_GameplaySceneState state;
    Nexus_V1_SceneLight default_light;
    Nexus_V1_SceneDepthHistory depth_history;
    Nexus_V1_HudSceneInput captured_hud;
    Nexus_V1_SceneVdp1RasterState derived_raster;
    uint8_t shadow_registers[0x120];
    uint8_t *remap;
    uint8_t *owned_lines = NULL;
    const uint8_t *dm;
    const uint8_t *stabg_tiles = NULL;
    uint8_t back_table[224U * 2U];
    size_t dm_size, offset, bytes;
    uint32_t floor_parent;
    int32_t vertical_step;
    int gameplay_light = 1;
    if (!engine || !(s = engine->gameplay_session) || !engine->viewport ||
        engine->viewport->source_scene != &s->binding ||
        engine->viewport->source_scene_frame_valid < 0 || !engine->level_loaded ||
        !engine->current_level_dgn_data || !engine->current_level_dgn_identity_data ||
        s->scene.dgn != engine->current_level_dgn_data ||
        s->scene.dgn_size != engine->current_level_dgn_size || s->scene.dgn_size <= 0 ||
        memcmp(engine->current_level_dgn_data, engine->current_level_dgn_identity_data,
               (size_t)s->scene.dgn_size) || size != 0x100000u ||
        !nexus_v1_gameplay_scene_state_decode(ram, size, verified, &state) ||
        (display && (!display->display_state_verified || !display->vram || !display->cram ||
            !display->registers || display->vram_size != sizeof(s->display_vram) ||
            display->cram_size != sizeof(s->display_cram) ||
            display->registers_size < sizeof(s->display_registers))) ||
        (display && !nexus_v1_vdp2_scene_registers_match_shadow(ram, size, verified,
            display->registers, display->registers_size)) ||
        state.palette_base != s->bank.palette_vram_base ||
        state.palette_index_base != s->palette_index_base ||
        state.material_base != s->bank.first || state.descriptor_count != s->bank.count ||
        state.bucket_count != s->binding.workspace->queue->bucket_count ||
        !s->bank.descriptors) return 0;
    if (s->scene_ram) {
        size_t graph_count;
        if (!nexus_v1_title_scene_graph_from_work_ram(s->scene.dgn,
                (size_t)s->scene.dgn_size, ram, size, verified, 0, 0, 0,
                NULL, 0, &graph_count)) return 0;
    }
    /* Preserve the source pitch contribution to the live camera's Y position.
     * The viewport's video-step path adds the signed pitch delta in the same way. */
    vertical_step = (int32_t)s->binding.vertical_step +
        gameplay_signed_pitch(state.camera.angles[0]) - gameplay_signed_pitch(s->binding.tilt[0]);
    if (vertical_step < INT16_MIN || vertical_step > INT16_MAX) return 0;
    if (!replace_lines && (s->scene.gameplay_line_registers || s->scene.gameplay_line_stride ||
        s->scene.gameplay_line_count || s->scene.gameplay_lines_verified ||
        s->hud.line_registers || s->hud.line_register_stride || s->hud.line_register_count ||
        s->hud.line_registers_verified || s->hud.nbg0_rows || s->hud.nbg0_row_count ||
        s->hud.nbg0_rows_verified || s->hud.nbg1_rows || s->hud.nbg1_row_count ||
        s->hud.nbg2_lines || s->hud.nbg2_line_count)) return 0;
    if (replace_lines) {
        if (!display) return 0;
        if (lines) {
            Nexus_V1_Vdp2YmirNbg0RowState row0[NEXUS_FB_H], row1[NEXUS_FB_H];
            Nexus_V1_Vdp2Nbg2LineState row2[NEXUS_FB_H];
            size_t y;
            if (lines_verified != 1 || !nexus_v1_vdp2_scene_build_gameplay_scanlines(
                    row0, row1, row2, NEXUS_FB_H, display->registers,
                    display->registers_size, lines, stride, count)) return 0;
            owned_lines = malloc((size_t)NEXUS_FB_H * 0x120U);
            if (!owned_lines) return 0;
            for (y = 0; y < NEXUS_FB_H; ++y)
                memcpy(owned_lines + y * 0x120U, lines + y * stride, 0x120U);
        } else if (stride || count || lines_verified) return 0;
    }
    if (!display) {
        memcpy(shadow_registers, s->display_registers, sizeof(shadow_registers));
        if (!nexus_v1_vdp2_scene_registers_from_shadow(ram, size, verified,
                shadow_registers, sizeof(shadow_registers))) { free(owned_lines); return 0; }
    }
    if (s->scene.magic_ring && !gameplay_magic_palette_cached(s, s->scene.magic_ring,
            display ? display->cram : s->display_cram,
            display ? display->registers : shadow_registers)) {
        free(owned_lines);
        return 0;
    }
    offset = 0x4be44u + (size_t)state.material_base * 10u;
    bytes = (size_t)state.descriptor_count * 10u;
    if (offset > size || bytes > size - offset ||
        (s->capture_descriptors && bytes != s->capture_descriptor_size) ||
        memcmp(s->capture_descriptors ? s->capture_descriptors : s->bank.descriptors,
            ram + offset, bytes)) { free(owned_lines); return 0; }
    dm = s->binding.dm;
    dm_size = s->binding.dm_size;
    if (!dm && !dm_size) dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!dm || dm_size < 0x3a1a0u || dm_size > INT_MAX ||
        !nexus_v1_dgn_bytes_match_canonical_md5(dm, (int)dm_size,
            nexus_v1_known_file_md5("DM.BIN")) ||
        !gameplay_projection_verified(dm, dm_size, &state) ||
        !nexus_v1_scene_shade_tables_match(dm + 0x3a180u, 32, 1,
            state.shading.table_base, s->bank.vram_bus, s->bank.vram_size)) {
        free(owned_lines); return 0;
    }
    if (s->scene.bind_live_floor_textures &&
        !nexus_v1_floor_texture_root_from_work_ram(dm, dm_size, ram, size, verified, &floor_parent)) {
        free(owned_lines); return 0;
    }
    if (!nexus_v1_gameplay_raster_from_work_ram(dm, dm_size, ram, size, verified,
            scene_word(display ? display->registers : shadow_registers), &derived_raster)) {
        free(owned_lines); return 0;
    }
    if (display) {
        Nexus_V1_Vdp2SceneInput hud_display = *display;
        uint8_t *hud_vram = NULL;
        uint8_t hud_cram[4096];
        if (s->hud.initialize_stabg_tiles &&
            !(stabg_tiles = nexus_v1_stabg_nbg2_tiles(s->hud.ui))) {
            free(owned_lines); return 0;
        }
        if (stabg_tiles || s->initialize_back_table) {
            hud_vram = malloc(sizeof(s->display_vram));
            if (!hud_vram) { free(owned_lines); return 0; }
            memcpy(hud_vram, display->vram, sizeof(s->display_vram));
            if (stabg_tiles) memcpy(hud_vram + 0x64000U, stabg_tiles, 791U * 64U);
            if (s->initialize_back_table) {
                if (!gameplay_back_table_profile(display->registers) ||
                    !nexus_v1_title_build_back_table(s->binding.dm, s->binding.dm_size,
                        hud_vram, sizeof(s->display_vram))) {
                    free(hud_vram); free(owned_lines); return 0;
                }
                memcpy(back_table, hud_vram + 0x7f000U, sizeof(back_table));
            }
            hud_display.vram = hud_vram;
        }
        if (s->hud.initialize_stabg_stat_palette) {
            memcpy(hud_cram, display->cram, sizeof(hud_cram));
            if (!nexus_v1_stabg_nbg2_initialize_stat_palette(s->hud.ui,
                    hud_cram, sizeof(hud_cram))) {
                free(hud_vram); free(owned_lines); return 0;
            }
            hud_display.cram = hud_cram;
        }
        captured_hud = s->hud;
        if (!nexus_v1_hud_scene_bind_capture(&captured_hud, &hud_display)) {
            free(hud_vram);
            free(owned_lines); return 0;
        }
        free(hud_vram);
    }
    remap = malloc(state.remap_size);
    if (!remap) { free(owned_lines); return 0; }
    memcpy(remap, state.remap, state.remap_size);
    nexus_v1_scene_light_gameplay(state.camera.angles[1], &default_light);
    for (size_t i = 0; i < 3; ++i)
        if (state.light.angles[i] != default_light.angles[i] ||
            state.light.vector[i] != default_light.vector[i]) gameplay_light = 0;
    /* A refresh of the same projection must retain the preceding grid depth.
     * A changed source projection starts from its supplied depth state. */
    depth_history = engine->viewport->depth_history;
    if (!gameplay_projection_matches(s, &state)) depth_history.valid = 0;
    /* Rebind to invalidate the frame before publishing the refreshed state. */
    if (!nexus_viewport_bind_gameplay_scene(engine->viewport, &s->binding)) {
        free(remap);
        free(owned_lines);
        return 0;
    }
    engine->viewport->depth_history = depth_history;
    if (display) {
        memmove(s->display_vram, display->vram, sizeof(s->display_vram));
        if (stabg_tiles) memcpy(s->display_vram + 0x64000U, stabg_tiles, 791U * 64U);
        if (s->initialize_back_table) memcpy(s->display_vram + 0x7f000U, back_table, sizeof(back_table));
        memmove(s->display_cram, display->cram, sizeof(s->display_cram));
        if (s->hud.initialize_stabg_stat_palette)
            (void)nexus_v1_stabg_nbg2_initialize_stat_palette(s->hud.ui,
                s->display_cram, sizeof(s->display_cram));
        memmove(s->display_registers, display->registers, sizeof(s->display_registers));
        s->hud = captured_hud;
    } else memcpy(s->display_registers, shadow_registers, sizeof(shadow_registers));
    if (replace_lines) {
        free(s->owned_lines);
        s->owned_lines = owned_lines;
        s->scene.gameplay_line_registers = owned_lines;
        s->scene.gameplay_line_stride = owned_lines ? 0x120U : 0;
        s->scene.gameplay_line_count = owned_lines ? NEXUS_FB_H : 0;
        s->scene.gameplay_lines_verified = owned_lines != NULL;
        s->hud.line_registers = NULL;
        s->hud.line_register_stride = s->hud.line_register_count = 0;
        s->hud.line_registers_verified = 0;
        s->hud.nbg0_rows = s->hud.nbg1_rows = NULL;
        s->hud.nbg0_row_count = s->hud.nbg1_row_count = 0;
        s->hud.nbg0_rows_verified = 0;
        s->hud.nbg2_lines = NULL;
        s->hud.nbg2_line_count = 0;
    }
    free(s->remap);
    s->remap = remap;
    s->candidates.remap = remap;
    s->candidates.remap_size = state.remap_size;
    s->candidates.bounds = state.bounds;
    s->raster.local_x = derived_raster.local_x;
    s->raster.local_y = derived_raster.local_y;
    s->raster.sys_clip_h = derived_raster.sys_clip_h;
    s->raster.sys_clip_v = derived_raster.sys_clip_v;
    s->raster.even_odd_verified = derived_raster.even_odd_verified;
    s->raster.even_odd_coord_select = derived_raster.even_odd_coord_select;
    s->scene.near_depth = state.near_depth;
    s->scene.depth_shift = state.depth_shift;
    s->scene.depth_shift_base = state.depth_shift_base;
    s->scene.depth_min = state.depth_min;
    s->scene.depth_max = state.depth_max;
    s->scene.scale_x = state.scale_x;
    s->scene.scale_y = state.scale_y;
    s->scene.dividend_x = state.dividend_x;
    s->scene.dividend_y = state.dividend_y;
    s->shading = state.shading;
    s->scene.shading = &s->shading;
    s->light = state.light;
    s->binding.tilt[0] = state.camera.angles[0];
    s->binding.tilt[2] = state.camera.angles[2];
    s->binding.vertical_step = (int16_t)vertical_step;
    s->binding.light = gameplay_light ? NULL : &s->light;
    if (s->scene_ram) memmove(s->scene_ram, ram, 0x100000u);
    return 1;
}

int nexus_v1_gameplay_session_update_from_work_ram(Nexus_V1_Engine *engine,
    const uint8_t *ram, size_t size, int verified)
{
    return gameplay_session_update(engine, ram, size, verified, NULL, 0, NULL, 0, 0, 0);
}

int nexus_v1_gameplay_session_update_from_capture(Nexus_V1_Engine *engine,
    const uint8_t *ram, size_t size, int verified, const Nexus_V1_Vdp2SceneInput *display)
{
    return display && gameplay_session_update(engine, ram, size, verified, display,
        0, NULL, 0, 0, 0);
}

int nexus_v1_gameplay_session_update_from_capture_scanlines(Nexus_V1_Engine *engine,
    const uint8_t *ram, size_t size, int verified, const Nexus_V1_Vdp2SceneInput *display,
    const uint8_t *lines, size_t stride, size_t count, int lines_verified)
{
    return gameplay_session_update(engine, ram, size, verified, display, 1,
        lines, stride, count, lines_verified);
}

static int gameplay_session_install(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source, const Nexus_V1_GameplaySessionSeed *seed,
    const uint8_t *verified_ram, size_t ram_size, int reallocate)
{
    Nexus_V1_GameplaySession *session, *previous;
    Nexus_Viewport *probe = NULL;
    Nexus_V1_HudSceneInput hud;
    const Nexus_V1_GridTextureFlags *flags;
    const Nexus_V1_LoaderBases *bases;
    if (!engine || !engine->viewport || !source || !source->scene || !seed ||
        !seed->scene_state_verified ||
        (seed->vram ? seed->vram_size != 0x80000u : (!reallocate || seed->vram_size != 0)) ||
        !seed->level_header ||
        seed->level_header_size < 10u ||
        !source->camera_parent || !source->scene_parent || !source->hud ||
        source->scene->magic_ring || source->scene->floor_textures || !source->scene->candidates ||
        !source->scene->bank || !source->scene->raster ||
        !source->scene->packet || !source->scene->display ||
        !source->scene->display->display_state_verified ||
        !source->scene->display->display || !source->scene->display->vram ||
        !source->scene->display->cram || !source->scene->display->registers ||
        source->scene->display->vram_size != 0x80000U ||
        source->scene->display->cram_size != 4096U ||
        source->scene->display->registers_size < 0x120U ||
        !source->hud->marker_state.display_state_verified ||
        !engine->level_loaded || !engine->current_level_dgn_data ||
        engine->current_level_dgn_size <= 0 ||
        source->scene->dgn != engine->current_level_dgn_data ||
        source->scene->dgn_size != engine->current_level_dgn_size ||
        source->scene->level != &engine->current_level ||
        !source->scene->source_hash_verified ||
        !engine->current_level_structure2_source.canonical_hash_verified ||
        !engine->current_level_structure2_source.materialization_bound ||
        !engine->current_level_structure2_source.loaded_bytes_bound ||
        !engine->current_level_dgn_identity_data ||
        memcmp(engine->current_level_dgn_data, engine->current_level_dgn_identity_data,
               (size_t)engine->current_level_dgn_size)) return 0;
    hud = *source->hud;
    if (!hud.ui && !hud.marker &&
        !nexus_v1_engine_hud_bind_resources(engine, &hud)) return 0;
    if (!hud.ui || !hud.marker || !hud.marker->valid) return 0;
    session = calloc(1, sizeof(*session));
    if (!session) return 0;
    session->palette_index_base = scene_word(seed->level_header + 4);
    session->workspace = nexus_v1_gameplay_workspace_create(seed->capacity);
    session->textures = reallocate
        ? nexus_v1_scene_texture_resources_create_from_source(verified_ram,
            ram_size, seed->scene_state_verified,
            source->dm, source->dm_size, 1)
        : nexus_v1_scene_texture_resources_create(seed->vram,
            seed->vram_size, seed->allocator_head, seed->palette_base);
    if (!session->workspace || !session->textures) goto fail;
    if (verified_ram) {
        Nexus_V1_GridTextureFlags flags;
        Nexus_V1_SceneTextureResources *captured = NULL;
        size_t offset, bytes;
        if (ram_size < 0x9524cu ||
            seed->allocator_head != scene_long(verified_ram + 0x95248) ||
            !nexus_v1_scene_grid_texture_flags(engine->current_level_dgn_data,
                (size_t)engine->current_level_dgn_size, &flags)) goto fail;
        offset = 0x4be44u + (size_t)scene_word(verified_ram + 0x49b0a) * 10u;
        bytes = (size_t)flags.descriptor_count * 10u;
        if (offset > ram_size || bytes > ram_size - offset ||
            !(session->capture_descriptors = malloc(bytes))) goto fail;
        memcpy(session->capture_descriptors, verified_ram + offset, bytes);
        session->capture_descriptor_size = bytes;
        if (reallocate) {
            /* Verify the original bank before replacing its addresses. Future
             * snapshots are checked against these original descriptors. */
            if (seed->vram) {
                captured = nexus_v1_scene_texture_resources_create(seed->vram,
                    seed->vram_size, seed->allocator_head, seed->palette_base);
                if (!captured || !nexus_v1_scene_texture_resources_restore(captured,
                        engine->current_level_dgn_data, (size_t)engine->current_level_dgn_size,
                        1, seed->level_header, seed->level_header_size,
                        session->capture_descriptors, bytes)) {
                    nexus_v1_scene_texture_resources_destroy(captured);
                    goto fail;
                }
                nexus_v1_scene_texture_resources_destroy(captured);
            }
            if (!nexus_v1_scene_texture_resources_load(session->textures,
                    engine->current_level_dgn_data, (size_t)engine->current_level_dgn_size,
                    1, seed->level_header, seed->level_header_size)) goto fail;
        } else {
            if (!nexus_v1_scene_texture_resources_restore(session->textures,
                engine->current_level_dgn_data, (size_t)engine->current_level_dgn_size,
                1, seed->level_header, seed->level_header_size, verified_ram + offset, bytes))
                goto fail;
        }
    } else if (!nexus_v1_scene_texture_resources_load(session->textures,
            engine->current_level_dgn_data, (size_t)engine->current_level_dgn_size,
            1, seed->level_header, seed->level_header_size)) goto fail;
    session->scene = *source->scene;
    session->candidates = *source->scene->candidates;
    if (session->candidates.remap_size) {
        if (!session->candidates.remap ||
            !(session->remap = malloc(session->candidates.remap_size))) goto fail;
        memcpy(session->remap, session->candidates.remap, session->candidates.remap_size);
    }
    session->candidates.remap = session->remap;
    session->bank = *source->scene->bank;
    session->raster = *source->scene->raster;
    if (!nexus_v1_scene_texture_resources_bind(session->textures,
            &session->candidates, &session->bank, &session->raster, &flags, &bases))
        goto fail;
    session->scene.grid_flags = flags->flags;
    session->scene.ground_selector_base = bases->material_base;
    session->scene.candidates = &session->candidates;
    session->scene.bank = &session->bank;
    session->scene.raster = &session->raster;
    session->display = *source->scene->display;
    memcpy(&session->display_surface, session->display.display, sizeof(session->display_surface));
    memcpy(session->display_vram, session->display.vram, sizeof(session->display_vram));
    memcpy(session->display_cram, session->display.cram, sizeof(session->display_cram));
    memcpy(session->display_registers, session->display.registers, sizeof(session->display_registers));
    session->initialize_back_table = seed->initialize_back_table;
    if (session->initialize_back_table && (!verified_ram ||
        !gameplay_back_table_profile(session->display_registers) ||
        !nexus_v1_title_build_back_table(source->dm, source->dm_size,
            session->display_vram, sizeof(session->display_vram)))) goto fail;
    if (hud.initialize_stabg_tiles && (!verified_ram || hud.name_page_base != 0x60000U ||
        !nexus_v1_stabg_nbg2_initialize_tiles(hud.ui, session->display_vram,
            sizeof(session->display_vram)))) goto fail;
    if (hud.initialize_stabg_stat_palette && (!verified_ram ||
        !nexus_v1_stabg_nbg2_initialize_stat_palette(hud.ui, session->display_cram,
            sizeof(session->display_cram)))) goto fail;
    session->display.display = &session->display_surface;
    session->display.vram = session->display_vram;
    session->display.cram = session->display_cram;
    session->display.registers = session->display_registers;
    session->display.registers_size = sizeof(session->display_registers);
    if (hud.display_panels_present && !nexus_v1_hud_scene_bind_capture(&hud, &session->display))
        goto fail;
    if (source->scene->work_ram_high || source->scene->work_ram_size ||
        source->scene->work_ram_scene_verified) {
        if (!nexus_v1_vdp2_scene_registers_from_shadow(source->scene->work_ram_high,
                source->scene->work_ram_size, source->scene->work_ram_scene_verified,
                session->display_registers, sizeof(session->display_registers))) goto fail;
        if (session->scene.live_grid_required) {
            if (!source->scene->work_ram_scene_verified ||
                source->scene->work_ram_size != 0x100000u ||
                !(session->scene_ram = malloc(0x100000u))) goto fail;
            memcpy(session->scene_ram, source->scene->work_ram_high, 0x100000u);
            session->scene.work_ram_high = session->scene_ram;
        } else {
            session->scene.work_ram_high = NULL;
            session->scene.work_ram_size = 0;
            session->scene.work_ram_scene_verified = 0;
        }
    }
    session->scene.display = &session->display;
    session->packet = *source->scene->packet;
    session->scene.packet = &session->packet;
    if (source->scene->shading) {
        session->shading = *source->scene->shading;
        session->scene.shading = &session->shading;
    }
    session->hud = hud;
    session->hud.scene = &session->display;
    if (hud.initialize_face_slots) {
        if (!verified_ram) goto fail;
        const char *hash = nexus_v1_known_file_md5("FACE.BIN");
        Nexus_V1_FaceBinHeader face_header;
        int face_size = 0;
        session->face_source = nexus_v1_read_file(engine, "FACE.BIN", &face_size);
        if (!session->face_source || face_size <= 0 || !hash ||
            !asset_memory_matches_md5(session->face_source, (size_t)face_size, hash) ||
            !nexus_v1_face_bin_parse_header(session->face_source, face_size, &face_header) ||
            face_header.portrait_count != NEXUS_FACE_BIN_PORTRAIT_COUNT) goto fail;
        session->hud.face_source = session->face_source;
        session->hud.face_source_size = face_size;
    }
    if (verified_ram && source->dm) {
        session->hud.name_source_dm = source->dm;
        session->hud.name_source_dm_size = source->dm_size;
        session->hud.name_source_verified = 1;
    }
    session->marker = *hud.marker;
    session->hud.marker = &session->marker;
    session->hud.workspace = NULL;
    session->binding = *source;
    memcpy(session->camera_parent, source->camera_parent, sizeof(session->camera_parent));
    memcpy(session->scene_parent, source->scene_parent, sizeof(session->scene_parent));
    session->binding.camera_parent = session->camera_parent;
    session->binding.scene_parent = session->scene_parent;
    if (source->light) {
        session->light = *source->light;
        session->binding.light = &session->light;
    }
    session->binding.scene = &session->scene;
    session->binding.hud = &session->hud;
    session->binding.workspace = nexus_v1_gameplay_workspace_render(session->workspace);
    session->binding.frame = nexus_v1_gameplay_workspace_frame(session->workspace);
    session->binding.transforms = nexus_v1_gameplay_workspace_nodes(session->workspace,
        &session->binding.transform_capacity);
    /* Render into the new session before replacing a working viewport. */
    probe = calloc(1, sizeof(*probe));
    if (!probe || !nexus_viewport_bind_gameplay_scene(probe, &session->binding))
        goto fail;
    nexus_viewport_render(probe, engine);
    if (!nexus_viewport_source_scene_ready(probe)) goto fail;
    free(probe);
    probe = NULL;
    if (!nexus_viewport_bind_gameplay_scene(engine->viewport, &session->binding)) goto fail;
    previous = engine->gameplay_session;
    engine->gameplay_session = session;
    session_destroy(previous);
    return 1;
fail:
    free(probe);
    session_destroy(session);
    return 0;
}

int nexus_v1_gameplay_session_install(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source, const Nexus_V1_GameplaySessionSeed *seed)
{
    return gameplay_session_install(engine, source, seed, NULL, 0, 0);
}
