/* Live SET_MINION_DESTINATION command and source skill XP. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void dm2_v1_runtime_test_minion_skill_exp(int);
extern void dm2_v1_runtime_test_minion_dest_unbound(int);
extern void dm2_v1_runtime_test_minion_dest_bounds(int);
extern int dm2_v1_runtime_test_copy_consume_hero(int, DM2_V1_Hero *);
extern uint32_t dm2_v1_runtime_test_hand_dispatch_fingerprint(void);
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
    int menu = -1, ok = 0, changed = 0;
    uint16_t selected_item = 0xffffu;
    int32_t before[20], after;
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
    for (int type = 9; type <= 9 && menu < 0; ++type)
        for (int index = 0; index < 1024 && menu < 0; ++index) {
            uint16_t item = (uint16_t)((type << 10) | index);
            if (!dm2_v1_record_pool_address(pools, item) ||
                !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL)) continue;
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
            menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, 44);
            if (menu >= 0) selected_item = item;
        }
    REQUIRE(menu >= 0);
    for (int skill = 0; skill < 20; ++skill)
        REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    {
        uint32_t fingerprint = dm2_v1_runtime_test_hand_dispatch_fingerprint();
        dm2_v1_runtime_test_minion_dest_unbound(1);
        REQUIRE(!dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(receipt.fail_closed && !receipt.minion_dest_set);
        REQUIRE(dm2_v1_runtime_test_hand_dispatch_fingerprint() == fingerprint);
        dm2_v1_runtime_test_minion_dest_unbound(0);
    }
    {
        DM2_V1_Hero hero;
        uint8_t before_w6[2];
        const uint8_t *record = dm2_v1_record_pool_address(pools, selected_item);
        REQUIRE(record);
        memcpy(before_w6, record + 6, sizeof(before_w6));
        dm2_v1_runtime_test_minion_dest_bounds(1);
        REQUIRE(!dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(!receipt.fail_closed && !receipt.minion_dest_set &&
                receipt.hand_cooldown_delay == 1 && receipt.skill_exp_gained == 0);
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &hero));
        REQUIRE((hero.heroflag & 0x0800) != 0);
        REQUIRE(memcmp(before_w6, record + 6, sizeof(before_w6)) == 0);
        dm2_v1_runtime_test_minion_dest_bounds(0);
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    }
    /* The hand command uses the live party pose (SKProject c_engage.cpp:570).
     * Exercise the mounted CMDSTR field before the separate injected-XP case. */
    {
        uint8_t cls1, cls2;
        DM2_V1_SkprojectQueryCls1Receipt r1;
        DM2_V1_SkprojectQueryCls2Receipt r2;
        DM2_V1_CmdstrEntryReceipt field = {0};
        const uint8_t *record = dm2_v1_record_pool_address(pools, selected_item);
        int map, x, y, dir, row = -1, xp = 0;
        REQUIRE(record);
        REQUIRE(dm2_v1_runtime_get_party_pose(&map, &x, &y, &dir));
        REQUIRE(dm2_v1_skproject_query_cls1_from_record_ex(selected_item, pools, &cls1, &r1));
        REQUIRE(dm2_v1_skproject_query_cls2_from_record(selected_item, pools, &cls2, &r2));
        for (int cmd = 8; cmd < 12; ++cmd) {
            if (dm2_v1_query_cmdstr_entry_receipt(loader, cls1, cls2, cmd, 2, &field) &&
                field.found && field.value == 44) {
                REQUIRE(row == -1);
                row = cmd;
            }
        }
        REQUIRE(row >= 0);
        memset(&field, 0, sizeof(field));
        if (dm2_v1_query_cmdstr_entry_receipt(loader, cls1, cls2, row, 9, &field) && field.found)
            xp = field.value;
        {
            int success = dm2_v1_runtime_proceed_hand_command(menu, &receipt);
            if (!success) fprintf(stderr, "destination receipt fail_closed=%d set=%d xp=%d cooldown=%d\n",
                receipt.fail_closed, receipt.minion_dest_set, receipt.skill_exp_gained,
                receipt.hand_cooldown_delay);
            REQUIRE(success);
        }
        REQUIRE(receipt.minion_dest_set && !receipt.fail_closed && receipt.skill_exp_gained == xp);
        /* DOS records store words little-endian. Destination packs X, Y, map. */
        REQUIRE((record[6] | (record[7] << 8)) ==
                ((x & 31) | ((y & 31) << 5) | ((map & 63) << 10)));
        for (int skill = 0; skill < 20; ++skill) {
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
            if (after > before[skill]) ++changed;
            before[skill] = after;
        }
        REQUIRE(xp > 0 ? changed > 0 : changed == 0);
        changed = 0;
        printf("Retail minion destination CMDSTR %d XP %d\n", row, xp);
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, 44);
        REQUIRE(menu >= 0);
    }
    dm2_v1_runtime_test_minion_skill_exp(12);
    REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
    REQUIRE(receipt.minion_dest_set && !receipt.fail_closed);
    REQUIRE(receipt.skill_exp_gained > 0);
    for (int skill = 0; skill < 20; ++skill) {
        REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
        if (after > before[skill]) ++changed;
    }
    REQUIRE(changed > 0);
    puts("PASS: retail minion destination awards live skill XP");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
