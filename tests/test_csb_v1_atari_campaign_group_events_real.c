#include "csb_v1_boot.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_creature_ai_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "asset_find_by_hash.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int find_adjacent_attackable_group(
    const CSB_V1_DungeonData *dungeon, int level,
    uint16_t *out_group_thing, int *out_group_x, int *out_group_y,
    int *out_party_x, int *out_party_y)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    int x;
    int y;

    if (!dungeon || !out_group_thing || !out_group_x || !out_group_y ||
        !out_party_x || !out_party_y) return 0;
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
                    int direction;
                    /* F0195 resets attack/dead/approach groups before their
                     * initial C37.  A wandering/approaching original C04 is
                     * therefore suitable for a source-authentic attack probe. */
                    if ((behavior == 0 || behavior == 2 || behavior == 3 ||
                         behavior >= 4) &&
                        CREATURE_GetProfile_Compat((int)record[4]) &&
                        CREATURE_GetProfile_Compat((int)record[4])->attackTicks != 255 &&
                        CREATURE_GetProfile_Compat((int)record[4])->baseAttack > 0) {
                        for (direction = 0; direction < 4; ++direction) {
                            const int party_x = x + dx[direction];
                            const int party_y = y + dy[direction];
                            if (csb_v1_dungeon_get_square_type(
                                    dungeon, level, party_x, party_y) != 1)
                                continue;
                            *out_group_thing = (uint16_t)thing;
                            *out_group_x = x;
                            *out_group_y = y;
                            *out_party_x = party_x;
                            *out_party_y = party_y;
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

static int run_real_mini_ranged_projectile_probe(const char *save_path)
{
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData *dungeon;
    int chosen_level = -1;
    int chosen_x = -1;
    int chosen_y = -1;
    int party_x = -1;
    int party_y = -1;
    uint16_t chosen_thing = THING_NONE;
    int chosen_type = -1;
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
                        (record[4] == CREATURE_TYPE_SWAMP_SLIME ||
                         record[4] == CREATURE_TYPE_WIZARD_EYE)) {
                        static const int dx[4] = {0, 1, 0, -1};
                        static const int dy[4] = {-1, 0, 1, 0};
                        int direction;
                        for (direction = 0; direction < 4; ++direction) {
                            const int candidate_x = x + dx[direction] * 2;
                            const int candidate_y = y + dy[direction] * 2;
                            if (csb_v1_dungeon_get_square_type(
                                    dungeon, level, x + dx[direction],
                                    y + dy[direction]) != 1 ||
                                csb_v1_dungeon_get_square_type(
                                    dungeon, level, candidate_x,
                                    candidate_y) != 1) continue;
                            chosen_thing = (uint16_t)thing;
                            chosen_type = record[4];
                            chosen_level = level;
                            chosen_x = x;
                            chosen_y = y;
                            party_x = candidate_x;
                            party_y = candidate_y;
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
    runtime.party_x = party_x;
    runtime.party_y = party_y;
    runtime.party_state.PartyMapX = party_x;
    runtime.party_state.PartyMapY = party_y;
    csb_v1_dungeon_set_current_level(chosen_level);
    if (csb_v1_runtime_f0195_group_add_all_active_groups(&runtime) < 1) {
        fprintf(stderr,
                "FAIL: source F0195 did not activate ranged C04 at level %d (%d,%d)\n",
                chosen_level, chosen_x, chosen_y);
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    for (i = 0; i < 512 && runtime.projectiles.count == 0; ++i) {
        if (csb_v1_runtime_tick_v1(&runtime) != 1) {
            fprintf(stderr,
                    "FAIL: source runtime stopped during ranged-monster probe\n");
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
    }
    if (runtime.projectiles.count == 0) {
        fprintf(stderr,
                "FAIL: original creature type %d at level %d (%d,%d) did not create C14\n",
                chosen_type, chosen_level, chosen_x, chosen_y);
        csb_v1_runtime_cleanup(&runtime);
        return 1;
    }
    printf("PASS: original MINI.DAT creature type %d at level %d (%d,%d) "
           "created %u source C14 projectile(s) while party was at %d,%d\n",
           chosen_type, chosen_level, chosen_x, chosen_y,
           (unsigned int)runtime.projectiles.count, party_x, party_y);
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
        const struct DM1_Event_V1 *event =
            &runtime.timeline_queue.events[i];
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
        offparty_groups != 145 || offparty_group_events != 0) {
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

    /* A real save retains its original dungeon, party, creatures, RNG state,
     * and current game time. Inject only the single off-party C37 trigger so
     * the production F0209/F0202/F0267 path can be observed independently of
     * a new-game C127 mirror-catalog requirement. */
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
    int party_x = -1;
    int party_y = -1;
    int dx = group_x - party_x;
    int dy = group_y - party_y;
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
    /* The monster C38 check above advances this same authentic runtime for
     * as many as 512 ticks. Group AI can move or kill the originally selected
     * C04 before the player-action route runs, so choose a currently live
     * adjacent source group for the combat probe instead of using stale map
     * coordinates from before that simulation. */
    if (!find_adjacent_attackable_group(
            dungeon, runtime->current_level, &group_thing,
            &group_x, &group_y, &party_x, &party_y)) {
        fputs("FAIL: authentic Atari campaign had no live adjacent C04 for the M11 action probe\n",
              stderr);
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

    runtime->party_x = party_x;
    runtime->party_y = party_y;
    runtime->party_state.PartyMapX = party_x;
    runtime->party_state.PartyMapY = party_y;
    runtime->party_state.PartyDirection = (uint8_t)runtime->party_dir;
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
    if (!find_adjacent_attackable_group(
            dungeon, 1, &adjacent_group, &adjacent_group_x,
            &adjacent_group_y, &adjacent_party_x, &adjacent_party_y)) {
        fprintf(stderr,
                "FAIL: original Atari map 1 has no C04 adjacent to an open square for an AI probe\n");
        csb_v1_boot_cleanup(&boot);
        return 1;
    }
    /* Use the authentic map and C04 records, adding only the minimum live
     * party presence needed for F0209 to perceive the party during C37. */
    runtime->party_x = adjacent_party_x;
    runtime->party_y = adjacent_party_y;
    if (!append_authentic_c127_champion(dungeon, runtime)) {
        fprintf(stderr,
                "FAIL: original Atari DUNGEON.DAT C127 catalogue did not provide a live champion\n");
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

    /* ReDMCSB MENU.C F0402 selects the front C04 and PROJEXPL.C F0231
     * applies champion melee damage. Use the authentic map/group records and
     * C127 champion already loaded above; this specifically covers the
     * player-to-monster direction missing from the campaign attack check. */
    if (!verify_authentic_player_melee_damage(
            &boot)) {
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
            return run_real_mini_ranged_projectile_probe(mini_path);
        }
    }
    return 0;
}
