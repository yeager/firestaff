/* Live LOAD_GDAT_INTERFACE subtype-16 paths. The fixture seeds
 * in-memory text records; the DOS archive and save remain untouched. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void dm2_v1_runtime_test_hand_skill_exp(int, int);
extern int dm2_v1_runtime_test_interface_fixture(int);
extern int dm2_v1_runtime_test_interface_window(int);
extern int dm2_v1_runtime_test_interface_sound(int *, int *, int *);
extern int dm2_v1_runtime_test_interface_sound_seed(void);
extern int dm2_v1_runtime_test_floor_sound_seed(void);
extern int dm2_v1_runtime_test_floor_decorated_seed(void);
extern int dm2_v1_runtime_test_floor_sound_result(void);
extern int dm2_v1_runtime_test_interface_sensors(int);
extern int dm2_v1_runtime_test_floor_inventory_absent(void);
extern int dm2_v1_runtime_test_floor_chest_seed(void);
extern int dm2_v1_runtime_test_floor_chest_plan(void);
extern int dm2_v1_runtime_test_interface_sensor_timer(int, int, int, int);
extern uint32_t dm2_v1_runtime_test_timer_queue_fingerprint(void);
extern int dm2_v1_runtime_test_fill_enchant_timer_queue(void);
extern int dm2_v1_runtime_test_clear_hand_cooldown(int, int);
extern int dm2_v1_runtime_test_hand_menu_slot(int, int, int);
extern int dm2_v1_runtime_test_light_cell(int, int, int, int, int *, int *);
extern int dm2_v1_runtime_test_saved_stone_prepass(int, int, int);
extern int dm2_v1_runtime_test_saved_teleporter_detail(int, int, int);
extern int dm2_v1_runtime_test_saved_class34(int, int, int, int, int *);

/* Resume uses the saved tile links, which can differ from the mounted dungeon. */
static int test_resume_interface(const char *archive, int cross)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_EngageCommandRequest request = {0};
    DM2_V1_EngageCommandReceipt receipt;
    char save[1024];
    int map = -1, x = -1, y = -1, old_dir, m, px, py, dir, count = 0, ok = 0;
    const uint8_t *first = NULL;
    const uint8_t *targets[1024];
    uint16_t words[1024];
    uint8_t *destination = NULL, *source = NULL;
    int dest_map = -1, dest_x = -1, dest_y = -1;
    int source_map = -1, source_x = -1, source_y = -1;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "resume clear FAIL %d: %s\n", __LINE__, #c); goto done; } } while (0)
    if (snprintf(save, sizeof(save), "%s::data/sksave3.bak", archive) >= (int)sizeof(save)) return 1;
    CHECK(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    CHECK(dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    candidate = launch.profile->game_load_runtime_session_candidate;
    CHECK(candidate && candidate->sksave_map_owner_valid);
    CHECK(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    CHECK(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
    CHECK(dm2_v1_runtime_get_party_pose(&m, &px, &py, &old_dir));
    if (!cross) {
        int tested = 0;
        DM2_V1_SksaveMapOwner *owner = &candidate->sksave_map_owner;
        for (int xx = 0; xx < dungeon->level_widths[3] && !tested; ++xx)
        for (int yy = 0; yy < dungeon->level_heights[3] && !tested; ++yy) {
            uint16_t root;
            size_t offset = owner->map_tile_offsets[3] +
                (size_t)xx * dungeon->level_heights[3] + yy;
            int raw, first;
            uint8_t before;
            if (offset >= owner->map_tiles_size ||
                !dm2_v1_sksave_map_owner_tile_record_link(owner, 3, xx, yy, &root) ||
                root != 0xfffeu || (owner->map_tiles[offset] >> 5) > 1 ||
                (owner->map_tiles[offset] & 0x10u)) continue;
            before = owner->map_tiles[offset];
            owner->map_tiles[offset] ^= 1u;
            /* Ensure the saved value differs from the mounted source. */
            if (owner->map_tiles[offset] == dm2_v1_dungeon_get_tile_raw(dungeon, 3, xx, yy))
                owner->map_tiles[offset] ^= 2u;
            CHECK(dm2_v1_runtime_test_light_cell(3, xx, yy, 1, &raw, &first));
            CHECK(raw == owner->map_tiles[offset] && first == -1);
            CHECK(dm2_v1_runtime_test_light_cell(3, xx, yy, 3, &raw, &first));
            CHECK(!!dm2_v1_runtime_test_light_cell(3, xx, yy, 2, &raw, &first) ==
                  ((owner->map_tiles[offset] >> 5) == 0));
            CHECK(!dm2_v1_runtime_test_light_cell(3, xx, yy, 0, &raw, &first));
            owner->map_tiles[offset] = before;
            tested = 1;
        }
        CHECK(tested);
        tested = 0;
        for (int xx = 0; xx < dungeon->level_widths[3] && !tested; ++xx)
        for (int yy = 0; yy < dungeon->level_heights[3] && !tested; ++yy) {
            uint16_t root;
            size_t offset = owner->map_tile_offsets[3] +
                (size_t)xx * dungeon->level_heights[3] + yy;
            int raw, first;
            uint8_t before;
            if (offset >= owner->map_tiles_size ||
                (owner->map_tiles[offset] >> 5) != 0 ||
                !dm2_v1_sksave_map_owner_tile_record_link(owner, 3, xx, yy, &root) ||
                root == 0xfffeu ||
                !dm2_v1_record_pool_address(pools, (int16_t)root)) continue;
            before = owner->map_tiles[offset];
            owner->map_tiles[offset] ^= 1u;
            if (owner->map_tiles[offset] == dm2_v1_dungeon_get_tile_raw(dungeon, 3, xx, yy))
                owner->map_tiles[offset] ^= 2u;
            CHECK(dm2_v1_runtime_test_light_cell(3, xx, yy, 2, &raw, &first));
            CHECK(raw == owner->map_tiles[offset] && first == root);
            CHECK(!dm2_v1_runtime_test_light_cell(3, xx, yy, 1, &raw, &first));
            owner->map_tiles[offset] = before;
            tested = 1;
        }
        CHECK(tested);
        tested = 0;
        for (int map = 0; map < dungeon->level_count && !tested; ++map)
        for (int xx = 0; xx < dungeon->level_widths[map] && !tested; ++xx)
        for (int yy = 0; yy < dungeon->level_heights[map] && !tested; ++yy) {
            uint16_t root;
            size_t offset = owner->map_tile_offsets[map] +
                (size_t)xx * dungeon->level_heights[map] + yy;
            int raw, first;
            uint8_t before;
            if (offset >= owner->map_tiles_size ||
                (owner->map_tiles[offset] >> 5) != 2 ||
                !(owner->map_tiles[offset] & 8u) ||
                !dm2_v1_sksave_map_owner_tile_record_link(owner, map, xx, yy, &root) ||
                root == 0xfffeu ||
                !dm2_v1_record_pool_address(pools, (int16_t)root)) continue;
            before = owner->map_tiles[offset];
            owner->map_tiles[offset] ^= 1u;
            if (owner->map_tiles[offset] == dm2_v1_dungeon_get_tile_raw(dungeon, map, xx, yy))
                owner->map_tiles[offset] ^= 2u;
            CHECK(dm2_v1_runtime_test_light_cell(map, xx, yy, 3, &raw, &first));
            CHECK(raw == owner->map_tiles[offset] && first == root);
            CHECK(!dm2_v1_runtime_test_light_cell(map, xx, yy, 1, &raw, &first));
            CHECK(dm2_v1_runtime_test_saved_stone_prepass(map, xx, yy));
            owner->map_tiles[offset] = before;
            tested = 1;
        }
        CHECK(tested);
        tested = 0;
        for (int map = 0; map < dungeon->level_count && !tested; ++map)
        for (int xx = 0; xx < dungeon->level_widths[map] && !tested; ++xx)
        for (int yy = 0; yy < dungeon->level_heights[map] && !tested; ++yy) {
            uint16_t root, w2, w4;
            const uint8_t *record;
            size_t origin = owner->map_tile_offsets[map] +
                (size_t)xx * dungeon->level_heights[map] + yy;
            size_t dest;
            int dm, dx, dy;
            uint8_t origin_byte, dest_byte;
            if (origin >= owner->map_tiles_size ||
                (owner->map_tiles[origin] >> 5) != 5 ||
                dm2_v1_runtime_test_saved_teleporter_detail(map, xx, yy) != 1 ||
                !dm2_v1_sksave_map_owner_tile_record_link(owner, map, xx, yy, &root) ||
                !(record = dm2_v1_record_pool_address(pools, (int16_t)root))) continue;
            w2 = pools->source_words_big_endian
                ? (uint16_t)(((uint16_t)record[2] << 8) | record[3])
                : (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
            w4 = pools->source_words_big_endian
                ? (uint16_t)(((uint16_t)record[4] << 8) | record[5])
                : (uint16_t)(record[4] | ((uint16_t)record[5] << 8));
            dm = w4 >> 8; dx = w2 & 31; dy = (w2 >> 5) & 31;
            if (dm >= dungeon->level_count || dx >= dungeon->level_widths[dm] ||
                dy >= dungeon->level_heights[dm]) continue;
            dest = owner->map_tile_offsets[dm] +
                (size_t)dx * dungeon->level_heights[dm] + dy;
            if (dest >= owner->map_tiles_size || dest == origin) continue;
            dest_byte = owner->map_tiles[dest];
            owner->map_tiles[dest] = 0;
            CHECK(dm2_v1_runtime_test_saved_teleporter_detail(map, xx, yy) == 0);
            owner->map_tiles[dest] = dest_byte;
            origin_byte = owner->map_tiles[origin];
            owner->map_tiles[origin] = 0;
            CHECK(dm2_v1_runtime_test_saved_teleporter_detail(map, xx, yy) == -1);
            owner->map_tiles[origin] = origin_byte;
            tested = 1;
        }
        CHECK(tested);
        tested = 0;
        {
            static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
            for (int map = 0; map < dungeon->level_count && !tested; ++map)
            for (int xx = 0; xx < dungeon->level_widths[map] && !tested; ++xx)
            for (int yy = 0; yy < dungeon->level_heights[map] && !tested; ++yy) {
                size_t offset = owner->map_tile_offsets[map] +
                    (size_t)xx * dungeon->level_heights[map] + yy;
                if (offset >= owner->map_tiles_size || (owner->map_tiles[offset] >> 5) != 4)
                    continue;
                for (int dir = 0; dir < 4 && !tested; ++dir) {
                    int ax = xx + dx[(dir + 1) & 3], ay = yy + dy[(dir + 1) & 3];
                    int link;
                    uint16_t adjacent;
                    if (((owner->map_tiles[offset] >> 3) & 1) == (dir & 1) ||
                        !dm2_v1_sksave_map_owner_tile_record_link(owner, map, ax, ay, &adjacent) ||
                        !dm2_v1_runtime_test_saved_class34(map, xx, yy, dir, &link)) continue;
                    CHECK(link == adjacent);
                    tested = 1;
                }
            }
        }
        CHECK(tested);
        {
            static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
            unsigned edges = 0;
            for (int map = 0; map < dungeon->level_count && edges != 15u; ++map)
            for (int xx = 0; xx < dungeon->level_widths[map]; ++xx)
            for (int yy = 0; yy < dungeon->level_heights[map]; ++yy) {
                uint16_t root;
                size_t offset = owner->map_tile_offsets[map] +
                    (size_t)xx * dungeon->level_heights[map] + yy;
                if (offset >= owner->map_tiles_size ||
                    !dm2_v1_sksave_map_owner_tile_record_link(owner, map, xx, yy, &root) ||
                    root != 0xfffeu) continue;
                for (int side = 0; side < 4; ++side) {
                    int ax = xx + dx[side], ay = yy + dy[side];
                    int dir = (side + 3) & 3, link;
                    uint8_t original;
                    if ((edges & (1u << side)) ||
                        (ax >= 0 && ay >= 0 && ax < dungeon->level_widths[map] &&
                         ay < dungeon->level_heights[map])) continue;
                    original = owner->map_tiles[offset];
                    owner->map_tiles[offset] = (uint8_t)(0x80u | ((dir & 1) ? 0u : 8u));
                    CHECK(dm2_v1_runtime_test_saved_class34(map, xx, yy, dir, &link));
                    CHECK(link == 0xfffe);
                    owner->map_tiles[offset] = original;
                    edges |= 1u << side;
                }
            }
            CHECK(edges == 15u);
        }
    }
    for (int level = 0; level < dungeon->level_count; ++level)
    for (int xx = 0; xx < dungeon->level_widths[level]; ++xx)
    for (int yy = 0; yy < dungeon->level_heights[level]; ++yy) {
        uint16_t link;
        CHECK(dm2_v1_sksave_map_owner_tile_record_link(&candidate->sksave_map_owner,
              level, xx, yy, &link));
        for (int n = 0; link != 0xfffeu && n < 1024; ++n) {
            int16_t next;
            uint16_t word;
            const uint8_t *record = dm2_v1_record_pool_address(pools, (int16_t)link);
            if (!record) fprintf(stderr, "missing saved record %04x at %d/%d/%d\n", link, level, xx, yy);
            CHECK(record);
            CHECK(dm2_v1_record_pool_next_link(pools, (int16_t)link, &next));
            word = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
            if (dm2_v1_record_handle_pool((int16_t)link) == 2 &&
                (word & 7u) == 3u && ((word >> 11) & 31u) == 15u) {
                CHECK(count < 1024);
                targets[count] = record;
                words[count] = word;
                ++count;
                if (!first) { first = record; map = level; x = xx; y = yy; }
            }
            if (cross && dm2_v1_record_handle_pool((int16_t)link) == 2 &&
                n == 0 && (uint16_t)next == 0xfffeu &&
                (candidate->sksave_map_owner.map_tiles[
                    candidate->sksave_map_owner.map_tile_offsets[level] +
                    xx * dungeon->level_heights[level] + yy] >> 5) == 1) {
                if (!destination) {
                    destination = (uint8_t *)(uintptr_t)record;
                    dest_map = level; dest_x = xx; dest_y = yy;
                } else if (!source && level != dest_map) {
                    source = (uint8_t *)(uintptr_t)record;
                    source_map = level; source_x = xx; source_y = yy;
                }
            }
            link = (uint16_t)next;
        }
    }
    CHECK(first && count > 0);
    if (cross) {
        CHECK(destination && source);
        map = source_map; x = source_x; y = source_y;
        /* Seed the live saved records only. */
        for (int i = 0; i < count; ++i)
            ((uint8_t *)(uintptr_t)targets[i])[2] &= (uint8_t)~1u;
        destination[2] = 3u; destination[3] = 15u << 3;
        source[2] = 2u; source[3] = 16u << 3;
    }
    dm2_v1_runtime_set_position(map, x, y, old_dir);
    if (cross) {
        uint16_t root;
        CHECK(dm2_v1_sksave_map_owner_tile_record_link(&candidate->sksave_map_owner, map, x, y, &root));
        CHECK(dm2_v1_record_pool_address(pools, (int16_t)root) == source);
        CHECK(source[2] == 2 && source[3] == 128);
    }
    request.hero_index = 0; request.hero_alive = 1; request.hero_hp = 1;
    request.cmd.action_id = 54;
    CHECK(dm2_v1_runtime_engage_command(&request, &receipt));
    CHECK(!receipt.fail_closed && receipt.interface_loaded == cross);
    if (!cross) for (int i = 0; i < count; ++i)
        CHECK((uint16_t)(targets[i][2] | ((uint16_t)targets[i][3] << 8)) ==
              (uint16_t)(words[i] & ~1u));
    CHECK(dm2_v1_runtime_get_party_pose(&m, &px, &py, &dir));
    CHECK(m == (cross ? dest_map : map) && px == (cross ? dest_x : x) &&
          py == (cross ? dest_y : y) && dir == old_dir);
    puts("PASS: resumed interface uses saved DB2 targets and tile links");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef CHECK
}

int main(int argc, char **argv)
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
    if (argc > 1 && strcmp(argv[1], "resume-clear") == 0) return test_resume_interface(archive, 0);
    if (argc > 1 && strcmp(argv[1], "resume-cross") == 0) return test_resume_interface(archive, 1);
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
    if (argc > 1) {
        int old_map, old_x, old_y, old_dir, map, px, py, dir;
        (void)argv;
        REQUIRE(dm2_v1_runtime_get_party_pose(&old_map, &old_x, &old_y, &old_dir));
        REQUIRE(old_map == 0);
        if (strcmp(argv[1], "blocked") == 0) {
            REQUIRE(dm2_v1_runtime_test_interface_fixture(3));
            REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
            REQUIRE(!dm2_v1_runtime_proceed_hand_command(menu, &receipt));
            REQUIRE(receipt.fail_closed && !receipt.interface_loaded);
            REQUIRE(dm2_v1_runtime_get_party_pose(&map, &px, &py, &dir));
            REQUIRE(map == old_map && px == old_x && py == old_y && dir == old_dir);
            puts("PASS: unbound destination actuator rejects without movement");
            ok = 1;
            goto done;
        }
        REQUIRE(dm2_v1_runtime_test_interface_fixture(strcmp(argv[1], "sensor-decorated") == 0 ? 6 : 2));
        if (strcmp(argv[1], "sensors") == 0 || strcmp(argv[1], "sensor-sound") == 0 ||
            strcmp(argv[1], "sensor-full") == 0 || strcmp(argv[1], "sensor-direction") == 0 || strcmp(argv[1], "sensor-mismatch") == 0 || strcmp(argv[1], "sensor-audio") == 0 || strcmp(argv[1], "sensor-decorated") == 0 || strcmp(argv[1], "sensor-audio-full") == 0 || strcmp(argv[1], "sensor-inert") == 0 || strcmp(argv[1], "sensor-mixed") == 0 || strcmp(argv[1], "sensor-inert-seven") == 0 || strcmp(argv[1], "sensor-inventory") == 0 || strcmp(argv[1], "sensor-chest") == 0) {
            int chest = strcmp(argv[1], "sensor-chest") == 0;
            int inventory = strcmp(argv[1], "sensor-inventory") == 0;
            int seven = strcmp(argv[1], "sensor-inert-seven") == 0;
            int mixed = strcmp(argv[1], "sensor-mixed") == 0;
            int inert = strcmp(argv[1], "sensor-inert") == 0;
            int audio_full = strcmp(argv[1], "sensor-audio-full") == 0;
            int decorated = strcmp(argv[1], "sensor-decorated") == 0;
            int audio = strcmp(argv[1], "sensor-audio") == 0;
            int mismatch = strcmp(argv[1], "sensor-mismatch") == 0;
            int full = strcmp(argv[1], "sensor-full") == 0;
            int reject = strcmp(argv[1], "sensor-sound") == 0;
            uint32_t before;
            if (inventory) REQUIRE(dm2_v1_runtime_test_floor_inventory_absent());
            if (chest) REQUIRE(dm2_v1_runtime_test_floor_chest_seed());
            REQUIRE(dm2_v1_runtime_test_interface_sensors(chest ? 12 : inventory ? 11 : seven ? 10 : mixed ? 9 : inert ? 8 : audio_full ? 7 : decorated ? 5 : audio ? 4 : mismatch ? 3 : strcmp(argv[1], "sensor-direction") == 0 ? 2 : reject));
            if (chest) {
                REQUIRE(dm2_v1_runtime_test_floor_chest_plan());
                puts("PASS: detached chest triggers both floor sensor plans");
                ok = 1;
                goto done;
            }
            REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
            if (decorated) REQUIRE(dm2_v1_runtime_test_floor_decorated_seed());
            if (audio || audio_full) REQUIRE(dm2_v1_runtime_test_floor_sound_seed());
            if (full || audio_full) REQUIRE(dm2_v1_runtime_test_fill_enchant_timer_queue());
            before = dm2_v1_runtime_test_timer_queue_fingerprint();
            if (reject || full || audio_full) {
                REQUIRE(!dm2_v1_runtime_proceed_hand_command(menu, &receipt));
                REQUIRE(receipt.fail_closed && !receipt.interface_loaded);
                REQUIRE(dm2_v1_runtime_test_timer_queue_fingerprint() == before);
                if (audio_full) REQUIRE(dm2_v1_runtime_test_floor_sound_result() == 0);
                REQUIRE(dm2_v1_runtime_get_party_pose(&map, &px, &py, &dir));
                REQUIRE(map == old_map && px == old_x && py == old_y && dir == old_dir);
            } else {
                REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
                REQUIRE(receipt.interface_loaded && !receipt.fail_closed);
                REQUIRE(dm2_v1_runtime_get_party_pose(&map, &px, &py, &dir));
                REQUIRE(map > 0 && dir == old_dir);
                REQUIRE(dm2_v1_runtime_test_interface_sensor_timer(old_map, 7, 9, (inventory || chest) ? 0 : 1) == (inert || seven ? 0 : 1));
                REQUIRE(dm2_v1_runtime_test_interface_sensor_timer(map, 8, 10, (inventory || chest) ? 0 : mismatch ? 1 : 0) == (inert || mixed || seven ? 0 : 1));
                if (decorated) REQUIRE(dm2_v1_runtime_test_floor_sound_result() == 2);
                if (audio) REQUIRE(dm2_v1_runtime_test_floor_sound_result() == 1);
            }
            puts("PASS: interface floor sensor transaction");
            ok = 1;
            goto done;
        }
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(receipt.interface_loaded && !receipt.fail_closed);
        REQUIRE(dm2_v1_runtime_get_party_pose(&map, &px, &py, &dir));
        REQUIRE(map > 0 && dir == old_dir);
        {
            int link = dm2_v1_dungeon_get_first_thing(dungeon, map, px, py);
            const uint8_t *record = dm2_v1_record_pool_address(pools, (int16_t)link);
            unsigned word;
            REQUIRE(link != -1 && record);
            word = pools->source_words_big_endian
                ? ((unsigned)record[2] << 8) | record[3]
                : ((unsigned)record[3] << 8) | record[2];
            REQUIRE((word & 7u) == 3u && ((word >> 11) & 31u) == 15u);
        }
        puts("PASS: seeded cross-map interface floor transition");
        ok = 1;
        goto done;
    }
    x = dm2_v1_runtime_get_party_x();
    y = dm2_v1_runtime_get_party_y();
    REQUIRE(dm2_v1_runtime_test_interface_fixture(1));
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    REQUIRE(dm2_v1_runtime_test_interface_sound_seed());
    REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
    REQUIRE(receipt.interface_loaded && !receipt.fail_closed);
    {
        int sample, priority, volume;
        REQUIRE(dm2_v1_runtime_test_interface_sound(&sample, &priority, &volume));
        REQUIRE(sample == 42 && priority == 0x8c && volume == 0x80);
    }
    REQUIRE(dm2_v1_runtime_get_party_x() != x || dm2_v1_runtime_get_party_y() != y);
    puts("PASS: retail interface menu, no-match and same-map text match");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
