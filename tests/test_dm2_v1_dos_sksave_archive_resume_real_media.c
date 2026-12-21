/* Opt-in real DOS archive::SKSAVE resume gate. */

#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int saved_records_match_runtime(const DM2_V1_BootProfile *profile)
{
    const DM2_V1_DungeonData *dungeon, *live;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    if (!profile || !(dungeon = profile->dungeon_data) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &live, &pools, &loader) || live != dungeon || !pools || !loader)
        return 0;
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &pools->pools[db];
        if (dungeon->thing_type_counts[db] != pool->record_count) {
            fprintf(stderr, "MIRROR_COUNT db=%d raw=%d pool=%d\n", db,
                    dungeon->thing_type_counts[db], pool->record_count);
            return 0;
        }
        for (int index = 0; index < pool->record_count; ++index) {
            uint16_t handle = (uint16_t)((db << 10) | index);
            int raw_size = 0;
            const uint8_t *raw = dm2_v1_dungeon_get_thing_record(
                dungeon, handle, NULL, NULL, &raw_size);
            const uint8_t *pooled = dm2_v1_record_pool_address(pools, handle);
            if (!raw || !pooled || raw_size != pool->record_size ||
                memcmp(raw, pooled, (size_t)raw_size) != 0) {
                fprintf(stderr, "MIRROR_RECORD handle=%04x raw_size=%d pool_size=%d\n",
                        handle, raw_size, pool->record_size);
                return 0;
            }
        }
    }
    return 1;
}

int main(void)
{
    static const struct {
        const char *member;
        int level;
        int party_x;
        int party_y;
        int party_dir;
    } saves[] = {
        { "data/sksave0.dat", 11, 15, 2, 3 },
        { "data/sksave0.bak", 11, 15, 3, 0 },
        { "data/sksave1.dat", 11, 15, 10, 2 },
        { "data/sksave1.bak", 11, 15, 10, 2 },
        { "data/sksave2.dat", 24, 4, 3, 1 },
        { "data/sksave2.bak", 8, 13, 10, 1 },
        { "data/sksave3.dat", 8, 8, 21, 0 },
        { "data/sksave3.bak", 8, 8, 21, 0 }
    };
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    char save_path[1024];
    size_t index;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is required");
        return 77;
    }
    for (index = 0u; index < sizeof(saves) / sizeof(saves[0]); ++index) {
        DM2_V1_BootStartupLaunch launch;
        DM2_V1_BootRuntimeReceipt before_turn;
        DM2_V1_BootRuntimeReceipt after_turn;
        int launched;
        int prepared;
        int committed;
        int mirrored;
        int mirrored_after_turn;
        int restored;
        int turned;
        int names_match = 1;

        if (snprintf(save_path, sizeof(save_path), "%s::%s", archive,
                     saves[index].member) >= (int)sizeof(save_path)) {
            puts("FAIL: archive path is too long");
            return 1;
        }
        memset(&launch, 0, sizeof(launch));
        launched = dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile != NULL;
        prepared = launched &&
            dm2_v1_boot_prepare_sksave_resume_path(&launch, save_path);
        if (prepared && index == 2u) {
            static const char *const expected[4] = {
                "TORHAM", "BANE", "SERI", "EQUUS" };
            const DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
                (const DM2_V1_GameLoadRuntimeSessionCandidate *)
                    launch.profile->game_load_runtime_session_candidate;
            names_match = candidate && candidate->party.heros_in_party == 4;
            for (int hero = 0; names_match && hero < 4; ++hero)
                names_match = strncmp(candidate->party.hero[hero].name1,
                    expected[hero], DM2_HERO_SIZE_1STNAME) == 0;
        }
        committed = prepared &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile);
        mirrored = committed && saved_records_match_runtime(launch.profile);
        memset(&before_turn, 0, sizeof(before_turn));
        memset(&after_turn, 0, sizeof(after_turn));
        restored = mirrored && names_match &&
            dm2_v1_boot_runtime_capture(launch.profile, &before_turn) &&
            before_turn.current_level == saves[index].level &&
            before_turn.party_x == saves[index].party_x &&
            before_turn.party_y == saves[index].party_y &&
            before_turn.party_dir == saves[index].party_dir;
        turned = restored &&
            dm2_v1_boot_runtime_turn(launch.profile, -1, &after_turn) &&
            after_turn.operation_result == 0 &&
            after_turn.party_dir == ((before_turn.party_dir + 3) & 3);
        mirrored_after_turn = turned &&
            saved_records_match_runtime(launch.profile);
        dm2_v1_boot_startup_launch_cleanup(&launch);
        if (!mirrored_after_turn) {
            printf("FAIL: archive %s launch=%d prepare=%d names=%d commit=%d mirror=%d restore=%d turn=%d postmirror=%d\n",
                   saves[index].member, launched, prepared, names_match,
                   committed, mirrored, restored, turned,
                   mirrored_after_turn);
            return 1;
        }
    }
    puts("PASS: every authentic DM2 DOS archive::SKSAVE slot mirrors its records, resumes and turns in memory");
    return 0;
}
