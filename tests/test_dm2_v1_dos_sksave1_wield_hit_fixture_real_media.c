/* Authentic DOS SKSAVE1 records with separate strengthened and retail-stat
 * WIELD modes. The baseline retail miss test remains separate. These prove
 * the live damage/XP/think handoff, not a natural campaign input trace. */

#include "dm2_v1_boot.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int readable(const char *path)
{
    FILE *file = path ? fopen(path, "rb") : NULL;
    if (!file) return 0;
    fclose(file);
    return 1;
}

int main(int argc, char **argv)
{
    int retail_stats = argc == 2 &&
        strcmp(argv[1], "--retail-stats") == 0;
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_GameLoadMoverecCaiiReceipt activation;
    DM2_V1_BootRuntimeInventoryReceipt swap;
    DM2_V1_CreatureScheduleReceipt schedule;
    DM2_V1_EngageCommandReceipt attack;
    DM2_V1_RuntimeWieldAttackReceipt wield;
    DM2_V1_RuntimeCreatureRecordReceipt before, pending, after;
    DM2_V1_RuntimeCreatureDamageReceipt wound;
    int32_t skill_before[20], skill_after[20];
    int64_t xp_delta = 0;
    uint32_t changed_skills = 0u;
    int skill_changes = 0;
    int original_map;
    DM2_V1_Hero saved_hero;
    uint32_t saved_random_seed;
    int ok = 0;

#define REQUIRE(condition, message) do { \
    if (!(condition)) { fputs("FAIL: " message "\n", stderr); goto cleanup; } \
} while (0)

    if (argc != 1 && !retail_stats) return 2;

    if (!archive || !save || !readable(archive)) {
        puts("SKIP: local original DOS archive and SKSAVE1 are required");
        return 77;
    }
    memset(&launch, 0, sizeof(launch));
    memset(&activation, 0, sizeof(activation));
    memset(&swap, 0, sizeof(swap));
    memset(&schedule, 0, sizeof(schedule));
    memset(&attack, 0, sizeof(attack));
    memset(&wield, 0, sizeof(wield));
    memset(&before, 0, sizeof(before));
    memset(&pending, 0, sizeof(pending));
    memset(&after, 0, sizeof(after));
    memset(&wound, 0, sizeof(wound));

    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile, "DOS launch");
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save),
            "SKSAVE1 prepare");
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate && candidate->party.heros_in_party >= 4,
            "SKSAVE1 party candidate");
    REQUIRE(dm2_v1_get_creature_at(&candidate->record_pools,
                                  &candidate->dungeon, 25, 3, 3) == 0x1091,
            "authentic map-25 DB4 target");
    saved_hero = candidate->party.hero[3];
    saved_random_seed = candidate->source_random_seed;

    /* SKProject c_moverec.cpp:980-984 can activate a moved nonstatic DB4.
     * Invoke that existing candidate owner with the authentic record and
     * restore its map before commit. This is an explicit test fixture, not
     * a claim that the saved campaign has already triggered that move. */
    original_map = candidate->current_map;
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                candidate, 25), "candidate map-25 context");
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_activate_moverec_caii(
                candidate, 0x1091, 3, 3, &activation) &&
            activation.valid && activation.allocation_performed,
            "source moverec CAII activation");
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                candidate, original_map), "candidate map restore");
    if (retail_stats)
        REQUIRE(memcmp(&candidate->party.hero[3], &saved_hero,
                       sizeof(saved_hero)) == 0 &&
                candidate->source_random_seed == saved_random_seed,
                "CAII activation changed saved hero or RNG seed");

    /* The default fixture strengthens hero 3 in memory. The retail-stat mode
     * retains all saved hero values. Both keep the original archive read-only. */
    if (!retail_stats) {
        DM2_V1_Hero *hero = &candidate->party.hero[3];
        for (int ability = 0; ability < DM2_NUM_ABILITIES; ++ability) {
            hero->ability[ability][0] = 100;
            hero->ability[ability][1] = 100;
        }
        for (int major = 0; major < 5; ++major)
            for (int minor = 0; minor < 4; ++minor)
                hero->skill[major][minor] = 10000;
        hero->curStamina = hero->maxStamina;
    }
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile),
            "SKSAVE1 commit");

    REQUIRE(dm2_v1_boot_runtime_swap_inventory_slot(
                launch.profile, 2, 7, &swap) && swap.status,
            "retail inventory hand swap");
    dm2_v1_runtime_set_position(25, 3, 4, 0);
    REQUIRE(dm2_v1_runtime_query_creature_at(25, 3, 3,
                &before.record_handle) && before.record_handle == 0x1091,
            "active DB4 cell");
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1091, &before) &&
            before.caii_slot != 255 && before.hp > 2,
            "active damageable DB4 receipt");
    for (int skill = 0; skill < 20; ++skill)
        REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(
                    3, (uint8_t)skill, &skill_before[skill]),
                "pre-attack hero XP");

    /* The source 0x21/0x22 producer also binds the live think owner. */
    REQUIRE(dm2_v1_runtime_schedule_creature_at(25, 3, 3, &schedule) &&
            schedule.valid && schedule.enqueued,
            "pre-attack creature schedule");
    for (int cycle = 0;
         cycle < 4 && dm2_v1_runtime_get_active_champion_index() != 3;
         ++cycle)
        REQUIRE(dm2_v1_runtime_cycle_action_champion(),
                "select WIELD hero 3");
    REQUIRE(dm2_v1_runtime_get_active_champion_index() == 3 &&
            dm2_v1_runtime_activate_action_hand(3, 0),
            "hero 3 hand admission");
    REQUIRE(dm2_v1_runtime_proceed_hand_command(0, &attack) &&
            dm2_v1_runtime_last_wield_attack_receipt(&wield) &&
            wield.valid && wield.calculation_valid && wield.calculation_hit &&
            wield.final_damage == 2 && wield.hp_applied &&
            wield.skill_exp_awarded == 4 && wield.skill_exp_applied &&
            wield.creature_record == 0x1091,
            "positive source WIELD/CAII receipt");
    for (int skill = 0; skill < 20; ++skill) {
        REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(
                    3, (uint8_t)skill, &skill_after[skill]),
                "post-attack hero XP");
        if (skill_after[skill] > skill_before[skill]) {
            ++skill_changes;
            changed_skills |= 1u << skill;
        }
        REQUIRE(skill_after[skill] >= skill_before[skill],
                "WIELD reduced hero XP");
        xp_delta += (int64_t)skill_after[skill] - skill_before[skill];
    }
    /* SKProject c_hero.cpp:1178-1237 halves this saved combat window's
     * four-XP award, scales it by map difficulty nine, then writes 18 to
     * both the learned and aggregate skill entries. */
    REQUIRE(skill_changes == 2 && changed_skills == 0x21u &&
            skill_after[0] - skill_before[0] == 18 &&
            skill_after[5] - skill_before[5] == 18 && xp_delta == 36,
            "WIELD XP did not match live learned and aggregate skill deltas");
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1091, &pending) &&
            pending.hp == before.hp && pending.pending_damage == 2,
            "source CAII damage accumulator");

    memset(&schedule, 0, sizeof(schedule));
    REQUIRE(dm2_v1_runtime_schedule_creature_at(25, 3, 3, &schedule) &&
            schedule.valid && schedule.enqueued,
            "post-hit creature think schedule");
    dm2_v1_runtime_tick();
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1091, &after) &&
            before.hp - after.hp == pending.pending_damage &&
            after.pending_damage == 0 &&
            dm2_v1_runtime_last_creature_damage_receipt(&wound) &&
            wound.valid && wound.wound_applied &&
            wound.creature_record == 0x1091 &&
            wound.hp_before == before.hp && wound.hp_after == after.hp,
            "think timer did not apply pending damage to DB4 HP");

    printf("PASS: %s SKSAVE1 WIELD applies %d pending damage to DB4 HP %u -> %u and raises %d live skill entries (mask %05x, total XP delta %lld)\n",
           retail_stats ? "retail-stat" : "strengthened",
           pending.pending_damage, before.hp, after.hp, skill_changes,
           changed_skills, (long long)xp_delta);
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
