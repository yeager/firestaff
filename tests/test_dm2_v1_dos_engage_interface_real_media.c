/* Live LOAD_GDAT_INTERFACE subtype-16 same-map path. The fixture seeds
 * in-memory text records; the DOS archive and save remain untouched. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>

extern void dm2_v1_runtime_test_hand_skill_exp(int, int);
extern int dm2_v1_runtime_test_interface_fixture(int);
extern int dm2_v1_runtime_test_interface_window(int);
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
    int menu = -1, ok = 0, x, y;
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
    for (int type = 5; type <= 10 && menu < 0; ++type)
        for (int index = 0; index < 1024 && menu < 0; ++index) {
            uint16_t item = (uint16_t)((type << 10) | index);
            if (!dm2_v1_record_pool_address(pools, item) ||
                !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL)) continue;
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
            menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, 54);
        }
    REQUIRE(menu >= 0);
    {
        int32_t before[20], after;
        int changed = 0;
        for (int skill = 0; skill < 20; ++skill)
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
        dm2_v1_runtime_test_hand_skill_exp(54, 12);
        REQUIRE(dm2_v1_runtime_test_interface_fixture(0));
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(!receipt.interface_loaded && !receipt.fail_closed);
        REQUIRE(receipt.skill_exp_gained == 12);
        for (int skill = 0; skill < 20; ++skill) {
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
            if (after > before[skill]) ++changed;
        }
        REQUIRE(changed > 0);
    }
    REQUIRE(dm2_v1_runtime_test_interface_window(-1) == 7);
    (void)dm2_v1_runtime_test_interface_window(7);
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
    REQUIRE(!receipt.interface_loaded && !receipt.fail_closed);
    REQUIRE(dm2_v1_runtime_test_interface_window(-1) == 1);
    (void)dm2_v1_runtime_test_interface_window(255);
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
    REQUIRE(!receipt.interface_loaded && !receipt.fail_closed);
    REQUIRE(dm2_v1_runtime_test_interface_window(-1) == 1);
    x = dm2_v1_runtime_get_party_x();
    y = dm2_v1_runtime_get_party_y();
    REQUIRE(dm2_v1_runtime_test_interface_fixture(1));
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
    REQUIRE(receipt.interface_loaded && !receipt.fail_closed);
    REQUIRE(dm2_v1_runtime_get_party_x() != x || dm2_v1_runtime_get_party_y() != y);
    puts("PASS: retail interface menu, no-match and same-map text match");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
