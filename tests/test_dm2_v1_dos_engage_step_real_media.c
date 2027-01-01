/* The rope's command on authentic DOS dungeon squares: it moves the party onto
 * a pit and nothing else (SKULLWIN/c_engage.cpp:354-384), and the climb costs
 * stamina, not health (c_move.cpp:2489-2519). */
#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_actuator_event_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE3_BAK");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_EngageCommandRequest request = {0};
    DM2_V1_EngageCommandReceipt receipt;
    int x = -1, y = -1, ok = 0;
    FILE *media;
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); goto done; } } while (0)
    if (!archive || !save || !(media = fopen(archive, "rb"))) return 77;
    fclose(media);
    if (!strstr(save, "::")) {
        media = fopen(save, "rb");
        if (!media) return 77;
        fclose(media);
    }
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate &&
        dm2_v1_game_load_runtime_session_candidate_change_current_map_to(candidate, 3));
    {
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(launch.profile);
        DM2_V1_CmdstrEntryReceipt field;
        REQUIRE(dm2_v1_query_cmdstr_entry_receipt(loader, 21, 45, 8, 2, &field) &&
                field.found && field.value == 10);
        for (int key = 16; key <= 17; ++key)
            REQUIRE(dm2_v1_query_cmdstr_entry_receipt(loader, 21, 45, 8, key, &field) &&
                    !field.found);
    }
    /* Find two consecutive plain floors, with an empty destination chain. */
    for (int xx = 1; xx < candidate->dungeon.level_widths[3] - 1 && x < 0; ++xx)
        for (int yy = 2; yy < candidate->dungeon.level_heights[3] - 1; ++yy) {
            if (dm2_v1_dungeon_get_square_type(&candidate->dungeon, 3, xx, yy) == 1 &&
                dm2_v1_dungeon_get_square_type(&candidate->dungeon, 3, xx, yy-1) == 1 &&
                dm2_v1_dungeon_get_first_thing(&candidate->dungeon, 3, xx, yy) < 0 &&
                dm2_v1_dungeon_get_first_thing(&candidate->dungeon, 3, xx, yy-1) < 0 &&
                dm2_v1_get_creature_at(&candidate->record_pools, &candidate->dungeon,
                                      3, xx, yy-1) == DM2_V1_RECORD_HANDLE_NULL) {
                x = xx; y = yy; break;
            }
        }
    REQUIRE(x >= 0);
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    dm2_v1_runtime_set_position(3, x, y, 0);
    request.hero_index = 0;
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.cmd.action_id = 10;
    request.cmd.power_base = 12;
    request.cmd.skill_exp = 8;
    /* Plain floor takes no rope. */
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            !receipt.stepped_forward && !receipt.fail_closed);
    REQUIRE(dm2_v1_runtime_get_party_x() == x && dm2_v1_runtime_get_party_y() == y);
    {
        int before[4][6], after[4][6], map, xx, yy, dir;
        int level = -1, px = -1, py = -1;
        /* An open pit with free floor to the south and no pit under it. */
        for (int map = 0; map < candidate->dungeon.level_count && level < 0; ++map) {
            const DM2_V1_DungeonData *dungeon = &candidate->dungeon;
            for (int xx = 1; xx < dungeon->level_widths[map] - 1 && level < 0; ++xx)
                for (int yy = 1; yy < dungeon->level_heights[map] - 1; ++yy) {
                    int tx, ty, under, tile;
                    if ((dm2_v1_dungeon_get_tile_raw(dungeon, map, xx, yy) & 0xf8) != 0x48 ||
                        (dm2_v1_dungeon_get_tile_raw(dungeon, map, xx, yy+1) & 0xf0) != 0x20 ||
                        dm2_v1_get_creature_at(&candidate->record_pools, dungeon,
                                               map, xx, yy) != DM2_V1_RECORD_HANDLE_NULL)
                        continue;
                    for (under = 0; under < dungeon->level_count; ++under) {
                        if (dungeon->map_level_number[under] !=
                            dungeon->map_level_number[map] + 1) continue;
                        tx = xx + dungeon->map_offset_x[map] - dungeon->map_offset_x[under];
                        ty = yy + dungeon->map_offset_y[map] - dungeon->map_offset_y[under];
                        if (tx < 0 || ty < 0 || tx >= dungeon->level_widths[under] ||
                            ty >= dungeon->level_heights[under]) continue;
                        tile = dm2_v1_dungeon_get_tile_raw(dungeon, under, tx, ty);
                        if ((tile >> 5) != 1) continue;
                        level = map; px = xx; py = yy;
                        break;
                    }
                    if (level >= 0) break;
                }
        }
        REQUIRE(level >= 0);
        dm2_v1_runtime_set_position(level, px, py + 1, 0);
        for (int i = 0; i < 4; ++i)
            REQUIRE(dm2_v1_runtime_get_hero_vitals(i, before[i]));
        REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
                receipt.stepped_forward && !receipt.fail_closed);
        REQUIRE(dm2_v1_runtime_get_party_pose(&map, &xx, &yy, &dir) &&
                map != level);
        for (int i = 0; i < 4; ++i) {
            REQUIRE(dm2_v1_runtime_get_hero_vitals(i, after[i]));
            REQUIRE(after[i][0] == before[i][0]);
            REQUIRE(before[i][0] == 0 || after[i][2] < before[i][2]);
        }
    }
    /* Facing the same tile from one square behind is tested separately by
     * placing the party immediately south of the first non-floor tile. */
    x = -1; y = -1;
    for (int xx = 1; xx < candidate->dungeon.level_widths[3] - 1 && x < 0; ++xx)
        for (int yy = 1; yy < candidate->dungeon.level_heights[3] - 1; ++yy)
            if (dm2_v1_dungeon_get_square_type(&candidate->dungeon, 3, xx, yy) == 0 &&
                dm2_v1_dungeon_get_square_type(&candidate->dungeon, 3, xx, yy+1) == 1) {
                x = xx; y = yy+1; break;
            }
    REQUIRE(x >= 0);
    dm2_v1_runtime_set_position(3, x, y, 0);
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            !receipt.stepped_forward && !receipt.fail_closed &&
            receipt.hand_cooldown_delay == 0);
    REQUIRE(dm2_v1_runtime_get_party_x() == x && dm2_v1_runtime_get_party_y() == y);
    /* Seed only the live DB3 copy on an authentic single-sensor floor.
     * The archive and dungeon bytes remain unchanged. Action 3 emits its
     * inverse transition value for both arrival and departure. */
    {
        const DM2_V1_DungeonData *dungeon = NULL;
        const DM2_V1_RecordPoolSet *pools = NULL;
        const DM2_V1_AssetLoader *loader = NULL;
        uint8_t *sensor = NULL;
        int sx = -1, sy = -1;
        DM2_V1_SourceTimer before[DM2_V1_SOURCE_TIMER_MAX];
        DM2_V1_SourceTimer after[DM2_V1_SOURCE_TIMER_MAX];
        uint16_t before_ids[DM2_V1_SOURCE_TIMER_MAX];
        uint16_t after_ids[DM2_V1_SOURCE_TIMER_MAX];
        REQUIRE(dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) && dungeon && pools && loader);
        for (int xx = 1; xx < dungeon->level_widths[3] - 1 && !sensor; ++xx)
            for (int yy = 1; yy < dungeon->level_heights[3] - 1; ++yy) {
                uint16_t root, north, south;
                const DM2_V1_SksaveMapOwner *owner = &candidate->sksave_map_owner;
                size_t base = owner->map_tile_offsets[3] +
                    (size_t)xx * dungeon->level_heights[3];
                int16_t next;
                if (base + (size_t)yy + 1 >= owner->map_tiles_size ||
                    !dm2_v1_sksave_map_owner_tile_record_link(owner, 3, xx, yy, &root) ||
                    !dm2_v1_sksave_map_owner_tile_record_link(owner, 3, xx, yy-1, &north) ||
                    !dm2_v1_sksave_map_owner_tile_record_link(owner, 3, xx, yy+1, &south) ||
                    dm2_v1_record_handle_pool((int16_t)root) != 3 ||
                    (owner->map_tiles[base + yy] >> 5) != 1 ||
                    (owner->map_tiles[base + yy-1] >> 5) != 1 ||
                    (owner->map_tiles[base + yy+1] >> 5) != 1 ||
                    north != 0xfffeu || south != 0xfffeu ||
                    !dm2_v1_record_pool_next_link(pools, (int16_t)root, &next) ||
                    (uint16_t)next != 0xfffeu) continue;
                sensor = dm2_v1_record_pool_address_mut(
                    (DM2_V1_RecordPoolSet *)pools, (int16_t)root);
                if (sensor) { sx = xx; sy = yy; break; }
            }
        REQUIRE(sensor && sx >= 0);
        sensor[2] = (uint8_t)((sensor[2] & 0x80u) | 1u);
        sensor[3] = 0;
        sensor[4] = 24u; /* action 3, no inversion or sound */
        sensor[5] = 0;
        dm2_v1_runtime_set_position(3, sx, sy + 1, 0);
        for (int arriving = 1; arriving >= 0; --arriving) {
            size_t n_before = dm2_v1_runtime_copy_source_timers(
                before, before_ids, DM2_V1_SOURCE_TIMER_MAX);
            size_t n_after;
            int new_sensor_timers = 0;
            /* A closed pit takes the party like a floor. */
            {
                DM2_V1_DungeonData *live = (DM2_V1_DungeonData *)dungeon;
                const int ty = sy - !arriving;
                const int raw = dm2_v1_dungeon_get_tile_raw(live, 3, sx, ty);
                REQUIRE(raw >= 0);
                (void)dm2_v1_dungeon_set_tile_raw(live, 3, sx, ty,
                                                  (raw & 0x10) | 0x40);
            }
            REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
                    receipt.stepped_forward && !receipt.fail_closed);
            REQUIRE(dm2_v1_runtime_get_party_x() == sx &&
                    dm2_v1_runtime_get_party_y() == sy - !arriving);
            n_after = dm2_v1_runtime_copy_source_timers(
                after, after_ids, DM2_V1_SOURCE_TIMER_MAX);
            REQUIRE(n_after == n_before + 1);
            for (size_t i = 0; i < n_after; ++i) {
                int existing = 0;
                for (size_t j = 0; j < n_before; ++j)
                    if (after_ids[i] == before_ids[j]) existing = 1;
                if (!existing && after[i].type == 0x04u &&
                    ((after[i].ticks_and_map >> 24) == 3u) &&
                    (((uint16_t)after[i].value_b >> 8) ==
                        (unsigned)(arriving ? 0 : 1)))
                    ++new_sensor_timers;
            }
            REQUIRE(new_sensor_timers == 1);
        }
    }
    puts("PASS: the rope climbs down a pit unhurt, not floor or wall, and works sensors");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
