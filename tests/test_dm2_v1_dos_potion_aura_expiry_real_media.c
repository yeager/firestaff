#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_party.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>

/* SKWINDOS/dm2byf.cpp:7137-7145 creates type 0x48; dm2bya.cpp:5439-5452
 * subtracts its value when due. The original save and timer queue stay
 * untouched; only this candidate's DB8 and hero aura are adjusted. */
int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    DM2_V1_SourceTimer timer;
    DM2_V1_ProceedTimersReceipt receipt;
    uint8_t *record, *raw_record;
    uint32_t due;
    uint32_t equipped_before;
    int start_tick, stage = 0, ok = 0;
    char save[1024];
    FILE *file;

    if (!archive || !*archive) return 77;
    file = fopen(archive, "rb");
    if (!file) return 77;
    fclose(file);
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
            (int)sizeof(save) ||
        !dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    stage = 1;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 2 ||
        candidate->party.hero[1].item[9] != 0x2000 ||
        candidate->party.hero[0].curHP <= 0 ||
        !(record = dm2_v1_record_pool_address_mut(
              &candidate->record_pools, 0x2000)) ||
        !(raw_record = (uint8_t *)(uintptr_t)
          dm2_v1_dungeon_get_thing_record(
              (DM2_V1_DungeonData *)launch.profile->dungeon_data,
              0x2000u, NULL, NULL, NULL))) goto done;
    if (candidate->record_pools.source_words_big_endian) {
        if (record[2] != 0x14u || record[3] != 0u) goto done;
        record[2] = raw_record[2] = 0x18u;
        record[3] = raw_record[3] = 0u;
    } else {
        if (record[2] != 0u || record[3] != 0x14u) goto done;
        record[2] = raw_record[2] = 0u;
        record[3] = raw_record[3] = 0x18u;
    }
    candidate->party.hero[1].item[9] = -1;
    candidate->leader_hand_record = 0x2000;
    candidate->party.hero[0].ench_aura = 2;
    candidate->party.hero[0].ench_power = 0;
    for (int i = 1; i < DM2_MAX_HEROES; ++i)
        candidate->party.hero[i].ench_power = 0;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        dm2_v1_runtime_get_enchant_timer(0, &timer)) goto done;
    start_tick = dm2_v1_runtime_get_tick_count();
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    if (!dm2_v1_runtime_consume_potion_from_leader_hand() ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
        hero.ench_aura != 2 || hero.ench_power != 12 ||
        !dm2_v1_runtime_get_enchant_timer(0, &timer) ||
        timer.type != 0x48u || timer.actor != 1u || timer.value_a != 12)
        goto done;
    due = (uint32_t)(start_tick + 144) & DM2_V1_SOURCE_TIMER_TICK_MASK;
    if (dm2_v1_source_timer_tick(&timer) != due) goto done;
    stage = 3;
    for (int i = 0; i < 143; ++i) dm2_v1_runtime_tick();
    if (dm2_v1_runtime_get_tick_count() != start_tick + 143 ||
        !dm2_v1_runtime_get_enchant_timer(0, &timer) ||
        timer.actor != 1u || timer.value_a != 12 ||
        dm2_v1_source_timer_tick(&timer) != due ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
        hero.ench_aura != 2 || hero.ench_power != 12) goto done;
    stage = 4;
    dm2_v1_runtime_tick();
    if (dm2_v1_runtime_get_tick_count() != start_tick + 144 ||
        dm2_v1_runtime_get_enchant_timer(0, &timer) ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
        hero.ench_aura != 2 || hero.ench_power != 0 ||
        !dm2_v1_runtime_last_proceed_timers_receipt(&receipt) ||
        receipt.type_dispatched_tally[0x48] != 1 ||
        receipt.type_rejected_tally[0x48] != 0) goto done;
    if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
        equipped_before) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS kind6 aura expiry stage=%d\n", stage);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok) puts("PASS: DOS kind6 aura timer expires after 144 live ticks");
    return ok ? 0 : 1;
}
