#include "nexus_v1_gameplay_capture_source.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_mechanics.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_viewport.h"
#include "nexus_v1_scene_texture_resources.h"
#include "nexus_v1_scene_resources.h"
#include "nexus_v1_scene_vdp1_packet.h"
#include "nexus_v1_vdp1_raster_state.h"
#include "nexus_v1_stabg_nbg2.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    Nexus_V1_GameplayCaptureSource *source;
    uint8_t vram[0x80000];
    uint8_t vdp2[0x80000];
    uint8_t cram[4096];
    const uint8_t *original_cram;
    Nexus_V1_Vdp2SceneInput display;
    const uint8_t *original_vdp2;
    int omit_vram;
} ShadeRebuildFixture;

static int provide_modified_vram(Nexus_V1_Engine *engine, void *context,
    Nexus_V1_GameplayCaptureProfile *profile, Nexus_V1_GameplaySessionSeed *seed,
    const uint8_t **ram, size_t *size)
{
    ShadeRebuildFixture *fixture = context;
    const size_t offset = 0x1814u * 8u;
    if (!nexus_v1_gameplay_capture_source_provide(engine, fixture->source,
            profile, seed, ram, size)) return 0;
    fixture->display = *profile->display;
    fixture->original_vdp2 = fixture->display.vram;
    fixture->original_cram = fixture->display.cram;
    memcpy(fixture->cram, fixture->original_cram, sizeof(fixture->cram));
    for (unsigned slot = 1; slot <= 4; ++slot) for (unsigned entry = 1; entry <= 3; entry += 2)
        memset(fixture->cram + (slot * 16U + entry) * 2U, 0x5a, 2);
    fixture->display.cram = fixture->cram;
    memcpy(fixture->vdp2, fixture->original_vdp2, sizeof(fixture->vdp2));
    memset(fixture->vdp2 + 0x64000U, 0x5a, 791U * 64U);
    memset(fixture->vdp2 + 0x7f000U, 0x5a, 224U * 2U);
    fixture->display.vram = fixture->vdp2;
    profile->display = &fixture->display;
    memcpy(fixture->vram, seed->vram, sizeof(fixture->vram));
    if (!fixture->vram[offset]) return 0;
    memset(fixture->vram + offset, 0, 256);
    memset(fixture->vram, 0xa5, 32);
    seed->vram = fixture->vram;
    if (fixture->omit_vram) {
        seed->vram = NULL;
        seed->vram_size = 0;
    }
    return 1;
}

static int check_rebuilt_shade(Nexus_V1_Engine *engine, const ShadeRebuildFixture *fixture)
{
    const Nexus_V1_SceneVdp1Bank *bank;
    size_t dm_size = 0, offset = 0x1814u * 8u;
    const uint8_t *dm;
    size_t i, corner;
    if (!engine || !engine->viewport || !engine->viewport->source_scene) return 0;
    bank = engine->viewport->source_scene->scene->bank;
    dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!bank || !bank->vram_bus || bank->vram_size != 0x80000u ||
        !dm || dm_size < 0x3a1a0u) return 0;
    if (!engine->viewport->source_scene->scene->display || !fixture->original_vdp2 ||
        memcmp(engine->viewport->source_scene->scene->display->vram + 0x64000u,
            fixture->original_vdp2 + 0x64000u, 791U * 64U) ||
        memcmp(engine->viewport->source_scene->scene->display->vram + 0x7f000u,
            fixture->original_vdp2 + 0x7f000u, 224U * 2U) ||
        fixture->vdp2[0x7f000u] != 0x5aU ||
        fixture->vdp2[0x64000u] != 0x5aU) return 0;
    for (unsigned slot = 1; slot <= 4; ++slot) for (unsigned entry = 1; entry <= 3; entry += 2) {
        size_t pos = (slot * 16U + entry) * 2U;
        if (memcmp(engine->viewport->source_scene->scene->display->cram + pos,
                fixture->original_cram + pos, 2) || fixture->cram[pos] != 0x5a) return 0;
    }
    for (i = 0; i < 32; ++i)
        if (bank->vram_bus[i] || fixture->vram[i] != 0xa5u) return 0;
    for (i = 0; i < 32; ++i) {
        unsigned level = dm[0x3a180u + i];
        unsigned colour = 0x8000u | level | (level << 5) | (level << 10);
        for (corner = 0; corner < 4; ++corner, offset += 2)
            if (bank->vram_bus[offset] != (uint8_t)(colour >> 8) ||
                bank->vram_bus[offset + 1] != (uint8_t)colour ||
                fixture->vram[offset] || fixture->vram[offset + 1]) return 0;
    }
    return 1;
}

static int check_raster(const char *directory, const uint8_t *ram, size_t size,
                        const Nexus_V1_GameplayCaptureProfile *profile)
{
    char path[4096];
    uint8_t *dm;
    FILE *file;
    Nexus_V1_SceneVdp1RasterState raster, unchanged;
    Nexus_V1_SceneVdp1RasterState control_state = {0}, saved_control;
    uint8_t packet[32], expected[32];
    uint8_t *vram;
    const uint16_t coordinates[4] = {0, 0, 320, 224};
    const uint16_t local_coordinates[4] = {0x1fff, 112, 0, 0};
    uint16_t tvmd;
    int n, ok;
    if (!directory || !*directory) return 1;
    n = snprintf(path, sizeof(path), "%s/DM.BIN", directory);
    if (n < 0 || (size_t)n >= sizeof(path) || !(file = fopen(path, "rb"))) return 0;
    dm = malloc(555144u);
    if (!dm) { fclose(file); return 0; }
    ok = fread(dm, 1, 555144u, file) == 555144u && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    tvmd = (uint16_t)((profile->display->registers[0] << 8) | profile->display->registers[1]);
    memset(&raster, 0x5a, sizeof(raster));
    unchanged = raster;
    ok = ok && !nexus_v1_gameplay_raster_from_work_ram(dm, 555144u, ram, size, 0, tvmd, &raster) &&
        !memcmp(&raster, &unchanged, sizeof(raster)) &&
        !nexus_v1_gameplay_raster_from_work_ram(dm, 555144u, ram, size, 1, 0, &raster) &&
        !memcmp(&raster, &unchanged, sizeof(raster)) &&
        nexus_v1_gameplay_raster_from_work_ram(dm, 555144u, ram, size, 1, tvmd, &raster) &&
        raster.local_x == 160 && raster.local_y == 112 && raster.sys_clip_h == 319 &&
        raster.sys_clip_v == 223 && !raster.user_clip_verified;
    memset(packet, 0x5a, sizeof(packet));
    memcpy(expected, packet, sizeof(packet));
    expected[0] = 0x10; expected[1] = 0x08;
    expected[12] = expected[13] = expected[14] = expected[15] = 0;
    expected[20] = 1; expected[21] = 0x40;
    expected[22] = 0; expected[23] = 0xe0;
    ok = ok && nexus_v1_scene_vdp1_control_fields(dm, 555144u, 1,
        NEXUS_V1_VDP1_USER_CLIP, coordinates, packet, sizeof(packet)) &&
        !memcmp(packet, expected, sizeof(packet)) &&
        nexus_v1_vdp1_raster_apply_control(packet, sizeof(packet), &control_state) &&
        control_state.user_clip_verified && control_state.user_clip_x1 == 320 &&
        control_state.user_clip_y1 == 224 &&
        nexus_v1_scene_vdp1_control_fields(dm, 555144u, 1,
            NEXUS_V1_VDP1_LOCAL_COORDINATE, local_coordinates, packet, sizeof(packet)) &&
        nexus_v1_vdp1_raster_apply_control(packet, sizeof(packet), &control_state) &&
        control_state.local_x == -1 && control_state.local_y == 112 &&
        control_state.user_clip_x1 == 320;
    vram = malloc(0x80000u);
    if (!vram) { free(dm); return 0; }
    memcpy(vram, profile->display->vram, 0x80000u);
    memset(vram + 0x60000u, 0x5a, 0x1000u);
    ok = ok && nexus_v1_stabg_nbg2_initialize_names(dm, 555144u, 1, vram, 0x80000u) &&
        !memcmp(vram, profile->display->vram, 0x80000u);
    /* A replaced panel may contain arbitrary names. Other cells must match
     * the retail fill before the page can be reconstructed. */
    memset(vram + 0x60004u, 0x5a, 8u * 4u);
    ok = ok && nexus_v1_stabg_nbg2_rebuild_names(dm, 555144u, 1, 1, vram, 0x80000u) &&
        !memcmp(vram, profile->display->vram, 0x80000u);
    vram[0x60000u] ^= 1u;
    ok = ok && !nexus_v1_stabg_nbg2_rebuild_names(dm, 555144u, 1, 1, vram, 0x80000u) &&
        vram[0x60000u] == (uint8_t)(profile->display->vram[0x60000u] ^ 1u);
    vram[0x60000u] ^= 1u;
    dm[0x3b90c] ^= 0x80u;
    ok = ok && !nexus_v1_stabg_nbg2_initialize_names(dm, 555144u, 1, vram, 0x80000u) &&
        !memcmp(vram, profile->display->vram, 0x80000u);
    dm[0x3b90c] ^= 0x80u;
    free(vram);
    memcpy(packet, expected, sizeof(packet));
    saved_control = control_state;
    packet[0] |= 0x40u;
    ok = ok && !nexus_v1_vdp1_raster_apply_control(packet, sizeof(packet), &control_state) &&
        !memcmp(&saved_control, &control_state, sizeof(control_state));
    memcpy(packet, expected, sizeof(packet));
    dm[0x738fc] ^= 1u;
    ok = ok && !nexus_v1_scene_vdp1_control_fields(dm, 555144u, 1,
        NEXUS_V1_VDP1_USER_CLIP, coordinates, packet, sizeof(packet)) &&
        !memcmp(packet, expected, sizeof(packet));
    free(dm);
    return ok;
}

static int check_raster_update(Nexus_V1_Engine *engine, const uint8_t *ram, size_t size,
    ShadeRebuildFixture *fixture)
{
    uint8_t *changed;
    const Nexus_V1_SceneVdp1RasterState *raster;
    int ok = 0;
    if (!engine || !engine->viewport || !engine->viewport->source_scene ||
        !ram || size != 0x100000u || !(changed = malloc(size))) return 0;
    memcpy(changed, ram, size);
    /* Exercise the FBCR shadow transition on a private copy of the capture. */
    changed[0x972bf] ^= 0x10u;
    if (!nexus_v1_gameplay_session_update_from_work_ram(engine, changed, size, 1)) goto done;
    {
        const Nexus_V1_TitleSceneRenderInput *scene = engine->viewport->source_scene->scene;
        const uint8_t *owned = scene->work_ram_high;
        uint8_t saved_pointer[4], saved_byte;
        if (!scene->live_grid_required || !owned || owned == changed ||
            scene->work_ram_size != size || memcmp(owned, changed, size)) goto done;
        saved_byte = changed[0];
        changed[0] ^= 1u;
        if (owned[0] != saved_byte) goto done;
        changed[0] = saved_byte;
        memcpy(saved_pointer, changed + 0x6457c, sizeof(saved_pointer));
        memset(changed + 0x6457c, 0, sizeof(saved_pointer));
        if (nexus_v1_gameplay_session_update_from_work_ram(engine, changed, size, 1) ||
            memcmp(owned + 0x6457c, saved_pointer, sizeof(saved_pointer))) goto done;
        memcpy(changed + 0x6457c, saved_pointer, sizeof(saved_pointer));
    }
    raster = engine->viewport->source_scene->scene->raster;
    if (!raster->even_odd_verified || raster->even_odd_coord_select != ((changed[0x972bf] >> 4) & 1u))
        goto done;
    nexus_viewport_render(engine->viewport, engine);
    if (!nexus_viewport_source_scene_ready(engine->viewport)) goto done;
    memset(fixture->vdp2 + 0x64000U, 0x5a, 791U * 64U);
    memset(fixture->vdp2 + 0x7f000U, 0x5a, 224U * 2U);
    for (unsigned slot = 1; slot <= 4; ++slot) for (unsigned entry = 1; entry <= 3; entry += 2)
        memset(fixture->cram + (slot * 16U + entry) * 2U, 0x5a, 2);
    if (!nexus_v1_gameplay_session_update_from_capture(engine, changed, size, 1,
            &fixture->display) ||
        memcmp(engine->viewport->source_scene->scene->display->vram + 0x64000U,
            fixture->original_vdp2 + 0x64000U, 791U * 64U) ||
        memcmp(engine->viewport->source_scene->scene->display->vram + 0x7f000U,
            fixture->original_vdp2 + 0x7f000U, 224U * 2U) ||
        fixture->vdp2[0x7f000U] != 0x5aU ||
        fixture->vdp2[0x64040U] != 0x5aU) goto done;
    for (unsigned slot = 1; slot <= 4; ++slot) for (unsigned entry = 1; entry <= 3; entry += 2) {
        size_t pos = (slot * 16U + entry) * 2U;
        if (memcmp(engine->viewport->source_scene->scene->display->cram + pos,
                fixture->original_cram + pos, 2) || fixture->cram[pos] != 0x5a) goto done;
    }
    nexus_viewport_render(engine->viewport, engine);
    if (!nexus_viewport_source_scene_ready(engine->viewport)) goto done;
    changed[0x972bf] |= 8u;
    if (nexus_v1_gameplay_session_update_from_work_ram(engine, changed, size, 1) ||
        !nexus_viewport_source_scene_ready(engine->viewport) ||
        raster->even_odd_coord_select != ((changed[0x972bf] >> 4) & 1u)) goto done;
    ok = 1;
done:
    free(changed);
    return ok;
}

static int check_hud_redraw(Nexus_V1_Engine *engine)
{
    Nexus_V1_Vdp2SceneFrame *before;
    int index, ok = 0;
    if (!engine || !engine->viewport || !engine->viewport->source_scene) return 0;
    /* Use retail rows with all three resources available. */
    for (index = 0; index < engine->champions.champion_count &&
         engine->champions.party_count < NEXUS_MAX_PARTY; ++index) {
        const Nexus_V1_Champion *c = &engine->champions.champions[index];
        if (c->roster_row_available && c->health > 0 && c->stamina > 0 && c->mana > 0 &&
            nexus_v1_champion_recruit(&engine->champions, index) < 0) return 0;
    }
    if (engine->champions.party_count != NEXUS_MAX_PARTY ||
        !nexus_v1_champion_activate_new_game_party(&engine->champions) ||
        !nexus_viewport_hud_changed(engine->viewport, engine)) return 0;
    nexus_viewport_render(engine->viewport, engine);
    if (!nexus_viewport_source_scene_ready(engine->viewport) ||
        nexus_viewport_hud_changed(engine->viewport, engine)) return 0;
    before = malloc(sizeof(*before));
    if (!before) return 0;
    for (int slot = 0; slot < NEXUS_MAX_PARTY; ++slot) {
        Nexus_V1_Champion *champion = &engine->champions.champions[engine->champions.party[slot]];
        for (int bar = 0; bar < 3; ++bar) {
            int *value = bar == 0 ? &champion->health :
                         bar == 1 ? &champion->stamina : &champion->mana;
            int changed_pixels = 0, left = 17 + slot * 64 + bar * 5;
            *before = *engine->viewport->source_scene->frame;
            *value /= 2;
            if (!nexus_viewport_hud_changed(engine->viewport, engine)) goto done;
            nexus_v1_tick(engine);
            if (!nexus_viewport_source_scene_ready(engine->viewport) ||
                nexus_viewport_hud_changed(engine->viewport, engine)) goto done;
            for (size_t y = 0; y < NEXUS_FB_H; ++y) for (size_t x = 0; x < NEXUS_FB_W; ++x) {
                size_t p = y * NEXUS_FB_W + x;
                if (before->rgba[p] == engine->viewport->source_scene->frame->rgba[p]) continue;
                if (x < (size_t)left || x >= (size_t)(left + 4) || y < 18U || y >= 42U)
                    goto done;
                ++changed_pixels;
            }
            if (!changed_pixels) goto done;
        }
    }
    ok = 1;
done:
    free(before);
    return ok;
}

static int check_pose_redraw(Nexus_V1_Engine *engine)
{
    Nexus_V1_Vdp2SceneFrame *before;
    Nexus_V1_GameState saved;
    int ok = 0;
    if (!engine || !engine->viewport || !engine->viewport->source_scene ||
        !engine->game.saturn_live_pose_bound ||
        nexus_viewport_pose_changed(engine->viewport, engine)) return 0;
    before = malloc(sizeof(*before));
    if (!before) return 0;
    *before = *engine->viewport->source_scene->frame;
    saved = engine->game;
    if (!nexus_v1_game_bind_saturn_pose(&engine->game, saved.saturn_live_placement, 16,
            saved.saturn_live_height, (uint16_t)(saved.saturn_live_heading + 0x100U)) ||
        !nexus_viewport_pose_changed(engine->viewport, engine)) goto done;
    nexus_v1_tick(engine);
    ok = nexus_viewport_source_scene_ready(engine->viewport) &&
        !nexus_viewport_pose_changed(engine->viewport, engine) &&
        memcmp(before, engine->viewport->source_scene->frame, sizeof(*before)) != 0;
done:
    engine->game = saved;
    nexus_viewport_render(engine->viewport, engine);
    free(before);
    return ok && nexus_viewport_source_scene_ready(engine->viewport);
}

static int check_unbound_retail_movement(Nexus_V1_Engine *engine)
{
    static const int commands[] = {NEXUS_CMD_FORWARD, NEXUS_CMD_BACKWARD,
        NEXUS_CMD_STRAFE_LEFT, NEXUS_CMD_STRAFE_RIGHT,
        NEXUS_CMD_TURN_LEFT, NEXUS_CMD_TURN_RIGHT};
    Nexus_V1_GameState saved;
    if (!engine || !engine->mechanics || engine->source == NEXUS_SRC_NONE ||
        !engine->game.saturn_live_pose_bound) {
        fputs("Unbound movement test requires a live retail pose\n", stderr);
        return 0;
    }
    saved = engine->game;
    for (int required = 0; required <= 1; ++required) {
        for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
            Nexus_MechanicsState movement = *engine->mechanics;
            movement.input_head = movement.input_tail = movement.input_count = 0;
            movement.move_cooldown_ticks = 0;
            movement.pending_teleport = movement.saturn_quarter_active = 0;
            movement.saturn_quarter_request = 0;
            engine->game.saturn_live_pose_bound = 0;
            engine->game.saturn_live_pose_required = required;
            if (nexus_mechanics_push_command(&movement, commands[i]) != 0) {
                engine->game = saved;
                return 0;
            }
            nexus_mechanics_tick(&movement, engine);
            if (movement.party_x != saved.party_x || movement.party_y != saved.party_y ||
                movement.party_dir != saved.party_dir ||
                engine->game.saturn_live_pose_bound) {
                fprintf(stderr, "Unbound retail command %d required %d changed pose (%d,%d,%d) from (%d,%d,%d)\n",
                    commands[i], required, movement.party_x, movement.party_y, movement.party_dir,
                    saved.party_x, saved.party_y, saved.party_dir);
                engine->game = saved;
                return 0;
            }
        }
    }
    engine->game = saved;
    return 1;
}

int main(void)
{
    const char *directory = getenv("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR");
    Nexus_V1_GameplayCaptureSource *source;
    Nexus_V1_GameplayCaptureProfile profile;
    Nexus_V1_GameplaySessionSeed seed;
    Nexus_V1_Engine *engine;
    ShadeRebuildFixture *fixture = NULL;
    const uint8_t *ram = NULL;
    size_t size = 0;
    int ok = 0;
    if (!directory || !*directory) return 77;
    source = nexus_v1_gameplay_capture_source_open(directory);
    if (!source) {
        fputs("Cold-boot capture source rejected verified inputs\n", stderr);
        return 1;
    }
    engine = calloc(1, sizeof(*engine));
    if (!engine) goto done;
    if (nexus_v1_gameplay_capture_source_provide(engine, source, &profile, &seed, &ram, &size))
        goto done;
    engine->level_loaded = 1;
    engine->game.current_level = NEXUS_V1_FIRST_PLAYABLE_LEVEL;
    engine->game.saturn_live_pose_bound = 1;
    if (!nexus_v1_gameplay_capture_source_provide(engine, source, &profile, &seed, &ram, &size) ||
        !ram || size != 0x100000U || !profile.hud || profile.hud->display_panels_present ||
        !profile.reallocate_texture_bank || !profile.display || !profile.display->display_state_verified ||
        !seed.scene_state_verified || seed.vram_size != 0x80000U ||
        !seed.level_header || seed.level_header_size != 10U) goto done;
    if (!check_raster(getenv("FIRESTAFF_NEXUS_DATA_DIR"), ram, size, &profile)) goto done;
    engine->game.current_level = NEXUS_V1_FIRST_PLAYABLE_LEVEL + 1;
    if (nexus_v1_gameplay_capture_source_provide(engine, source, &profile, &seed, &ram, &size))
        goto done;
    {
        const char *retail = getenv("FIRESTAFF_NEXUS_DATA_DIR");
        if (retail && *retail) {
            Nexus_V1_DungeonStartReceipt receipt;
            Nexus_V1_Engine *live;
            fixture = calloc(1, sizeof(*fixture));
            if (!fixture) goto done;
            fixture->source = source;
            for (fixture->omit_vram = 0; fixture->omit_vram < 2; ++fixture->omit_vram) {
                if (nexus_v1_launcher_init(retail) != 0) goto done;
                live = nexus_v1_launcher_get_engine();
                ok = live && nexus_v1_launcher_set_gameplay_provider(
                        provide_modified_vram, fixture) &&
                    nexus_v1_launcher_start_retail_new_game(&receipt) &&
                    nexus_viewport_source_scene_ready(live->viewport) &&
                    check_rebuilt_shade(live, fixture) &&
                    check_raster_update(live, ram, size, fixture) &&
                    check_pose_redraw(live) &&
                    check_hud_redraw(live) &&
                    check_unbound_retail_movement(live);
                nexus_v1_launcher_shutdown();
                if (!ok) goto done;
            }
        }
    }
    puts("PASS: verified cold-boot gameplay source with empty party panels");
    ok = 1;
done:
    free(fixture);
    free(engine);
    nexus_v1_gameplay_capture_source_close(source);
    return ok ? 0 : 1;
}
