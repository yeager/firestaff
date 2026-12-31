/* DOS SKSAVE0.dat supplies map 25, the AI table and one DB4 creature with its
 * CAII slot and think timer. Only that record's type and hit points, its
 * pending damage and the party position change in memory. The creature then
 * has to walk away from its tile and keep walking, take an item from a
 * champion, and disappear once its wounds kill it. */
#include "dm2_test_allow_kind.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_dbitem_alloc_pc34_compat.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAP = 25, FROM_X = 5, FROM_Y = 8, PARTY_X = 8, PARTY_Y = 8 };
/* Loading a save numbers its creatures afresh, so run() looks this one up. */
static int16_t creature_handle;
enum { TICKS = 600, WIDTH = 32 };
enum { WALK, STEAL, DIE };

static int readable(const char *path)
{
    FILE *file = path ? fopen(path, "rb") : NULL;
    if (!file) return 0;
    fclose(file);
    return 1;
}

static int party_weight(void)
{
    int total = 0;
    for (uint8_t i = 0; i < 4; ++i) {
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        memset(&hero, 0, sizeof(hero));
        if (dm2_v1_runtime_get_source_hero_state(i, &hero))
            total += hero.weight;
    }
    return total;
}

/* Finds the creature on MAP. Returns its possessions through *first. */
static int locate(int *x, int *y, uint16_t *first)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                      &loader))
        return 0;
    for (*x = 0; *x < dungeon->level_widths[MAP]; ++*x) {
        for (*y = 0; *y < dungeon->level_heights[MAP]; ++*y) {
            const uint8_t *record;
            if ((dm2_v1_get_creature_at(pools, dungeon, MAP, *x, *y) &
                 0x3fff) != creature_handle ||
                !(record = dm2_v1_record_pool_address(pools, creature_handle)))
                continue;
            *first = (uint16_t)(record[2] | (record[3] << 8));
            return 1;
        }
    }
    return 0;
}

static int run(const char *archive, const char *save, uint8_t type, int goal)
{
    static const char *const names[] = {
        "keeps walking", "steals from the party", "dies of its wounds"
    };
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    uint8_t *record, *slot = NULL;
    uint8_t seen[WIDTH][WIDTH];
    int ok = 0, tiles = 0, weight, x = -1, y = -1;
    uint16_t first = 0xfffeu, first_before = 0xfffeu;
    memset(seen, 0, sizeof(seen));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save))
        goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    creature_handle = (int16_t)(dm2_v1_get_creature_at(&candidate->record_pools,
        &candidate->dungeon, MAP, FROM_X, FROM_Y) & 0x3fff);
    if (dm2_v1_record_handle_pool(creature_handle) != 4 ||
        !(record = dm2_v1_record_pool_address_mut(&candidate->record_pools,
                                                  creature_handle)))
        goto done;
    for (int i = 0; i < candidate->caii_slots.capacity; ++i) {
        uint8_t *entry = candidate->caii_slots.slots +
            (size_t)i * DM2_V1_CAII_SLOT_SIZE;
        if ((entry[0] | (entry[1] << 8)) == (creature_handle & 0x3ff)) slot = entry;
    }
    if (!slot) goto done;
    record[4] = type;
    dm2_test_allow_kind(&candidate->dungeon, MAP, type);
    record[6] = goal == DIE ? 5 : 200;
    record[7] = 0;
    /* Pending damage, CAII word@0x14. */
    if (goal == DIE) slot[0x14] = 100;
    if (!dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
            candidate, MAP) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile))
        goto done;
    dm2_v1_runtime_set_position(MAP, PARTY_X, PARTY_Y, 0);
    if (!locate(&x, &y, &first_before)) goto done;
    weight = party_weight();
    for (int tick = 0; tick < TICKS && !ok; ++tick) {
        dm2_v1_runtime_tick();
        if (!locate(&x, &y, &first)) {
            ok = goal == DIE;
            break;
        }
        if (x < WIDTH && y < WIDTH && !seen[x][y]) {
            seen[x][y] = 1;
            ++tiles;
        }
        /* A save can end several tile chains in one record. The creature used
         * to stop for good once it had been appended to such a chain. These
         * two types keep away from the party. Its neighbours kill the party
         * after some 70 ticks, and then time stands still. */
        if (goal == WALK) ok = tiles >= 5;
        if (goal == STEAL)
            ok = party_weight() < weight && first != first_before;
    }
done:
    printf("%s: creature type %u %s (last seen at %d,%d, %d tiles)\n",
           ok ? "PASS" : "FAIL", type, names[goal], x, y, tiles);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

static int kind_on_map(const DM2_V1_RecordPoolSet *pools,
                       const DM2_V1_DungeonData *dungeon, uint8_t type)
{
    int count = 0;
    for (int x = 0; x < dungeon->level_widths[MAP]; ++x)
        for (int y = 0; y < dungeon->level_heights[MAP]; ++y) {
            const int16_t there =
                dm2_v1_get_creature_at(pools, dungeon, MAP, x, y);
            const uint8_t *record = DM2_V1_RECORD_HANDLE_IS_NONE(there)
                ? NULL : dm2_v1_record_pool_address(pools, there);
            count += record && record[4] == type && record[5] != 0xffu;
        }
    return count;
}

/* Timer 0x5E brings creatures back, also where one stands already, and a pool
 * without a free record gets one from the world: SKSAVE0 has no free weapon. */
static int run_return(const char *archive, const char *save)
{
    DM2_V1_BootStartupLaunch launch = {0};
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    const uint8_t *record;
    int16_t there, weapon;
    uint8_t type;
    int before, after, ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                      &loader))
        goto done;
    there = dm2_v1_get_creature_at(pools, dungeon, MAP, FROM_X, FROM_Y);
    record = DM2_V1_RECORD_HANDLE_IS_NONE(there)
        ? NULL : dm2_v1_record_pool_address(pools, there);
    if (!record) goto done;
    type = record[4];
    before = kind_on_map(pools, dungeon, type);
    for (int i = 0; i < 3; ++i) {
        DM2_V1_SourceTimer timer;
        memset(&timer, 0, sizeof(timer));
        timer.type = 0x5eu;
        timer.ticks_and_map = ((uint32_t)MAP << 24) |
            (uint32_t)(dm2_v1_runtime_get_tick_count() + 1);
        timer.value_a = (int16_t)(FROM_X | (FROM_Y << 8));
        timer.value_b = (int16_t)(uint16_t)(type << 8);
        if (dm2_v1_runtime_enqueue_source_timer(&timer, (uint16_t)(900 + i)) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
    }
    for (int i = 0; i < 12; ++i) dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                      &loader)) goto done;
    after = kind_on_map(pools, dungeon, type);
    weapon = dm2_v1_record_pool_alloc_new_record(
        (DM2_V1_RecordPoolSet *)(uintptr_t)pools, 5u);
    ok = after == before + 3 && weapon != DM2_V1_RECORD_HANDLE_NULL &&
        dm2_v1_record_handle_pool(weapon) == 5;
    printf("%s: creatures return, %d -> %d of type %u; weapon record %04x\n",
           ok ? "PASS" : "FAIL", before, after, type, (unsigned)weapon & 0xffffu);
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE0_DAT");
    int ok = 1;
    if (!archive || !save || !readable(archive)) return 77;
    ok &= run(archive, save, 82, WALK);
    ok &= run(archive, save, 13, WALK);
    ok &= run(archive, save, 14, STEAL); /* command 0x0a */
    ok &= run(archive, save, 15, DIE);   /* command 0x13 */
    ok &= run(archive, save, 38, DIE);
    ok &= run_return(archive, save);
    return ok ? 0 : 1;
}
