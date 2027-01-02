/* Authentic DOS SKSAVE0 public movement to a live DB4 and retail WIELD hit.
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
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE0_BAK");
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_EngageCommandReceipt attack;
    DM2_V1_RuntimeWieldAttackReceipt wield;
    DM2_V1_RuntimeCreatureRecordReceipt before, pending, after;
    DM2_V1_RuntimeCreatureDamageReceipt wound;
    int16_t creature = 0, target = 0;
    int32_t xp_before = 0, xp_after = 0;
    int observed_tick = 0;
    int ok = 0;

#define REQUIRE(condition, message) do { \
    if (!(condition)) { fputs("FAIL: " message "\n", stderr); goto cleanup; } \
} while (0)

    if (!archive || !save || !readable(archive)) {
        puts("SKIP: local original DOS archive and SKSAVE0 are required");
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
            "SKSAVE0 resume");
    REQUIRE(dm2_v1_runtime_get_party_x() == 15 &&
            dm2_v1_runtime_get_party_y() == 3,
            "authentic saved party pose");
    REQUIRE(dm2_v1_runtime_query_creature_at(11, 10, 10, &creature) &&
            !DM2_V1_RECORD_HANDLE_IS_NONE(creature),
            "authentic map-11 target");
    target = creature; /* loading numbers the records anew */

    /* The saved party stands behind two closed doors, so it is put in the
     * corridor next to the target. Everything after that is a public
     * gameplay command. */
    dm2_v1_runtime_set_position(11, 9, 9, 3);
    REQUIRE(move_with_source_cooldown(1) && dm2_v1_runtime_turn(1) == 0,
            "step next to the target");
    REQUIRE(dm2_v1_runtime_get_party_x() == 10 &&
            dm2_v1_runtime_get_party_y() == 9 &&
            dm2_v1_runtime_get_party_dir() == 2 &&
            dm2_v1_runtime_query_creature_at(11, 10, 10, &creature) &&
            creature == target, "facing the live target");
    REQUIRE(dm2_v1_runtime_creature_record_receipt(creature, &before) &&
            before.hp > 0 &&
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
    /* A bare hand has the champion's own commands: the entry of class 0x16
     * and the hero's type instead of an item (c_hero.cpp:2064-2158). */
    {
        DM2_V1_ClickItemSlotReceipt taken;
        uint32_t held =
            dm2_v1_runtime_get_champion_inventory_object(0, 0);
        int slot = 0, damage = 0;
        memset(&taken, 0, sizeof(taken));
        if (held != 0xffffu && held != 0u)
            REQUIRE(dm2_v1_runtime_click_item_slot(0, &taken) &&
                    taken.item_swapped, "take the weapon out of the hand");
        held = dm2_v1_runtime_get_champion_inventory_object(0, 0);
        REQUIRE(held == 0xffffu || held == 0u, "bare hand");
        for (int attempt = 0; attempt < 120 && damage <= 0; ++attempt) {
            /* The target walks about, so the party turns after it. */
            for (int dir = 0; dir < 4; ++dir) {
                static const int step[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
                int px = dm2_v1_runtime_get_party_x();
                int py = dm2_v1_runtime_get_party_y();
                if (dm2_v1_runtime_query_creature_at(11, px + step[dir][0],
                        py + step[dir][1], &creature) && creature == target)
                    dm2_v1_runtime_set_position(11, px, py, dir);
            }
            for (int wait = 0; wait < 40 &&
                    !dm2_v1_runtime_activate_action_hand(0, 0); ++wait)
                dm2_v1_runtime_tick();
            memset(&attack, 0, sizeof(attack));
            memset(&wield, 0, sizeof(wield));
            slot = attempt % 3;
            if (dm2_v1_runtime_proceed_hand_command(slot, &attack) &&
                dm2_v1_runtime_last_wield_attack_receipt(&wield) &&
                wield.valid && wield.item_handle == -1)
                damage = wield.final_damage;
        }
        REQUIRE(damage > 0, "a bare hand hurts the creature");
        printf("bare hand: command %d, damage %d\n", slot, damage);
    }
    printf("PASS: public SKSAVE0 route WIELD hit; DB4 HP %u -> %u after %d natural think tick(s), XP %d -> %d\n",
           before.hp, after.hp, observed_tick, xp_before, xp_after);
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
