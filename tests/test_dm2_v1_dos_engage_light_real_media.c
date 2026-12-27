/* Seeded DOS hand-menu light commands, skill XP and queue rollback. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>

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
    {
        const int actions[] = {6, 38, 39};
        int tested = 0, last_menu = -1;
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
        REQUIRE(tested > 0 && last_menu >= 0 && last_item != 0xffffu);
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
