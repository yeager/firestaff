/* Exercise the live CONFUSE_CREATURE owner on a seeded retail map pose.
 * This is a constructed command, not a naturally selected hand action. */
#include "dm2_v1_boot.h"
#include "dm2_v1_think_creature_pc34_compat.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE3_BAK");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_EngageCommandRequest request = {0};
    DM2_V1_EngageCommandReceipt receipt;
    uint32_t before, after;
    int ok = 0;
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); goto done; } } while (0)
    FILE *media;
    if (!archive || !save) return 77;
    media = fopen(archive, "rb");
    if (!media) return 77;
    fclose(media);
    if (!strstr(save, "::")) {
        media = fopen(save, "rb");
        if (!media) return 77;
        fclose(media);
    }
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate &&
        dm2_v1_game_load_runtime_session_candidate_change_current_map_to(candidate, 3) &&
        !DM2_V1_RECORD_HANDLE_IS_NONE(dm2_v1_get_creature_at(
            &candidate->record_pools, &candidate->dungeon, 3, 2, 12)));
    {
        const int rows[][3] = {{16, 4, 10}, {16, 35, 8}, {16, 37, 8}};
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(launch.profile);
        DM2_V1_CmdstrEntryReceipt field;
        for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
            REQUIRE(dm2_v1_query_cmdstr_entry_receipt(loader, rows[i][0],
                    rows[i][1], rows[i][2], 2, &field) &&
                    field.found && field.value == 5);
            /* These retail rows omit optional damage type and WHERE. */
            for (int key = 16; key <= 17; ++key) {
                REQUIRE(dm2_v1_query_cmdstr_entry_receipt(loader, rows[i][0],
                    rows[i][1], rows[i][2], key, &field) && !field.found);
            }
        }
    }
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &hero));
    if (hero.absolute_direction != 0) {
        REQUIRE(dm2_v1_runtime_turn(-(int)hero.absolute_direction) == 0);
        REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &hero) &&
                hero.absolute_direction == 0);
    }
    request.hero_index = 0;
    request.hero_alive = 1;
    request.hero_hp = hero.cur_hp;
    request.cmd.action_id = 5;
    request.cmd.delay = 100;
    request.cmd.skill_exp = 8;
    dm2_v1_runtime_set_position(3, 2, 13, 0);
    REQUIRE(dm2_v1_runtime_get_source_rng_seed(&before));
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            receipt.creature_confused && !receipt.fail_closed);
    REQUIRE(dm2_v1_runtime_get_source_rng_seed(&after) && before != after);
    /* Facing an empty square is a normal failure with quarter XP. */
    dm2_v1_runtime_set_position(3, 2, 15, 0);
    REQUIRE(!dm2_v1_runtime_engage_command(&request, &receipt) &&
            !receipt.creature_confused && !receipt.fail_closed &&
            receipt.skill_exp_gained == 2);
    puts("PASS: live CONFUSE_CREATURE target and empty-square failure");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
