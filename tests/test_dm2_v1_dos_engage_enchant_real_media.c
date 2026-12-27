/* Seeded hand commands against DOS media. This exercises the live owner,
 * without asserting that these actions occur in a natural hand slot. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void dm2_v1_runtime_test_hand_skill_exp(int, int);
extern uint32_t dm2_v1_runtime_test_hand_dispatch_fingerprint(void);
extern int dm2_v1_runtime_test_fill_enchant_timer_queue(void);
extern uint32_t dm2_v1_runtime_test_timer_queue_fingerprint(void);
extern int dm2_v1_runtime_test_clear_hand_cooldown(int, int);
extern int dm2_v1_runtime_test_hand_menu_slot(int, int, int);

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    const int aura[] = {5, 4, 6, 3};
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_EngageCommandRequest request;
    DM2_V1_EngageCommandReceipt receipt;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_SourceTimer timer;
    uint32_t previous_tick = 0;
    int ok = 0, last_menu = -1;
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d\n", __LINE__); goto cleanup; } } while (0)
    if (!archive || !save) return 77;
    memset(&launch, 0, sizeof(launch));
    memset(&request, 0, sizeof(request));
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.hero_index = 0;
    for (int i = 0; i < 4; ++i) {
        const int delay = i == 0 ? 1 : 32 + 8 * i;
        const int duration = (delay < 32 ? 32 : delay) * 4;
        const uint32_t expected_tick =
            ((uint32_t)dm2_v1_runtime_get_tick_count() + (uint32_t)duration) &
            DM2_V1_SOURCE_TIMER_TICK_MASK;
        int found = 0, previous_still_targets_hero = 0;
        int expected_power = duration >> 5;
        int reduce = 0;
        /* The source clears selected mismatched auras before checking every
         * champion slot for power above 50. This seed has no active power
         * above 50 after clearing the previous distinct aura. */
        for (unsigned h = 0; h < 4; ++h) {
            DM2_V1_RuntimeSourceHeroStateReceipt before;
            if (!dm2_v1_runtime_get_source_hero_state((uint8_t)h, &before))
                continue;
            if (before.ench_aura == aura[i] && before.cur_hp != 0 &&
                before.ench_power > 50) reduce = 1;
        }
        if (reduce) expected_power >>= 2;
        request.cmd.action_id = 12 + i;
        request.cmd.delay = delay;
        REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt));
        REQUIRE(receipt.enchantment_cast && !receipt.fail_closed);
        REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &hero));
        REQUIRE(hero.ench_aura == aura[i] && hero.ench_power == expected_power);
        for (unsigned j = 0; j < DM2_V1_SOURCE_TIMER_MAX &&
             dm2_v1_runtime_get_enchant_timer((uint16_t)j, &timer); ++j) {
            if (!(timer.actor & 1u)) continue;
            if (dm2_v1_source_timer_tick(&timer) == expected_tick &&
                timer.value_a == expected_power) ++found;
            if (i > 0 && dm2_v1_source_timer_tick(&timer) == previous_tick)
                ++previous_still_targets_hero;
        }
        REQUIRE(found == 1 && previous_still_targets_hero == 0);
        previous_tick = expected_tick;
    }
    /* Resolve the compacted menu from authentic record and CMDSTR bytes.
     * Only the in-memory hand root is seeded. No media is changed. */
    {
        const DM2_V1_DungeonData *dungeon;
        const DM2_V1_RecordPoolSet *pools;
        const DM2_V1_AssetLoader *loader;
        REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
        REQUIRE(dm2_v1_runtime_activate_action_hand(0, 0));
        for (int action = 12; action <= 15; ++action) {
            int menu = -1, changed = 0;
            int32_t before[20], after;
            uint16_t selected = 0xffffu;
            /* Empty hand may itself carry a champion command. */
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, 0xffffu) == 0);
            menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, action);
            for (int type = 5; menu < 0 && type <= 10; ++type) {
                for (int index = 0; menu < 0 && index < 1024; ++index) {
                    uint16_t item = (uint16_t)((type << 10) | index);
                    if (!dm2_v1_record_pool_address(pools, item) ||
                        !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL))
                        continue;
                    REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
                    menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, action);
                    if (menu >= 0) selected = item;
                }
            }
            REQUIRE(menu >= 0);
            last_menu = menu;
            REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
            for (int skill = 0; skill < 20; ++skill)
                REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
            dm2_v1_runtime_test_hand_skill_exp(action, 12);
            REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
            REQUIRE(receipt.enchantment_cast && !receipt.fail_closed &&
                    receipt.skill_exp_gained > 0);
            for (int skill = 0; skill < 20; ++skill) {
                REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
                if (after > before[skill]) ++changed;
            }
            REQUIRE(changed > 0);
            REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &hero));
            REQUIRE(hero.ench_aura == aura[action - 12]);
            printf("PASS: action %d via compacted hand slot %d, item %04x\n",
                   action, menu, selected);
        }
    }
    {
        DM2_V1_RuntimeSourceHeroStateReceipt before;
        uint32_t queue_before;
        REQUIRE(dm2_v1_runtime_test_fill_enchant_timer_queue());
        REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &before));
        queue_before = dm2_v1_runtime_test_timer_queue_fingerprint();
        request.cmd.action_id = 12;
        request.cmd.delay = 32;
        REQUIRE(!dm2_v1_runtime_engage_command(&request, &receipt));
        REQUIRE(receipt.fail_closed && !receipt.success &&
                !receipt.hand_cooldown_delay && !receipt.stamina_cost &&
                !receipt.skill_exp_gained);
        REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &hero));
        REQUIRE(hero.ench_aura == before.ench_aura &&
                hero.ench_power == before.ench_power);
        REQUIRE(dm2_v1_runtime_test_timer_queue_fingerprint() == queue_before);
    }
    {
        uint32_t hand_before;
        int32_t before[20], after;
        REQUIRE(last_menu >= 0 && dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        for (int skill = 0; skill < 20; ++skill)
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
        hand_before = dm2_v1_runtime_test_hand_dispatch_fingerprint();
        REQUIRE(!dm2_v1_runtime_proceed_hand_command(last_menu, &receipt));
        REQUIRE(receipt.fail_closed && !receipt.skill_exp_gained);
        REQUIRE(dm2_v1_runtime_test_hand_dispatch_fingerprint() == hand_before);
        for (int skill = 0; skill < 20; ++skill) {
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
            REQUIRE(after == before[skill]);
        }
    }
    {
        const DM2_V1_DungeonData *dungeon;
        const DM2_V1_RecordPoolSet *pools;
        const DM2_V1_AssetLoader *loader;
        int menu = -1, changed = 0;
        int32_t before[20], after;
        REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
        for (int type = 5; type <= 10 && menu < 0; ++type)
            for (int index = 0; index < 1024 && menu < 0; ++index) {
                uint16_t item = (uint16_t)((type << 10) | index);
                if (!dm2_v1_record_pool_address(pools, item) ||
                    !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL))
                    continue;
                REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
                menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, 9);
            }
        REQUIRE(menu >= 0);
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        for (int skill = 0; skill < 20; ++skill)
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
        dm2_v1_runtime_test_hand_skill_exp(9, 12);
        REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(!receipt.fail_closed && receipt.skill_exp_gained == 12);
        for (int skill = 0; skill < 20; ++skill) {
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
            if (after > before[skill]) ++changed;
        }
        REQUIRE(changed > 0);
    }
    puts("PASS: four seeded DOS self-enchantments update aura and timer");
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
