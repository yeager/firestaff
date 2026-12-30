/* DOS SKSAVE0.dat supplies the level, the AI table and one DB4 creature with
 * its CAII slot and think timer. Only that record's type and hit points and
 * the party position change in memory. The same creature then has to hurt the
 * party in melee, push it, reach it with a spell, and finally kill it with
 * exploding spells that leave clouds on the tile the dead champions' items
 * drop onto. */
#include "dm2_v1_boot.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAP = 1, PARTY_X = 7, PARTY_Y = 16, TICKS = 600 };
enum { HURT = 0, PUSH = 1, KILL = 2 };

static int readable(const char *path)
{
    FILE *file = path ? fopen(path, "rb") : NULL;
    if (!file) return 0;
    fclose(file);
    return 1;
}

static int total_hp(void)
{
    int total = 0;
    for (uint8_t i = 0; i < 4; ++i) {
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        memset(&hero, 0, sizeof(hero));
        if (dm2_v1_runtime_get_source_hero_state(i, &hero))
            total += hero.cur_hp;
    }
    return total;
}

/* Returns 1 when the party lost hit points within TICKS and, for PUSH, also
 * left its tile, or for KILL has no hit points left. */
static int run(const char *archive, const char *save, uint8_t type, int goal)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    uint8_t *record;
    int ok = 0, hurt = 0, moved = 0, before;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save))
        goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate ||
        dm2_v1_get_creature_at(&candidate->record_pools,
                               &candidate->dungeon, MAP, 9, 17) != 0x1000 ||
        !(record = dm2_v1_record_pool_address_mut(&candidate->record_pools,
                                                  0x1000)))
        goto done;
    record[4] = type;
    record[6] = 200;
    record[7] = 0;
    if (!dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
            candidate, MAP) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile))
        goto done;
    dm2_v1_runtime_set_position(MAP, PARTY_X, PARTY_Y, 0);
    before = total_hp();
    for (int tick = 0; tick < TICKS; ++tick) {
        dm2_v1_runtime_tick();
        if (total_hp() < before) hurt = 1;
        before = total_hp();
        if (dm2_v1_runtime_get_party_x() != PARTY_X ||
            dm2_v1_runtime_get_party_y() != PARTY_Y)
            moved = 1;
        if (hurt && (goal == HURT || (goal == PUSH && moved) || before == 0))
            break;
    }
    ok = hurt && moved == (goal == PUSH) && (before == 0) == (goal == KILL);
done:
    printf("%s: creature type %u %s\n", ok ? "PASS" : "FAIL", type,
           goal == PUSH ? "hurts and pushes the party" :
           goal == KILL ? "kills the party" : "hurts the party");
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE0_DAT");
    int ok = 1;
    if (!archive || !save || !readable(archive)) return 77;
    ok &= run(archive, save, 16, HURT); /* melee, command 0x08 */
    ok &= run(archive, save, 12, PUSH); /* push back, command 0x26 */
    ok &= run(archive, save, 32, HURT); /* spells, commands 0x27 and 0x28 */
    ok &= run(archive, save, 23, KILL); /* exploding spells */
    return ok ? 0 : 1;
}
