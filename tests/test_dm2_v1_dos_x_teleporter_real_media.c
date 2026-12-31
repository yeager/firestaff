/* The X marks of the original DOS dungeon and command 54 that uses them
 * (SKULLWIN c_gdatfile.cpp:2008 and 2108, SKWINSPX v4 ENGAGE_X_TELEPORTER).
 * Every mark (text usage 15) leads to the village mark (usage 16), which leads
 * back to the mark used last.  Exits with 77 without the original archive. */
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int map, x, y; int16_t handle; } Mark;
static const DM2_V1_RecordPoolSet *pools;

static unsigned word_of(const Mark *mark)
{
    const uint8_t *record = dm2_v1_record_pool_address(pools, mark->handle);
    return record ? record[2] | ((unsigned)record[3] << 8) : 0u;
}

static int stand(int map, int x, int y)
{
    int m, px, py, dir;
    return dm2_v1_runtime_get_party_pose(&m, &px, &py, &dir) && m == map &&
        px == x && py == y && dir == 1;
}

static int use(void)
{
    DM2_V1_EngageCommandRequest request;
    DM2_V1_EngageCommandReceipt receipt;
    memset(&request, 0, sizeof(request));
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.cmd.action_id = 54;
    return dm2_v1_runtime_engage_command(&request, &receipt) &&
        !receipt.fail_closed && receipt.interface_loaded;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_BootNewDungeonReceipt load;
    DM2_V1_BootChampionSelectionCensus roster;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_AssetLoader *loader;
    FILE *file = archive ? fopen(archive, "rb") : NULL;
    Mark marks[16], home = {-1, 0, 0, 0};
    int count = 0, selected = 0, ok = 0;
#define REQUIRE(c) do { if (!(c)) { \
    printf("FAIL line %d: %s\n", __LINE__, #c); goto done; } } while (0)
    if (!file) return 77;
    fclose(file);
    memset(&launch, 0, sizeof(launch));
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile);
    REQUIRE(dm2_v1_boot_load_new_dungeon(launch.profile, &load));
    REQUIRE(dm2_v1_boot_prepare_new_game_world(launch.profile));
    REQUIRE(dm2_v1_boot_prepared_new_game_mirror_roster(launch.profile,
                                                        &roster));
    for (int i = 0; i < roster.candidate_count && !selected; ++i) {
        const DM2_V1_BootChampionSelectionCandidate *c = &roster.candidates[i];
        DM2_V1_BootNewGamePartySelection selection = {
            c->mirror.map, c->mirror.x, c->mirror.y,
            c->selection_direction, c->mirror.object_id
        };
        if (c->valid)
            selected = dm2_v1_boot_select_new_game_champion(launch.profile,
                                                            &selection);
    }
    REQUIRE(selected);
    REQUIRE(dm2_v1_boot_commit_new_game_session(launch.profile));
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                         &loader));
    for (int map = 0; map < dungeon->level_count; ++map)
        for (int x = 0; x < dungeon->level_widths[map]; ++x)
            for (int y = 0; y < dungeon->level_heights[map]; ++y) {
                int16_t link =
                    (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                for (int n = 0; n < 64; ++n) {
                    Mark mark = {map, x, y, link};
                    int db;
                    if (link == DM2_V1_RECORD_HANDLE_END ||
                        link == DM2_V1_RECORD_HANDLE_NULL) break;
                    db = dm2_v1_record_handle_pool(link);
                    if (!dm2_v1_record_pool_address(pools, link) || db > 3)
                        break;
                    if (db == 2 && (word_of(&mark) & 6u) == 2u) {
                        if (word_of(&mark) >> 11 == 16u) home = mark;
                        if (word_of(&mark) >> 11 == 15u && count < 16)
                            marks[count++] = mark;
                    }
                    if (!dm2_v1_record_pool_next_link(pools, link, &link))
                        break;
                }
            }
    printf("%d marks, home %d:%d,%d\n", count, home.map, home.x, home.y);
    REQUIRE(count >= 2 && home.map >= 0);

    /* A tile without a mark does nothing. */
    dm2_v1_runtime_set_position(marks[0].map, marks[0].x, marks[0].y + 1, 1);
    REQUIRE(!use());
    for (int i = 0; i < count; ++i) {
        int lit = 0;
        dm2_v1_runtime_set_position(marks[i].map, marks[i].x, marks[i].y, 1);
        REQUIRE(use());
        REQUIRE(stand(home.map, home.x, home.y));
        for (int k = 0; k < count; ++k) lit += (int)(word_of(&marks[k]) & 1u);
        REQUIRE(lit == 1 && (word_of(&marks[i]) & 1u) == 1u);
        REQUIRE(use());
        REQUIRE(stand(marks[i].map, marks[i].x, marks[i].y));
    }
    puts("PASS: every X mark leads to the village and back");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
