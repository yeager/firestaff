/* Exercise the live wound path with equipment from an authentic DOS save. */
#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_proceed_timers_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_WoundRuntimeTestReceipt receipt;
    DM2_V1_RuntimeSourceHeroStateReceipt after_poison = {0};
    DM2_V1_SourceTimer poison = {0};
    char save[1024];
    int hero = -1, slot = -1, map, result = 1;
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
    candidate->party.hero[hero].poisoned = 1;
    candidate->party.hero[hero].poison = 64;
    map = candidate->source_party_map;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_test_live_wound(hero, 10, (uint16_t)(1u << slot), 3, &receipt) ||
        !receipt.armor_word || receipt.resolved <= 0 ||
        receipt.pending != receipt.resolved ||
        receipt.hp_after != receipt.hp_before - receipt.resolved ||
        receipt.body_after != (receipt.body_before | receipt.injury) ||
        receipt.pending_after || receipt.injury_after || receipt.timer_after < 0)
        goto done;
    poison.ticks_and_map = ((uint32_t)(uint8_t)map << 24) |
        ((uint32_t)(dm2_v1_runtime_get_tick_count() + 1) & DM2_V1_SOURCE_TIMER_TICK_MASK);
    poison.type = DM2_V1_TIMER_POISON;
    poison.actor = (uint8_t)hero;
    poison.value_a = 64;
    if (dm2_v1_runtime_enqueue_source_timer(&poison, DM2_V1_SOURCE_TIMER_MAX - 1) != DM2_V1_SOURCE_TIMER_OK)
        goto done;
    dm2_v1_runtime_tick();
    dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &after_poison) ||
        after_poison.cur_hp != receipt.hp_after - 1 || after_poison.damage_suffered != 1) {
        DM2_V1_ProceedTimersReceipt timers = {0};
        (void)dm2_v1_runtime_last_proceed_timers_receipt(&timers);
        fprintf(stderr, "Poison tick mismatch: hero=%d hp=%d expected=%d damage=%d map=%d tick=%d due=%d poison=%d/%d pending=%d dispatched=%d rejected=%d\n",
            hero, after_poison.cur_hp, receipt.hp_after - 1, after_poison.damage_suffered, map,
            dm2_v1_runtime_get_tick_count(), timers.due_count, after_poison.poison,
            after_poison.poisoned, after_poison.pending_damage, timers.type_dispatched_tally[DM2_V1_TIMER_POISON],
            timers.type_rejected_tally[DM2_V1_TIMER_POISON]);
        goto done;
    }
    printf("PASS: authentic DOS equipped slot %d wound resolved for %d HP; poison tick applied\n",
           slot, receipt.resolved);
    if (!dm2_v1_runtime_test_new_game_pending_reset()) {
        fputs("New-game pending wound reset failed\n", stderr);
        goto done;
    }
    puts("PASS: new game clears previous pending wounds and option bits");
    result = 0;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return result;
}
