/* Verify light-bearing EQUIP using an in-memory DOS inventory seed. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_item_ops_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern uint16_t dm2_v1_runtime_test_get_savegame_light(void);
extern int16_t dm2_v1_runtime_test_get_light(void);
extern int dm2_v1_runtime_test_light_check_pending(void);

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_EngageCommandRequest request = {0};
    DM2_V1_EngageCommandReceipt receipt;
    uint16_t selected = 0xffffu;
    int16_t delta = 0, before;
    int ok = 0;
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d\n", __LINE__); goto cleanup; } } while (0)
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
    for (int type = 5; type <= 10 && selected == 0xffffu; ++type) {
        for (int index = 0; index < 1024; ++index) {
            uint16_t item = (uint16_t)((type << 10) | index);
            DM2_V1_Hero hero;
            DM2_V1_ProcessItemBonusReceipt removed, added;
            if (!dm2_v1_record_pool_address(pools, item) ||
                !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL))
                continue;
            memset(&hero, 0, sizeof(hero));
            for (int s = 0; s < DM2_NUM_ITEMS; ++s) hero.item[s] = -1;
            if (!dm2_v1_process_source_item_bonus_for_timer_deferred_light(
                    &hero, 0, item, 11, -1, pools, loader, &removed) ||
                !dm2_v1_process_source_item_bonus_for_timer_deferred_light(
                    &hero, 0, item, 0, 1, pools, loader, &added)) continue;
            if (!added.light_recalc_count) continue;
            selected = item;
            delta = (int16_t)(removed.light_w00_delta + added.light_w00_delta);
            break;
        }
    }
    REQUIRE(selected != 0xffffu);
    REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, 0xffffu) == 0);
    REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 11, selected) == 0);
    before = dm2_v1_runtime_test_get_light();
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.hero_index = 0;
    request.hand = 0;
    request.cmd.action_id = 17;
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) && receipt.equipped);
    REQUIRE(dm2_v1_runtime_test_light_check_pending());
    REQUIRE(dm2_v1_runtime_test_get_light() == (int16_t)(before + delta));
    REQUIRE(dm2_v1_runtime_test_get_savegame_light() == (uint16_t)(before + delta));
    REQUIRE(dm2_v1_runtime_get_champion_inventory_object(0, 0) == selected);
    REQUIRE(dm2_v1_runtime_get_champion_inventory_object(0, 11) == 0);
    /* A hand-slot click removes the same source light owner. The next
     * runtime tick consumes the request before the following click. */
    REQUIRE(dm2_v1_runtime_set_leader_hand_object(0xffffu) == 0);
    dm2_v1_runtime_tick();
    REQUIRE(!dm2_v1_runtime_test_light_check_pending());
    for (int position = 0; position < 4 &&
         dm2_v1_runtime_get_source_leader_champion_index() != 0; ++position)
        dm2_v1_runtime_select_leader_at_position(position);
    REQUIRE(dm2_v1_runtime_get_source_leader_champion_index() == 0);
    REQUIRE(dm2_v1_runtime_click_inventory_eye());
    /* Seed after the tick so the click is independent of queued save timers. */
    REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, selected) == 0);
    REQUIRE(dm2_v1_runtime_click_item_slot(8, NULL));
    REQUIRE(dm2_v1_runtime_get_leader_hand_object() == selected);
    REQUIRE(dm2_v1_runtime_get_champion_inventory_object(0, 0) == 0);
    REQUIRE(dm2_v1_runtime_test_light_check_pending());
    REQUIRE(dm2_v1_runtime_click_item_slot(8, NULL));
    REQUIRE(dm2_v1_runtime_get_champion_inventory_object(0, 0) == selected);
    puts("PASS: seeded DOS light-bearing equipment updates ownership and light");
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
