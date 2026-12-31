#include "csb_v1_f0385_action_damage.h"
#include "csb_v1_boot.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "font_m11.h"
#include "csb_v1_champion_panel_hud_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_creature_ai_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "asset_find_by_hash.h"
#include "asset_loader_m11.h"
#include "csb_v1_atari_f0115_projectile_plan.h"
#include "csb_v1_atari_hud_bar_graphs.h"
#include "csb_v1_dungeon_world_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int M11_GameView_TestProbeCsbAtariF0115Projectile(
    M11_GameViewState *state,
    const CSB_V1_DungeonData *dungeon,
    const CSB_V1_RuntimeProfile *runtime,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height,
    int forward,
    int side,
    int view_square,
    int view_cell);

static int count_source_groups_on_level(const CSB_V1_DungeonData *dungeon,
                                        int level)
{
    int x;
    int y;
    int groups = 0;

    for (x = 0; x < dungeon->level_widths[level]; ++x) {
        for (y = 0; y < dungeon->level_heights[level]; ++y) {
            int thing = csb_v1_dungeon_get_first_thing(dungeon, level, x, y);
            int guard;
            for (guard = 0; guard < 128 && thing >= 0 &&
                 thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
                int type = -1;
                int record_size = 0;
                const uint8_t *record = csb_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)thing, &type, NULL, &record_size);
                if (!record || record_size < 2) return -1;
                if (type == CSB_V1_THING_TYPE_GROUP) {
                    ++groups;
                    break;
                }
                thing = (int)((uint16_t)record[0] |
                              ((uint16_t)record[1] << 8));
            }
            if (guard == 128 && thing != THING_NONE &&
                thing != THING_ENDOFLIST) return -1;
        }
    }
    return groups;
}

static int source_group_types_match_all_map_metadata(
    const CSB_V1_DungeonData *dungeon, int *out_maps, int *out_groups)
{
    int level;
    int checked_maps = 0;
    int checked_groups = 0;
    for (level = 0; level < dungeon->level_count; ++level) {
        const int metadata = dungeon->level_offsets[level] +
            dungeon->level_widths[level] * dungeon->level_heights[level];
        int x;
        ++checked_maps;
        for (x = 0; x < dungeon->level_widths[level]; ++x) {
            int y;
            for (y = 0; y < dungeon->level_heights[level]; ++y) {
                int thing = csb_v1_dungeon_get_first_thing(
                    dungeon, level, x, y);
                int guard;
                for (guard = 0; guard < 128 && thing >= 0 &&
                     thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
                    int type = -1;
                    int size = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        dungeon, (uint16_t)thing, &type, NULL, &size);
                    if (!record || size < 2) return 0;
                    if (type == CSB_V1_THING_TYPE_GROUP) {
                        int allowed;
                        int found = 0;
                        if (size < 6) return 0;
                        for (allowed = 0;
                             allowed < dungeon->map_creature_type_count[level];
                             ++allowed) {
                            if (dungeon->raw_data[metadata + allowed] ==
                                record[4]) {
                                found = 1;
                                break;
                            }
                        }
                        if (!found) return 0;
                        ++checked_groups;
                        break;
                    }
                    thing = (int)((uint16_t)record[0] |
                                  ((uint16_t)record[1] << 8));
                }
                if (guard == 128 && thing != THING_NONE &&
                    thing != THING_ENDOFLIST) return 0;
            }
        }
    }
    if (out_maps) *out_maps = checked_maps;
    if (out_groups) *out_groups = checked_groups;
    return 1;
}

static int count_events(const CSB_V1_RuntimeProfile *runtime,
                        int event_type,
                        int map_index)
{
    int i;
    int count = 0;
    for (i = 0; i < runtime->timeline_queue.eventCount; ++i) {
        const struct DM1_Event_V1 *event = &runtime->timeline_queue.events[i];
        if (event->type == event_type &&
            DM1_MAP_TIME_MAP(event->map_time) == map_index) {
            ++count;
        }
    }
    return count;
}

static int expect_original_group_type_and_cells(
    const CSB_V1_DungeonData *dungeon, uint16_t thing,
    uint8_t expected_type, uint8_t expected_cells)
{
    int record_type = -1;
    int record_index = -1;
    int record_size = 0;
    const uint8_t *record = csb_v1_dungeon_get_thing_record(
        dungeon, thing, &record_type, &record_index, &record_size);

    if (!record || record_type != CSB_V1_THING_TYPE_GROUP ||
        record_index != (int)(thing & 0x03ffu) || record_size != 16 ||
        record[4] != expected_type || record[5] != expected_cells) {
        fprintf(stderr,
                "FAIL: original Atari C04 %04x expected Type/Cells=%u/%u, got %d/%d/%d/%d/%d\n",
                (unsigned int)thing, (unsigned int)expected_type,
                (unsigned int)expected_cells, record_type, record_index,
                record_size, record ? record[4] : -1,
                record ? record[5] : -1);
        return 0;
    }
    return 1;
}

static int render_expected_atari_projectile(
    uint8_t framebuffer[320u * 200u], const M11_AssetSlot *asset,
    const CSB_V1_AtariF0115ProjectilePlan *plan, const uint8_t *palette)
{
    const uint64_t x_step = ((uint64_t)asset->width << 16) /
        (unsigned int)plan->draw_width_pixels;
    const uint64_t y_step = ((uint64_t)asset->height << 16) /
        (unsigned int)plan->draw_height;
    const int left = 48 + plan->source_coordinate_x -
        plan->draw_byte_width + 1;
    const int top = 33 + plan->destination_center_y -
        (plan->draw_height >> 1) + ((plan->draw_height & 1) == 0);
    int changed = 0;
    for (int y = 0; y < plan->draw_height; ++y) {
        const int sample_y = plan->flip_vertical ? plan->draw_height - 1 - y : y;
        const unsigned int source_y = (unsigned int)(
            (y_step / 2u + 32767u + (uint64_t)sample_y * y_step) >> 16);
        const int dy = top + y;
        if (dy < 33 || dy >= 169 || source_y >= asset->height) continue;
        for (int x = 0; x < plan->draw_width_pixels; ++x) {
            const int sample_x = plan->flip_horizontal
                ? plan->draw_width_pixels - 1 - x : x;
            const unsigned int source_x = (unsigned int)(
                (x_step / 2u + 32767u + (uint64_t)sample_x * x_step) >> 16);
            const int dx = left + x;
            unsigned char color;
            if (dx < 48 || dx >= 272 || source_x >= asset->width) continue;
            color = asset->pixels[source_y * asset->width + source_x];
            if (palette) color = palette[color & 0x0fu];
            if (color == 10u) continue;
            framebuffer[(size_t)dy * 320u + (size_t)dx] = color;
            ++changed;
        }
    }
    return changed;
}

static int verify_natural_projectile_raster(
    CSB_V1_BootProfile *asset_boot, CSB_V1_DungeonData *dungeon,
    CSB_V1_RuntimeProfile *runtime, uint16_t source_group_thing)
{
    static const int forward_x[4] = {0, 1, 0, -1};
    static const int forward_y[4] = {-1, 0, 1, 0};
    static const int side_x[4] = {1, 0, -1, 0};
    static const int side_y[4] = {0, 1, 0, -1};
    M11_GameViewState *view = NULL;
    uint8_t reserved[PROJECTILE_LIST_CAPACITY];
    uint8_t metadata_frame[320u * 200u];
    int original_party_dir;
    int result = 0;

    if (!asset_boot || !asset_boot->graphics_path[0] || !dungeon || !runtime)
        return -1;
    original_party_dir = runtime->party_dir;
    view = (M11_GameViewState *)calloc(1u, sizeof(*view));
    if (!view) return -1;
    M11_GameView_Init(view);
    if (!M11_AssetLoader_InitCsbAtariStFromFile(
            &view->assetLoader, asset_boot->graphics_path)) {
        fprintf(stderr, "FAIL: original Atari GRAPHICS.DAT did not open for natural C14 raster\n");
        goto done;
    }
    view->active = 1;
    view->assetsAvailable = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = asset_boot;
    view->csbStartupExpectedPackageIdentity = 1u;
    view->csbAtariStRuntimeHandoffComplete = 1u;

    for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        reserved[i] = runtime->projectiles.entries[i].reserved3;
        runtime->projectiles.entries[i].reserved3 = 0;
    }
    memset(metadata_frame, 0, sizeof(metadata_frame));
    (void)M11_GameView_TestProbeCsbAtariF0115Projectile(
        view, dungeon, runtime, metadata_frame, 320, 200, 0, 0, 9, 0);
    for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i)
        runtime->projectiles.entries[i].reserved3 = reserved[i];
    if (!view->csbAtariStObjectAspectsValid ||
        !view->csbAtariStWeaponAspectsValid) {
        fprintf(stderr, "FAIL: original Atari C559 object/weapon aspects did not initialize for C14 raster\n");
        goto done;
    }

    for (int projectile_index = 0;
         projectile_index < PROJECTILE_LIST_CAPACITY; ++projectile_index) {
        struct ProjectileInstance_Compat *projectile =
            &runtime->projectiles.entries[projectile_index];
        uint8_t reserved[PROJECTILE_LIST_CAPACITY];
        uint8_t actual[320u * 200u];
        uint8_t expected[320u * 200u];
        uint16_t projectile_thing;
        const uint8_t *record;
        unsigned int absolute_cell;
        int record_type = -1;
        int record_size = 0;
        int source_slot;
        int selector;
        int forward;
        int side;
        if (projectile->reserved3 == 0 ||
            projectile->mapIndex != runtime->current_level ||
            projectile->ownerKind != PROJECTILE_OWNER_CREATURE ||
            (projectile->ownerIndex >> 2) != (int)source_group_thing ||
            projectile->projectileSubtype != PROJECTILE_SUBTYPE_SLIME) continue;
        absolute_cell = (unsigned int)projectile->cell & 3u;
        projectile_thing = (uint16_t)((absolute_cell << 14) |
            (14u << 10) | (unsigned int)projectile->slotIndex);
        record = csb_v1_dungeon_get_thing_record(
            dungeon, projectile_thing, &record_type, NULL, &record_size);
        if (!record || record_type != 14 || record_size < 8 ||
            ((record[4] != (uint8_t)projectile->kineticEnergy ||
              record[5] != (uint8_t)projectile->attack) &&
             !(projectile->ownerKind == PROJECTILE_OWNER_CREATURE &&
               (uint16_t)projectile->reserved1 == THING_NONE))) continue;
        /* Turn the test camera toward the authentic projectile.  The runtime
         * party is stationary while this probe renders; camera orientation is
         * independent of the projectile's source-authentic movement. */
        {
            const int dx = projectile->mapX - runtime->party_x;
            const int dy = projectile->mapY - runtime->party_y;
            if (dx == 1) runtime->party_dir = 1;
            else if (dy == 1) runtime->party_dir = 2;
            else if (dx == -1) runtime->party_dir = 3;
            else if (dy == -1) runtime->party_dir = 0;
            else continue;
        }
        source_slot = (int)((uint16_t)record[2] |
                            ((uint16_t)record[3] << 8));
        if ((((unsigned)source_slot >> 10) & 0x0fu) == 15u) {
            if (!csb_v1_atari_f0115_resolve_f0142_selector(
                    (uint16_t)source_slot, 0, 0, &selector)) continue;
        } else if (projectile->ownerKind != PROJECTILE_OWNER_CREATURE ||
                   (uint16_t)projectile->reserved1 != THING_NONE ||
                   !csb_v1_atari_f0115_resolve_creature_projectile_selector(
                       projectile->projectileSubtype, &selector)) continue;

        for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i)
            reserved[i] = runtime->projectiles.entries[i].reserved3;
        for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
            if (i != projectile_index)
                runtime->projectiles.entries[i].reserved3 = 0;
        }
        for (forward = 0; forward <= 3; ++forward) {
            for (side = -1; side <= 1; ++side) {
                const int map_x = runtime->party_x +
                    forward_x[runtime->party_dir & 3] * forward +
                    side_x[runtime->party_dir & 3] * side;
                const int map_y = runtime->party_y +
                    forward_y[runtime->party_dir & 3] * forward +
                    side_y[runtime->party_dir & 3] * side;
                const int view_cell =
                    ((int)absolute_cell - (runtime->party_dir & 3) + 4) & 3;
                const int view_square =
                    dm1_viewport_3d_f0115_view_square_index(forward, side);
                CSB_V1_AtariF0115ProjectileInput input;
                CSB_V1_AtariF0115ProjectilePlan plan;
                const M11_AssetSlot *asset;
                const uint8_t *palette = NULL;
                int expected_pixels;
                int changed = 0;
                if ((forward == 0 && side != 0) ||
                    map_x != projectile->mapX || map_y != projectile->mapY ||
                    view_square < 0) continue;
                memset(&input, 0, sizeof(input));
                input.c558 = view->csbAtariStCreatureC558;
                input.c558_size = sizeof(view->csbAtariStCreatureC558);
                input.f0142_selector = selector;
                input.view_square = view_square;
                input.view_cell = view_cell;
                input.projectile_direction = projectile->direction & 3;
                input.party_direction = runtime->party_dir & 3;
                input.map_x = projectile->mapX;
                input.map_y = projectile->mapY;
                input.kinetic_energy =
                    (projectile->ownerKind == PROJECTILE_OWNER_CREATURE &&
                     (uint16_t)projectile->reserved1 == THING_NONE)
                        ? projectile->kineticEnergy : record[4];
                {
                    const int plan_result =
                        csb_v1_atari_f0115_plan_projectile(&input, &plan);
                    if (plan_result != CSB_V1_ATARI_F0115_PROJECTILE_DRAW_PROJECTILE) continue;
                }

                memset(actual, 0x5a, sizeof(actual));
                memset(expected, 0x5a, sizeof(expected));
                (void)M11_GameView_TestProbeCsbAtariF0115Projectile(
                    view, dungeon, runtime, actual, 320, 200, forward,
                    side, view_square, view_cell);
                asset = M11_AssetLoader_Load(
                    &view->assetLoader, (unsigned int)plan.native_graphic_index);
                if (!asset || !asset->loaded || !asset->pixels ||
                    asset->width != (unsigned short)(plan.source_byte_width * 2) ||
                    asset->height != plan.source_height) {
                    fprintf(stderr, "FAIL: natural C14 selected missing original M613 bitmap %d\n",
                            plan.native_graphic_index);
                    result = -1;
                    goto restore_projectiles;
                }
                if (plan.palette_change_index == 0)
                    palette = view->dm1NativeObjectPalettes;
                else if (plan.palette_change_index == 1)
                    palette = view->dm1NativeObjectPalettes + 16;
                expected_pixels = render_expected_atari_projectile(
                    expected, asset, &plan, palette);
                for (size_t i = 0u; i < sizeof(actual); ++i)
                    if (actual[i] != 0x5au) ++changed;
                if (expected_pixels == 0 || changed == 0 ||
                    memcmp(actual, expected, sizeof(actual)) != 0) {
                    fprintf(stderr,
                        "FAIL: natural Atari C14 F0115 pixels differ from original M613 plan "
                        "(slot=%d thing=0x%04x selector=%d square=%d cell=%d graphic=%d changed=%d expected=%d)\n",
                        projectile_index, (unsigned int)projectile_thing,
                        selector, view_square, view_cell,
                        plan.native_graphic_index, changed, expected_pixels);
                    result = -1;
                    goto restore_projectiles;
                }

                projectile->reserved3 = 0;
                memset(actual, 0x5a, sizeof(actual));
                (void)M11_GameView_TestProbeCsbAtariF0115Projectile(
                    view, dungeon, runtime, actual, 320, 200, forward,
                    side, view_square, view_cell);
                projectile->reserved3 = 1;
                for (size_t i = 0u; i < sizeof(actual); ++i) {
                    if (actual[i] != 0x5au) {
                        fprintf(stderr, "FAIL: inactive natural C14 changed live F0115 pixels\n");
                        result = -1;
                        goto restore_projectiles;
                    }
                }
                printf("PASS: authentic Atari C04 created live C14 0x%04x; live F0115 matched original M613 graphic %d (%d pixels), and rejected its inactive runtime entry\n",
                       (unsigned int)projectile_thing,
                       plan.native_graphic_index, expected_pixels);
                result = 1;
                goto restore_projectiles;
            }
        }
restore_projectiles:
        for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i)
            runtime->projectiles.entries[i].reserved3 = reserved[i];
        if (result != 0) break;
    }
    if (result == 0) {
        for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
            const struct ProjectileInstance_Compat *projectile =
                &runtime->projectiles.entries[i];
            if (projectile->reserved3) {
                const unsigned int cell = (unsigned int)projectile->cell & 3u;
                const uint16_t thing = (uint16_t)((cell << 14) |
                    (14u << 10) | (unsigned int)projectile->slotIndex);
                int type = -1;
                int size = 0;
                const uint8_t *record = csb_v1_dungeon_get_thing_record(
                    dungeon, thing, &type, NULL, &size);
                fprintf(stderr,
                    "DEBUG natural C14 slot=%d thing=0x%04x map=%d:%d,%d cell=%d dir=%d energy=%u attack=%u subtype=%d associated=0x%04x record=%d/%d source=0x%04x raw=%u/%u party=%d:%d,%d dir=%d\n",
                    i, thing, projectile->mapIndex, projectile->mapX,
                    projectile->mapY, projectile->cell, projectile->direction,
                    projectile->kineticEnergy, projectile->attack,
                    projectile->projectileSubtype,
                    (unsigned int)(uint16_t)projectile->reserved1, type, size,
                    record ? (unsigned int)((uint16_t)record[2] |
                        ((uint16_t)record[3] << 8)) : 0u,
                    record ? record[4] : 0u,
                    record ? record[5] : 0u,
                    runtime->current_level, runtime->party_x,
                    runtime->party_y, runtime->party_dir);
            }
        }
        fprintf(stderr, "FAIL: natural Atari C14 was not visible in an F0115 view cell before it expired\n");
    }
done:
    /* The raster probe temporarily turns the camera toward the source
     * projectile. Keep this integration-test helper observational: callers
     * must see the runtime direction they supplied. */
    runtime->party_dir = original_party_dir;
    runtime->party_state.PartyDirection = (uint8_t)original_party_dir;
    if (view->assetLoader.initialized) M11_AssetLoader_Shutdown(&view->assetLoader);
    /* This probe borrows the caller's stack boot profile. Do not let session
     * teardown treat it as an owned profile or clear the process-global CSB
     * runtime used by the rest of this integration test. */
    view->csbBootProfile = NULL;
    view->sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    M11_GameView_Shutdown(view);
    free(view);
    return result;
}

static int active_source_swamp_slime_group(
    const CSB_V1_RuntimeProfile *runtime,
    const CSB_V1_DungeonData *dungeon,
    uint16_t group_thing)
{
    int state_index;

    if (!runtime || !dungeon) return 0;
    for (state_index = 0;
         state_index < runtime->active_group_state_count &&
         state_index < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP;
         ++state_index) {
        const CSB_V1_RuntimeActiveGroupState *state =
            &runtime->active_group_state[state_index];
        int thing_type = -1;
        int thing_size = 0;
        const uint8_t *record;
        if (!state->valid || state->group_thing != group_thing ||
            state->map_index != runtime->current_level) continue;
        record = csb_v1_dungeon_get_thing_record(
            dungeon, group_thing, &thing_type, NULL, &thing_size);
        return record && thing_type == CSB_V1_THING_TYPE_GROUP &&
            thing_size >= 16 &&
            record[4] == CSB_CREATURE_TYPE_SWAMP_SLIME;
    }
    return 0;
}

static int find_attackable_group_with_two_square_approach(
    const CSB_V1_DungeonData *dungeon, int level,
    uint16_t *out_group_thing, int *out_group_x, int *out_group_y,
    int *out_start_x, int *out_start_y, int *out_party_dir,
    int *out_adjacent_x, int *out_adjacent_y)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    int x;
    int y;
    if (!dungeon || level < 0 || level >= dungeon->level_count ||
        !out_group_thing || !out_group_x || !out_group_y ||
        !out_start_x || !out_start_y || !out_party_dir ||
        !out_adjacent_x || !out_adjacent_y) return 0;
    for (x = 0; x < dungeon->level_widths[level]; ++x) {
        for (y = 0; y < dungeon->level_heights[level]; ++y) {
            int thing = csb_v1_dungeon_get_first_thing(dungeon, level, x, y);
            int guard;
            for (guard = 0; guard < 128 && thing >= 0 &&
                 thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
                int type = -1;
                int size = 0;
                const uint8_t *record = csb_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)thing, &type, NULL, &size);
                if (!record || size < 2) return 0;
                if (type == CSB_V1_THING_TYPE_GROUP && size >= 16) {
                    const int behavior = record[14] & 0x0f;
                    const struct CreatureBehaviorProfile_Compat *creature =
                        CREATURE_GetProfile_Compat((int)record[4]);
                    int direction;
                    if ((behavior == 0 || behavior == 2 || behavior == 3 ||
                         behavior >= 4) && creature &&
                        creature->attackTicks != 255 &&
                        creature->baseAttack > 0) {
                        for (direction = 0; direction < 4; ++direction) {
                            const int adjacent_x = x + dx[direction];
                            const int adjacent_y = y + dy[direction];
                            const int start_x = x + 2 * dx[direction];
                            const int start_y = y + 2 * dy[direction];
                            if (csb_v1_dungeon_get_square_type(
                                    dungeon, level, adjacent_x, adjacent_y) != 1 ||
                                csb_v1_dungeon_get_square_type(
                                    dungeon, level, start_x, start_y) != 1)
                                continue;
                            *out_group_thing = (uint16_t)thing;
                            *out_group_x = x;
                            *out_group_y = y;
                            *out_start_x = start_x;
                            *out_start_y = start_y;
                            *out_party_dir = (direction + 2) & 3;
                            *out_adjacent_x = adjacent_x;
                            *out_adjacent_y = adjacent_y;
                            return 1;
                        }
                    }
                    break;
                }
                thing = (int)((uint16_t)record[0] |
                              ((uint16_t)record[1] << 8));
            }
            if (guard == 128) return 0;
        }
    }
    return 0;
}

static int find_attackable_group_at_party_position(
    const CSB_V1_DungeonData *dungeon, int level,
    int party_x, int party_y, uint16_t *out_group_thing,
    int *out_group_x, int *out_group_y)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    int direction;
    if (!dungeon || level < 0 || level >= dungeon->level_count ||
        !out_group_thing || !out_group_x || !out_group_y) return 0;
    for (direction = 0; direction < 4; ++direction) {
        const int group_x = party_x + dx[direction];
        const int group_y = party_y + dy[direction];
        int thing = csb_v1_dungeon_get_first_thing(
            dungeon, level, group_x, group_y);
        int guard;
        for (guard = 0; guard < 128 && thing >= 0 &&
             thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
            int type = -1;
            int size = 0;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)thing, &type, NULL, &size);
            const struct CreatureBehaviorProfile_Compat *creature;
            int behavior;
            if (!record || size < 2) return 0;
            behavior = size >= 15 ? record[14] & 0x0f : -1;
            if (type == CSB_V1_THING_TYPE_GROUP && size >= 16) {
                creature = CREATURE_GetProfile_Compat((int)record[4]);
                if ((behavior == 0 || behavior == 2 || behavior == 3 ||
                     behavior >= 4) && creature &&
                    creature->attackTicks != 255 && creature->baseAttack > 0) {
                    *out_group_thing = (uint16_t)thing;
                    *out_group_x = group_x;
                    *out_group_y = group_y;
                    return 1;
                }
                break;
            }
            thing = (int)((uint16_t)record[0] |
                          ((uint16_t)record[1] << 8));
        }
        if (guard == 128) return 0;
    }
    return 0;
}

/* Independent ReDMCSB BASE.C F0027/F0028/F0029 generator. */
static uint16_t source_g0349_next(uint32_t *seed)
{
    *seed = *seed * UINT32_C(0xBB40E62D) + UINT32_C(11);
    return (uint16_t)(*seed >> 8);
}

/* MEDIA029 F0216 SLIME, then F0321/F0313 and F0217. This bounded
 * fixture has a small enough attack to exclude the F0321 wound loop:
 * even zero defense scales it below the Atari F0307 minimum of 13. */
static int source_atari_slime_impact_seed(
    uint32_t seed, const struct ProjectileInstance_Compat *projectile,
    uint16_t existing_wounds, uint32_t *out_seed, int *out_poison_roll)
{
    int slime_roll;
    int attack;
    int minimum_attack;
    int slot;

    if (!projectile || !out_seed || !out_poison_roll ||
        projectile->projectileSubtype != PROJECTILE_SUBTYPE_SLIME ||
        projectile->kineticEnergy < 0 || projectile->attack < 0) return 0;
    slime_roll = source_g0349_next(&seed) & 15; /* M003(16), poison + 10 */
    attack = slime_roll + (source_g0349_next(&seed) & 31); /* M003(32) */
    attack = ((attack + projectile->kineticEnergy) >> 4) + 1;
    attack += source_g0349_next(&seed) % ((attack >> 1) + 1); /* M002 */
    attack += source_g0349_next(&seed) & 3; /* M004 */
    minimum_attack = attack >> 1;
    attack -= 32 - (projectile->attack >> 3);
    if (attack < minimum_attack) attack = minimum_attack;
    if (attack <= 0 || attack > 6) return 0;

    /* F0313 is called for head and torso, each with a vitality roll
     * and an additional M004 penalty roll if that slot is wounded. */
    for (slot = 2; slot <= 3; ++slot) {
        (void)source_g0349_next(&seed);
        if (existing_wounds & (1u << slot))
            (void)source_g0349_next(&seed);
    }
    (void)source_g0349_next(&seed); /* F0321 M003(128) wound check */
    *out_poison_roll = source_g0349_next(&seed) & 1; /* F0217 M005 */
    *out_seed = seed;
    return 1;
}

static int run_real_mini_ranged_projectile_probe(
    const char *save_path, CSB_V1_BootProfile *asset_boot)
{
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData *dungeon;
    int chosen_level = -1;
    int chosen_x = -1;
    int chosen_y = -1;
    int party_x = -1;
    int party_y = -1;
    int chosen_direction = -1;
    uint16_t chosen_thing = THING_NONE;
    uint16_t source_group_thing = THING_NONE;
    unsigned int created_projectile_count;
    uint32_t source_test_start_time;
    int impact_tick = -1;
    int hit_health_before = 0;
    int hit_health_after = 0;
    int hit_poison_before = 0;
    int hit_poison_after = 0;
    uint32_t hit_seed_before = 0;
    uint32_t hit_seed_after = 0;
    uint16_t hit_wounds_before = 0;
    struct ProjectileInstance_Compat hit_projectile_before_tick = {0};
    int hit_projectile_snapshot_valid = 0;
    int level;
    int i;

    if (!save_path || !save_path[0]) return 77;
    csb_v1_runtime_init(&runtime, NULL);
    if (csb_v1_runtime_load_game_from_path(&runtime, save_path) !=
            CSB_V1_LOAD_OK || !runtime.dungeon_handle ||
        runtime.level_count != 11) {
        fprintf(stderr,
                "FAIL: original Atari MINI.DAT did not load its 11-level source dungeon\n");
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    dungeon = runtime.dungeon_handle;
    for (level = 0; level < dungeon->level_count && chosen_thing == THING_NONE;
         ++level) {
        int x;
        for (x = 0; x < dungeon->level_widths[level] &&
             chosen_thing == THING_NONE; ++x) {
            int y;
            for (y = 0; y < dungeon->level_heights[level] &&
                 chosen_thing == THING_NONE; ++y) {
                int thing = csb_v1_dungeon_get_first_thing(
                    dungeon, level, x, y);
                int guard;
                for (guard = 0; guard < 128 && thing >= 0 &&
                     thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
                    int type = -1;
                    int size = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        dungeon, (uint16_t)thing, &type, NULL, &size);
                    if (!record || size < 2) break;
                    if (type == CSB_V1_THING_TYPE_GROUP && size >= 16 &&
                        record[4] == CSB_CREATURE_TYPE_SWAMP_SLIME) {
                        static const int dx[4] = {0, 1, 0, -1};
                        static const int dy[4] = {-1, 0, 1, 0};
                        int direction;
                        for (direction = 0; direction < 4; ++direction) {
                            const int candidate_x = x + dx[direction];
                            const int candidate_y = y + dy[direction];
                            if (csb_v1_dungeon_get_square_type(
                                    dungeon, level, x + dx[direction],
                                    y + dy[direction]) != 1 ||
                                csb_v1_dungeon_get_square_type(
                                    dungeon, level, candidate_x,
                                    candidate_y) != 1) continue;
                            chosen_thing = (uint16_t)thing;
                            chosen_level = level;
                            chosen_x = x;
                            chosen_y = y;
                            party_x = candidate_x;
                            party_y = candidate_y;
                            chosen_direction = direction;
                            break;
                        }
                    }
                    thing = (int)((uint16_t)record[0] |
                                  ((uint16_t)record[1] << 8));
                }
            }
        }
    }
    if (chosen_thing == THING_NONE) {
        fprintf(stderr,
                "FAIL: original MINI.DAT has no ranged C04 with two source corridor squares\n");
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }

    runtime.current_level = chosen_level;
    runtime.variant_id = CSB_V1_VARIANT_ST21_EN;
    runtime.party_x = party_x;
    runtime.party_y = party_y;
    runtime.party_dir = (chosen_direction + 2) & 3;
    runtime.party_state.PartyMapX = party_x;
    runtime.party_state.PartyMapY = party_y;
    runtime.party_state.PartyDirection = (uint8_t)runtime.party_dir;
    csb_v1_dungeon_set_current_level(chosen_level);
    if (csb_v1_runtime_f0195_group_add_all_active_groups(&runtime) < 1) {
        fprintf(stderr,
                "FAIL: source F0195 did not activate ranged C04 at level %d (%d,%d)\n",
                chosen_level, chosen_x, chosen_y);
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    {
        int selected_state = -1;
        int state_index;
        for (state_index = 0;
             state_index < runtime.active_group_state_count &&
             state_index < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP;
             ++state_index) {
            const CSB_V1_RuntimeActiveGroupState *state =
                &runtime.active_group_state[state_index];
            if (state->valid && state->group_thing == chosen_thing &&
                state->map_index == chosen_level &&
                state->map_x == chosen_x && state->map_y == chosen_y) {
                selected_state = state_index;
                break;
            }
        }
        if (selected_state < 0) {
            fprintf(stderr,
                    "FAIL: source F0195 did not activate selected original Swamp Slime C04 0x%04x\n",
                    (unsigned int)chosen_thing);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        {
            const CSB_V1_RuntimeActiveGroupState selected =
                runtime.active_group_state[selected_state];
            memset(runtime.active_group_state, 0,
                   sizeof(runtime.active_group_state));
            runtime.active_group_state[0] = selected;
            runtime.active_group_state_count = 1u;
        }
    }
    for (i = 0; i < runtime.timeline_queue.eventCount;) {
        const uint16_t event_index = runtime.timeline_queue.timeline[i];
        const struct DM1_Event_V1 *event =
            &runtime.timeline_queue.events[event_index];
        if (event->type >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
            event->type <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3 &&
            (DM1_MAP_TIME_MAP(event->map_time) != chosen_level ||
             event->b_mapX != chosen_x || event->b_mapY != chosen_y)) {
            (void)dm1v1_event_delete(&runtime.timeline_queue, event_index);
            continue;
        }
        ++i;
    }
    source_test_start_time = runtime.game_time;
    for (i = 0; i < 2048; ++i) {
        int matching_slime_projectile = 0;
        int projectile_index;
        for (projectile_index = 0;
             projectile_index < PROJECTILE_LIST_CAPACITY;
             ++projectile_index) {
            const struct ProjectileInstance_Compat *projectile =
                &runtime.projectiles.entries[projectile_index];
            if (projectile->slotIndex >= 0 && projectile->reserved3 != 0 &&
                projectile->ownerKind == PROJECTILE_OWNER_CREATURE &&
                projectile->projectileSubtype == PROJECTILE_SUBTYPE_SLIME &&
                (projectile->ownerIndex >> 2) == (int)chosen_thing &&
                active_source_swamp_slime_group(&runtime, dungeon,
                                                chosen_thing)) {
                matching_slime_projectile = 1;
                source_group_thing = chosen_thing;
                break;
            }
        }
        if (matching_slime_projectile) break;
        if (csb_v1_runtime_tick_v1(&runtime) != 1) {
            fprintf(stderr,
                    "FAIL: source runtime stopped during ranged-monster probe\n");
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
    }
    if (source_group_thing == THING_NONE) {
        fprintf(stderr,
                "FAIL: original MINI.DAT Swamp Slime C04 0x%04x did not produce its source-owned SLIME C14 within 2048 ticks at adjacent pose %d,%d\n",
                (unsigned int)chosen_thing, chosen_x, chosen_y);
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    /* Stop only this source group from scheduling unrelated C33/AI ticks.
     * The authentic C14 projectile remains in the projectile list and owns
     * its own C49 movement events. This isolates combat RNG at impact. */
    for (i = 0; i < runtime.timeline_queue.eventCount;) {
        const uint16_t event_index = runtime.timeline_queue.timeline[i];
        const struct DM1_Event_V1 *event =
            &runtime.timeline_queue.events[event_index];
        if (event->type >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
            event->type <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3 &&
            DM1_MAP_TIME_MAP(event->map_time) == chosen_level &&
            event->b_mapX == chosen_x && event->b_mapY == chosen_y) {
            (void)dm1v1_event_delete(&runtime.timeline_queue, event_index);
            continue;
        }
        ++i;
    }
    if (runtime.party_state.ChampionCount > 0) {
        /* Keep the source C14 collision cell occupied by the champion in
         * this controlled hit fixture. The original save's leader is in cell
         * 2 while this authentic C04 launches its SLIME C14 in cell 0. */
        runtime.party_state.Champions[0].Cell = 0u;
        runtime.party_state.Champions[0].CurrentHealth =
            runtime.party_state.Champions[0].MaximumHealth;
        runtime.party_state.Champions[0].PoisonDose = 0;
    }
    created_projectile_count = (unsigned int)runtime.projectiles.count;
    {
        int raster_result = 0;
        for (i = 0; i < 32 && raster_result == 0; ++i) {
            uint8_t matching_slime_slots[PROJECTILE_LIST_CAPACITY] = { 0 };
            const int hp_before_tick = runtime.party_state.ChampionCount > 0
                ? runtime.party_state.Champions[0].CurrentHealth : 0;
            const int poison_before_tick = runtime.party_state.ChampionCount > 0
                ? runtime.party_state.Champions[0].PoisonDose : 0;
            const uint32_t seed_before_tick = runtime.csbwin_random_seed;
            int projectile_index;
            raster_result = verify_natural_projectile_raster(
                asset_boot, dungeon, &runtime, source_group_thing);
            if (raster_result == 0) {
                for (projectile_index = 0;
                     projectile_index < PROJECTILE_LIST_CAPACITY;
                     ++projectile_index) {
                    const struct ProjectileInstance_Compat *projectile =
                        &runtime.projectiles.entries[projectile_index];
                    if (projectile->slotIndex >= 0 &&
                        projectile->reserved3 != 0 &&
                        projectile->ownerKind == PROJECTILE_OWNER_CREATURE &&
                        projectile->ownerIndex ==
                            ((int)source_group_thing << 2) &&
                        projectile->projectileSubtype ==
                            PROJECTILE_SUBTYPE_SLIME) {
                        matching_slime_slots[projectile_index] = 1u;
                    }
                }
                if (csb_v1_runtime_tick_v1(&runtime) != 1) {
                    fprintf(stderr,
                            "FAIL: original Atari runtime stopped while advancing its natural C14 to a visible cell\n");
                    csb_v1_runtime_cleanup(&runtime);
                    return 1;
                }
                for (projectile_index = 0;
                     projectile_index < runtime.last_timeline_dispatch.count;
                     ++projectile_index) {
                    const struct DM1_DispatchRecord_V1 *dispatch =
                        &runtime.last_timeline_dispatch.records[projectile_index];
                    if (dispatch->dispatchKind == DM1_DISPATCH_PROJECTILE &&
                        dispatch->eventType == DM1_EVENT_MOVE_PROJECTILE &&
                        dispatch->aux0 >= 0 &&
                        dispatch->aux0 < PROJECTILE_LIST_CAPACITY &&
                        matching_slime_slots[dispatch->aux0] &&
                        runtime.party_state.ChampionCount > 0 &&
                        (runtime.party_state.Champions[0].CurrentHealth <
                             hp_before_tick ||
                         runtime.party_state.Champions[0].PoisonDose >
                             poison_before_tick)) {
                        impact_tick = (int)(runtime.game_time -
                                            source_test_start_time);
                        hit_health_before = hp_before_tick;
                        hit_health_after =
                            runtime.party_state.Champions[0].CurrentHealth;
                        hit_poison_before = poison_before_tick;
                        hit_poison_after =
                            runtime.party_state.Champions[0].PoisonDose;
                        hit_seed_before = seed_before_tick;
                        hit_seed_after = runtime.csbwin_random_seed;
                        break;
                    }
                }
            }
        }
        if (raster_result != 1) {
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
    }
    {
        const int champion_count = runtime.party_state.ChampionCount;
        const int health_before = champion_count > 0
            ? runtime.party_state.Champions[0].CurrentHealth : 0;
        const int poison_before = champion_count > 0
            ? runtime.party_state.Champions[0].PoisonDose : 0;
        const uint32_t seed_before = runtime.csbwin_random_seed;
        for (i = 0; impact_tick < 0 && i < 64; ++i) {
            uint8_t matching_slime_slots[PROJECTILE_LIST_CAPACITY] = { 0 };
            struct ProjectileInstance_Compat projectile_before_tick[PROJECTILE_LIST_CAPACITY];
            int health_tick_before = champion_count > 0
                ? runtime.party_state.Champions[0].CurrentHealth : 0;
            int poison_tick_before = champion_count > 0
                ? runtime.party_state.Champions[0].PoisonDose : 0;
            const uint32_t seed_before_tick = runtime.csbwin_random_seed;
            const uint16_t wounds_before_tick = champion_count > 0
                ? runtime.party_state.Champions[0].Wounds : 0;
            int projectile_index;
            int matched_c49 = 0;
            for (projectile_index = 0;
                 projectile_index < PROJECTILE_LIST_CAPACITY;
                 ++projectile_index) {
                const struct ProjectileInstance_Compat *projectile =
                    &runtime.projectiles.entries[projectile_index];
                if (projectile->slotIndex >= 0 && projectile->reserved3 != 0 &&
                    projectile->ownerKind == PROJECTILE_OWNER_CREATURE &&
                    projectile->ownerIndex == ((int)source_group_thing << 2) &&
                    projectile->projectileSubtype == PROJECTILE_SUBTYPE_SLIME) {
                    matching_slime_slots[projectile_index] = 1u;
                    projectile_before_tick[projectile_index] = *projectile;
                }
            }
            if (csb_v1_runtime_tick_v1(&runtime) != 1) break;
            for (projectile_index = 0;
                 projectile_index < runtime.last_timeline_dispatch.count;
                 ++projectile_index) {
                const struct DM1_DispatchRecord_V1 *dispatch =
                    &runtime.last_timeline_dispatch.records[projectile_index];
                if (dispatch->dispatchKind == DM1_DISPATCH_PROJECTILE &&
                    dispatch->eventType == DM1_EVENT_MOVE_PROJECTILE &&
                    dispatch->aux0 >= 0 &&
                    dispatch->aux0 < PROJECTILE_LIST_CAPACITY &&
                    matching_slime_slots[dispatch->aux0]) {
                    matched_c49 = 1;
                    break;
                }
            }
            if (matched_c49 && champion_count > 0 &&
                (runtime.party_state.Champions[0].CurrentHealth < health_tick_before ||
                 runtime.party_state.Champions[0].PoisonDose > poison_tick_before)) {
                if (runtime.last_timeline_dispatch.count != 1 ||
                    projectile_index < 0 ||
                    projectile_index >= PROJECTILE_LIST_CAPACITY ||
                    !matching_slime_slots[projectile_index]) {
                    fprintf(stderr,
                            "FAIL: isolated Swamp Slime C49 impact had %d same-tick dispatches instead of one\n",
                            runtime.last_timeline_dispatch.count);
                    csb_v1_runtime_cleanup(&runtime);
                    return 1;
                }
                hit_projectile_before_tick =
                    projectile_before_tick[projectile_index];
                hit_projectile_snapshot_valid = 1;
                impact_tick = (int)(runtime.game_time - source_test_start_time);
                hit_health_before = health_tick_before;
                hit_health_after = runtime.party_state.Champions[0].CurrentHealth;
                hit_poison_before = poison_tick_before;
                hit_poison_after = runtime.party_state.Champions[0].PoisonDose;
                hit_seed_before = seed_before_tick;
                hit_seed_after = runtime.csbwin_random_seed;
                hit_wounds_before = wounds_before_tick;
                break;
            }
        }
        if (impact_tick < 0 || !runtime.csbwin_random_seed_valid ||
            !hit_projectile_snapshot_valid ||
            hit_seed_after == hit_seed_before) {
            fprintf(stderr,
                    "FAIL: original MINI.DAT Swamp Slime C04 0x%04x SLIME C14 did not hit the leader on its C49 event within 64 ticks (HP=%d->%d poison=%d->%d seed=%08x->%08x projectiles=%u)\n",
                    (unsigned int)source_group_thing,
                    health_before,
                    champion_count > 0 ? runtime.party_state.Champions[0].CurrentHealth : 0,
                    poison_before,
                    champion_count > 0 ? runtime.party_state.Champions[0].PoisonDose : 0,
                    seed_before, runtime.csbwin_random_seed,
                    (unsigned int)runtime.projectiles.count);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        {
            uint32_t expected_seed = 0;
            int poison_roll = -1;
            if (!source_atari_slime_impact_seed(
                    hit_seed_before, &hit_projectile_before_tick,
                    hit_wounds_before, &expected_seed, &poison_roll) ||
                expected_seed != hit_seed_after ||
                (poison_roll == 0 && hit_poison_after != hit_poison_before)) {
                fprintf(stderr,
                        "FAIL: Atari SLIME C49 source RNG mismatch (seed %08x -> %08x, expected %08x, poison roll %d, wounds %04x)\n",
                        hit_seed_before, hit_seed_after, expected_seed,
                        poison_roll, hit_wounds_before);
                csb_v1_runtime_cleanup(&runtime);
                return 1;
            }
        }
        printf("PASS: original MINI.DAT Swamp Slime C04 0x%04x SLIME C14 hit leader on its isolated C49 event after %d source tick(s); projectile E=%d A=%d assoc=%04x; HP=%d->%d poison=%d->%d G0349=%08x->%08x\n",
               (unsigned int)source_group_thing, impact_tick,
               hit_projectile_before_tick.kineticEnergy,
               hit_projectile_before_tick.attack,
               (unsigned int)(uint16_t)hit_projectile_before_tick.reserved1,
               hit_health_before, hit_health_after,
               hit_poison_before, hit_poison_after,
               hit_seed_before, hit_seed_after);
    }
    printf("PASS: original MINI.DAT Swamp Slime at level %d (%d,%d) "
           "created %u source C14 projectile(s) while party was at %d,%d\n",
           chosen_level, chosen_x, chosen_y,
           created_projectile_count, party_x, party_y);
    csb_v1_runtime_cleanup(&runtime);
    return 0;
}

static int run_real_mini_offparty_c37_probe(const char *save_path)
{
    CSB_V1_RuntimeProfile runtime;
    int offparty_groups = 0;
    int offparty_group_events = 0;
    int eligible_groups = 0;
    int attempted_events = 0;
    uint16_t active_groups_before;
    char save_md5[33];
    int level;
    int i;

    if (!save_path || !save_path[0]) return 77;
    csb_v1_runtime_init(&runtime, NULL);
    if (csb_v1_runtime_load_game_from_path(&runtime, save_path) !=
            CSB_V1_LOAD_OK || !runtime.dungeon_handle ||
        runtime.level_count < 2) {
        fprintf(stderr, "FAIL: original Atari MINI.DAT did not load for off-party C37 probe\n");
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    if (!asset_file_md5_hex(save_path, save_md5) ||
        strcmp(save_md5, "531ea104a2fbc2011ea73d11f274c57d") != 0) {
        fprintf(stderr, "FAIL: Atari MINI.DAT hash did not match the authenticated source (%s)\n",
                save_path);
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    /* Atari MINI.DAT does not encode the retail-media edition. Bind the
     * verified source save to the Atari ST 2.1 edition which owns its
     * DUNGEON.DAT rather than leaving runtime_load_game's neutral variant. */
    runtime.variant_id = CSB_V1_VARIANT_ST21_EN;
    if (!expect_original_group_type_and_cells(
            runtime.dungeon_handle, 0x1086u, 16u, 108u) ||
        !expect_original_group_type_and_cells(
            runtime.dungeon_handle, 0x1047u, 17u, 177u) ||
        !expect_original_group_type_and_cells(
            runtime.dungeon_handle, 0x1052u, 17u, 198u)) {
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    active_groups_before = runtime.active_group_state_count;
    for (level = 0; level < runtime.dungeon_handle->level_count; ++level) {
        int x;
        if (level == runtime.current_level) continue;
        for (x = 0; x < runtime.dungeon_handle->level_widths[level]; ++x) {
            int y;
            for (y = 0; y < runtime.dungeon_handle->level_heights[level]; ++y) {
                int thing = csb_v1_dungeon_get_first_thing(
                    runtime.dungeon_handle, level, x, y);
                int guard;
                for (guard = 0; guard < 128 && thing >= 0 &&
                     thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
                    int type = -1;
                    int size = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        runtime.dungeon_handle, (uint16_t)thing,
                        &type, NULL, &size);
                    if (!record || size < 2) {
                        csb_v1_runtime_cleanup(&runtime);
                        return 1;
                    }
                    if (type == CSB_V1_THING_TYPE_GROUP) ++offparty_groups;
                    thing = (int)((uint16_t)record[0] |
                                  ((uint16_t)record[1] << 8));
                }
            }
        }
    }
    for (i = 0; i < runtime.timeline_queue.eventCount; ++i) {
        const struct DM1_Event_V1 *event = &runtime.timeline_queue.events[
            runtime.timeline_queue.timeline[i]];
        const int map = (int)DM1_MAP_TIME_MAP(event->map_time);
        const int event_type = (int)event->type;
        if (map != runtime.current_level &&
            event_type >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
            event_type <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
            ++offparty_group_events;
        }
    }
    if (runtime.dungeon_handle->level_count != 11 ||
        runtime.current_level != 4 || runtime.party_x != 22 ||
        runtime.party_y != 18 || !runtime.csbwin_random_seed_valid ||
        offparty_groups != 145 || offparty_group_events != 13) {
        fprintf(stderr,
                "FAIL: authenticated Atari MINI.DAT state mismatch (maps=%d party-map=%d party=%d,%d groups=%d queued-offparty=%d)\n",
                runtime.dungeon_handle->level_count, runtime.current_level,
                (int)runtime.party_x, (int)runtime.party_y, offparty_groups,
                offparty_group_events);
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    printf("Original Atari MINI.DAT: maps=%d party-map=%d party=(%d,%d) "
           "game-time=%u variant=%d rng-valid=%d rng=%08x "
           "off-party-groups=%d queued-off-party-C29-C41=%d\n",
           runtime.dungeon_handle->level_count, runtime.current_level,
           (int)runtime.party_x, (int)runtime.party_y,
           (unsigned int)runtime.game_time, (int)runtime.variant_id,
           runtime.csbwin_random_seed_valid,
           (unsigned int)runtime.csbwin_random_seed, offparty_groups,
           offparty_group_events);

    /* F0435 restored the 13 original off-party group events above. Isolate
     * the following controlled F0209/F0202/F0267 probe from those events. */
    if (!dm1v1_event_queue_init(&runtime.timeline_queue, runtime.game_time) ||
        !dm1v1_event_queue_set_ordering_policy(
            &runtime.timeline_queue, DM1_EVENT_ORDER_PC34_MEDIA707)) {
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    for (level = 0; level < runtime.dungeon_handle->level_count; ++level) {
        int x;
        if (level == runtime.current_level) continue;
        for (x = 0; x < runtime.dungeon_handle->level_widths[level]; ++x) {
            int y;
            for (y = 0; y < runtime.dungeon_handle->level_heights[level]; ++y) {
                int thing = csb_v1_dungeon_get_first_thing(
                    runtime.dungeon_handle, level, x, y);
                int guard;
                for (guard = 0; guard < 128 && thing >= 0 &&
                     thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
                    int type = -1;
                    int size = 0;
                    const uint8_t *group = csb_v1_dungeon_get_thing_record(
                        runtime.dungeon_handle, (uint16_t)thing,
                        &type, NULL, &size);
                    if (!group || size < 2) {
                        csb_v1_runtime_cleanup(&runtime);
                        return 1;
                    }
                    if (type == CSB_V1_THING_TYPE_GROUP && size >= 16) {
                        struct DM1CreatureInfo_Compat creature_info;
                        const uint32_t saved_seed =
                            runtime.csbwin_random_seed;
                        const uint32_t expected_seed = saved_seed *
                            UINT32_C(0xbb40e62d) + UINT32_C(11);
                        const int direction =
                            csb_v1_runtime_main_random_mask(&runtime, 3);
                        static const int dx[4] = { 0, 1, 0, -1 };
                        static const int dy[4] = { -1, 0, 1, 0 };
                        const int next_x = x + dx[direction & 3];
                        const int next_y = y + dy[direction & 3];

                        runtime.csbwin_random_seed = saved_seed;
                        if (direction >= 0 &&
                            csb_v1_dungeon_get_square_type(
                                runtime.dungeon_handle, level,
                                next_x, next_y) == 1 &&
                            F0890d_ORCH_GetCreatureInfoPc34Compat(
                                (int)group[4], &creature_info)) {
                            struct DM1_Event_V1 event;
                            const uint16_t group_thing = (uint16_t)thing;
                            int tick;
                            int dispatched = 0;
                            int moved = 0;
                            ++eligible_groups;
                            memset(&event, 0, sizeof(event));
                            event.map_time = DM1_MAP_TIME_MAKE(
                                level, runtime.game_time);
                            event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
                            event.priority = (uint8_t)(
                                255u - creature_info.movementTicks);
                            event.b_mapX = (uint8_t)x;
                            event.b_mapY = (uint8_t)y;
                            if (csb_v1_runtime_add_timeline_event(
                                    &runtime, &event) < 0) {
                                csb_v1_runtime_cleanup(&runtime);
                                return 1;
                            }
                            ++attempted_events;
                            for (tick = 0; tick < 32 && !dispatched; ++tick) {
                                int dispatch_index;
                                if (csb_v1_runtime_tick_v1(&runtime) != 1) {
                                    csb_v1_runtime_cleanup(&runtime);
                                    return 1;
                                }
                                for (dispatch_index = 0;
                                     dispatch_index <
                                         runtime.last_timeline_dispatch.count;
                                     ++dispatch_index) {
                                    const struct DM1_DispatchRecord_V1 *record =
                                        &runtime.last_timeline_dispatch.records[
                                            dispatch_index];
                                    if (record->eventType ==
                                            DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                                        record->mapIndex == level &&
                                        record->mapX == x &&
                                        record->mapY == y) {
                                        dispatched = 1;
                                        break;
                                    }
                                }
                            }
                            if (!dispatched) {
                                csb_v1_runtime_cleanup(&runtime);
                                return 1;
                            }
                            moved = csb_v1_dungeon_get_first_thing(
                                runtime.dungeon_handle, level,
                                next_x, next_y) == group_thing;
                            if (moved) {
                                const struct DM1_Event_V1 *next_event = NULL;
                                uint32_t map_gap = (uint32_t)abs(
                                    level - runtime.current_level) << 4;
                                uint32_t movement_delay =
                                    (uint32_t)creature_info.movementTicks << 1;
                                uint32_t expected_delay = map_gap >
                                    movement_delay ? map_gap : movement_delay;
                                int queued_offparty_group_events = 0;
                                for (i = 0; i < runtime.timeline_queue.eventCount;
                                     ++i) {
                                    const int event_index =
                                        runtime.timeline_queue.timeline[i];
                                    const struct DM1_Event_V1 *queued;
                                    if (event_index < 0 || event_index >=
                                            DM1_EVENT_MAX_COUNT) continue;
                                    queued = &runtime.timeline_queue.events[
                                        event_index];
                                    if (queued->type ==
                                            DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                                        DM1_MAP_TIME_MAP(queued->map_time) ==
                                            (uint32_t)level) {
                                        ++queued_offparty_group_events;
                                        if (queued->b_mapX == next_x &&
                                            queued->b_mapY == next_y)
                                            next_event = queued;
                                    }
                                }
                                if (!next_event ||
                                    queued_offparty_group_events != 1 ||
                                    expected_delay == 0u ||
                                    DM1_MAP_TIME_TIME(next_event->map_time) !=
                                        runtime.game_time - 1u + expected_delay ||
                                    next_event->priority != (uint8_t)(
                                        255u - creature_info.movementTicks) ||
                                    runtime.csbwin_random_seed != expected_seed ||
                                    runtime.active_group_state_count !=
                                        active_groups_before) {
                                    csb_v1_runtime_cleanup(&runtime);
                                    return 1;
                                }
                                printf("PASS: original Atari MINI.DAT off-party C37 moved creature %u group 0x%04x on map %d from (%d,%d) to (%d,%d), consumed one saved-stream RNG draw, and queued C37 at +%u\n",
                                       (unsigned int)group[4],
                                       (unsigned int)group_thing, level, x, y,
                                       next_x, next_y, expected_delay);
                                {
                                    const uint32_t second_expected_seed =
                                        expected_seed * UINT32_C(0xbb40e62d) +
                                        UINT32_C(11);
                                    const uint32_t second_due =
                                        DM1_MAP_TIME_TIME(next_event->map_time);
                                    const uint32_t second_start_time =
                                        runtime.game_time;
                                    int second_dispatched = 0;
                                    int second_ticks = 0;
                                    int second_dispatch_x = next_x;
                                    int second_dispatch_y = next_y;
                                    int queued_after_second = 0;
                                    const struct DM1_Event_V1 *second_event = NULL;

                                    /* ReDMCSB GROUP.C:F0209 requeues the
                                     * off-party group as C37 after each
                                     * single random-direction step. Continue
                                     * from the authentic save RNG instead of
                                     * treating the first move as a complete
                                     * timeline proof. */
                                    while (!second_dispatched &&
                                           second_ticks <= (int)expected_delay + 2) {
                                        int dispatch_index;
                                        if (csb_v1_runtime_tick_v1(&runtime) != 1) {
                                            csb_v1_runtime_cleanup(&runtime);
                                            return 1;
                                        }
                                        ++second_ticks;
                                        for (dispatch_index = 0;
                                             dispatch_index < runtime.last_timeline_dispatch.count;
                                             ++dispatch_index) {
                                            const struct DM1_DispatchRecord_V1 *dispatch =
                                                &runtime.last_timeline_dispatch.records[dispatch_index];
                                            if (dispatch->eventType ==
                                                    DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                                                dispatch->mapIndex == level &&
                                                dispatch->mapX == next_x &&
                                                dispatch->mapY == next_y) {
                                                second_dispatched = 1;
                                                second_dispatch_x = dispatch->mapX;
                                                second_dispatch_y = dispatch->mapY;
                                                break;
                                            }
                                        }
                                    }
                                    for (i = 0; i < runtime.timeline_queue.eventCount; ++i) {
                                        const int event_index =
                                            runtime.timeline_queue.timeline[i];
                                        const struct DM1_Event_V1 *queued;
                                        if (event_index < 0 || event_index >=
                                                DM1_EVENT_MAX_COUNT) continue;
                                        queued = &runtime.timeline_queue.events[event_index];
                                        if (queued->type ==
                                                DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                                            DM1_MAP_TIME_MAP(queued->map_time) ==
                                                (uint32_t)level) {
                                            ++queued_after_second;
                                            second_event = queued;
                                        }
                                    }
                                    if (!second_dispatched ||
                                        second_ticks != (int)(second_due -
                                            second_start_time + 1u) ||
                                        runtime.csbwin_random_seed !=
                                            second_expected_seed ||
                                        runtime.active_group_state_count !=
                                            active_groups_before ||
                                        queued_after_second != 1 || !second_event ||
                                        second_event->priority != (uint8_t)(
                                            255u - creature_info.movementTicks) ||
                                        DM1_MAP_TIME_TIME(second_event->map_time) !=
                                            runtime.game_time - 1u + expected_delay) {
                                        fprintf(stderr,
                                                "FAIL: original Atari MINI.DAT off-party C37 chain dispatch=%d ticks=%d rng=%08x expected=%08x active=%u queued=%d\n",
                                                second_dispatched, second_ticks,
                                                (unsigned int)runtime.csbwin_random_seed,
                                                (unsigned int)second_expected_seed,
                                                (unsigned int)runtime.active_group_state_count,
                                                queued_after_second);
                                        csb_v1_runtime_cleanup(&runtime);
                                        return 1;
                                    }
                                    printf("PASS: original Atari MINI.DAT off-party C37 chain dispatched the requeued event at (%d,%d) after %d ticks, consumed exactly one further saved-stream RNG draw, and retained one future C37 at +%u\n",
                                           second_dispatch_x, second_dispatch_y,
                                           second_ticks, expected_delay);
                                }
                                csb_v1_runtime_cleanup(&runtime);
                                return 0;
                            }
                        }
                    }
                    thing = (int)((uint16_t)group[0] |
                                  ((uint16_t)group[1] << 8));
                }
            }
        }
    }
    printf("Off-party C37 probe candidates: eligible=%d attempted=%d\n",
           eligible_groups, attempted_events);
    csb_v1_runtime_cleanup(&runtime);
    fputs("FAIL: original Atari MINI.DAT had no off-party group with a successful source-selected C37 step\n",
          stderr);
    return 1;
}

static int append_authentic_c127_champion(
    const CSB_V1_DungeonData *dungeon, CSB_V1_RuntimeProfile *runtime)
{
    struct GameWorld_Compat query_world;
    struct ChampionMirrorCatalog_Compat catalog;
    struct ChampionState_Compat champion;
    uint8_t *snapshot;
    int i;
    int appended = 0;

    int snapshot_byte_count;

    if (!dungeon || !runtime || !dungeon->raw_data ||
        dungeon->raw_size < 2 || dungeon->raw_size > INT_MAX) return 0;
    /* Match M11's authenticated runtime-body query path: boot has already
     * verified the source checksum, and Atari's normalized runtime buffer
     * still carries that now-stale two-byte trailer. */
    snapshot_byte_count = dungeon->raw_size - 2;
    if (snapshot_byte_count <= 0) return 0;
    snapshot = (uint8_t *)malloc((size_t)snapshot_byte_count);
    if (!snapshot) return 0;
    memcpy(snapshot, dungeon->raw_data, (size_t)snapshot_byte_count);
    memset(&query_world, 0, sizeof(query_world));
    if (!F0882_WORLD_InitFromAuthenticatedRuntimeDungeonBodyBuffer_Compat(
            snapshot, snapshot_byte_count,
            (uint32_t)dungeon->ornament_random_seed, &query_world)) {
        free(snapshot);
        return 0;
    }
    free(snapshot);
    memset(&catalog, 0, sizeof(catalog));
    if (!query_world.things ||
        F0652_CHAMPION_BuildMirrorCatalog_Compat(
            query_world.things, &catalog) <= 0) {
        F0883_WORLD_Free_Compat(&query_world);
        return 0;
    }
    for (i = 0; i < catalog.count; ++i) {
        const int ordinal = catalog.records[i].mirrorOrdinal;
        memset(&champion, 0, sizeof(champion));
        if (F0675_CHAMPION_MirrorCatalogCopyRecord_Compat(
                &catalog, ordinal, &champion) &&
            F0634_CHAMPION_HasValidEncodedMirrorFields_Compat(&champion) &&
            csb_v1_runtime_append_mirror_candidate_source_compat(
                runtime, &champion) == 0 &&
            runtime->party_state_valid &&
            runtime->party_state.ChampionCount == 1 &&
            runtime->party_state.Champions[0].CurrentHealth > 0) {
            appended = 1;
            break;
        }
    }
    F0883_WORLD_Free_Compat(&query_world);
    return appended;
}

static int move_csb_party_forward_through_m11(
    CSB_V1_BootProfile *boot, int expected_x, int expected_y,
    int expected_direction)
{
    M11_GameViewState view;
    CSB_V1_RuntimeM11MirrorReceipt_PC34 mirror;
    CSB_V1_RuntimeProfile *runtime;
    M11_GameInputResult input_result;
    int moved;
    if (!boot || !boot->runtime.party_state_valid ||
        !boot->runtime.dungeon_handle) return 0;
    runtime = &boot->runtime;
    memset(&mirror, 0, sizeof(mirror));
    if (!csb_v1_boot_runtime_m11_mirror_receipt_pc34(boot, &mirror) ||
        !mirror.valid || !mirror.party.valid ||
        mirror.party.party.championCount < 1 ||
        !mirror.party.party.champions[0].present) return 0;
    M11_GameView_Init(&view);
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = boot;
    view.csbState.level_loaded = mirror.view.level_loaded;
    view.csbState.current_level = mirror.view.current_level;
    view.csbState.party_x = mirror.view.party_x;
    view.csbState.party_y = mirror.view.party_y;
    view.csbState.party_dir = mirror.view.party_dir;
    view.world.party = mirror.party.party;
    view.world.gameTick = (uint32_t)runtime->game_time;
    if (view.world.party.activeChampionIndex < 0)
        view.world.party.activeChampionIndex = 0;
    input_result = M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    moved = input_result != M11_GAME_INPUT_IGNORED &&
        runtime->party_x == expected_x && runtime->party_y == expected_y &&
        runtime->party_state.PartyMapX == expected_x &&
        runtime->party_state.PartyMapY == expected_y &&
        runtime->party_dir == expected_direction &&
        runtime->party_state.PartyDirection == (uint8_t)expected_direction;
    view.csbBootProfile = NULL;
    view.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    view.active = 0;
    M11_GameView_Shutdown(&view);
    if (!moved) {
        fprintf(stderr,
                "FAIL: authentic CSB M11 forward input did not move party to expected melee approach square %d,%d while preserving direction %d (result=%d actual=%d,%d direction=%d state=%d,%d,%d)\n",
                expected_x, expected_y, expected_direction, (int)input_result,
                (int)runtime->party_x, (int)runtime->party_y,
                (int)runtime->party_state.PartyMapX,
                (int)runtime->party_state.PartyMapY,
                (int)runtime->party_dir,
                (int)runtime->party_state.PartyDirection);
        return 0;
    }
    printf("PASS: authentic CSB M11 forward input moved the party to the original C04 approach square (%d,%d)\n",
           expected_x, expected_y);
    return 1;
}

/* ReDMCSB CHAMDRAW.C F0292/F0287 redraw the source bars after live combat
 * changes CHARDESC health. Check the production M11 frame against the source
 * mask compositor fed by a fresh runtime receipt. */
static int verify_authentic_atari_hud_after_damage(CSB_V1_BootProfile *boot)
{
    M11_GameViewState view;
    CSB_V1_RuntimeM11MirrorReceipt_PC34 mirror;
    CSB_V1_AtariHudChampionBars bars[4];
    unsigned char frame[320 * 200];
    unsigned char expected[320 * 200];
    unsigned int filled_rows;
    int x, y, ok = 0;

    if (!boot || !boot->runtime.party_state_valid ||
        boot->runtime.party_state.ChampionCount < 1 ||
        !boot->runtime.dungeon_handle) return 0;
    memset(&mirror, 0, sizeof(mirror));
    if (!csb_v1_boot_runtime_m11_mirror_receipt_pc34(boot, &mirror) ||
        !mirror.valid || !mirror.party.valid ||
        mirror.party.party.championCount < 1 ||
        !mirror.party.party.champions[0].present) return 0;
    if (mirror.party.party.champions[0].hp.maximum == 0u ||
        mirror.party.party.champions[0].hp.current >=
            mirror.party.party.champions[0].hp.maximum) {
        fprintf(stderr, "FAIL: authentic Atari C38 hit did not leave partial health for HUD capture\n");
        return 0;
    }

    M11_GameView_Init(&view);
    if (!M11_AssetLoader_InitCsbAtariStFromFile(
            &view.assetLoader, boot->graphics_path)) {
        fprintf(stderr, "FAIL: original Atari GRAPHICS.DAT did not open for HUD capture\n");
        goto done;
    }
    view.active = 1;
    view.assetsAvailable = 1;
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = boot;
    view.csbAtariStRuntimeHandoffComplete = 1u;
    view.csbStartupExpectedPackageIdentity = 1u;
    view.csbState.level_loaded = mirror.view.level_loaded;
    view.csbState.current_level = mirror.view.current_level;
    view.csbState.party_x = mirror.view.party_x;
    view.csbState.party_y = mirror.view.party_y;
    view.csbState.party_dir = mirror.view.party_dir;
    view.world.party = mirror.party.party;
    view.world.gameTick = (uint32_t)boot->runtime.game_time;
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(&view, frame, 320, 200);
    /* The 33 rows above the raster split use the second palette bank. */
    for (x = 0; x < 33 * 320; ++x) frame[x] &= 0x0fu;
    memcpy(expected, frame, sizeof(expected));
    memset(bars, 0, sizeof(bars));
    for (x = 0; x < mirror.party.party.championCount && x < 4; ++x) {
        const struct ChampionState_Compat *champion =
            &mirror.party.party.champions[x];
        bars[x].present = champion->present;
        bars[x].statistics_enabled = champion->present;
        bars[x].current[0] = champion->hp.current;
        bars[x].maximum[0] = champion->hp.maximum;
        bars[x].current[1] = champion->stamina.current;
        bars[x].maximum[1] = champion->stamina.maximum;
        bars[x].current[2] = champion->mana.current;
        bars[x].maximum[2] = champion->mana.maximum;
    }
    if (!csb_v1_atari_hud_draw_bar_graphs(expected, sizeof(expected), bars)) {
        fprintf(stderr, "FAIL: source Atari F0287 bar oracle rejected live champion stats\n");
        goto done;
    }
    for (y = 2; y < 27; ++y) {
        for (x = 46; x < 66; ++x) {
            const size_t offset = (size_t)y * 320u + (size_t)x;
            if (frame[offset] != expected[offset]) {
                fprintf(stderr,
                        "FAIL: authentic Atari HUD damage bar differs at (%d,%d): %u != %u\n",
                        x, y, (unsigned int)frame[offset],
                        (unsigned int)expected[offset]);
                goto done;
            }
        }
    }
    /* CSBWin CSBCode.cpp::DisplayCharacterDamage draws C015 at
     * (69*champion,0)..(+47,6), followed by the number. The small
     * indicator must not be centered in the entire status box. */
    {
        const M11_AssetSlot *damage = M11_AssetLoader_Load(&view.assetLoader, 15u);
        if (!boot->runtime.champion_display_damage[0] || !damage ||
            !damage->loaded || !damage->pixels || damage->width != 48u ||
            damage->height != 7u) {
            fprintf(stderr, "FAIL: authentic Atari C015 damage surface unavailable\n");
            goto done;
        }
        for (y = 0; y < 7; ++y) for (x = 0; x < 48; ++x) {
            const unsigned char color = damage->pixels[y * damage->width + x];
            /* Number glyphs are drawn over the source bitmap. */
            if (color == 10u || (x >= 13 && x < 38)) continue;
            if (frame[y * 320 + x] != color) {
                fprintf(stderr, "FAIL: Atari C015 damage is not at source screen origin (%d,%d)\n", x, y);
                goto done;
            }
        }
        puts("PASS: authentic Atari C015 damage uses source screen origin");
    }
    /* F0287 rounds the fixed point height up. A damaged champion can
     * still fill all 25 rows (e.g. 289/300); partial HP need not leave
     * a blank pixel row. */
    {
        const unsigned int scaled =
            ((unsigned int)mirror.party.party.champions[0].hp.current *
             1024u * 25u) / mirror.party.party.champions[0].hp.maximum;
        filled_rows = (scaled >> 10) + ((scaled & 1023u) != 0u);
    }
    if (filled_rows > 25u ||
        (filled_rows == 0u && frame[2u * 320u + 46u] != 12u) ||
        (filled_rows > 0u &&
         frame[(2u + 25u - filled_rows) * 320u + 46u] != 7u) ||
        (filled_rows > 0u && filled_rows < 25u &&
         frame[(1u + 25u - filled_rows) * 320u + 46u] != 12u)) {
        fprintf(stderr, "FAIL: authentic Atari F0287 health fill boundary is not the live partial value (health=%u/%u rows=%u top=%u boundary=%u)\n",
                (unsigned)mirror.party.party.champions[0].hp.current,
                (unsigned)mirror.party.party.champions[0].hp.maximum, filled_rows,
                (unsigned)frame[2u * 320u + 46u],
                filled_rows <= 25u ?
                    (unsigned)frame[(2u + 25u - filled_rows) * 320u + 46u] : 0u);
        goto done;
    }
    /* CHAMDRAW.C F0290/F0289 reads the selected CHARDESC, not a
     * potentially stale M11 mirror. Bind the real M653 and exercise the
     * production inventory compositor with an intentionally stale mirror. */
    {
        CSB_AtariStLoader loader;
        uint8_t font[M11_FONT_BITMAP_BYTES];
        int loaded;
        csb_atari_st_graphics_loader_init(&loader);
        loaded = csb_atari_st_graphics_loader_open(&loader, boot->graphics_path) &&
            loader.item_count == 563 &&
            csb_atari_st_graphics_loader_read_item(&loader, 0x22d, font,
                sizeof(font)) == (int)sizeof(font) &&
            M11_Font_LoadFromRawBitmap(&view.originalFont,
                M11_FONT_GRAPHIC_INDEX_LEGACY, font, sizeof(font));
        csb_atari_st_graphics_loader_close(&loader);
        if (!loaded) {
            fprintf(stderr, "FAIL: original Atari M653 unavailable for inventory values\n");
            goto done;
        }
        view.originalFontAvailable = 1;
        view.inventoryPanelActive = 1;
        view.dm1InventoryChampionOrdinal = 1;
        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(&view, frame, 320, 200);
        /* F0288 pads each number to three characters; F0289 prints the
         * slash separately at viewport x=73. Compare the actual native glyphs. */
        memcpy(expected, frame, sizeof(expected));
        {
            const struct ChampionState_Compat *champ = &mirror.party.party.champions[0];
            const unsigned current[3] = {champ->hp.current, champ->stamina.current / 10u, champ->mana.current};
            const unsigned maximum[3] = {champ->hp.maximum, champ->stamina.maximum / 10u, champ->mana.maximum};
            for (int field = 0; field < 3; ++field) {
                char cur[4], max[4];
                int top = 33 + 116 + 8 * field - 4;
                if (!CSB_ChampionPanel_FormatIntegerF0288((int)current[field], 1, 3, cur, sizeof(cur)) ||
                    !CSB_ChampionPanel_FormatIntegerF0288((int)maximum[field], 1, 3, max, sizeof(max))) goto done;
                for (int c = 0; c < 3; ++c) {
                    M11_Font_DrawChar(&view.originalFont, expected, 320, 200, 55 + 6*c, top, (unsigned char)cur[c], 13, 12, 1);
                    M11_Font_DrawChar(&view.originalFont, expected, 320, 200, 79 + 6*c, top, (unsigned char)max[c], 13, 12, 1);
                }
                M11_Font_DrawChar(&view.originalFont, expected, 320, 200, 73, top, '/', 13, 12, 1);
                for (int py = top; py < top + 6; ++py)
                    for (int px = 55; px < 97; ++px)
                        if (frame[py * 320 + px] != expected[py * 320 + px]) {
                            fprintf(stderr, "FAIL: Atari F0290 native glyph differs at (%d,%d)\n", px, py);
                            goto done;
                        }
            }
        }
        view.world.party.champions[0].hp.current =
            mirror.party.party.champions[0].hp.current == 1 ? 2 : 1;
        view.world.party.champions[0].stamina.current = 0;
        view.world.party.champions[0].mana.current = 0;
        memset(expected, 0, sizeof(expected));
        M11_GameView_Draw(&view, expected, 320, 200);
        for (y = 145; y < 167; ++y) {
            for (x = 55; x < 97; ++x) {
                size_t offset = (size_t)y * 320u + (size_t)x;
                if (frame[offset] != expected[offset]) {
                    fprintf(stderr, "FAIL: Atari F0290 inventory values depend on stale M11 party at (%d,%d)\n", x, y);
                    goto done;
                }
            }
        }
        printf("PASS: authentic Atari F0290 uses native party values despite stale M11 mirror\n");
    }
    /* CSBWin DisplayCharacterDamage draws C016 over the selected
     * champion's portrait, after the normal F0292 portrait pass. */
    {
        const M11_AssetSlot *damage = M11_AssetLoader_Load(&view.assetLoader, 16u);
        if (!boot->runtime.champion_display_damage[0] || !damage ||
            !damage->loaded || !damage->pixels || damage->width != 32u ||
            damage->height != 29u) {
            fprintf(stderr, "FAIL: authentic Atari C016 damage surface unavailable\n");
            goto done;
        }
        view.inventoryPanelActive = 1;
        view.dm1InventoryChampionOrdinal = 1;
        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(&view, frame, 320, 200);
        for (y = 0; y < 29; ++y) for (x = 0; x < 32; ++x) {
            unsigned char color = damage->pixels[y * 32 + x];
            /* F0623's text is overlaid on the source graphic. */
            if (color == 10u || (y >= 12 && y <= 18 && x >= 7 && x <= 27))
                continue;
            if (frame[y * 320 + x + 7] != color) {
                fprintf(stderr, "FAIL: Atari selected C016 overwritten at (%d,%d)\n", x, y);
                goto done;
            }
        }
        puts("PASS: Atari selected C016 is presented over the inventory portrait");
        view.inventoryPanelActive = 0;
    }
    printf("PASS: original Atari M11 HUD redraws source F0287 health %u/%u (%u/25 rows) after C38 damage\n",
           (unsigned int)mirror.party.party.champions[0].hp.current,
           (unsigned int)mirror.party.party.champions[0].hp.maximum,
           filled_rows);
    ok = 1;
done:
    view.csbBootProfile = NULL;
    view.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    view.active = 0;
    M11_GameView_Shutdown(&view);
    return ok;
}

static int verify_authentic_closed_door_cooldown(CSB_V1_BootProfile *boot)
{
    CSB_V1_RuntimeProfile *runtime = &boot->runtime;
    CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
    CSB_V1_RuntimeM11MirrorReceipt_PC34 mirror;
    M11_GameViewState view;
    static const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    int level = runtime->current_level, x, y, direction, row = -1;
    unsigned char actions[3];

    /* The PUNCH before this check may still be cooling down (F0330). */
    for (x = 0; x < 64 &&
         (runtime->party_state.Champions[0].Attributes & 0x0008u); ++x)
        (void)csb_v1_runtime_tick_v1(runtime);
    /* A controlled pose on the authentic map isolates F0407's closed-door
     * cooldown from movement and random combat outcomes. */
    for (level = 0; level < dungeon->level_count; ++level)
    for (x = 0; x < dungeon->level_widths[level]; ++x) {
        for (y = 0; y < dungeon->level_heights[level]; ++y) {
            int square = csb_v1_dungeon_get_raw_square(dungeon, level, x, y);
            int thing_type = -1;
            int thing;
            if (square < 0 || (square >> 5) != 4 || (square & 7) != 4) continue;
            thing = csb_v1_dungeon_get_first_thing(dungeon, level, x, y);
            if (thing < 0 || !csb_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)thing, &thing_type, NULL, NULL) ||
                thing_type != CSB_THING_TYPE_DOOR) continue;
            for (direction = 0; direction < 4; ++direction) {
                int px = x - dx[direction], py = y - dy[direction];
                if (csb_v1_dungeon_get_square_type(dungeon, level, px, py) != 1)
                    continue;
                runtime->current_level = level;
                runtime->party_x = px;
                runtime->party_y = py;
                runtime->party_dir = direction;
                runtime->party_state.PartyDirection = (uint8_t)direction;
                runtime->party_state.Champions[0].Direction = (uint8_t)direction;
                goto found_door;
            }
        }
    }
    fputs("FAIL: no authentic closed door with adjacent corridor\n", stderr);
    return 0;

found_door:
    memset(&mirror, 0, sizeof(mirror));
    if (!csb_v1_boot_runtime_m11_mirror_receipt_pc34(boot, &mirror) ||
        !mirror.valid || !mirror.party.valid) return 0;
    M11_GameView_Init(&view);
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = boot;
    view.csbState.level_loaded = mirror.view.level_loaded;
    view.csbState.current_level = mirror.view.current_level;
    view.csbState.party_x = mirror.view.party_x;
    view.csbState.party_y = mirror.view.party_y;
    view.csbState.party_dir = mirror.view.party_dir;
    view.world.party = mirror.party.party;
    view.world.gameTick = (uint32_t)runtime->game_time;
    runtime->action_area = CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
    if (M11_GameView_SetActingChampion(&view, 0) &&
        M11_GameView_GetActingActionIndices(&view, actions)) {
        for (int i = 0; i < 3; ++i)
            if (actions[i] == DM1_ACTION_KICK) row = i;
    }
    if (row < 0 || !M11_GameView_TriggerActionRow(&view, row) ||
        view.actionDisabledTicks[0] != 6) {
        fprintf(stderr, "FAIL: authentic closed-door KICK cooldown row=%d ticks=%u\n",
                row, (unsigned)view.actionDisabledTicks[0]);
        view.csbBootProfile = NULL;
        view.active = 0;
        M11_GameView_Shutdown(&view);
        return 0;
    }
    view.csbBootProfile = NULL;
    view.active = 0;
    M11_GameView_Shutdown(&view);
    puts("PASS: authentic closed-door KICK uses the six-tick F0407 cooldown");
    return 1;
}

static int verify_authentic_player_melee_damage(
    CSB_V1_BootProfile *boot)
{
    M11_GameViewState view;
    CSB_V1_RuntimeM11MirrorReceipt_PC34 mirror;
    CSB_V1_RuntimeProfile *runtime;
    CSB_V1_DungeonData *dungeon;
    unsigned char actions[3];
    int action_row = -1;
    int action_x, action_y, action_w, action_h;
    int row_x, row_y, row_w, row_h;
    unsigned int hp_before = 0u;
    unsigned int hp_after = 0u;
    int successful_damage_events = 0;
    uint16_t group_thing = THING_NONE;
    int group_x = -1;
    int group_y = -1;
    int party_x;
    int party_y;
    int dx = 0;
    int dy = 0;
    int attempt;

    /* ReDMCSB MENU.C F0389 (696), F0391 (803), F0407 (1197), and F0402
     * (992) own menu activation through melee resolution; PROJEXPL.C F0231
     * (1416) applies the creature damage. Drive those M11 pointer routes on
     * the authentic Atari C127/C04 records instead of calling the runtime
     * melee bridge directly. */
    if (!boot || !boot->runtime.party_state_valid ||
        !boot->runtime.dungeon_handle ||
        boot->runtime.party_state.ChampionCount < 1) return 0;
    runtime = &boot->runtime;
    dungeon = runtime->dungeon_handle;
    party_x = runtime->party_x;
    party_y = runtime->party_y;
    /* The monster C38 check above advances this same authentic runtime for
     * as many as 512 ticks. Group AI can move or kill the originally selected
     * C04 before the player-action route runs, so choose a currently live
     * adjacent source group for the combat probe instead of using stale map
     * coordinates from before that simulation. */
    if (!find_attackable_group_at_party_position(
            dungeon, runtime->current_level, party_x, party_y,
            &group_thing, &group_x, &group_y)) {
        fprintf(stderr,
                "FAIL: no live attackable C04 was adjacent to authentic Atari party position %d,%d for the M11 action probe\n",
                party_x, party_y);
        return 0;
    }
    dx = group_x - party_x;
    dy = group_y - party_y;
    if (dx == 0 && dy == -1) runtime->party_dir = 0;
    else if (dx == 1 && dy == 0) runtime->party_dir = 1;
    else if (dx == 0 && dy == 1) runtime->party_dir = 2;
    else if (dx == -1 && dy == 0) runtime->party_dir = 3;
    else {
        fprintf(stderr,
                "FAIL: authentic Atari combat probe party %d,%d is not adjacent to C04 %d,%d\n",
                party_x, party_y, group_x, group_y);
        return 0;
    }

    runtime->party_state.PartyDirection = (uint8_t)runtime->party_dir;
    /* F0407 targets the acting champion's Direction, which can differ from
     * the party direction. This probe constructs an adjacent facing pose. */
    runtime->party_state.Champions[0].Direction = (uint8_t)runtime->party_dir;
    memset(&mirror, 0, sizeof(mirror));
    if (!csb_v1_boot_runtime_m11_mirror_receipt_pc34(boot, &mirror) ||
        !mirror.valid || !mirror.party.valid ||
        mirror.party.party.championCount != 1 ||
        !mirror.party.party.champions[0].present) {
        fputs("FAIL: authentic C127 party did not produce the M11 input mirror\n",
              stderr);
        return 0;
    }
    M11_GameView_Init(&view);
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = boot;
    view.csbState.level_loaded = mirror.view.level_loaded;
    view.csbState.current_level = mirror.view.current_level;
    view.csbState.party_x = mirror.view.party_x;
    view.csbState.party_y = mirror.view.party_y;
    view.csbState.party_dir = mirror.view.party_dir;
    view.world.party = mirror.party.party;
    view.world.gameTick = (uint32_t)runtime->game_time;
    if (view.world.party.activeChampionIndex < 0)
        view.world.party.activeChampionIndex = 0;
    if (!M11_GameView_GetV1ActionIconCellZone(
            0, &action_x, &action_y, &action_w, &action_h) ||
        !M11_GameView_SetActingChampion(&view, 0) ||
        M11_GameView_GetActingChampionOrdinal(&view) != 1u ||
        !M11_GameView_GetActingActionIndices(&view, actions)) {
        fputs("FAIL: M11 Atari action set did not resolve the authentic C127 G0489 rows\n",
              stderr);
        view.csbBootProfile = NULL;
        view.active = 0;
        M11_GameView_Shutdown(&view);
        return 0;
    }
    M11_GameView_ClearActingChampion(&view);
    boot->runtime.action_area = CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
    for (int row = 0; row < 3; ++row) {
        if (actions[row] == DM1_ACTION_PUNCH) {
            action_row = row;
            break;
        }
    }
    if (action_row < 0 ||
        !M11_GameView_GetV1ActionMenuRowZone(
            action_row, &row_x, &row_y, &row_w, &row_h)) {
        fputs("FAIL: original CSB G0489 action set did not expose PUNCH in M11\n",
              stderr);
        view.csbBootProfile = NULL;
        view.active = 0;
        M11_GameView_Shutdown(&view);
        return 0;
    }
    for (attempt = 0; attempt < 24; ++attempt) {
        int group_type = -1;
        int group_size = 0;
        int creature_count;
        int creature;
        const uint8_t *group;
        if (attempt > 0) {
            int wait_guard = 0;
            while (view.actionDisabledTicks[0] > 0 && wait_guard++ < 256)
                (void)M11_GameView_AdvanceIdleTick(&view);
            if (view.actionDisabledTicks[0] > 0) {
                fputs("FAIL: authentic Atari CSB PUNCH cooldown did not expire through source idle ticks\n",
                      stderr);
                view.csbBootProfile = NULL;
                view.active = 0;
                M11_GameView_Shutdown(&view);
                return 0;
            }
        }
        group = csb_v1_dungeon_get_thing_record(
            dungeon, group_thing, &group_type, NULL, &group_size);
        if (!group || group_type != CSB_V1_THING_TYPE_GROUP ||
            group_size < 16) {
            fputs("FAIL: authentic Atari C04 disappeared before M11 PUNCH input\n",
                  stderr);
            view.csbBootProfile = NULL;
            view.active = 0;
            M11_GameView_Shutdown(&view);
            return 0;
        }
        creature_count = (int)(((uint16_t)group[14] |
                                ((uint16_t)group[15] << 8)) >> 5 & 0x03u) + 1;
        if (creature_count > 4) creature_count = 4;
        hp_before = 0u;
        for (creature = 0; creature < creature_count; ++creature)
            hp_before += (unsigned int)group[6 + creature * 2] |
                ((unsigned int)group[7 + creature * 2] << 8);

        if (M11_GameView_HandlePointerButton(
                &view, action_x + action_w / 2, action_y + action_h / 2,
                M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
            M11_GameView_GetActingChampionOrdinal(&view) != 1u ||
            M11_GameView_HandlePointerButton(
                &view, row_x + row_w / 2, row_y + row_h / 2,
                M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED) {
            fprintf(stderr,
                    "FAIL: M11 pointer route did not dispatch authentic CSB PUNCH attempt %d\n",
                    attempt + 1);
            view.csbBootProfile = NULL;
            view.active = 0;
            M11_GameView_Shutdown(&view);
            return 0;
        }

        group = csb_v1_dungeon_get_thing_record(
            dungeon, group_thing, &group_type, NULL, &group_size);
        hp_after = 0u;
        if (group && group_type == CSB_V1_THING_TYPE_GROUP) {
            if (group_size < 16) {
                fputs("FAIL: authentic Atari C04 record became truncated after M11 PUNCH\n",
                      stderr);
                view.csbBootProfile = NULL;
                view.active = 0;
                M11_GameView_Shutdown(&view);
                return 0;
            }
            creature_count = (int)(((uint16_t)group[14] |
                                    ((uint16_t)group[15] << 8)) >> 5 & 0x03u) + 1;
            if (creature_count > 4) creature_count = 4;
            for (creature = 0; creature < creature_count; ++creature)
                hp_after += (unsigned int)group[6 + creature * 2] |
                    ((unsigned int)group[7 + creature * 2] << 8);
        }
        if (hp_after < hp_before) {
            ++successful_damage_events;
            if (successful_damage_events >= 2) {
                printf("PASS: authentic Atari M11 action-menu PUNCH caused %d damage events against C04 0x%04x through pointer input; latest HP %u->%u after source cooldowns\n",
                       successful_damage_events,
                       (unsigned int)group_thing, hp_before, hp_after);
                view.csbBootProfile = NULL;
                view.active = 0;
                M11_GameView_Shutdown(&view);
                return 1;
            }
        }
    }

    fprintf(stderr,
            "FAIL: authentic Atari C127 M11 PUNCH input caused only %d damage events against adjacent C04 (latest HP %u->%u)\n",
            successful_damage_events,
            hp_before, hp_after);
    view.csbBootProfile = NULL;
    view.active = 0;
    M11_GameView_Shutdown(&view);
    return 0;
}

int main(int argc, char **argv)
{
    const char *source = getenv("FIRESTAFF_CSB_ATARI_STX");
    CSB_V1_BootProfile boot;
    CSB_V1_DungeonData *dungeon;
    CSB_V1_RuntimeProfile *runtime;
    int expected_groups;
    int initial_groups;
    int added_groups;
    int initial_level;
    int approach_start_x = 0;
    int approach_start_y = 0;
    int approach_direction = 0;
    int validated_maps = 0;
    int validated_groups = 0;
    int c37_dispatches = 0;
    uint16_t adjacent_group = 0u;
    int adjacent_group_x = 0;
    int adjacent_group_y = 0;
    int adjacent_party_x = 0;
    int adjacent_party_y = 0;
    int c38_damage_seen = 0;
    int c38_group_dispatches = 0;
    int last_c38_x = -1;
    int last_c38_y = -1;
    int i;

    if (argc == 2 && strcmp(argv[1], "--mini-offparty") == 0) {
        const char *mini_path = getenv("FIRESTAFF_CSB_ATARI_MINI");
        return run_real_mini_offparty_c37_probe(mini_path);
    }

    if (!source || !source[0]) {
        puts("SKIP: FIRESTAFF_CSB_ATARI_STX not set");
        return 77;
    }

    csb_v1_boot_profile_init(&boot);
    if (csb_v1_boot_scan_assets(&boot, source) != 0 ||
        (boot.variant_id != CSB_V1_VARIANT_ST20_EN &&
         boot.variant_id != CSB_V1_VARIANT_ST21_EN) ||
        csb_v1_boot_enter_game(&boot) != 0) {
        fprintf(stderr, "FAIL: supplied original Atari campaign did not boot\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }

    runtime = &boot.runtime;
    dungeon = (CSB_V1_DungeonData *)runtime->dungeon_handle;
    if (!dungeon || dungeon->level_count < 2 || dungeon->square_bytes != 1) {
        fprintf(stderr, "FAIL: original Atari campaign has no source map 1\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }

    /* Production boot must run MAIN.C F003's initial F0195 handoff itself.
     * Verify the authentic start map before this test deliberately moves the
     * party-map owner to map 1 below. */
    initial_level = runtime->current_level;
    initial_groups = count_source_groups_on_level(dungeon, initial_level);
    if (initial_groups < 0 ||
        runtime->active_group_state_count != (uint16_t)initial_groups ||
        count_events(runtime, DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
                     initial_level) != initial_groups) {
        fprintf(stderr,
                "FAIL: production Atari boot map %d group handoff expected=%d active=%u C37=%d\n",
                initial_level, initial_groups,
                (unsigned int)runtime->active_group_state_count,
                count_events(runtime, DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
                             initial_level));
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    if (csb_v1_runtime_tick_v1(runtime) != 1 ||
        csb_v1_runtime_tick_v1(runtime) != 1) {
        fprintf(stderr,
                "FAIL: production Atari boot map %d did not advance two ticks\n",
                initial_level);
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    {
        int dispatched = 0;
        for (i = 0; i < runtime->last_timeline_dispatch.count; ++i) {
            const struct DM1_DispatchRecord_V1 *record =
                &runtime->last_timeline_dispatch.records[i];
            if (record->eventType == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                record->mapIndex == initial_level) ++dispatched;
        }
        if (dispatched != initial_groups) {
            fprintf(stderr,
                    "FAIL: production Atari boot map %d dispatched %d/%d initial C37 events\n",
                    initial_level, dispatched, initial_groups);
            csb_v1_boot_cleanup(&boot);
            return 1;
        }
    }

    /* This test enters the authentic second map directly to exercise the
     * source F0195 map-load boundary without fabricating a dungeon, group,
     * creature, party, or timeline event. */
    runtime->current_level = 1;
    csb_v1_dungeon_set_current_level(1);
    expected_groups = count_source_groups_on_level(dungeon, 1);
    if (expected_groups <= 0) {
        fprintf(stderr,
                "FAIL: original Atari campaign map 1 has no readable C04 groups\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    if (!find_attackable_group_with_two_square_approach(
            dungeon, 1, &adjacent_group, &adjacent_group_x,
            &adjacent_group_y, &approach_start_x, &approach_start_y,
            &approach_direction, &adjacent_party_x, &adjacent_party_y)) {
        fprintf(stderr,
                "FAIL: original Atari map 1 has no attackable C04 with an open two-square approach\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    /* Select only the corridor endpoints from the original map. The final
     * approach square is reached through the production M11 input bridge
     * before F0195 activates the group AI. */
    runtime->party_x = approach_start_x;
    runtime->party_y = approach_start_y;
    runtime->party_dir = approach_direction;
    runtime->party_state.PartyMapX = approach_start_x;
    runtime->party_state.PartyMapY = approach_start_y;
    runtime->party_state.PartyDirection = (uint8_t)approach_direction;
    if (!append_authentic_c127_champion(dungeon, runtime)) {
        fprintf(stderr,
                "FAIL: original Atari DUNGEON.DAT C127 catalogue did not provide a live champion\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    if (!move_csb_party_forward_through_m11(
            &boot, adjacent_party_x, adjacent_party_y,
            approach_direction)) {
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    if (!source_group_types_match_all_map_metadata(
            dungeon, &validated_maps, &validated_groups)) {
        fprintf(stderr,
                "FAIL: an Atari C04 Type field does not match its map's allowed-creature table\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }

    added_groups = csb_v1_runtime_f0195_group_add_all_active_groups(runtime);
    if (added_groups != expected_groups ||
        runtime->active_group_state_count != (uint16_t)expected_groups ||
        count_events(runtime, DM1_EVENT_UPDATE_BEHAVIOR_GROUP, 1) !=
            expected_groups) {
        fprintf(stderr,
                "FAIL: authentic Atari map 1 group handoff expected=%d added=%d active=%u C37=%d\n",
                expected_groups, added_groups,
                (unsigned int)runtime->active_group_state_count,
                count_events(runtime, DM1_EVENT_UPDATE_BEHAVIOR_GROUP, 1));
        csb_v1_boot_cleanup(&boot);
        return 1;
    }

    /* F0180 schedules each group's first C37 at GameTime + 1. F0002
     * processes the source event heap before incrementing GameTime. */
    if (csb_v1_runtime_tick_v1(runtime) != 1 ||
        csb_v1_runtime_tick_v1(runtime) != 1) {
        fprintf(stderr, "FAIL: source runtime did not advance two game ticks\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    for (i = 0; i < runtime->last_timeline_dispatch.count; ++i) {
        const struct DM1_DispatchRecord_V1 *record =
            &runtime->last_timeline_dispatch.records[i];
        if (record->eventType == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
            record->mapIndex == 1) {
            ++c37_dispatches;
        }
    }
    if (c37_dispatches != expected_groups) {
        fprintf(stderr,
                "FAIL: authentic Atari map 1 dispatched %d/%d initial C37 events\n",
                c37_dispatches, expected_groups);
        csb_v1_boot_cleanup(&boot);
        return 1;
    }

    {
        int group_type = -1;
        int group_size = 0;
        const uint8_t *group_record = csb_v1_dungeon_get_thing_record(
            dungeon, adjacent_group, &group_type, NULL, &group_size);
        int attack_events = count_events(
            runtime, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 1) +
            count_events(runtime, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1, 1) +
            count_events(runtime, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_2, 1) +
            count_events(runtime, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3, 1);
        if (!group_record || group_type != CSB_V1_THING_TYPE_GROUP ||
            group_size < 16 || (group_record[14] & 0x0fu) != 6 ||
            attack_events == 0) {
            fprintf(stderr,
                    "FAIL: authentic Atari C04 at %d,%d adjacent to party %d,%d did not enter C6 and queue C38/C39 attacks (behavior=%d events=%d)\n",
                    adjacent_group_x, adjacent_group_y,
                    adjacent_party_x, adjacent_party_y,
                    group_record && group_size >= 16
                        ? (int)(group_record[14] & 0x0fu) : -1,
                    attack_events);
            csb_v1_boot_cleanup(&boot);
            return 1;
        }
    }

    for (i = 0; i < 512 && !c38_damage_seen; ++i) {
        int dispatch_index;
        if (csb_v1_runtime_tick_v1(runtime) != 1) {
            fprintf(stderr,
                    "FAIL: authentic Atari C38 attack timeline stopped before damage\n");
            csb_v1_boot_cleanup(&boot);
            return 1;
        }
        for (dispatch_index = 0;
             dispatch_index < runtime->last_timeline_dispatch.count;
             ++dispatch_index) {
            const struct DM1_DispatchRecord_V1 *record =
                &runtime->last_timeline_dispatch.records[dispatch_index];
            if (record->eventType == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
                record->mapIndex == 1) {
                ++c38_group_dispatches;
                last_c38_x = record->mapX;
                last_c38_y = record->mapY;
                if (record->mapX == adjacent_group_x &&
                    record->mapY == adjacent_group_y &&
                    runtime->party_state.Champions[0].CurrentHealth <
                        runtime->party_state.Champions[0].MaximumHealth) {
                    c38_damage_seen = 1;
                    break;
                }
            }
        }
    }
    if (!c38_damage_seen) {
        fprintf(stderr,
                "FAIL: authentic Atari C04 0x%04x entered C6 but no C38 damage reached the authentic C127 champion within 512 source ticks (health=%d maximum=%d c38-dispatches=%d last=%d,%d game-time=%u)\n",
                (unsigned int)adjacent_group,
                runtime->party_state.Champions[0].CurrentHealth,
                runtime->party_state.Champions[0].MaximumHealth,
                c38_group_dispatches, last_c38_x, last_c38_y,
                runtime->game_time);
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    if (!verify_authentic_atari_hud_after_damage(&boot)) {
        csb_v1_boot_cleanup(&boot);
        return 1;
    }

    /* ReDMCSB MENU.C F0402 selects the front C04 and PROJEXPL.C F0231
     * applies champion melee damage. Use the authentic map/group records and
     * C127 champion already loaded above; this specifically covers the
     * player-to-monster direction missing from the campaign attack check. */
    if (!verify_authentic_player_melee_damage(
            &boot)) {
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    if (!verify_authentic_closed_door_cooldown(&boot)) {
        csb_v1_boot_cleanup(&boot);
        return 1;
    }

    printf("PASS: %d authentic Atari maps contain %d C04 groups whose Type fields match their allowed-creature tables; production boot map %d admitted and dispatched %d initial C37 events; map 1 admitted %d groups and dispatched all initial C37 events; authentic C04 0x%04x at %d,%d entered C6 from adjacent test party pose %d,%d, queued C38/C39, and damaged authentic C127 champion %s to %d/%d HP\n",
           validated_maps, validated_groups, initial_level, initial_groups,
           expected_groups, (unsigned int)adjacent_group, adjacent_group_x,
           adjacent_group_y, adjacent_party_x, adjacent_party_y,
           runtime->party_state.Champions[0].Name,
           runtime->party_state.Champions[0].CurrentHealth,
           runtime->party_state.Champions[0].MaximumHealth);
    csb_v1_boot_cleanup(&boot);
    {
        const char *mini_path = getenv("FIRESTAFF_CSB_ATARI_MINI");
        if (mini_path && mini_path[0]) {
            return run_real_mini_ranged_projectile_probe(mini_path, &boot);
        }
    }
    return 0;
}
