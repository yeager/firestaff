#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_party.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byf.cpp:815-877,7137-7145. Original DB8 0x2000 becomes
 * kind 6 only in the candidate's in-memory pool and dungeon mirror. The
 * original W2 0x1400 denotes an empty flask (class 2 = 20). */
static int check_case(const char *archive, int mode)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_SourceTimer timer, found, other;
    DM2_V1_SourceTimer timers_before[DM2_V1_SOURCE_TIMER_MAX];
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    uint8_t *record, *raw_record, cls2 = 0xffu;
    uint8_t saved_record[16], saved_raw[16];
    DM2_V1_Hero snapshot_hero;
    uint32_t flask, equipped_before;
    int size, ok = 0, stage = 0, tick, timer_count_before = 0;
    char save[1024];

    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
            (int)sizeof(save) ||
        !dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    stage = 1;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 2 ||
        candidate->party.hero[0].item[0] != 0x2000 ||
        candidate->party.hero[0].curHP <= 0 ||
        !(record = dm2_v1_record_pool_address_mut(
              &candidate->record_pools, 0x2000)) ||
        !(raw_record = (uint8_t *)(uintptr_t)
          dm2_v1_dungeon_get_thing_record(
              (DM2_V1_DungeonData *)launch.profile->dungeon_data,
              0x2000u, NULL, NULL, NULL))) goto done;
    size = dm2_v1_record_pool_record_size(8);
    if (size < 4 || size > (int)sizeof(saved_record) ||
        (candidate->record_pools.source_words_big_endian ?
         (record[2] != 0x14u || record[3] != 0u) :
         (record[2] != 0u || record[3] != 0x14u))) goto done;
    /* Source kind 6, power 0: ((6 + 6) << 8) = 0x0c00. */
    if (candidate->record_pools.source_words_big_endian) {
        record[2] = raw_record[2] = 0x0cu;
        record[3] = raw_record[3] = 0u;
    } else {
        record[2] = raw_record[2] = 0u;
        record[3] = raw_record[3] = 0x0cu;
    }
    candidate->party.hero[0].item[0] = -1;
    candidate->leader_hand_record = 0x2000;
    candidate->party.hero[0].ench_aura = mode == 1 || mode == 3 ? 1 : 2;
    candidate->party.hero[0].ench_power = mode == 2 ? 250 :
                                           mode == 1 ? 40 : 0;
    for (int i = 1; i < DM2_MAX_HEROES; ++i)
        candidate->party.hero[i].ench_power = 0;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools) goto done;
    tick = dm2_v1_runtime_get_tick_count();
    record = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools,
                                             0x2000);
    raw_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        dungeon, 0x2000u, NULL, NULL, NULL);
    if (!record || !raw_record) goto done;
    memcpy(saved_record, record, (size_t)size);
    memcpy(saved_raw, raw_record, (size_t)size);
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    if (mode == 1) {
        memset(&timer, 0, sizeof(timer));
        timer.ticks_and_map = ((uint32_t)candidate->source_party_map << 24) |
            ((uint32_t)(tick + 400) & DM2_V1_SOURCE_TIMER_TICK_MASK);
        timer.type = 0x48u;
        timer.actor = 3u;
        timer.value_a = 5;
        if (dm2_v1_runtime_enqueue_source_timer(&timer, 25u) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
    }
    if (mode == 3) {
        memset(&timer, 0, sizeof(timer));
        timer.type = 0x48u;
        timer.actor = 0u;
        timer.value_a = 1;
        for (int i = 0; i < (int)DM2_V1_SOURCE_TIMER_MAX; ++i) {
            timer.ticks_and_map = ((uint32_t)candidate->source_party_map << 24) |
                ((uint32_t)(tick + 1000 + i) & DM2_V1_SOURCE_TIMER_TICK_MASK);
            if (dm2_v1_runtime_enqueue_source_timer(&timer, (uint16_t)i) ==
                DM2_V1_SOURCE_TIMER_FULL) break;
        }
        if (dm2_v1_runtime_enqueue_source_timer(
                &timer, (uint16_t)(DM2_V1_SOURCE_TIMER_MAX - 1u)) !=
            DM2_V1_SOURCE_TIMER_FULL) goto done;
        while (timer_count_before < (int)DM2_V1_SOURCE_TIMER_MAX &&
               dm2_v1_runtime_get_enchant_timer(
                   (uint16_t)timer_count_before,
                   &timers_before[timer_count_before]))
            ++timer_count_before;
    }
    stage = 3;
    if (mode == 3) {
        int consumed = dm2_v1_runtime_consume_potion_from_leader_hand();
        record = dm2_v1_record_pool_address_mut(
            (DM2_V1_RecordPoolSet *)pools, 0x2000);
        if (consumed || !record ||
            dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
            !dm2_v1_runtime_get_source_hero_state(0, &after) ||
            after.ench_power != before.ench_power ||
            after.ench_aura != before.ench_aura ||
            memcmp(saved_record, record, (size_t)size) != 0 ||
            memcmp(saved_raw, raw_record, (size_t)size) != 0) goto done;
        for (int i = 0; i < timer_count_before; ++i) {
            if (!dm2_v1_runtime_get_enchant_timer((uint16_t)i, &found) ||
                found.ticks_and_map != timers_before[i].ticks_and_map ||
                found.actor != timers_before[i].actor ||
                found.value_a != timers_before[i].value_a) goto done;
        }
        if (dm2_v1_runtime_get_enchant_timer(
                (uint16_t)timer_count_before, &found)) goto done;
        if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
            equipped_before) goto done;
        ok = 1;
        goto done;
    }
    if (!dm2_v1_runtime_consume_potion_from_leader_hand() ||
        !dm2_v1_runtime_get_source_hero_state(0, &after) ||
        after.ench_aura != 2 ||
        after.ench_power != (mode == 2 ? 253 : 12) ||
        after.cur_hp != before.cur_hp ||
        after.cur_mp != before.cur_mp) goto done;
    if (!dm2_v1_runtime_get_enchant_timer(0, &found) ||
        found.type != 0x48u || found.actor != 1u ||
        found.value_a != (mode == 2 ? 3 : 12) ||
        dm2_v1_source_timer_tick(&found) !=
            ((uint32_t)(tick + 144) & DM2_V1_SOURCE_TIMER_TICK_MASK)) goto done;
    if (mode == 1) {
        if (!dm2_v1_runtime_get_enchant_timer(1, &other) ||
            other.actor != 2u || other.value_a != 5 ||
            dm2_v1_runtime_get_enchant_timer(2, &other)) goto done;
    } else if (dm2_v1_runtime_get_enchant_timer(1, &other)) goto done;
    flask = dm2_v1_runtime_get_leader_hand_object();
    if (flask == 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != flask ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] != equipped_before ||
        !dm2_v1_skproject_query_cls2_from_record(
            (uint16_t)flask, pools, &cls2, &cls2_receipt) ||
        cls2 != 0x14u) goto done;
    memcpy(&snapshot_hero, snapshot.original_champion_records[0],
           sizeof(snapshot_hero));
    if (snapshot_hero.ench_aura != 2 ||
        snapshot_hero.ench_power != (mode == 2 ? 253 : 12))
        goto done;
    stage = 4;
    {
        const uint8_t *pool_flask = dm2_v1_record_pool_address(
            pools, (int16_t)flask);
        const uint8_t *raw_flask = dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)flask, NULL, NULL, NULL);
        if (!pool_flask || !raw_flask ||
            memcmp(pool_flask, raw_flask, (size_t)size) != 0) goto done;
    }
    if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
        equipped_before) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS kind6 aura mode=%d stage=%d\n",
                     mode, stage);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    FILE *file;
    if (!archive || !*archive) return 77;
    file = fopen(archive, "rb");
    if (!file) return 77;
    fclose(file);
    if (!check_case(archive, 0) || !check_case(archive, 1) ||
        !check_case(archive, 2) || !check_case(archive, 3)) return 1;
    puts("PASS: DOS kind6 timed aura, overlapping mask and queue rollback");
    return 0;
}
