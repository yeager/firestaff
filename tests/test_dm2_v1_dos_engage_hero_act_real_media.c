/* Exercise HERO_ACT with retail CMDSTR rows and controlled champion MP.
 * The seed modifies only the in-memory session. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>

extern int dm2_v1_runtime_test_set_hero_mp(int, int16_t);
extern int dm2_v1_runtime_test_clear_hand_cooldown(int, int);
extern int dm2_v1_runtime_test_hand_menu_slot(int, int, int);
extern int dm2_v1_runtime_test_fill_enchant_timer_queue(void);
extern uint32_t dm2_v1_runtime_test_timer_queue_fingerprint(void);
extern uint32_t dm2_v1_runtime_test_hand_dispatch_fingerprint(void);

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    const int aura[] = {1, 0, 2}, mp[] = {0, 1, 3, 4};
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_EngageCommandRequest request = {0};
    DM2_V1_EngageCommandReceipt receipt;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_SourceTimer timer;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    int ok = 0;
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); goto done; } } while (0)
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.hero_index = 0;
    request.cmd.action_id = 33;
    request.cmd.delay = 32;
    request.cmd.skill_exp = 20;
    for (unsigned i = 0; i < sizeof(mp) / sizeof(mp[0]); ++i) {
        uint32_t now = (uint32_t)dm2_v1_runtime_get_tick_count();
        uint32_t queue_before = dm2_v1_runtime_test_timer_queue_fingerprint();
        int found = 0;
        unsigned duration = (32u + 8u * i) * 3u;
        if (mp[i] < 4) duration >>= 1;
        request.cmd.delay = (int16_t)(32u + 8u * i);
        REQUIRE(dm2_v1_runtime_test_set_hero_mp(0, (int16_t)mp[i]));
        REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt));
        REQUIRE(!receipt.fail_closed && receipt.enchantment_cast == (mp[i] != 0));
        REQUIRE(receipt.skill_exp_gained == (mp[i] < 4 ? 5 : 20));
        REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &hero) && hero.cur_mp == 0);
        if (!mp[i]) {
            REQUIRE(dm2_v1_runtime_test_timer_queue_fingerprint() == queue_before);
            continue;
        }
        REQUIRE(hero.ench_aura == 1);
        for (unsigned j = 0; j < DM2_V1_SOURCE_TIMER_MAX &&
             dm2_v1_runtime_get_enchant_timer((uint16_t)j, &timer); ++j)
            if ((timer.actor & 1u) &&
                dm2_v1_source_timer_tick(&timer) == ((now + duration) & DM2_V1_SOURCE_TIMER_TICK_MASK) &&
                timer.value_a == (int16_t)(duration >> 5)) ++found;
        REQUIRE(found == 1);
    }
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
    REQUIRE(dm2_v1_runtime_activate_action_hand(0, 0));
    for (int action = 33; action <= 35; ++action) {
        int menu = -1;
        for (int type = 5; type <= 10 && menu < 0; ++type)
            for (int index = 0; index < 1024 && menu < 0; ++index) {
                uint16_t item = (uint16_t)((type << 10) | index);
                if (!dm2_v1_record_pool_address(pools, item) ||
                    !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL)) continue;
                REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
                menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, action);
            }
        REQUIRE(menu >= 0);
        REQUIRE(dm2_v1_runtime_test_set_hero_mp(0, 4));
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        {
            int result = dm2_v1_runtime_proceed_hand_command(menu, &receipt);
            if (!result) fprintf(stderr, "action=%d menu=%d fail=%d valid=%d\n", action, menu, receipt.fail_closed, receipt.valid);
            REQUIRE(result);
        }
        REQUIRE(receipt.enchantment_cast && !receipt.fail_closed);
        REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &hero));
        REQUIRE(hero.ench_aura == aura[action - 33] && hero.cur_mp == 0);
        if (action == 35) {
            uint32_t hand_before, queue_before;
            REQUIRE(dm2_v1_runtime_test_fill_enchant_timer_queue());
            REQUIRE(dm2_v1_runtime_test_set_hero_mp(0, 4));
            REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
            /* The first cast spent a charge of the item, and the command
             * list drops entries whose charge is gone (IS_ITEM_HAND_ACTIVABLE),
             * so look for an item that still offers HERO_ACT before taking
             * its menu slot again. */
            menu = -1;
            for (int type = 5; type <= 10 && menu < 0; ++type)
                for (int index = 0; index < 1024 && menu < 0; ++index) {
                    uint16_t item = (uint16_t)((type << 10) | index);
                    if (!dm2_v1_record_pool_address(pools, item) ||
                        !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL)) continue;
                    REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
                    menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, action);
                }
            REQUIRE(menu >= 0);
            hand_before = dm2_v1_runtime_test_hand_dispatch_fingerprint();
            queue_before = dm2_v1_runtime_test_timer_queue_fingerprint();
            REQUIRE(!dm2_v1_runtime_proceed_hand_command(menu, &receipt));
            REQUIRE(receipt.fail_closed);
            REQUIRE(dm2_v1_runtime_test_hand_dispatch_fingerprint() == hand_before);
            REQUIRE(dm2_v1_runtime_test_timer_queue_fingerprint() == queue_before);
        }
    }
    puts("PASS: HERO_ACT MP boundaries, retail menus and queue rollback");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
