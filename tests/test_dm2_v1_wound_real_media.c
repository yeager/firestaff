/* Exercise the live wound path with equipment from an authentic DOS save. */
#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_WoundRuntimeTestReceipt receipt;
    char save[1024];
    int hero = -1, slot = -1, result = 1;
    if (!archive || !*archive) return 77;
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >= (int)sizeof(save) ||
        !dm2_v1_boot_startup_launch_alloc(archive, &launch) || !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    for (int i = 0; i < candidate->party.heros_in_party && hero < 0; ++i) {
        if (candidate->party.hero[i].curHP <= 20) continue;
        for (int s = 2; s < 6; ++s) {
            if (candidate->party.hero[i].item[s] != -1) {
                hero = i;
                slot = s;
                break;
            }
        }
    }
    if (hero < 0) goto done;
    /* The source excludes the champion currently being recruited. */
    candidate->source_next_champion_number = 0;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_test_live_wound(hero, 10, (uint16_t)(1u << slot), 3, &receipt) ||
        !receipt.armor_word || receipt.resolved <= 0 ||
        receipt.pending != receipt.resolved ||
        receipt.hp_after != receipt.hp_before - receipt.resolved ||
        receipt.body_after != (receipt.body_before | receipt.injury) ||
        receipt.pending_after || receipt.injury_after || receipt.timer_after < 0)
        goto done;
    printf("PASS: authentic DOS equipped slot %d wound resolved for %d HP\n",
           slot, receipt.resolved);
    result = 0;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return result;
}
