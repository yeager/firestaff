#include "nexus_v1_game.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_scene_resources.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_mechanics.h"
#include "nexus_v1_world.h"
#include "nexus_v1_save.h"
#include "nexus_v1_champions.h"
#include "asset_find_by_hash.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_game_scene.h"
#include "nexus_v1_gameplay_session.h"
#include "nexus_v1_viewport.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_startup_menu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int verify_retail_headings(const uint8_t *dm_bin, size_t dm_bin_size)
{
    static const struct {
        int level;
        uint16_t heading;
        int party_dir;
    } cases[] = {
        {1, 0x8000U, NEXUS_DIR_NORTH},
        {3, 0x4000U, NEXUS_DIR_EAST},
        {8, 0x0000U, NEXUS_DIR_SOUTH},
        {11, 0xc000U, NEXUS_DIR_WEST}
    };
    size_t i;
    {
        Nexus_V1_RetailStartEntry start;
        uint8_t placement[16], untouched[16];
        memset(placement, 0x5a, sizeof(placement));
        memcpy(untouched, placement, sizeof(placement));
        if (nexus_v1_game_retail_new_game_placement(dm_bin, 0, placement) ||
            memcmp(placement, untouched, sizeof(placement)) ||
            !nexus_v1_game_parse_retail_start_entry(dm_bin, dm_bin_size, 1, &start) ||
            !nexus_v1_game_retail_new_game_placement(dm_bin, dm_bin_size, placement) ||
            placement[0] || placement[1] != start.x ||
            placement[2] || placement[3] != start.y ||
            placement[4] || placement[5] != 0xc0 ||
            placement[6] != 0xff || placement[7] != 0xff)
            return 0;
        for (i = 8; i < sizeof(placement); ++i)
            if (placement[i]) return 0;
    }

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        Nexus_V1_RetailStartEntry entry;
        memset(&entry, 0, sizeof(entry));
        entry.party_dir = -1;
        if (!nexus_v1_game_parse_retail_start_entry(
                dm_bin, dm_bin_size, cases[i].level, &entry) ||
            entry.retail_heading != cases[i].heading ||
            entry.party_dir != cases[i].party_dir) {
            fprintf(stderr,
                    "FAIL: DM.BIN level %d heading 0x%04x resolved as 0x%04x / %d\n",
                    cases[i].level, cases[i].heading,
                    entry.retail_heading, entry.party_dir);
            return 0;
        }
    }
    return 1;
}

static int verify_retail_start_scene(const char *level_path,
    const uint8_t *dm_bin, size_t dm_bin_size,
    const Nexus_V1_DungeonStartReceipt *receipt);
static uint8_t saved_test_placement[16];
static uint16_t saved_test_heading;
static int32_t saved_test_turn_speed;

static int verify_retail_launcher_start(const char *directory, const char *level_path,
    const uint8_t *dm_bin, size_t dm_bin_size)
{
    uint8_t expected[16];
    int32_t center[3];
    Nexus_V1_DungeonStartReceipt first, retry;
    int ok;
    if (!nexus_v1_game_retail_new_game_placement(dm_bin, dm_bin_size, expected) ||
        nexus_v1_launcher_init(directory) != 0) return 0;
    {
        Nexus_V1_Engine *engine = nexus_v1_launcher_get_engine();
        size_t size = 0, cached_size = 0;
        const uint8_t *source = nexus_v1_engine_scene_dm(engine, &size);
        if (!source || size != dm_bin_size || memcmp(source, dm_bin, size) ||
            nexus_v1_engine_scene_dm(engine, &cached_size) != source || cached_size != size) {
            nexus_v1_launcher_shutdown();
            return 0;
        }
        if (getenv("FIRESTAFF_NEXUS_TEST_NATIVE_HUD_RESOURCES")) {
            Nexus_V1_HudSceneInput hud = {0}, saved;
            Nexus_UI_Surface *surface = &engine->ui.surfaces[NEXUS_SURFACE_STABG];
            uint64_t hash = surface->source_bytes_fnv1a64;
            hud.character_base = 0x20000;
            if (!nexus_v1_engine_hud_bind_resources(engine, &hud) ||
                hud.ui != &engine->ui ||
                hud.marker != nexus_v1_engine_hud_leader_marker(engine) ||
                !hud.marker->valid || hud.character_base != 0x20000) {
                nexus_v1_launcher_shutdown();
                return 0;
            }
            saved = hud;
            surface->source_bytes_fnv1a64 ^= 1;
            if (nexus_v1_engine_hud_bind_resources(engine, &hud) ||
                memcmp(&hud, &saved, sizeof(hud))) {
                nexus_v1_launcher_shutdown();
                return 0;
            }
            surface->source_bytes_fnv1a64 = hash;
        }
    }
    {
        Nexus_V1_LauncherGameplayCaptureReceipt capture;
        Nexus_V1_GameplayCaptureProfile profile = {0};
        Nexus_V1_GameplaySessionSeed seed = {0};
        Nexus_V1_Engine *engine = nexus_v1_launcher_get_engine();
        if (nexus_v1_launcher_start_retail_new_game_from_capture(
                &profile, &seed, NULL, 0, &capture) || capture.start_ready ||
            capture.scene_installed || capture.viewport_ready || engine->level_loaded) {
            nexus_v1_launcher_shutdown();
            return 0;
        }
    }
    {
        Nexus_V1_ChampionPool *pool = &nexus_v1_launcher_get_engine()->champions;
        if (nexus_v1_champion_recruit(pool, 0) != 0 ||
            nexus_v1_champion_recruit(pool, 1) != 1 ||
            pool->champions[0].alive || pool->champions[1].alive) {
            nexus_v1_launcher_shutdown();
            return 0;
        }
    }
    nexus_v1_launcher_get_engine()->game.tick_count = 27;
    ok = nexus_v1_launcher_start_retail_new_game(&first) &&
         nexus_v1_launcher_get_engine()->champions.champions[0].alive ==
             (nexus_v1_launcher_get_engine()->champions.champions[0].health != 0) &&
         nexus_v1_launcher_get_engine()->champions.champions[1].alive ==
             (nexus_v1_launcher_get_engine()->champions.champions[1].health != 0) &&
         !nexus_v1_launcher_get_engine()->champions.champions[2].alive &&
         nexus_v1_launcher_get_engine()->game.tick_count == 0 &&
         first.status == NEXUS_V1_DUNGEON_START_READY &&
         first.saturn_initial_placement_bound &&
         nexus_v1_launcher_get_engine()->game.saturn_live_pose_bound &&
         nexus_v1_launcher_get_engine()->game.saturn_live_heading == 0x8000 &&
         nexus_v1_launcher_get_engine()->game.needs_redraw &&
         nexus_v1_launcher_get_engine()->viewport &&
         (nexus_v1_launcher_get_engine()->viewport->source_scene ||
          nexus_v1_launcher_get_engine()->viewport->source_scene_status ==
              NEXUS_VIEWPORT_SCENE_SOURCE_REQUIRED) &&
         (nexus_v1_launcher_get_engine()->viewport->source_scene ||
          (nexus_v1_launcher_get_engine()->viewport->last_dgn_render_receipt.attempted &&
           nexus_v1_launcher_get_engine()->viewport->last_dgn_render_receipt.party_x == first.party_x &&
           nexus_v1_launcher_get_engine()->viewport->last_dgn_render_receipt.party_y == first.party_y)) &&
         nexus_v1_grid_center_position(nexus_v1_launcher_get_engine()->current_level_dgn_data,
             (size_t)nexus_v1_launcher_get_engine()->current_level_dgn_size,
             (uint32_t)first.party_x, (uint32_t)first.party_y, 0xe666, center) &&
         nexus_v1_launcher_get_engine()->game.saturn_live_height == center[1] &&
         !memcmp(nexus_v1_launcher_get_engine()->game.saturn_live_placement,
                 expected, sizeof(expected)) &&
         !memcmp(first.saturn_initial_placement, expected, sizeof(expected)) &&
         nexus_v1_launcher_start_retail_new_game(&retry) &&
         retry.saturn_initial_placement_bound &&
         !memcmp(retry.saturn_initial_placement, expected, sizeof(expected)) &&
         verify_retail_start_scene(level_path, dm_bin, dm_bin_size, &first);
    if (ok && getenv("FIRESTAFF_NEXUS_SAVE_TEST_PATH")) {
        Nexus_V1_LauncherResumeReceipt resumed;
        Nexus_V1_Engine *engine = nexus_v1_launcher_get_engine();
        uint8_t changed[16];
        const char *path = getenv("FIRESTAFF_NEXUS_SAVE_TEST_PATH");
        engine->mechanics->saturn_turn_speed = 0x100000;
        engine->mechanics->move_cooldown_ticks = 17;
        engine->mechanics->spell_power = 3;
        engine->mechanics->game_over = 1;
        ok = nexus_v1_saturn_move_scaled_placement(expected, 16, 64, 64,
                dm_bin, dm_bin_size, 0x8000, 0x400, changed, 16) >= 0 &&
            memcmp(changed, expected, 16) != 0 &&
            nexus_v1_game_bind_saturn_pose_from_level(&engine->game,
                engine->current_level_dgn_data, (size_t)engine->current_level_dgn_size,
                changed, 16, 0xe666, 0x8000) &&
            nexus_v1_launcher_resume_from_save_path(path, NULL, &resumed) &&
            resumed.engine && resumed.engine->game.saturn_live_pose_bound &&
            resumed.host_receipt.mode_update.set_title_active &&
            !resumed.host_receipt.mode_update.title_active &&
            resumed.host_receipt.mode_update.set_save_select_active &&
            !resumed.host_receipt.mode_update.save_select_active &&
            resumed.host_receipt.mode_update.set_champion_select_active &&
            !resumed.host_receipt.mode_update.champion_select_active &&
            saved_test_turn_speed > 0x0a0000 &&
            resumed.engine->mechanics->saturn_turn_speed == saved_test_turn_speed &&
            resumed.engine->mechanics->saturn_dash == 1 &&
            resumed.engine->mechanics->saturn_quarter_active &&
            resumed.engine->mechanics->saturn_quarter_remaining == -0x0d35 &&
            resumed.engine->mechanics->saturn_quarter_rate == -0x200 &&
            resumed.engine->mechanics->move_cooldown_ticks == 0 &&
            resumed.engine->mechanics->spell_power == -1 &&
            !resumed.engine->mechanics->game_over &&
            !memcmp(resumed.engine->game.saturn_live_placement, saved_test_placement, 16) &&
            resumed.engine->game.saturn_live_heading == saved_test_heading &&
            memcmp(saved_test_placement, expected, 16) != 0 && saved_test_heading != 0x8000;
        if (ok) {
            Nexus_V1_SaturnTurnMotion expected_turn = {{saved_test_heading, 0}, saved_test_turn_speed};
            Nexus_V1_SaturnTurnMotion resumed_turn = {{saved_test_heading, 0},
                resumed.engine->mechanics->saturn_turn_speed};
            ok = nexus_v1_saturn_turn_input(&expected_turn, 1, 0x3000, 1, 1) == 1 &&
                 nexus_v1_saturn_turn_input(&resumed_turn, 1, 0x3000, 1, 1) == 1 &&
                 expected_turn.turn.angle == resumed_turn.turn.angle &&
                 expected_turn.speed_accumulator == resumed_turn.speed_accumulator;
        }
        if (ok) {
            char legacy_path[1024];
            int n = snprintf(legacy_path, sizeof(legacy_path), "%s.legacy", path);
            Nexus_V1_World *legacy = calloc(1, sizeof(*legacy));
            FILE *existing = n > 0 && (size_t)n < sizeof(legacy_path) ?
                fopen(legacy_path, "rb") : NULL;
            if (existing) fclose(existing);
            ok = legacy && n > 0 && (size_t)n < sizeof(legacy_path) && !existing;
            if (ok) {
                nexus_v1_world_init(legacy);
                nexus_v1_party_place(legacy, engine->game.current_level,
                    engine->game.party_x, engine->game.party_y, engine->game.party_dir);
                ok = nexus_v1_save_full_to_path(legacy_path, engine->game.current_level,
                    engine->game.party_x, engine->game.party_y, engine->game.party_dir,
                    0, 0, &engine->champions, legacy) == NEXUS_SAVE_OK;
                if (ok) {
                    ok = !nexus_v1_launcher_resume_from_save_path(legacy_path, NULL, &resumed) &&
                        engine->game.saturn_live_pose_bound &&
                        !memcmp(engine->game.saturn_live_placement, saved_test_placement, 16);
                    remove(legacy_path);
                }
                if (ok) {
                    int x, y, found = 0;
                    uint8_t wall[16];
                    for (y = 0; y < 64 && !found; ++y)
                        for (x = 0; x < 64; ++x)
                            if (!nexus_v1_level_move_allowed(&engine->current_level, x, y, x, y)) {
                                found = 1;
                                break;
                            }
                    if (found) --y;
                    memcpy(wall, expected, 16);
                    wall[0] = 0; wall[1] = (uint8_t)x;
                    wall[2] = 0; wall[3] = (uint8_t)y;
                    nexus_v1_party_place(legacy, engine->game.current_level, x, y,
                        engine->game.party_dir);
                    ok = found && nexus_v1_world_bind_saturn_pose(legacy, wall, 16,
                        engine->game.saturn_live_height, engine->game.saturn_live_heading) &&
                        nexus_v1_save_full_to_path(legacy_path, engine->game.current_level,
                            x, y, engine->game.party_dir, 0, 0, &engine->champions,
                            legacy) == NEXUS_SAVE_OK;
                    if (ok) {
                        ok = !nexus_v1_launcher_resume_from_save_path(legacy_path, NULL, &resumed) &&
                            engine->game.saturn_live_pose_bound &&
                            !memcmp(engine->game.saturn_live_placement, saved_test_placement, 16);
                        remove(legacy_path);
                    }
                }
            }
            free(legacy);
        }
    }
    nexus_v1_launcher_shutdown();
    return ok;
}

static uint8_t *read_file(const char *path, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    long file_size;
    uint8_t *bytes;

    if (!file || fseek(file, 0, SEEK_END) != 0 ||
        (file_size = ftell(file)) <= 0 || fseek(file, 0, SEEK_SET) != 0) {
        if (file) fclose(file);
        return NULL;
    }
    bytes = (uint8_t *)malloc((size_t)file_size);
    if (!bytes || fread(bytes, 1U, (size_t)file_size, file) !=
                      (size_t)file_size) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)file_size;
    return bytes;
}

static int verify_retail_start_scene(const char *level_path,
    const uint8_t *dm_bin, size_t dm_bin_size,
    const Nexus_V1_DungeonStartReceipt *receipt)
{
    static Nexus_V1_TitleSceneTransform actual[128], expected[128];
    static int save_test_done;
    static const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const uint16_t angles[3] = {0, 0x8000, 0};
    Nexus_V1_SceneCamera previous = {0}, a, b;
    Nexus_V1_SceneWindow wa, wb;
    Nexus_V1_GameState game = {0};
    size_t size = 0, na = 0, nb = 0;
    uint8_t *level = read_file(level_path, &size);
    int32_t center[3], position[3];
    int ok = 0;
    if (!level || !asset_memory_matches_md5(level, size,
            "751e1442bf7dccbd41bf146b5be144ab")) goto done;
    game.current_level = receipt->level;
    game.party_x = receipt->party_x;
    game.party_y = receipt->party_y;
    game.party_dir = receipt->party_dir;
    game.dungeon_start = *receipt;
    if (!nexus_v1_grid_center_position(level, size, game.party_x, game.party_y, 0xe666, center) ||
        !nexus_v1_saturn_placement_position(receipt->saturn_initial_placement, 16, center[1], position) ||
        !nexus_v1_scene_live_transforms(level, size, 5, &previous, position, angles,
            0, 0, dm_bin, dm_bin_size, parent, parent, &b, &wb, expected, 128, &nb) ||
        !nexus_v1_game_scene_transforms(&game, 1, level, size, 5, 0, angles,
            &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
            &a, &wa, actual, 128, &na) ||
        na != nb || memcmp(&a, &b, sizeof(a)) || memcmp(&wa, &wb, sizeof(wa)) ||
        memcmp(actual, expected, na * sizeof(*actual))) goto done;
    {
        const char *path = getenv("FIRESTAFF_NEXUS_NEW_GAME_PLACEMENT_WRAM");
        if (path && *path) {
            Nexus_V1_SceneCamera captured;
            size_t ram_size = 0;
            uint8_t *ram = read_file(path, &ram_size);
            int matches = ram && asset_memory_matches_md5(ram, ram_size,
                "7f9d5e2ac4cda5e8c0f6b053da5840e8") &&
                ram_size >= 0x970a0 &&
                nexus_v1_scene_camera_decode(ram + 0x9707c, ram_size - 0x9707c, &captured) &&
                a.order == captured.order;
            unsigned i;
            if (matches) for (i = 0; i < 3; ++i) {
                if (a.first_translation[i] != captured.first_translation[i] ||
                    a.origin_translation[i] != captured.origin_translation[i] ||
                    a.angles[i] != captured.angles[i]) matches = 0;
            }
            free(ram);
            if (!matches) goto done;
        }
    }
    {
        Nexus_V1_GameState moved = game;
        uint16_t turned[3] = {angles[0], 0, angles[2]};
        /* Bind the authentic New Game placement through the live pose route. */
        if (!nexus_v1_game_bind_saturn_pose_from_level(&moved, level, size,
                receipt->saturn_initial_placement, 16, 0xe666, angles[1]) ||
            moved.saturn_live_height != center[1] ||
            !nexus_v1_game_scene_transforms(&moved, 1, level, size, 5, 0,
                angles, &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
                &b, &wb, actual, 128, &nb) || nb != na ||
            memcmp(&a, &b, sizeof(a)) || memcmp(&wa, &wb, sizeof(wa)) ||
            memcmp(actual, expected, na * sizeof(*actual))) goto done;
        {
            unsigned i;
            /* The live pose and native saves share the same heading quadrant. */
            for (i = 0; i < 64; ++i) {
                uint16_t heading = (uint16_t)(i * 1024U + 0x2000U);
                int dir = (int)(((uint16_t)(0x8000U - heading + 0x2000U)) >> 14);
                Nexus_V1_GameState candidate = moved, before;
                nexus_v1_game_sync_pose(&candidate, candidate.current_level,
                    candidate.party_x, candidate.party_y, dir);
                if (!nexus_v1_game_bind_saturn_pose(&candidate, receipt->saturn_initial_placement,
                        16, center[1], heading)) goto done;
                nexus_v1_game_sync_pose(&candidate, candidate.current_level,
                    candidate.party_x, candidate.party_y, (dir + 1) & 3);
                before = candidate;
                if (nexus_v1_game_bind_saturn_pose(&candidate, receipt->saturn_initial_placement,
                        16, center[1], heading) || memcmp(&candidate, &before, sizeof(candidate)))
                    goto done;
            }
        }
        {
            static Nexus_V1_Level source_level;
            const uint16_t retained[5] = {0xffff, 0xffff, 0xffff, 0xffff, 0xffff};
            unsigned direction;
            int clear = 0, retries = 0;
            {
                Nexus_V1_World *saved = calloc(1, sizeof(*saved));
                Nexus_V1_World *restored = calloc(1, sizeof(*restored));
                uint8_t *bytes = NULL;
                size_t length = 0;
                int ok = saved && restored;
                if (ok) {
                    nexus_v1_world_init(saved);
                    nexus_v1_party_place(saved, moved.current_level, moved.party_x,
                        moved.party_y, moved.party_dir);
                    ok = nexus_v1_world_bind_game_saturn_pose(saved, &moved);
                    saved->saturn_turn_speed = 0x0a6000;
                    saved->saturn_dash = 1;
                    saved->saturn_quarter_remaining = -0x0d35;
                }
                if (ok) {
                    /* Corrupt only the offsets of the authentic placement.
                     * The upper endpoint changes cells, as does the value
                     * immediately below the inclusive lower endpoint. */
                    static const uint32_t offsets[] = {
                        0x00280000U, 0xffd7ffffU, 0x0027ffffU, 0xffd80000U
                    };
                    unsigned axis, i;
                    for (axis = 0; axis < 2 && ok; ++axis) {
                        for (i = 0; i < 4 && ok; ++i) {
                            Nexus_V1_GameState candidate = moved, before = moved;
                            uint8_t placement[16];
                            uint32_t value = offsets[i];
                            unsigned pos = 8 + axis * 4;
                            memcpy(placement, moved.saturn_live_placement, 16);
                            placement[pos] = (uint8_t)(value >> 24);
                            placement[pos + 1] = (uint8_t)(value >> 16);
                            placement[pos + 2] = (uint8_t)(value >> 8);
                            placement[pos + 3] = (uint8_t)value;
                            if (i < 2) {
                                ok = !nexus_v1_game_bind_saturn_pose(&candidate,
                                    placement, 16, moved.saturn_live_height,
                                    moved.saturn_live_heading) &&
                                    !memcmp(&candidate, &before, sizeof(candidate)) &&
                                    !nexus_v1_world_bind_saturn_pose(saved, placement,
                                        16, moved.saturn_live_height, moved.saturn_live_heading) &&
                                    !memcmp(saved->saturn_placement, moved.saturn_live_placement, 16) &&
                                    saved->saturn_turn_speed == 0x0a6000;
                            } else {
                                ok = nexus_v1_game_bind_saturn_pose(&candidate, placement,
                                    16, moved.saturn_live_height, moved.saturn_live_heading) &&
                                    nexus_v1_world_bind_saturn_pose(saved, placement,
                                        16, moved.saturn_live_height, moved.saturn_live_heading);
                                ok = ok && nexus_v1_world_bind_game_saturn_pose(saved, &moved);
                                saved->saturn_turn_speed = 0x0a6000;
                            }
                        }
                    }
                    ok = ok && nexus_v1_world_bind_game_saturn_pose(saved, &moved);
                    saved->saturn_turn_speed = 0x0a6000;
                    saved->saturn_dash = 1;
                    saved->saturn_quarter_remaining = -0x0d35;
                }
                if (ok && !save_test_done && getenv("FIRESTAFF_NEXUS_SAVE_TEST_PATH")) {
                    const char *path = getenv("FIRESTAFF_NEXUS_SAVE_TEST_PATH");
                    Nexus_V1_GameState save_game = moved;
                    uint8_t placement[16];
                    Nexus_V1_ChampionPool *pool = malloc(sizeof(*pool));
                    Nexus_V1_ChampionPool *loaded_pool = malloc(sizeof(*loaded_pool));
                    Nexus_V1_Engine *session = calloc(1, sizeof(*session));
                    Nexus_MechanicsState mechanics;
                    Nexus_V1_SaveHeader header;
                    const char *roster_path = getenv("NEXUS_V1_RLOWFIX");
                    size_t roster_size = 0;
                    uint8_t *roster = roster_path ? read_file(roster_path, &roster_size) : NULL;
                    FILE *existing = fopen(path, "rb");
                    if (existing) { fclose(existing); ok = 0; }
                    if (!pool || !loaded_pool || !roster || !session) ok = 0;
                    if (ok) {
                        memset(pool, 0, sizeof(*pool));
                        memset(loaded_pool, 0, sizeof(*loaded_pool));
                        nexus_v1_world_init(restored);
                        ok = nexus_v1_saturn_move_scaled_placement(moved.saturn_live_placement,
                            16, 64, 64, dm_bin, dm_bin_size, 0x8000, 0x400,
                            placement, 16) >= 0 &&
                            nexus_v1_game_bind_saturn_pose_from_level(&save_game, level, size,
                                placement, 16, 0xe666, 0x8389) &&
                            nexus_v1_champions_init_from_rlowfix(pool, roster, roster_size);
                        if (ok) {
                            session->source = NEXUS_SRC_EXTRACTED;
                            session->level_loaded = 1;
                            session->game = save_game;
                            session->champions = *pool;
                            nexus_mechanics_init(&mechanics, save_game.party_x,
                                save_game.party_y, save_game.party_dir);
                            mechanics.map_index = save_game.current_level;
                            {
                                Nexus_V1_SaturnTurnMotion turn = {{save_game.saturn_live_heading, 0}, 0x0a0000};
                                ok = nexus_v1_saturn_turn_input(&turn, 1, 0x3000, 1, 1) == 1 &&
                                     nexus_v1_saturn_turn_input(&turn, 1, 0x3000, 1, 1) == 1;
                                mechanics.saturn_turn_speed = turn.speed_accumulator;
                            }
                            session->mechanics = &mechanics;
                            mechanics.saturn_dash = 1;
                            mechanics.saturn_quarter_active = 1;
                            mechanics.saturn_quarter_remaining = -0x0d35;
                            mechanics.saturn_quarter_rate = -0x200;
                            mechanics.pending_teleport = 1;
                            ok = ok && nexus_v1_save_movement_session_to_path(path, session) == NEXUS_SAVE_ERR_WRITE;
                            mechanics.pending_teleport = 0;
                        }
                        ok = ok && nexus_v1_save_movement_session_to_path(path, session) == NEXUS_SAVE_OK &&
                            nexus_v1_load_full_from_path(path, &header, loaded_pool, restored,
                                NULL, 0) == NEXUS_SAVE_OK && restored->saturn_pose_bound &&
                            restored->saturn_height == save_game.saturn_live_height &&
                            restored->saturn_heading == save_game.saturn_live_heading &&
                            !memcmp(restored->saturn_placement, save_game.saturn_live_placement, 16);
                        if (ok) {
                            memcpy(saved_test_placement, save_game.saturn_live_placement, 16);
                            saved_test_heading = save_game.saturn_live_heading;
                            saved_test_turn_speed = mechanics.saturn_turn_speed;
                        }
                    }
                    free(roster);
                    free(session);
                    free(loaded_pool);
                    free(pool);
                    if (ok) save_test_done = 1;
                }
                if (ok) {
                    length = nexus_v1_world_serialize_size(saved);
                    bytes = malloc(length);
                    ok = bytes && nexus_v1_world_serialize(saved, bytes, length) == length &&
                        nexus_v1_world_deserialize(restored, bytes, length) == 0 &&
                        restored->saturn_pose_bound &&
                        restored->saturn_height == moved.saturn_live_height &&
                        restored->saturn_heading == moved.saturn_live_heading &&
                        restored->saturn_turn_speed == saved->saturn_turn_speed &&
                        restored->saturn_dash == 1 && restored->saturn_quarter_remaining == -0x0d35 &&
                        !memcmp(restored->saturn_placement, moved.saturn_live_placement, 16) &&
                        nexus_v1_world_hash(saved) == nexus_v1_world_hash(restored) &&
                        nexus_v1_world_deserialize(restored, bytes, length - 1) != 0;
                }
                if (ok) {
                    /* Version 2 ends before the optional pose record. */
                    bytes[4] = 2;
                    ok = nexus_v1_world_deserialize(restored, bytes, length - 36) == 0 &&
                        !restored->saturn_pose_bound;
                }
                if (ok) {
                    bytes[4] = 3;
                    ok = nexus_v1_world_deserialize(restored, bytes, length - 8) == 0 &&
                        restored->saturn_pose_bound && restored->saturn_turn_speed == 0;
                    bytes[length - 36] = 2;
                    ok = ok && nexus_v1_world_deserialize(restored, bytes, length - 8) != 0;
                }
                if (ok) {
                    bytes[4] = 4;
                    bytes[length - 36] = 1;
                    bytes[length - 8] = 1;
                    ok = nexus_v1_world_deserialize(restored, bytes, length) != 0;
                    bytes[length - 8] = 0xff;
                    ok = ok && nexus_v1_world_deserialize(restored, bytes, length) != 0;
                    bytes[length - 8] = 0;
                    bytes[length - 36] = 0;
                    ok = ok && nexus_v1_world_deserialize(restored, bytes, length) != 0;
                }
                if (ok) {
                    bytes[4] = 5;
                    bytes[length - 36] = 1;
                    bytes[length - 8] = 0;
                    bytes[length - 4] = 2;
                    ok = nexus_v1_world_deserialize(restored, bytes, length) != 0;
                }
                if (ok) {
                    nexus_v1_party_place(saved, moved.current_level, moved.party_x,
                        moved.party_y, (moved.party_dir + 1) & 3);
                    ok = !saved->saturn_pose_bound &&
                        !nexus_v1_world_bind_game_saturn_pose(saved, &moved);
                }
                free(bytes);
                free(restored);
                free(saved);
                if (!ok) goto done;
            }
            if (nexus_v1_level_load(&source_level, level, (int)size, 1)) goto done;
            for (direction = 0; direction < 64; ++direction) {
                Nexus_V1_GameState walk = moved, before = moved;
                Nexus_V1_SaturnLevelProbes probes;
                uint8_t expected_pose[16];
                uint32_t response = 0xffffffffU;
                uint16_t angle = (uint16_t)(direction * 1024U);
                int expected_status, status;
                if (!nexus_v1_level_saturn_collision_probes(&source_level,
                        moved.saturn_live_placement, 16, dm_bin, dm_bin_size,
                        angle, 0x400, 0x9000, &probes) ||
                    nexus_v1_saturn_move_scaled_placement(moved.saturn_live_placement,
                        16, 64, 64, dm_bin, dm_bin_size, angle, 0x400,
                        expected_pose, 16) < 0) goto done;
                expected_status = nexus_v1_saturn_collision_probe_mask(probes.hits, 5) ? 0 : 1;
                status = nexus_v1_game_advance_saturn_pose(&walk, &source_level,
                    level, size, dm_bin, dm_bin_size, angle, 0x400, 0x400, 1,
                    0x9000, 0xe666, retained, 0xffff, &response);
                if (status != expected_status ||
                    (status == 0 && memcmp(&walk, &before, sizeof(walk))) ||
                    (status == 1 && (!walk.saturn_live_pose_bound ||
                     memcmp(walk.saturn_live_placement, expected_pose, 16)))) goto done;
                if (direction == 0) {
                    ++retries;
                    /* Use the verified Ymir response and actor header to test
                     * retry composition with this retail level's placement. */
                    const uint32_t captured_response = 0x3a;
                    static const uint8_t header[20] = {
                        2,0,0,0,2,0,0,0,0,0,0xfd,0xc0,0,0,0,0x24,
                        0x31,0xe3,0,0
                    };
                    Nexus_V1_SaturnCollisionRetryCall call;
                    Nexus_V1_GameState retry = moved, direct = moved;
                    uint8_t actor[56] = {0};
                    uint32_t actual = 0, expected = 0;
                    int a, b;
                    memcpy(actor, header, sizeof(header));
                    memcpy(actor + 40, moved.saturn_live_placement, 16);
                    if (!nexus_v1_saturn_collision_retry_call(captured_response, actor,
                            sizeof(actor), 0x400, &call)) goto done;
                    a = nexus_v1_game_retry_saturn_pose(&retry, &source_level,
                        level, size, dm_bin, dm_bin_size, captured_response, actor,
                        sizeof(actor), 0x400, 0xe666, retained, 0xffff, &actual);
                    b = nexus_v1_game_advance_saturn_pose(&direct, &source_level,
                        level, size, dm_bin, dm_bin_size, call.angle, call.scale,
                        call.scale, 1, call.probe_scale, 0xe666, retained, 0xffff,
                        &expected);
                    if (a != b || actual != expected ||
                        memcmp(&retry, &direct, sizeof(retry))) goto done;
                    actor[40] ^= 1;
                    before = retry;
                    if (nexus_v1_game_retry_saturn_pose(&retry, &source_level,
                            level, size, dm_bin, dm_bin_size, captured_response, actor,
                            sizeof(actor), 0x400, 0xe666, retained, 0xffff,
                            &actual) != -1 || memcmp(&retry, &before, sizeof(retry)))
                        goto done;
                }
                clear += status == 1;
                before = walk;
                response = 0xffffffffU;
                if (nexus_v1_game_advance_saturn_pose(&walk, &source_level,
                        level, size, dm_bin, 0, angle, 0x400, 0x400, 1, 0x9000,
                        0xe666, retained, 0xffff, &response) != -1 ||
                    memcmp(&walk, &before, sizeof(walk)) || response != 0xffffffffU) goto done;
            }
            if (!clear || !retries) {
                fprintf(stderr, "Nexus start probes: %d clear, %d retries\n", clear, retries);
                goto done;
            }
            {
                Nexus_V1_GameState walk = moved;
                uint8_t expected_pose[16];
                unsigned tick;
                memcpy(expected_pose, walk.saturn_live_placement, 16);
                for (tick = 0; tick < 30; ++tick) {
                    Nexus_V1_SaturnTravelStep travel;
                    uint32_t response;
                    if (nexus_v1_saturn_travel_placement(expected_pose, 16,
                            64, 64, dm_bin, dm_bin_size, angles[1], 0x400, 0x400,
                            1, expected_pose, 16, &travel) < 0 ||
                        nexus_v1_game_advance_saturn_pose(&walk, &source_level, level,
                            size, dm_bin, dm_bin_size, angles[1], 0x400, 0x400, 1,
                            0x9000, 0xe666, retained, 0xffff, &response) != 1 ||
                        memcmp(walk.saturn_live_placement, expected_pose, 16)) goto done;
                }
            }
            {
                Nexus_V1_Engine *runtime = calloc(1, sizeof(*runtime));
                Nexus_MechanicsState mechanics;
                uint8_t expected_pose[16];
                unsigned tick;
                int valid = runtime != NULL;
                char *separator;
                if (!runtime) goto done;
                runtime->source = NEXUS_SRC_EXTRACTED;
                if (strlen(level_path) >= sizeof(runtime->data_dir)) {
                    free(runtime);
                    goto done;
                }
                strcpy(runtime->data_dir, level_path);
                separator = strrchr(runtime->data_dir, '/');
                if (!separator) { free(runtime); goto done; }
                *separator = '\0';
                runtime->level_loaded = 1;
                runtime->current_level = source_level;
                runtime->current_level_dgn_data = level;
                runtime->current_level_dgn_size = (int)size;
                runtime->game = moved;
                nexus_mechanics_init(&mechanics, moved.party_x, moved.party_y, moved.party_dir);
                mechanics.map_index = 1;
                memcpy(expected_pose, moved.saturn_live_placement, 16);
                for (tick = 0; tick < 30 && valid; ++tick) {
                    Nexus_V1_SaturnTravelStep travel;
                    valid = nexus_v1_saturn_travel_placement(expected_pose, 16, 64, 64,
                        dm_bin, dm_bin_size, angles[1], 0x400, 0x400, 1,
                        expected_pose, 16, &travel) >= 0 &&
                        nexus_mechanics_push_command(&mechanics, NEXUS_CMD_FORWARD) == 0 &&
                        nexus_mechanics_tick(&mechanics, runtime) &&
                        runtime->saturn_motion_dm_checked && runtime->saturn_motion_dm &&
                        runtime->saturn_motion_dm_size == (int)dm_bin_size &&
                        runtime->game.saturn_live_pose_bound &&
                        !memcmp(runtime->game.saturn_live_placement, expected_pose, 16) &&
                        mechanics.party_x == runtime->game.party_x &&
                        mechanics.party_y == runtime->game.party_y;
                }
                if (valid) {
                    Nexus_V1_SaturnTurnMotion turn = {{0x8000, 0}, 0x0a0000};
                    for (tick = 0; tick < 8 && valid; ++tick) {
                        valid = nexus_v1_saturn_turn_input(&turn, 0, 0x3000, 1, 1) == 1 &&
                            nexus_mechanics_push_command(&mechanics, NEXUS_CMD_TURN_LEFT) == 0 &&
                            nexus_mechanics_tick(&mechanics, runtime) &&
                            runtime->game.saturn_live_pose_bound &&
                            runtime->game.saturn_live_heading == turn.turn.angle &&
                            mechanics.saturn_turn_speed == turn.speed_accumulator;
                    }
                    valid = valid && runtime->game.saturn_live_heading == 0x8389 &&
                        !nexus_mechanics_tick(&mechanics, runtime) &&
                        mechanics.saturn_turn_speed == 0x0a0000;
                    turn.speed_accumulator = 0x0a0000;
                    for (tick = 0; tick < 100 && valid; ++tick) {
                        int direction;
                        valid = nexus_v1_saturn_turn_input(&turn, 1, 0x3000, 1, 1) == 1 &&
                            nexus_mechanics_push_command(&mechanics, NEXUS_CMD_TURN_RIGHT) == 0 &&
                            nexus_mechanics_tick(&mechanics, runtime) &&
                            runtime->game.saturn_live_heading == turn.turn.angle &&
                            runtime->game.saturn_live_pose_bound;
                        direction = ((uint16_t)(0x8000U - turn.turn.angle + 0x2000U)) >> 14;
                        valid = valid && mechanics.party_dir == direction &&
                            runtime->game.party_dir == direction;
                    }
                    if (valid) {
                        /* Compare every host travel command at the live,
                         * fractional heading with the source movement owner.
                         * Start each command from the same authenticated pose.
                         * Special squares need their own event owner. */
                        static const struct {
                            int command;
                            unsigned angle_offset;
                        } moves[] = {
                            {NEXUS_CMD_FORWARD, 0},
                            {NEXUS_CMD_BACKWARD, 0x8000},
                            {NEXUS_CMD_STRAFE_LEFT, 0x4000},
                            {NEXUS_CMD_STRAFE_RIGHT, 0xc000}
                        };
                        const Nexus_V1_GameState origin = runtime->game;
                        const Nexus_MechanicsState origin_mechanics = mechanics;
                        size_t i;
                        valid = (origin.saturn_live_heading & 0x3fffU) != 0;
                        for (i = 0; i < sizeof(moves) / sizeof(moves[0]) && valid; ++i) {
                            Nexus_V1_GameState expected = origin;
                            uint32_t response = 0;
                            int status;
                            Nexus_SaturnTravelStatus expected_status;
                            int angle = (origin.saturn_live_heading +
                                         moves[i].angle_offset) & 0xffff;
                            status = nexus_v1_game_advance_saturn_pose(&expected,
                                &source_level, level, size, dm_bin, dm_bin_size,
                                (uint16_t)angle, 0x400, 0x400, 1, 0x9000,
                                0xe666, retained, 0xffff, &response);
                            if (status < 0) { valid = 0; break; }
                            expected_status = status ? NEXUS_SATURN_TRAVEL_MOVED :
                                NEXUS_SATURN_TRAVEL_COLLISION;
                            if (status && (expected.party_x != origin.party_x ||
                                expected.party_y != origin.party_y) &&
                                nexus_v1_level_get_square(&source_level,
                                    expected.party_x, expected.party_y) != NEXUS_SQUARE_FLOOR)
                                expected_status = NEXUS_SATURN_TRAVEL_EVENT_BLOCKED;
                            if (expected_status != NEXUS_SATURN_TRAVEL_MOVED)
                                expected = origin;
                            runtime->game = origin;
                            mechanics = origin_mechanics;
                            valid = nexus_mechanics_push_command(&mechanics, moves[i].command) == 0;
                            if (valid) {
                                (void)nexus_mechanics_tick(&mechanics, runtime);
                                valid = mechanics.saturn_travel_status == expected_status &&
                                    !memcmp(runtime->game.saturn_live_placement,
                                                expected.saturn_live_placement, 16) &&
                                    runtime->game.saturn_live_heading == origin.saturn_live_heading &&
                                    runtime->game.saturn_live_height == expected.saturn_live_height &&
                                    mechanics.party_x == expected.party_x &&
                                    mechanics.party_y == expected.party_y &&
                                    mechanics.party_dir == origin.party_dir;
                            }
                        }
                        runtime->game = origin;
                        mechanics = origin_mechanics;
                    }
                    if (valid) {
                        /* Find a real collision-free cell crossing, then
                         * substitute only the projected square type to test
                         * the event guard. The source collision bytes remain
                         * the authenticated retail level. */
                        Nexus_V1_GameState origin = runtime->game;
                        Nexus_MechanicsState saved = mechanics;
                        unsigned dir;
                        int found = 0;
                        for (dir = 0; dir < 4 && !found; ++dir) {
                            Nexus_V1_GameState walk = origin;
                            unsigned n;
                            uint16_t angle = (uint16_t)(origin.saturn_live_heading +
                                                        dir * 0x4000U);
                            for (n = 0; n < 128; ++n) {
                                Nexus_V1_GameState next = walk;
                                uint32_t response;
                                int status = nexus_v1_game_advance_saturn_pose(&next,
                                    &source_level, level, size, dm_bin, dm_bin_size,
                                    angle, 0x400, 0x400, 1, 0x9000, 0xe666,
                                    retained, 0xffff, &response);
                                if (status != 1) break;
                                if (next.party_x != walk.party_x ||
                                    next.party_y != walk.party_y) {
                                    uint8_t *square = &runtime->current_level.squares
                                        [next.party_y][next.party_x];
                                    uint8_t original = *square;
                                    int commands[] = {NEXUS_CMD_FORWARD,
                                        NEXUS_CMD_STRAFE_LEFT, NEXUS_CMD_BACKWARD,
                                        NEXUS_CMD_STRAFE_RIGHT};
                                    *square = NEXUS_SQUARE_STAIRS_UP;
                                    runtime->game = walk;
                                    nexus_mechanics_init(&mechanics, walk.party_x,
                                        walk.party_y, walk.party_dir);
                                    mechanics.map_index = 1;
                                    valid = nexus_mechanics_push_command(&mechanics,
                                        commands[dir]) == 0;
                                    if (valid) {
                                        (void)nexus_mechanics_tick(&mechanics, runtime);
                                        valid = mechanics.saturn_travel_status ==
                                            NEXUS_SATURN_TRAVEL_EVENT_BLOCKED &&
                                            mechanics.saturn_travel_x == next.party_x &&
                                            mechanics.saturn_travel_y == next.party_y &&
                                            mechanics.saturn_travel_square == NEXUS_SQUARE_STAIRS_UP &&
                                            !memcmp(runtime->game.saturn_live_placement,
                                                walk.saturn_live_placement, 16);
                                    }
                                    *square = original;
                                    found = 1;
                                    break;
                                }
                                walk = next;
                            }
                        }
                        valid = valid && found;
                        runtime->game = origin;
                        mechanics = saved;
                    }
                    if (valid) {
                        int dir = (mechanics.party_dir + 1) & 3;
                        static const int commands[] = {NEXUS_CMD_TURN_LEFT,
                            NEXUS_CMD_TURN_RIGHT, NEXUS_CMD_FORWARD,
                            NEXUS_CMD_BACKWARD, NEXUS_CMD_STRAFE_LEFT,
                            NEXUS_CMD_STRAFE_RIGHT};
                        size_t i;
                        nexus_v1_game_sync_pose(&runtime->game, mechanics.map_index,
                            mechanics.party_x, mechanics.party_y, dir);
                        mechanics.party_dir = dir;
                        valid = !runtime->game.saturn_live_pose_bound &&
                            runtime->game.saturn_live_pose_required;
                        for (i = 0; i < sizeof(commands) / sizeof(commands[0]) && valid; ++i)
                            valid = nexus_mechanics_push_command(&mechanics, commands[i]) == 0 &&
                                !nexus_mechanics_tick(&mechanics, runtime) &&
                                mechanics.party_dir == dir && runtime->game.party_dir == dir &&
                                mechanics.party_x == runtime->game.party_x &&
                                mechanics.party_y == runtime->game.party_y;
                    }
                }
                free(runtime->saturn_motion_dm);
                free(runtime);
                if (!valid) goto done;
            }
        }
        nexus_v1_game_sync_pose(&moved, 1, game.party_x, game.party_y, game.party_dir);
        if (!moved.saturn_live_pose_bound ||
            nexus_v1_game_bind_saturn_pose(&moved, receipt->saturn_initial_placement,
                15, center[1], angles[1]) || !moved.saturn_live_pose_bound)
            goto done;
        moved.tick_count = 100;
        if (!nexus_v1_game_scene_transforms(&moved, 1, level, size, 5, 0xe666,
                angles, &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
                &b, &wb, actual, 128, &nb) || nb != na ||
            memcmp(&a, &b, sizeof(a)) || memcmp(&wa, &wb, sizeof(wa))) goto done;
        nexus_v1_game_sync_pose(&moved, 1, game.party_x, game.party_y, NEXUS_DIR_EAST);
        if (moved.saturn_start_cell_departed || moved.saturn_live_pose_bound ||
            nexus_v1_game_scene_transforms(&moved, 1, level, size, 5, 0xe666,
                turned, &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
                &a, &wa, actual, 128, &na) ||
            !nexus_v1_saturn_direction_heading(NEXUS_DIR_EAST, &turned[1]) ||
            !nexus_v1_game_bind_saturn_pose_from_level(&moved, level, size,
                receipt->saturn_initial_placement, 16, 0xe666, turned[1]) ||
            !nexus_v1_scene_live_transforms(level, size, 5, &previous, position,
                turned, 0, 0, dm_bin, dm_bin_size, parent, parent, &b, &wb,
                expected, 128, &nb) ||
            !nexus_v1_game_scene_transforms(&moved, 1, level, size, 5, 0xe666,
                turned, &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
                &a, &wa, actual, 128, &na) || na != nb ||
            memcmp(&a, &b, sizeof(a)) || memcmp(actual, expected, na * sizeof(*actual)))
            goto done;
        nexus_v1_game_sync_pose(&moved, 1, game.party_x + 1, game.party_y, NEXUS_DIR_EAST);
        nexus_v1_game_sync_pose(&moved, 1, game.party_x, game.party_y, game.party_dir);
        if (!moved.saturn_start_cell_departed || moved.saturn_live_pose_bound ||
            nexus_v1_game_scene_transforms(&moved, 1, level, size, 5, 0xe666,
                angles, &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
                &a, &wa, actual, 128, &na))
            goto done;
    }
    /* Optional paired retail placement and heading from a Ymir write trace.
     * The file contains the 16 source bytes followed by a big-endian angle. */
    {
        const char *path = getenv("FIRESTAFF_NEXUS_LIVE_POSE_CAPTURE");
        if (path && *path) {
            size_t pose_size = 0;
            uint8_t *pose = read_file(path, &pose_size);
            Nexus_V1_GameState live = game;
            uint16_t live_angles[3] = {angles[0], 0, angles[2]};
            int matches = pose && pose_size == 18;
            if (matches) {
                live_angles[1] = (uint16_t)((unsigned)pose[16] << 8 | pose[17]);
                matches = (live_angles[1] & 0x3fffU) != 0 &&
                    nexus_v1_saturn_placement_position(pose, 16, center[1], position);
                nexus_v1_game_sync_pose(&live, 1, (int)((unsigned)pose[0] << 8 | pose[1]),
                    (int)((unsigned)pose[2] << 8 | pose[3]),
                    (int)(((uint16_t)(0x8000U - live_angles[1] + 0x2000U)) >> 14));
                matches = matches && nexus_v1_game_bind_saturn_pose_from_level(&live,
                    level, size, pose, 16, 0xe666, live_angles[1]) &&
                    live.saturn_live_height == center[1] &&
                    nexus_v1_scene_live_transforms(level, size, 5, &previous, position,
                        live_angles, 0, 0, dm_bin, dm_bin_size, parent, parent,
                        &b, &wb, expected, 128, &nb) &&
                    nexus_v1_game_scene_transforms(&live, 1, level, size, 5, 0,
                        angles, &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
                        &a, &wa, actual, 128, &na) && na == nb &&
                    !memcmp(&a, &b, sizeof(a)) && !memcmp(&wa, &wb, sizeof(wa)) &&
                    !memcmp(actual, expected, na * sizeof(*actual));
                if (matches) {
                    live.saturn_live_level = 2;
                    matches = !nexus_v1_game_scene_transforms(&live, 1, level, size,
                        5, 0, angles, &previous, 0, 0, dm_bin, dm_bin_size,
                        parent, parent, &a, &wa, actual, 128, &na);
                }
            }
            free(pose);
            if (!matches) goto done;
        }
    }
    /* A corrupted bound record must not silently select another scene. */
    game.dungeon_start.saturn_initial_placement[1] ^= 1U;
    if (nexus_v1_game_scene_transforms(&game, 1, level, size, 5, 0xe666, angles,
            &previous, 0, 0, dm_bin, dm_bin_size, parent, parent,
            &a, &wa, actual, 128, &na)) goto done;
    ok = 1;
done:
    free(level);
    return ok;
}

/* Exercise the retail movement owner against actual LEV01 cells. Special
 * squares have separate event owners and are outside this comparison. */
static int verify_retail_movement(const char *path, int level, const char *md5)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    static const int commands[4] = {NEXUS_CMD_FORWARD, NEXUS_CMD_STRAFE_RIGHT,
                                    NEXUS_CMD_BACKWARD, NEXUS_CMD_STRAFE_LEFT};
    size_t size = 0;
    uint8_t *bytes = read_file(path, &size);
    Nexus_V1_Engine *engine = calloc(1, sizeof(*engine));
    Nexus_V1_DgnStructure1Layout layout;
    int x, y, dir, step, passed = 0, blocked = 0, ok = 0, observed = 0;
    if (!bytes || !engine || size > 0x7fffffffU ||
        !asset_memory_matches_md5(bytes, size, md5) ||
        nexus_v1_level_load(&engine->current_level, bytes, (int)size, level) ||
        nexus_v1_dgn_structure1_layout(&layout, bytes, (int)size) ||
        !layout.structure1c.valid)
        goto done;
    /* This grid test exercises the compatibility movement path. Retail movement
     * requires a bound Saturn pose and is checked separately. */
    engine->source = NEXUS_SRC_NONE;
    engine->level_loaded = 1;
    for (y = 0; y < engine->current_level.height; ++y) {
        for (x = 0; x < engine->current_level.width; ++x) {
            const uint8_t *cell = bytes + layout.structure1_offset +
                layout.structure1b_relative_offset + (y * 64 + x) * 8;
            const uint8_t *table = bytes + layout.structure1_offset +
                layout.structure1c.relative_offset;
            Nexus_V1_SaturnCellBounds bounds, loaded_bounds;
            unsigned ref = ((unsigned)cell[6] & 15U) << 8 | cell[7];
            int kind = nexus_v1_saturn_cell_bounds(cell, 8, table,
                (size_t)layout.structure1c.size, &bounds);
            if (kind < 0 || kind != ((cell[4] & 8U) || ref == 0U ? 1 : 0))
                goto done;
            if (nexus_v1_level_saturn_cell_bounds(&engine->current_level, x, y,
                    &loaded_bounds) != kind || (kind == 0 &&
                (bounds.x1 != loaded_bounds.x1 || bounds.z1 != loaded_bounds.z1 ||
                 bounds.x2 != loaded_bounds.x2 || bounds.z2 != loaded_bounds.z2)))
                goto done;
            if (kind == 0) {
                uint8_t previous[16] = {0}, proposed[16] = {0};
                previous[1] = proposed[1] = (uint8_t)x;
                previous[3] = proposed[3] = (uint8_t)y;
                proposed[8] = 0;
                proposed[9] = 100;
                if (nexus_v1_level_saturn_bounded_motion_collision(&engine->current_level,
                        previous, 16, proposed, 16) !=
                    ((cell[1] & 1U) && (cell[2] & 0xf0U) == 0x10U ? -1 :
                     nexus_v1_saturn_cell_motion_collision(proposed, 16, previous, 16, &bounds)))
                    goto done;
                /* Both early returns precede the bounded-cell calculation. */
                if (cell[1] & 1U) previous[5] = 1;
                else previous[4] = 1;
                if (nexus_v1_level_saturn_bounded_motion_collision(&engine->current_level,
                        previous, 16, proposed, 16) != -1)
                    goto done;
            }
            if (level == 1 && x == 30 && y == 47) {
                /* Ymir SH-2 06019740, frame 1377, heading 3543.
                 * The origin cell has no bounds. The destination owns the hit. */
                static const uint8_t origin[16] = {
                    0,29, 0,47, 0,0,0,0, 0,0x19,0x16,0x80, 0,0x06,0xc7,0x80
                };
                static const uint8_t destination[16] = {
                    0,30, 0,47, 0,0,0,0, 0xff,0xec,0xce,0x80, 0,0x10,0x6d,0x40
                };
                if (nexus_v1_level_saturn_bounded_motion_collision(&engine->current_level,
                        origin, 16, destination, 16) != 0)
                    goto done;
            }
            /* These two records were read by SH-2 0x0601b224..0x0601b230
             * during the retained LEV01 backward-movement capture. */
            if (level == 1 && kind == 0 && ref == 3U &&
                (bounds.x1 != -40 || bounds.z1 != -20 || bounds.x2 != 20 || bounds.z2 != 39))
                goto done;
            if (level == 1 && kind == 0 && ref == 5U &&
                (bounds.x1 != -40 || bounds.z1 != -40 || bounds.x2 != 20 || bounds.z2 != 39))
                goto done;
            if (level == 1 && kind == 0 && (ref == 3U || ref == 5U)) {
                Nexus_V1_SaturnCellBounds sentinel = {1, 2, 3, 4};
                if (nexus_v1_saturn_cell_bounds(cell, 8, NULL, 0, &sentinel) != -1 ||
                    sentinel.x1 != 1 || sentinel.z1 != 2 || sentinel.x2 != 3 || sentinel.z2 != 4)
                    goto done;
                observed |= ref == 3U ? 1 : 2;
            }
            if (nexus_v1_level_get_square(&engine->current_level, x, y) != 1)
                continue;
            for (dir = 0; dir < 4; ++dir) {
                for (step = 0; step < 4; ++step) {
                    int target = (dir + step) & 3;
                    int tx = x + dx[target], ty = y + dy[target];
                    int square = nexus_v1_level_get_square(&engine->current_level, tx, ty);
                    int allowed = square == 1 &&
                        nexus_v1_level_get_collision_ref(&engine->current_level, tx, ty) != 0x0fff;
                    Nexus_MechanicsState mechanics;
                    if (square != 0 && square != 1) continue;
                    nexus_mechanics_init(&mechanics, x, y, dir);
                    mechanics.map_index = level;
                    nexus_mechanics_push_command(&mechanics, commands[step]);
                    (void)nexus_mechanics_tick(&mechanics, engine);
                    if (mechanics.party_x != (allowed ? tx : x) ||
                        mechanics.party_y != (allowed ? ty : y) ||
                        mechanics.party_dir != dir) {
                        fprintf(stderr, "FAIL: LEV%02d movement at %d,%d dir %d step %d\n",
                                level, x, y, dir, step);
                        goto done;
                    }
                    if (allowed) ++passed;
                    else ++blocked;
                }
            }
        }
    }
    ok = passed > 0 && (level != 1 || observed == 3);
    if (ok) printf("Nexus authentic LEV%02d movement: %d allowed, %d blocked\n", level, passed, blocked);
done:
    free(engine);
    free(bytes);
    return ok;
}

/* Compare the composed level query with the individual source primitives on
 * authentic LEV01 cells. The first origin comes from the paired Ymir trace. */
static int verify_retail_probes(const char *path, const uint8_t *dm, size_t dm_size)
{
    static const uint8_t origins[][16] = {
        {0,29, 0,47, 0,0,0,0, 0,0x19,0x16,0x80, 0,0x06,0xc7,0x80},
        {0,30, 0,47, 0,0,0,0, 0xff,0xec,0xce,0x80, 0,0x10,0x6d,0x40}
    };
    size_t size = 0, j;
    uint8_t *bytes = read_file(path, &size);
    Nexus_V1_Level *level = calloc(1, sizeof(*level));
    int ok = 0, checked = 0;
    unsigned a;
    if (!bytes || !level || size > 0x7fffffffU ||
        !asset_memory_matches_md5(bytes, size, "751e1442bf7dccbd41bf146b5be144ab") ||
        nexus_v1_level_load(level, bytes, (int)size, 1)) goto done;
    for (j = 0; j < sizeof(origins) / sizeof(origins[0]); ++j) {
        for (a = 0; a < 64; ++a) {
            Nexus_V1_SaturnLevelProbes actual, untouched;
            unsigned i;
            uint8_t initial[16];
            int initial_status = nexus_v1_saturn_move_scaled_placement(origins[j], 16,
                64, 64, dm, dm_size, (uint16_t)(a * 1024U), 0x400, initial, 16);
            if (initial_status < 0) goto done;
            memset(&actual, 0x5a, sizeof(actual));
            memcpy(&untouched, &actual, sizeof(actual));
            if (nexus_v1_level_saturn_collision_probes(level, origins[j], 16,
                    dm, 0, (uint16_t)(a * 1024U), 0x400, 0x9000, &actual) ||
                memcmp(&actual, &untouched, sizeof(actual))) goto done;
            if (!nexus_v1_level_saturn_collision_probes(level, origins[j], 16,
                    dm, dm_size, (uint16_t)(a * 1024U), 0x400, 0x9000, &actual)) goto done;
            for (i = 0; i < 5; ++i) {
                uint8_t destination[16], cell[8];
                Nexus_V1_SaturnCellBounds bounds;
                int status = nexus_v1_saturn_collision_probe_placement(initial, 16,
                    64, 64, dm, dm_size, (uint16_t)(a * 1024U), 0x9000, i,
                    destination, sizeof(destination));
                int x, z, kind, rejected;
                int32_t expected = -1;
                if (status < 0) goto done;
                x = (destination[0] << 8) | destination[1];
                z = (destination[2] << 8) | destination[3];
                if (nexus_v1_level_saturn_source_cell(level, x, z, cell)) goto done;
                kind = nexus_v1_level_saturn_cell_bounds(level, x, z, &bounds);
                rejected = nexus_v1_saturn_collision_cell_rejected(cell, 8,
                    destination, 16, origins[j], 16);
                if (kind < 0 || rejected < 0) goto done;
                if (!kind && !rejected &&
                    !((cell[1] & 1U) && (cell[2] & 0xf0U) == 0x10U))
                    expected = nexus_v1_saturn_cell_motion_collision(destination, 16,
                        origins[j], 16, &bounds);
                if (actual.hits[i] != expected) goto done;
                if (actual.secondary[i] != (expected != -1 && (cell[1] & 1U) ?
                        (cell[3] & 0x7fU) : 0xffffU)) goto done;
            }
            if (actual.initial_status != initial_status) goto done;
            ++checked;
        }
    }
    {
        /* A directed probe against the authentic cell exercises the source
         * lookup's secondary word, including its valid zero value. */
        const uint8_t origin[16] = {0,29, 0,47, 0,0,0,0, 0,0,0,0, 0,0x26,0,0};
        const uint16_t retained[5] = {0x11, 0x22, 0x33, 0x44, 0x55};
        uint16_t secondary[5];
        Nexus_V1_SaturnLevelProbes actual;
        Nexus_V1_SaturnProbeResolution resolution, unchanged;
        uint32_t expected_response, response = 0x12345678U;
        if (!nexus_v1_level_saturn_collision_probes(level, origin, sizeof(origin),
                dm, dm_size, 0, 0, 0x9000, &actual)) goto done;
        for (a = 1; a <= 3; ++a)
            if (actual.hits[a] != 0xc000 || actual.secondary[a] != 0) goto done;
        for (a = 0; a < 5; ++a)
            secondary[a] = actual.hits[a] == -1 ? retained[a] : actual.secondary[a];
        if (!nexus_v1_saturn_collision_response(actual.hits, 5, secondary, 0,
                0xffff, actual.initial_status, &expected_response) ||
            !nexus_v1_saturn_resolve_level_probes(&actual, retained, 0, 0xffff,
                &resolution) || resolution.response != expected_response ||
            memcmp(resolution.secondary, secondary, sizeof(secondary)) ||
            !nexus_v1_level_saturn_collision_response(level, origin, sizeof(origin),
                dm, dm_size, 0, 0, 0x9000, retained, 0xffff, &response) ||
            response != expected_response) goto done;
        unchanged = resolution;
        if (nexus_v1_saturn_resolve_level_probes(&actual, NULL, 0, 0xffff,
                &resolution) || resolution.response != unchanged.response ||
            memcmp(resolution.secondary, unchanged.secondary,
                sizeof(resolution.secondary))) goto done;
        response = 0x12345678U;
        if (nexus_v1_level_saturn_collision_response(level, origin, sizeof(origin),
                dm, 0, 0, 0, 0x9000, retained, 0xffff, &response) ||
            response != 0x12345678U) goto done;
    }
    ok = checked == 128;
done:
    free(level);
    free(bytes);
    return ok;
}

static int verify_retail_levels(const char *directory)
{
    /* Identities from the Nexus retail level registry in nexus_v1_game.c. */
    static const char *const hashes[] = {
        "751e1442bf7dccbd41bf146b5be144ab", "e2cb85d9fedc27f894a84e0f465fcde1",
        "19637d6b59849565f64565aed786d7ea", "85abc1b822e5c66ec4e99f1f676c140e",
        "ed5d54ab0ac1c927c1346dd966c8a5cc", "58c336ff6146e7216f0081e726823ea1",
        "c19e6038a017a320515ecbb66f6da197", "9bfc31bea631345a3660c2645be0e95b",
        "32a6450f29eb7babd73fcbe7a0310f22", "2928440e9c21457929f1323a28a42f70",
        "d7be5cd0d6e5c10afe99ec9950614fad", "db1cf70d6730615f73f191fad5e11e32",
        "f8876d0181d79727013236a6b597b99b", "a634dd5e95567ecbbbc332350c8cf12b",
        "5e6e237074f1e6b0decc629868a51f3c"
    };
    size_t i;
    for (i = 0; i < sizeof(hashes) / sizeof(hashes[0]); ++i) {
        char path[1024];
        int n = snprintf(path, sizeof(path), "%s/LEV%02u.DGN", directory, (unsigned)i + 1U);
        if (n < 0 || (size_t)n >= sizeof(path) ||
            !verify_retail_movement(path, (int)i + 1, hashes[i])) return 0;
    }
    return 1;
}

/* Consume paired Ymir vectors from the verifier without storing game data. */
static int verify_probe_stream(const char *dm_path, const char *level_path)
{
    size_t dm_size = 0, level_size = 0;
    uint8_t *dm = read_file(dm_path, &dm_size);
    uint8_t *bytes = read_file(level_path, &level_size);
    Nexus_V1_Level *level = calloc(1, sizeof(*level));
    char line[256];
    int ok = 0, count = 0;
    if (!dm || !bytes || !level || level_size > 0x7fffffffU ||
        !asset_memory_matches_md5(dm, dm_size, "e88d60859f65f08fa622e1992b02280f") ||
        !asset_memory_matches_md5(bytes, level_size, "751e1442bf7dccbd41bf146b5be144ab") ||
        nexus_v1_level_load(level, bytes, (int)level_size, 1)) goto done;
    while (fgets(line, sizeof(line), stdin)) {
        unsigned words[4], angle;
        int initial_scale, probe_scale, initial_status, hits[5], secondary[5], i;
        uint8_t origin[16];
        Nexus_V1_SaturnLevelProbes actual;
        if (sscanf(line, "%x %x %x %x %x %d %d %d %d %d %d %d %d %d %d %d %d %d",
                &words[0], &words[1], &words[2], &words[3], &angle, &initial_scale, &probe_scale,
                &initial_status, &hits[0], &hits[1], &hits[2], &hits[3], &hits[4],
                &secondary[0], &secondary[1], &secondary[2], &secondary[3], &secondary[4]) != 18 ||
            angle > 0xffffU) goto done;
        for (i = 0; i < 16; ++i)
            origin[i] = (uint8_t)(words[i / 4] >> (24 - 8 * (i % 4)));
        if (!nexus_v1_level_saturn_collision_probes(level, origin, sizeof(origin),
                dm, dm_size, (uint16_t)angle, initial_scale, probe_scale, &actual)) {
            fprintf(stderr, "Probe query unavailable at vector %d\n", count);
            goto done;
        }
        if (actual.initial_status != initial_status) {
            fprintf(stderr, "Initial status at vector %d is %d, expected %d\n",
                    count, actual.initial_status, initial_status);
            goto done;
        }
        for (i = 0; i < 5; ++i)
            if (actual.hits[i] != hits[i] || actual.secondary[i] != secondary[i]) {
                fprintf(stderr, "Probe %d at vector %d differs in hit or secondary word\n", i, count);
                goto done;
            }
        ++count;
    }
    ok = !ferror(stdin) && count > 0;
done:
    if (!ok) fprintf(stderr, "FAIL: paired probe stream at vector %d\n", count);
    else printf("Verified %d paired Nexus level probes\n", count);
    free(level);
    free(bytes);
    free(dm);
    return ok ? 0 : 1;
}

static int verify_response_stream(const char *dm_path, const char *level_path)
{
    size_t dm_size = 0, level_size = 0;
    uint8_t *dm = read_file(dm_path, &dm_size);
    uint8_t *bytes = read_file(level_path, &level_size);
    Nexus_V1_Level *level = calloc(1, sizeof(*level));
    char line[256];
    int ok = 0, count = 0;
    if (!dm || !bytes || !level || level_size > 0x7fffffffU ||
        !asset_memory_matches_md5(dm, dm_size, "e88d60859f65f08fa622e1992b02280f") ||
        !asset_memory_matches_md5(bytes, level_size, "751e1442bf7dccbd41bf146b5be144ab") ||
        nexus_v1_level_load(level, bytes, (int)level_size, 1)) goto done;
    while (fgets(line, sizeof(line), stdin)) {
        unsigned words[4], angle, retained_words[5], scratch, expected;
        int initial_scale, probe_scale, i;
        uint8_t origin[16];
        uint16_t retained[5];
        uint32_t response;
        if (sscanf(line, "%x %x %x %x %x %d %d %x %x %x %x %x %x %x",
                &words[0], &words[1], &words[2], &words[3], &angle,
                &initial_scale, &probe_scale, &retained_words[0], &retained_words[1],
                &retained_words[2], &retained_words[3], &retained_words[4],
                &scratch, &expected) != 14 || angle > 0xffffU || scratch > 0xffffU)
            goto done;
        for (i = 0; i < 16; ++i)
            origin[i] = (uint8_t)(words[i / 4] >> (24 - 8 * (i % 4)));
        for (i = 0; i < 5; ++i) {
            if (retained_words[i] > 0xffffU) goto done;
            retained[i] = (uint16_t)retained_words[i];
        }
        if (!nexus_v1_level_saturn_collision_response(level, origin, sizeof(origin),
                dm, dm_size, (uint16_t)angle, initial_scale, probe_scale,
                retained, (uint16_t)scratch, &response) || response != expected) {
            fprintf(stderr, "Collision response differs at vector %d\n", count);
            goto done;
        }
        ++count;
    }
    ok = !ferror(stdin) && count > 0;
done:
    if (!ok) fprintf(stderr, "FAIL: paired response stream at vector %d\n", count);
    else printf("Verified %d paired Nexus collision responses\n", count);
    free(level);
    free(bytes);
    free(dm);
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    Nexus_V1_DungeonStartReceipt receipt;
    Nexus_V1_GameState state;
    Nexus_V1_Engine engine;
    Nexus_V1_Level level;
    Nexus_V1_StartupHostReceipt failed_resume;
    char dm_path[1024], level_path[1024];
    char *real_args[5];

    if (argc == 2 && !strcmp(argv[1], "--real-data")) {
        const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
        FILE *file;
        int dm_length, level_length;
        if (!root || !*root) return 77;
        dm_length = snprintf(dm_path, sizeof(dm_path), "%s/DM.BIN", root);
        level_length = snprintf(level_path, sizeof(level_path), "%s/LEV01.DGN", root);
        if (dm_length < 0 || (size_t)dm_length >= sizeof(dm_path) ||
            level_length < 0 || (size_t)level_length >= sizeof(level_path)) return 1;
        file = fopen(dm_path, "rb");
        if (!file) return 77;
        fclose(file);
        file = fopen(level_path, "rb");
        if (!file) return 77;
        fclose(file);
        real_args[0] = argv[0];
        real_args[1] = dm_path;
        real_args[2] = level_path;
        real_args[3] = (char *)root;
        real_args[4] = NULL;
        argv = real_args;
        argc = 4;
    }

    if (!nexus_v1_startup_resume_status_host_receipt(
            NEXUS_V1_STARTUP_RESUME_STATUS_FAILED, &failed_resume) ||
        failed_resume.mode_update.set_title_active ||
        failed_resume.mode_update.set_save_select_active ||
        failed_resume.mode_update.set_champion_select_active) {
        fprintf(stderr, "FAIL: failed resume changed startup mode\n");
        return 1;
    }

    if (argc == 4 && !strcmp(argv[1], "--probe-stream"))
        return verify_probe_stream(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "--response-stream"))
        return verify_response_stream(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "--probe-resolution")) {
        size_t size = 0;
        uint8_t *dm = read_file(argv[2], &size);
        int ok = dm && asset_memory_matches_md5(dm, size,
            "e88d60859f65f08fa622e1992b02280f") && verify_retail_probes(argv[3], dm, size);
        free(dm);
        if (ok) puts("Nexus authentic probe resolution: PASS");
        return ok ? 0 : 1;
    }
    if (argc > 4) {
        fprintf(stderr, "usage: %s [authentic-DM.BIN [authentic-LEV01.DGN [level-directory]]]\n", argv[0]);
        return 2;
    }
    if (argc >= 2) {
        size_t retail_size = 0;
        uint8_t *retail_dm_bin = read_file(argv[1], &retail_size);
        if (!retail_dm_bin || !asset_memory_matches_md5(retail_dm_bin, retail_size,
                "e88d60859f65f08fa622e1992b02280f")) {
            fprintf(stderr, "FAIL: unable to read authentic DM.BIN: %s\n",
                    argv[1]);
            free(retail_dm_bin);
            return 1;
        }
        if (!verify_retail_headings(retail_dm_bin, retail_size) ||
            (argc >= 3 && !verify_retail_probes(argv[2], retail_dm_bin, retail_size)) ||
            (argc == 4 && !verify_retail_launcher_start(argv[3], argv[2], retail_dm_bin, retail_size))) {
            fprintf(stderr, "FAIL: retail start placement or launcher handoff\n");
            free(retail_dm_bin);
            return 1;
        }
        free(retail_dm_bin);
        if (argc >= 3 && !verify_retail_movement(argv[2], 1, "751e1442bf7dccbd41bf146b5be144ab")) return 1;
        if (argc == 4 && !verify_retail_levels(argv[3])) return 1;
        puts("Nexus authentic DM.BIN start headings: PASS");
        return 0;
    }

    if (nexus_v1_game_resolve_dungeon_start(NULL, 0, -1, -1, -1,
                                            &receipt) != 0 ||
        receipt.requested_dir != -1 || receipt.party_dir != -1 ||
        !receipt.blocks_runtime) {
        fprintf(stderr, "FAIL: unknown Saturn start direction was normalized\n");
        return 1;
    }
    if (nexus_v1_game_resolve_dungeon_start(NULL, 0, -1, -1, 2,
                                            &receipt) != 0 ||
        receipt.requested_dir != 2 || receipt.party_dir != 2) {
        fprintf(stderr, "FAIL: known start direction was not preserved\n");
        return 1;
    }
    memset(&level, 0, sizeof(level));
    level.width = 64;
    level.height = 64;
    level.squares[2][3] = 1;
    level.collision_refs[2][3] = 1;
    if (nexus_v1_game_resolve_dungeon_start(&level, 1, 2, 3, -1,
                                            &receipt) != 0 ||
        receipt.status != NEXUS_V1_DUNGEON_START_BLOCKED_DIRECTION ||
        receipt.blocks_runtime != 1 ||
        strcmp(nexus_v1_dungeon_start_status_name(receipt.status),
               "blocked-direction") != 0) {
        fprintf(stderr, "FAIL: unknown direction became a READY start\n");
        return 1;
    }
    if (nexus_v1_game_resolve_dungeon_start(&level, 1, 2, 3, 4,
                                            &receipt) != 0 ||
        receipt.status != NEXUS_V1_DUNGEON_START_BLOCKED_DIRECTION ||
        receipt.requested_dir != -1 || receipt.party_dir != -1 ||
        !receipt.blocks_runtime) {
        fprintf(stderr, "FAIL: out-of-range direction became a valid start\n");
        return 1;
    }
    nexus_v1_game_init(&state, "retail");
    receipt.status = NEXUS_V1_DUNGEON_START_READY;
    receipt.party_dir = -1;
    receipt.blocks_runtime = 0;
    receipt.fallback_visuals_permitted = 0;
    if (nexus_v1_game_apply_dungeon_start(&state, &receipt) != 0) {
        fprintf(stderr, "FAIL: READY receipt accepted unknown direction\n");
        return 1;
    }
    memset(&engine, 0, sizeof(engine));
    nexus_v1_sync_dgn_runtime_pose(&engine, NEXUS_V1_TITLE_LEVEL, -1, -1, -1);
    if (engine.game.party_dir != -1) {
        fprintf(stderr, "FAIL: unplaced runtime pose became a valid direction\n");
        return 1;
    }
    puts("Nexus dungeon-start provenance: PASS");
    return 0;
}
