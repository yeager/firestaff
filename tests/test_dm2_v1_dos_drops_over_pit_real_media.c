/* What a dying creature leaves goes through MOVE_RECORD_TO
 * (SKULLWIN/c_record.cpp:1651 and 1724), so over an open pit it falls to the
 * level below. Original DOS SKSAVE3.bak supplies the level, its pit and the
 * bat. In memory the bat is put over the pit with one hit point and a loose
 * thing to carry, and the party stands beside it. */
#include "dm2_v1_boot.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_spell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LEVEL = 43, BAT = 35, PIT_X = 11, PIT_Y = 6 };

static int readable(const char *path)
{
    FILE *file = path ? fopen(path, "rb") : NULL;
    if (!file) return 0;
    fclose(file);
    return 1;
}

/* Is this record on the square? */
static int holds(const DM2_V1_DungeonData *dungeon, int map, int x, int y,
                 int16_t handle)
{
    int cursor = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (int step = 0; cursor >= 0 && cursor < 0xfffe && step < 256; ++step) {
        int type = -1, size = 0;
        const uint8_t *record = dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)cursor, &type, NULL, &size);
        if (!record || size < 2) break;
        if (((cursor ^ handle) & 0x3fff) == 0) return 1;
        cursor = dm2_v1_dungeon_read_record_u16(dungeon, record);
    }
    return 0;
}

static int find(const DM2_V1_DungeonData *dungeon, int map, int16_t handle,
                int *at_x, int *at_y)
{
    for (int y = 0; y < dungeon->level_heights[map]; ++y)
        for (int x = 0; x < dungeon->level_widths[map]; ++x)
            if (holds(dungeon, map, x, y, handle)) {
                *at_x = x;
                *at_y = y;
                return 1;
            }
    return 0;
}

/* Hand the creature a thing that lies alone on a square. */
static int16_t give_a_thing(DM2_V1_GameLoadRuntimeSessionCandidate *game,
                            int16_t creature)
{
    DM2_V1_DungeonData *dungeon = &game->dungeon;
    uint8_t *owner = dm2_v1_record_pool_address_mut(&game->record_pools,
                                                    creature);
    for (int map = 0; owner && map < dungeon->level_count; ++map)
        for (int y = 0; y < dungeon->level_heights[map]; ++y)
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                const int first = dm2_v1_dungeon_get_first_thing(dungeon, map,
                                                                 x, y);
                const int pool = (first >> 10) & 15;
                int16_t next;
                if (first < 0 || first >= 0xfffe || pool < 5 || pool > 13 ||
                    !dm2_v1_record_pool_next_link(&game->record_pools,
                                                  (int16_t)first, &next) ||
                    next != DM2_V1_RECORD_HANDLE_END ||
                    dm2_v1_dungeon_set_first_thing(dungeon, map, x, y,
                                                   0xfffeu)) continue;
                owner[2] = (uint8_t)first;
                owner[3] = (uint8_t)(first >> 8);
                return (int16_t)first;
            }
    return DM2_V1_RECORD_HANDLE_NULL;
}

/* From the end of the list of its own square to the pit. */
static int put_over_pit(DM2_V1_GameLoadRuntimeSessionCandidate *game,
                        int16_t bat, int x, int y)
{
    DM2_V1_DungeonData *dungeon = &game->dungeon;
    uint8_t *record = dm2_v1_record_pool_address_mut(&game->record_pools, bat);
    int16_t at = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, LEVEL, x, y);
    int16_t head;
    if (!record || record[0] != 0xfeu || record[1] != 0xffu ||
        dm2_v1_dungeon_get_tile_raw(dungeon, LEVEL, PIT_X, PIT_Y) != 0x58)
        return 0;
    if (((at ^ bat) & 0x3fff) == 0) {
        if (dm2_v1_dungeon_set_first_thing(dungeon, LEVEL, x, y, 0xfffeu))
            return 0;
    } else {
        uint8_t *before;
        int16_t next;
        for (;;) {
            if (!dm2_v1_record_pool_next_link(&game->record_pools, at, &next) ||
                DM2_V1_RECORD_HANDLE_IS_NONE(next)) return 0;
            if (((next ^ bat) & 0x3fff) == 0) break;
            at = next;
        }
        before = dm2_v1_record_pool_address_mut(&game->record_pools, at);
        before[0] = 0xfeu;
        before[1] = 0xffu;
    }
    record[6] = 1;
    record[7] = 0;
    head = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, LEVEL, PIT_X,
                                                   PIT_Y);
    return dm2_v1_record_pool_append_to_list(&game->record_pools, &head,
                                             bat) &&
        dm2_v1_dungeon_set_first_thing(dungeon, LEVEL, PIT_X, PIT_Y,
                                       (uint16_t)head) == 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE3_BAK");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSpellCastReceipt cast = {0};
    DM2_V1_CreatureScheduleReceipt schedule = {0};
    DM2_V1_RuntimeMissileImpactReceipt impact = {0};
    DM2_V1_RuntimeCreatureDamageReceipt wound = {0};
    DM2_V1_DungeonData *dungeon;
    const uint8_t runes[4] = {0x60 /* Lo, power 1 */, DM2_RUNE_FUL,
                              DM2_RUNE_IR, 0};
    int16_t bat = DM2_V1_RECORD_HANDLE_NULL, thing;
    int stage = 0, ok = 0, x = -1, y = -1;
    int below = -1, lx = -1, ly = -1;
#define REQUIRE(cond) do { if (!(cond)) goto done; } while (0)
    if (!archive || !save || !readable(archive)) return 77;
    stage = 1;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
        launch.profile && dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate && candidate->party.heros_in_party >= 4);
    stage = 2;
    for (int ty = 0; x < 0 && ty < candidate->dungeon.level_heights[LEVEL];
         ++ty)
        for (int tx = 0; x < 0 && tx < candidate->dungeon.level_widths[LEVEL];
             ++tx) {
            const uint8_t *record;
            bat = dm2_v1_get_creature_at(&candidate->record_pools,
                                         &candidate->dungeon, LEVEL, tx, ty);
            if (!DM2_V1_RECORD_HANDLE_IS_NONE(bat) &&
                (record = dm2_v1_record_pool_address(
                     &candidate->record_pools, bat)) != NULL &&
                record[4] == BAT) {
                x = tx;
                y = ty;
            }
        }
    REQUIRE(x >= 0 && put_over_pit(candidate, bat, x, y));
    thing = give_a_thing(candidate, bat);
    REQUIRE(!DM2_V1_RECORD_HANDLE_IS_NONE(thing));
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
        candidate, LEVEL));
    candidate->party.hero[3].skill[0][3] = 65536;
    candidate->party.hero[3].curMP = 999;
    candidate->party.hero[3].maxMP = 999;
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    stage = 3;
    dungeon = (DM2_V1_DungeonData *)launch.profile->dungeon_data;
    dm2_v1_runtime_set_position(LEVEL, PIT_X - 1, PIT_Y, 1);
    REQUIRE(dm2_v1_runtime_activate_action_hand(3, 0));
    for (int tick = 0; tick < 200 && !wound.lethal; ++tick) {
        /* The source fails some casts at random. */
        if (tick % 10 == 0 &&
            dm2_v1_runtime_set_spell_runes(3, runes, 3))
            (void)dm2_v1_runtime_cast_spell_player(3, 0, &cast);
        dm2_v1_runtime_tick();
        if (!impact.hp_applied &&
            dm2_v1_runtime_last_missile_impact_receipt(&impact) &&
            impact.hp_applied && find(dungeon, LEVEL, bat, &x, &y))
            (void)dm2_v1_runtime_schedule_creature_at(LEVEL, x, y, &schedule);
        (void)dm2_v1_runtime_last_creature_damage_receipt(&wound);
    }
    stage = 4;
    REQUIRE(wound.valid && wound.lethal && wound.creature_record == bat);
    for (int tick = 0; tick < 64 && !wound.deallocated; ++tick) {
        REQUIRE(find(dungeon, LEVEL, bat, &x, &y));
        dm2_v1_runtime_tick();
        (void)dm2_v1_runtime_last_creature_damage_receipt(&wound);
    }
    stage = 5;
    REQUIRE(wound.deallocated && x == PIT_X && y == PIT_Y);
    REQUIRE(!find(dungeon, LEVEL, thing, &lx, &ly));
    stage = 6;
    for (int map = 0; map < dungeon->level_count && below < 0; ++map)
        if (find(dungeon, map, thing, &lx, &ly)) below = map;
    REQUIRE(below >= 0 && dungeon->map_level_number[below] ==
                              dungeon->map_level_number[LEVEL] + 1);
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok)
        printf("PASS: the bat's thing fell from %d:%d,%d to %d:%d,%d\n",
               (int)LEVEL, x, y, below, lx, ly);
    else
        fprintf(stderr, "FAIL: drops over an open pit, stage %d at %d,%d\n",
                stage, x, y);
    return ok ? 0 : 1;
#undef REQUIRE
}
