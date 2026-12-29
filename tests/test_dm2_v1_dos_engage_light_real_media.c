/* Seeded DOS hand-menu light commands, skill XP and queue rollback. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int dm2_v1_runtime_test_light_level(void);
extern int dm2_v1_runtime_test_fill_enchant_timer_queue(void);
extern uint32_t dm2_v1_runtime_test_timer_queue_fingerprint(void);
extern uint32_t dm2_v1_runtime_test_hand_dispatch_fingerprint(void);
extern void dm2_v1_runtime_test_hand_skill_exp(int, int);
extern int dm2_v1_runtime_test_clear_hand_cooldown(int, int);
extern int dm2_v1_runtime_test_hand_menu_slot(int, int, int);

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_EngageCommandReceipt receipt;
    DM2_V1_BootNewDungeonReceipt load;
    DM2_V1_BootChampionSelectionCensus roster;
    int selected = 0;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    int ok = 0;
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); goto done; } } while (0)
    if (!archive) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_load_new_dungeon(launch.profile, &load));
    REQUIRE(dm2_v1_boot_prepare_new_game_world(launch.profile));
    REQUIRE(dm2_v1_boot_prepared_new_game_mirror_roster(launch.profile, &roster));
    for (int i = 0; i < roster.candidate_count && !selected; ++i) {
        const DM2_V1_BootChampionSelectionCandidate *c = &roster.candidates[i];
        DM2_V1_BootNewGamePartySelection selection = {
            c->mirror.map, c->mirror.x, c->mirror.y,
            c->selection_direction, c->mirror.object_id
        };
        if (c->valid)
            selected = dm2_v1_boot_select_new_game_champion(launch.profile, &selection);
    }
    REQUIRE(selected);
    REQUIRE(dm2_v1_boot_commit_new_game_session(launch.profile));
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
    REQUIRE(dm2_v1_runtime_activate_action_hand(0, 0));
    /* Census every GDAT class pair's hand-command rows. The mounted DOS
     * edition may have no action-39 hand entry even though the dispatcher
     * supports it. Count the other light actions as a positive control. */
    {
        unsigned light_rows[3] = {0, 0, 0};
        unsigned xp_rows[3] = {0, 0, 0};
        for (int cls1 = 0; cls1 < 256; ++cls1)
        for (int cls2 = 0; cls2 < 256; ++cls2)
        for (int row = 8; row < 12; ++row) {
            DM2_V1_CmdstrEntryReceipt action = {0}, xp = {0};
            int slot;
            if (!dm2_v1_query_cmdstr_entry_receipt(loader, cls1, cls2, row, 2, &action) ||
                !action.found) continue;
            slot = action.value == 6 ? 0 : action.value == 38 ? 1 :
                   action.value == 39 ? 2 : -1;
            if (slot < 0) continue;
            ++light_rows[slot];
            if (dm2_v1_query_cmdstr_entry_receipt(loader, cls1, cls2, row, 9, &xp) &&
                xp.found && xp.value > 0) ++xp_rows[slot];
        }
        REQUIRE(light_rows[0] && light_rows[1]);
        printf("Retail light hand rows 6/38/39: %u/%u/%u, positive XP: %u/%u/%u\n",
               light_rows[0], light_rows[1], light_rows[2],
               xp_rows[0], xp_rows[1], xp_rows[2]);
    }
    {
        const int actions[] = {6, 38, 39};
        int tested = 0, authentic_xp_rows = 0, last_menu = -1;
        uint16_t last_item = 0xffffu;
        for (int a = 0; a < 3; ++a) {
            int menu = -1, changed = 0;
            int32_t before[20], after;
            for (int type = 5; type <= 10 && menu < 0; ++type)
                for (int index = 0; index < 1024 && menu < 0; ++index) {
                    uint16_t item = (uint16_t)((type << 10) | index);
                    if (!dm2_v1_record_pool_address(pools, item) ||
                        !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL))
                        continue;
                    REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
                    menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, actions[a]);
                    if (menu >= 0) last_item = item;
                }
            if (menu < 0) {
                printf("No retail DOS hand row for light action %d\n", actions[a]);
                continue;
            }
            /* Read the actual CMDSTR field 9 before using the separate
             * injected-XP test below. A missing field is zero in DOS. */
            {
                uint8_t cls1, cls2, row = 0xffu;
                DM2_V1_SkprojectQueryCls1Receipt r1;
                DM2_V1_SkprojectQueryCls2Receipt r2;
                DM2_V1_CmdstrEntryReceipt field = {0};
                int expected_xp = 0;
                REQUIRE(dm2_v1_skproject_query_cls1_from_record_ex(
                    last_item, pools, &cls1, &r1));
                REQUIRE(dm2_v1_skproject_query_cls2_from_record(
                    last_item, pools, &cls2, &r2));
                for (unsigned cmd = 8; cmd < 12; ++cmd) {
                    if (dm2_v1_query_cmdstr_entry_receipt(loader, cls1, cls2,
                            (int)cmd, 2, &field) && field.found &&
                        field.value == actions[a]) {
                        REQUIRE(row == 0xffu);
                        row = (uint8_t)cmd;
                    }
                }
                REQUIRE(row != 0xffu);
                memset(&field, 0, sizeof(field));
                if (dm2_v1_query_cmdstr_entry_receipt(loader, cls1, cls2,
                        row, 9, &field) && field.found)
                    expected_xp = field.value;
                REQUIRE(expected_xp >= 0);
                dm2_v1_runtime_test_hand_skill_exp(-1, 0);
                REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
                for (int skill = 0; skill < 20; ++skill)
                    REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
                REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
                REQUIRE(receipt.light_toggled && !receipt.fail_closed &&
                        receipt.skill_exp_gained == expected_xp);
                changed = 0;
                for (int skill = 0; skill < 20; ++skill) {
                    REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
                    if (after > before[skill]) ++changed;
                }
                REQUIRE(expected_xp ? changed > 0 : changed == 0);
                if (expected_xp > 0) ++authentic_xp_rows;
                printf("Retail light action %d CMDSTR %u XP %d\n",
                       actions[a], row, expected_xp);
            }
            REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
            for (int skill = 0; skill < 20; ++skill)
                REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
            dm2_v1_runtime_test_hand_skill_exp(actions[a], 12);
            REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
            REQUIRE(receipt.light_toggled && !receipt.fail_closed &&
                    receipt.skill_exp_gained == 12);
            for (int skill = 0; skill < 20; ++skill) {
                REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
                if (after > before[skill]) ++changed;
            }
            REQUIRE(changed > 0);
            ++tested;
            last_menu = menu;
        }
        REQUIRE(tested > 0 && authentic_xp_rows > 0 &&
                last_menu >= 0 && last_item != 0xffffu);
        REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, last_item) == 0);
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        REQUIRE(dm2_v1_runtime_test_fill_enchant_timer_queue());
        {
            uint32_t hand = dm2_v1_runtime_test_hand_dispatch_fingerprint();
            uint32_t queue = dm2_v1_runtime_test_timer_queue_fingerprint();
            int light = dm2_v1_runtime_test_light_level();
            REQUIRE(!dm2_v1_runtime_proceed_hand_command(last_menu, &receipt));
            REQUIRE(receipt.fail_closed && !receipt.skill_exp_gained);
            REQUIRE(dm2_v1_runtime_test_hand_dispatch_fingerprint() == hand);
            REQUIRE(dm2_v1_runtime_test_timer_queue_fingerprint() == queue);
            REQUIRE(dm2_v1_runtime_test_light_level() == light);
        }
    }
    puts("PASS: live DOS light command skill XP");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
