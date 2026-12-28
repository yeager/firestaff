/* Exercise subtype-15 through a real hand menu. Only the owned session copy
 * is seeded. The original DOS data and saved games remain untouched. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>

extern int dm2_v1_runtime_test_interface_fixture(int);
extern int dm2_v1_runtime_test_clear_hand_cooldown(int, int);
extern int dm2_v1_runtime_test_hand_menu_slot(int, int, int);

static unsigned read_word(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static void write_word(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_BootNewDungeonReceipt load;
    DM2_V1_BootChampionSelectionCensus roster;
    DM2_V1_EngageCommandReceipt receipt;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    uint8_t *source, *target, *other[3] = {NULL, NULL, NULL};
    int selected = 0, menu = -1, x, y, handle, ok = 0;
    unsigned source_word, target_word;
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
    REQUIRE(dm2_v1_runtime_test_interface_fixture(0));
    REQUIRE(dm2_v1_runtime_test_interface_fixture(1));
    x = dm2_v1_runtime_get_party_x();
    y = dm2_v1_runtime_get_party_y();
    handle = dm2_v1_dungeon_get_first_thing(dungeon, 0, x, y);
    REQUIRE(handle != -1);
    source = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools, (int16_t)handle);
    target = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools, (int16_t)(handle + 1));
    REQUIRE(source && target);
    write_word(source + 2, (15u << 11) | 3u);
    source_word = read_word(source + 2);
    target_word = read_word(target + 2);
    REQUIRE((target_word >> 11) == 15u && (target_word & 1u));
    /* Seed three existing text records on a different map in the session
     * copy. Preserve their links and all serialized media. */
    {
        int found = 0;
        for (int map = 1; map < dungeon->level_count && found < 3; ++map)
            for (int xx = 0; xx < dungeon->level_widths[map] && found < 3; ++xx)
                for (int yy = 0; yy < dungeon->level_heights[map] && found < 3; ++yy) {
                    int link = dm2_v1_dungeon_get_first_thing(dungeon, map, xx, yy);
                    for (int n = 0; link != -1 && (uint16_t)link != 0xfffeu &&
                         (((uint16_t)link >> 10) & 15u) <= 3u && n < 1024 && found < 3; ++n) {
                        int16_t next;
                        uint8_t *record = dm2_v1_record_pool_address_mut(
                            (DM2_V1_RecordPoolSet *)pools, (int16_t)link);
                        REQUIRE(record && dm2_v1_record_pool_next_link(pools, (int16_t)link, &next));
                        if ((((uint16_t)link >> 10) & 15u) == 2u &&
                            (read_word(record + 2) & 6u) == 2u) {
                            int duplicate = 0;
                            for (int j = 0; j < found; ++j)
                                if (other[j] == record) duplicate = 1;
                            if (!duplicate) other[found++] = record;
                        }
                        link = next;
                    }
                }
        REQUIRE(found == 3);
        write_word(other[0] + 2, (15u << 11) | 3u);
        write_word(other[1] + 2, (15u << 11) | 2u);
        write_word(other[2] + 2, (14u << 11) | 3u);
    }
    /* A cycle must be rejected before either target changes. */
    write_word(target, (unsigned)handle + 1u);
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    (void)dm2_v1_runtime_proceed_hand_command(menu, &receipt);
    REQUIRE(receipt.fail_closed);
    REQUIRE(read_word(source + 2) == source_word && read_word(target + 2) == target_word);
    REQUIRE(read_word(other[0] + 2) == ((15u << 11) | 3u));
    write_word(target, 0xfffeu);
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
    REQUIRE(!receipt.interface_loaded && !receipt.fail_closed);
    REQUIRE(read_word(source + 2) == (source_word & ~1u));
    REQUIRE(read_word(target + 2) == (target_word & ~1u));
    REQUIRE(read_word(other[0] + 2) == ((15u << 11) | 2u));
    REQUIRE(read_word(other[1] + 2) == ((15u << 11) | 2u));
    REQUIRE(read_word(other[2] + 2) == ((14u << 11) | 3u));
    REQUIRE(dm2_v1_runtime_get_party_x() == x && dm2_v1_runtime_get_party_y() == y);
    puts("PASS: subtype-15 clears target flags without movement; invalid chains are atomic");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
