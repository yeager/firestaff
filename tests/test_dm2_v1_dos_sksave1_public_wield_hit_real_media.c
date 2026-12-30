/* Authentic DOS SKSAVE1 public movement to a live DB4 and retail WIELD hit.
 * Source CAII allocation must schedule the natural think that applies HP. */

#include "dm2_v1_boot.h"
#include "dm2_v1_creature.h"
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

static int move_with_source_cooldown(int direction)
{
    for (int retry = 0; retry < 32; ++retry) {
        if (dm2_v1_runtime_move(direction) == 0) return 1;
        dm2_v1_runtime_tick();
    }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_EngageCommandReceipt attack;
    DM2_V1_RuntimeWieldAttackReceipt wield;
    DM2_V1_RuntimeCreatureRecordReceipt before, pending, after;
    DM2_V1_RuntimeCreatureDamageReceipt wound;
    int16_t creature = 0;
    int32_t xp_before = 0, xp_after = 0;
    int observed_tick = 0;
    int ok = 0;

#define REQUIRE(condition, message) do { \
    if (!(condition)) { fputs("FAIL: " message "\n", stderr); goto cleanup; } \
} while (0)

    if (!archive || !save || !readable(archive)) {
        puts("SKIP: local original DOS archive and SKSAVE1 are required");
        return 77;
    }
    memset(&launch, 0, sizeof(launch));
    memset(&attack, 0, sizeof(attack));
    memset(&wield, 0, sizeof(wield));
    memset(&before, 0, sizeof(before));
    memset(&pending, 0, sizeof(pending));
    memset(&after, 0, sizeof(after));
    memset(&wound, 0, sizeof(wound));
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile, "DOS launch");
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile),
            "SKSAVE1 resume");
    REQUIRE(dm2_v1_runtime_get_party_x() == 15 &&
            dm2_v1_runtime_get_party_y() == 10,
            "authentic saved party pose");
    REQUIRE(dm2_v1_runtime_query_creature_at(11, 5, 10, &creature) &&
            creature == 0x1003,
            "authentic map-11 target");

    /* Each move is the public gameplay command. Source cooldown ticks are
     * allowed, but no direct pose setter or saved-record edit is used. */
    REQUIRE(move_with_source_cooldown(0), "north corridor entry");
    for (int x = 14; x >= 5; --x) {
        REQUIRE(move_with_source_cooldown(3), "west corridor movement");
        REQUIRE(dm2_v1_runtime_get_party_x() == x &&
                dm2_v1_runtime_get_party_y() == 9,
                "west corridor pose");
    }
    REQUIRE(dm2_v1_runtime_turn(-1) == 0 &&
            dm2_v1_runtime_get_party_dir() == 2 &&
            dm2_v1_runtime_query_creature_at(11, 5, 10, &creature) &&
            creature == 0x1003,
            "south-facing live target");
    REQUIRE(dm2_v1_runtime_creature_record_receipt(creature, &before) &&
            before.hp == 160 && before.caii_slot == 0xffu &&
            dm2_v1_runtime_get_source_hero_skill_exp(0, 0, &xp_before),
            "retail pre-hit HP and XP");
    for (int cycle = 0; cycle < 4 &&
            dm2_v1_runtime_get_active_champion_index() != 0; ++cycle)
        REQUIRE(dm2_v1_runtime_cycle_action_champion(),
                "select WIELD hero 0");
    REQUIRE(dm2_v1_runtime_get_active_champion_index() == 0 &&
            dm2_v1_runtime_activate_action_hand(0, 0),
            "hero 0 hand admission");
    /* Other creatures share the random stream, so a blow can miss or do no
     * damage. */
    for (int attempt = 0; attempt < 50 && wield.final_damage <= 0;
         ++attempt) {
        memset(&attack, 0, sizeof(attack));
        memset(&wield, 0, sizeof(wield));
        REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, 0, &xp_before) &&
                dm2_v1_runtime_proceed_hand_command(1, &attack) &&
                dm2_v1_runtime_last_wield_attack_receipt(&wield) &&
                wield.valid, "WIELD blow");
    }
    REQUIRE(wield.calculation_hit &&
            wield.creature_record == creature && wield.final_damage > 0 &&
            wield.final_damage < before.hp && wield.hp_applied && wield.skill_exp_applied,
            "public-route retail WIELD hit");
    REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, 0, &xp_after) &&
            xp_after > xp_before &&
            dm2_v1_runtime_creature_record_receipt(creature, &pending) &&
            pending.hp == before.hp && pending.pending_damage == wield.final_damage &&
            pending.caii_slot != 0xffu,
            "WIELD XP and pending damage");

    /* SKWINDOS/dm2byf.cpp:2271-2338 calls SKW_1c9a_0cf7 during the
     * first CAII allocation. No test-only timer producer is invoked. */
    for (int tick = 0; tick < 20; ++tick) {
        dm2_v1_runtime_tick();
        REQUIRE(dm2_v1_runtime_creature_record_receipt(creature, &after),
                "natural post-tick creature receipt");
        if (after.hp == before.hp - wield.final_damage && after.pending_damage == 0) {
            observed_tick = tick + 1;
            break;
        }
    }
    REQUIRE(observed_tick > 0 &&
            after.hp == before.hp - wield.final_damage && after.pending_damage == 0 &&
            dm2_v1_runtime_last_creature_damage_receipt(&wound) &&
            wound.valid && wound.wound_applied &&
            wound.creature_record == creature &&
            wound.hp_before == before.hp && wound.hp_after == after.hp,
            "source think HP postcondition");
    printf("PASS: public SKSAVE1 route WIELD hit; DB4 HP %u -> %u after %d natural think tick(s), XP %d -> %d\n",
           before.hp, after.hp, observed_tick, xp_before, xp_after);
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
