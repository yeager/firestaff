#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_timer_queue_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byf.cpp::SKW_PLAYER_CONSUME_OBJECT and
 * dm2byg.cpp::SKW_2c1d_1bb5. The original SKSAVE2.BAK DB8 is an empty
 * flask; only a private candidate is re-encoded as a potion. */
static int check_case(const char *archive, int mode)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_TimerEntry timer = {0};
    char save[1024];
    uint8_t cls1, cls2, *old_record, *raw_record;
    uint8_t record_before[16], raw_before[16];
    uint16_t old_raw;
    uint32_t flask, equipped_before;
    uint16_t live_timers = 0;
    uint16_t surviving_slot = 0xffffu;
    int16_t surviving_amount = -1;
    int16_t first_timer_slot = -1, second_timer_slot = -1;
    int32_t remaining = 0;
    int hero, hand, record_size, ok = 0, stage = 0;
    int poisoned = mode != 0;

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
        !(old_record = dm2_v1_record_pool_address_mut(
              &candidate->record_pools, 0x2000))) goto done;
    stage = 2;
    old_raw = (uint16_t)(old_record[2] | ((uint16_t)old_record[3] << 8));
    if (old_raw != 0x1400u) goto done;
    raw_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        (DM2_V1_DungeonData *)launch.profile->dungeon_data,
        0x2000u, NULL, NULL, NULL);
    if (!raw_record) goto done;
    /* The original 0x1400 is source kind 14 and must reject. Positive
     * antidote cases use source kind 4: (4 + 6) << 8 = 0x0a00. The
     * poisoned case also checks that the high record flag is ignored. */
    if (mode != 2) {
        old_record[2] = raw_record[2] = 0x00u;
        old_record[3] = raw_record[3] = mode == 1 ? 0x8au : 0x0au;
    }

    /* No original archive byte is changed. Remove the decoded owner's link,
     * then publish the exact DB8 handle in the living hero's cursor hand. */
    candidate->party.hero[0].item[0] = -1;
    candidate->leader_hand_record = 0x2000;
    if (poisoned) {
        candidate->party.hero[0].poison = 10;
        candidate->party.hero[0].poisoned = 2;
        timer.ttype = 0x4bu;
        timer.actor = 0;
        timer.xA = 3;
        dm2_v1_timer_set_mticks(&timer, 0,
                                (int32_t)candidate->source_game_tick + 200);
        first_timer_slot = dm2_v1_timer_queue(&candidate->timer_queue, &timer);
        if (first_timer_slot < 0) goto done;
        timer.xA = 7;
        dm2_v1_timer_set_mticks(&timer,
            mode == 3 ? (candidate->source_party_map == 0 ? 1 : 0) : 0,
            (int32_t)candidate->source_game_tick + (mode == 3 ? 1 : 100));
        second_timer_slot = dm2_v1_timer_queue(&candidate->timer_queue, &timer);
        if (second_timer_slot < 0 || second_timer_slot <= first_timer_slot)
            goto done;
    }
    if (mode == 3) {
        candidate->party.hero[0].ench_power = 10;
        candidate->party.hero[1].heroflag &= (uint16_t)~0x0800u;
        if (candidate->party.hero[1].maxHP <= 0) goto done;
        candidate->party.hero[1].curHP = 0;
        candidate->party.hero[1].partypos = candidate->party.hero[0].partypos;
        candidate->party.hero[1].absdir = (candidate->party.absdir + 2) & 3;
    }
    stage = 3;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    if (mode == 3) {
        DM2_V1_SourceTimer enchant = {0};
        enchant.type = 0x47u;
        enchant.ticks_and_map =
            ((uint32_t)(candidate->source_party_map == 0 ? 1 : 0) << 24) |
            ((candidate->source_game_tick + 1u) & 0xffffffu);
        DM2_V1_SourceTimer indicator = enchant;
        indicator.type = DM2_V1_TIMER_PROCESS_0C;
        indicator.actor = 1u;
        if (dm2_v1_runtime_allocate_source_timer(&indicator, NULL) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
        DM2_V1_SourceTimer resurrection = enchant;
        resurrection.type = DM2_V1_TIMER_RESURRECTION;
        resurrection.actor = 1u;
        if (dm2_v1_runtime_allocate_source_timer(&resurrection, NULL) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
        DM2_V1_SourceTimer power = enchant;
        power.type = DM2_V1_TIMER_ENCH_POWER;
        power.actor = 1u;
        power.value_a = 3;
        if (dm2_v1_runtime_allocate_source_timer(&power, NULL) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
        DM2_V1_SourceTimer light = enchant;
        light.type = DM2_V1_TIMER_LIGHT;
        light.value_a = 2;
        if (dm2_v1_runtime_allocate_source_timer(&light, NULL) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
        dm2_v1_runtime_test_set_hero_ench(1u, 1);
        if (dm2_v1_runtime_allocate_source_timer(&enchant, NULL) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
    }
    stage = 31;
    if (!dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u) goto done;
    stage = 32;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools) goto done;
    stage = 33;
    if (!dm2_v1_skproject_query_cls1_from_record_ex(
            0x2000u, pools, &cls1, &cls1_receipt) ||
        !dm2_v1_skproject_query_cls2_from_record(
            0x2000u, pools, &cls2, &cls2_receipt)) goto done;
    if (cls1 != 19u || cls2 != (mode == 2 ? 20u : 10u)) goto done;
    stage = 4;
    hero = dm2_v1_runtime_get_active_champion_index();
    hand = dm2_v1_runtime_get_active_hand();
    if (!dm2_v1_runtime_get_source_hero_state(0, &before)) goto done;
    if (hero != 0 || hand < 0 || hand > 1 ||
        before.poisoned != (poisoned ? 2 : 0) ||
        before.poison != (poisoned ? 10 : 0)) goto done;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    raw_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        dungeon, 0x2000u, NULL, NULL, NULL);
    if (!raw_record) goto done;
    if (mode == 2) {
        old_record = dm2_v1_record_pool_address_mut(
            (DM2_V1_RecordPoolSet *)pools, 0x2000);
        record_size = dm2_v1_record_pool_record_size(8);
        if (!old_record || record_size < 4 ||
            record_size > (int)sizeof(record_before)) goto done;
        /* Original SKSAVE2 W2=0x1400 is source kind 14; reject it before
         * any record or poison-timer mutation. */
        memcpy(record_before, old_record, (size_t)record_size);
        memcpy(raw_before, raw_record, (size_t)record_size);
        if (dm2_v1_runtime_consume_potion_from_leader_hand() ||
            dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
            !dm2_v1_runtime_get_source_hero_state(0, &after) ||
            after.poison != before.poison ||
            after.poisoned != before.poisoned ||
            after.cur_hp != before.cur_hp ||
            memcmp(old_record, record_before, (size_t)record_size) != 0 ||
            memcmp(raw_record, raw_before, (size_t)record_size) != 0 ||
            !dm2_v1_runtime_get_poison_timer_summary(
                0, &live_timers, &remaining) ||
            live_timers != 2 || remaining != 10) goto done;
        printf("PASS: original source-invalid W2 preserved hand, hero, records and poison timers\n");
        if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
            equipped_before) goto done;
        ok = 1;
        goto done;
    }
    stage = 41;
    if (!dm2_v1_runtime_consume_potion_from_leader_hand()) goto done;
    stage = 42;
    if (!dm2_v1_runtime_get_source_hero_state(0, &after)) goto done;
    stage = 5;
    flask = dm2_v1_runtime_get_leader_hand_object();
    if (flask == 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != flask ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] != equipped_before ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            (uint16_t)flask, pools, &cls1, &cls1_receipt) || cls1 != 19u ||
        !dm2_v1_skproject_query_cls2_from_record(
            (uint16_t)flask, pools, &cls2, &cls2_receipt) || cls2 != 0x14u ||
        after.poison != (poisoned ? 2 : 0) ||
        after.poisoned != (poisoned ? 1 : 0)) goto done;
    {
        const uint8_t *pool_flask = dm2_v1_record_pool_address(
            pools, (int16_t)flask);
        const uint8_t *raw_flask = dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)flask, NULL, NULL, NULL);
        record_size = dm2_v1_record_pool_record_size(8);
        if (!pool_flask || !raw_flask || record_size < 4 ||
            memcmp(pool_flask, raw_flask, (size_t)record_size) != 0) goto done;
    }
    stage = 6;
    if (poisoned) {
        if (!dm2_v1_runtime_get_poison_timer_summary(
                0, &live_timers, &remaining) ||
            live_timers != 1 || remaining != 2 ||
            !dm2_v1_runtime_get_poison_timer_slot(
                0, &surviving_slot, &surviving_amount) ||
            surviving_slot != (uint16_t)second_timer_slot ||
            surviving_amount != 2) goto done;
        {
            DM2_V1_SourceTimer probe = {0};
            uint16_t allocated = UINT16_MAX;
            /* The fully cured first timer was deleted, so the next source
             * allocation must reuse its slot. No tick is advanced here. */
            probe.type = DM2_V1_TIMER_UPDATE_WEATHER;
            probe.ticks_and_map = DM2_V1_SOURCE_TIMER_TICK_MASK;
            if (dm2_v1_runtime_allocate_source_timer(&probe, &allocated) !=
                    DM2_V1_SOURCE_TIMER_OK ||
                allocated != (uint16_t)first_timer_slot) goto done;
        }
        if (mode == 3) {
            DM2_V1_SourceTimer timers[DM2_V1_SOURCE_TIMER_MAX];
            uint16_t indices[DM2_V1_SOURCE_TIMER_MAX];
            int party_map = -1, party_x, party_y, party_dir;
            int hp_before_tick = after.cur_hp;
            uint8_t countdown_before, countdown_after;
            int16_t light_before = dm2_v1_runtime_test_get_light();
            DM2_V1_RuntimeSourceHeroStateReceipt second_hero, second_before;
            int map_after, x_after, y_after, dir_after;
            size_t count;
            if (!dm2_v1_runtime_get_party_pose(
                    &party_map, &party_x, &party_y, &party_dir) ||
                party_map == (candidate->source_party_map == 0 ? 1 : 0))
                goto done;
            int expected_position = -1;
            for (int offset = 0; offset < 4; ++offset) {
                int position = (party_dir + offset) & 3;
                int occupied = 0;
                for (int i = 0; i < dm2_v1_runtime_get_champion_count(); ++i) {
                    DM2_V1_RuntimeSourceHeroStateReceipt member;
                    if (!dm2_v1_runtime_get_source_hero_state((uint8_t)i, &member))
                        goto done;
                    if (i != 1 && member.cur_hp != 0 &&
                        member.party_position == position) occupied = 1;
                }
                if (!occupied) { expected_position = position; break; }
            }
            if (!dm2_v1_runtime_get_source_hero_state(1, &second_before) ||
                !dm2_v1_runtime_get_hero_ench_countdown(&countdown_before)) goto done;
            /* Strengthen the defeated hero's in-memory inventory to check
             * that revival clears the source and presentation owners. */
            if (dm2_v1_runtime_set_champion_inventory_object(
                    1, 29, (uint32_t)flask) != 0 ||
                !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
                ((const DM2_ChampionRecord *)snapshot.champion_data[1])
                    ->inventory[29] != (uint32_t)flask) goto done;
            dm2_v1_runtime_tick();
            if (!dm2_v1_runtime_get_hero_ench_countdown(&countdown_after) ||
                countdown_after != (uint8_t)(countdown_before - 1u) ||
                dm2_v1_runtime_test_get_light() != (int16_t)(light_before + 14) ||
                dm2_v1_runtime_test_get_savegame_light() !=
                    (uint16_t)dm2_v1_runtime_test_get_light() ||
                !dm2_v1_runtime_get_source_hero_state(0, &after) ||
                !dm2_v1_runtime_get_party_pose(
                    &map_after, &x_after, &y_after, &dir_after) ||
                map_after != party_map || x_after != party_x ||
                y_after != party_y || dir_after != party_dir ||
                !dm2_v1_runtime_get_source_hero_state(1, &second_hero) ||
                !(second_hero.heroflag & 0x0800u) ||
                !(second_hero.heroflag & 0x4000u) ||
                expected_position < 0 ||
                second_hero.party_position != expected_position ||
                second_hero.absolute_direction != party_dir ||
                dm2_v1_runtime_get_champion_inventory_object(1, 29) != 0u ||
                !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
                ((const DM2_ChampionRecord *)snapshot.champion_data[1])
                    ->inventory[29] != 0u ||
                second_hero.max_hp !=
                    (second_before.max_hp - second_before.max_hp / 64 - 1 < 25
                         ? 25 : second_before.max_hp - second_before.max_hp / 64 - 1) ||
                second_hero.cur_hp != second_hero.max_hp / 2 ||
                after.ench_power != 7 ||
                after.poison != 1 || after.poisoned != 1 ||
                after.cur_hp != hp_before_tick - 1 ||
                !dm2_v1_runtime_get_poison_timer_slot(
                    0, &surviving_slot, &surviving_amount) ||
                surviving_amount != 1) goto done;
            count = dm2_v1_runtime_copy_source_timers(
                timers, indices, DM2_V1_SOURCE_TIMER_MAX);
            {
                int found_light = 0;
                for (size_t i = 0; i < count; ++i)
                    if (timers[i].type == DM2_V1_TIMER_LIGHT &&
                        timers[i].value_a == 1 &&
                        (int)(timers[i].ticks_and_map >> 24) == party_map)
                        found_light = 1;
                if (!found_light) goto done;
            }
            for (size_t i = 0; i < count; ++i)
                if (indices[i] == surviving_slot && timers[i].type == 0x4bu &&
                    (int)(timers[i].ticks_and_map >> 24) == party_map)
                    goto poison_map_verified;
            goto done;
        poison_map_verified:;
        }
    }
    printf("PASS: in-memory source-kind4 DOS potion became empty flask; poison=%d timers=%d\n",
           after.poison, live_timers);
    if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
        equipped_before) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS kind4 antidote case mode=%d stage=%d\n", mode, stage);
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
    return check_case(archive, 0) && check_case(archive, 1) &&
        check_case(archive, 2) && check_case(archive, 3) ? 0 : 1;
}
