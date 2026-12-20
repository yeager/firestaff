#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_party.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byf.cpp:7093-7103,7160-7186. The original DB8 0x2000
 * becomes kind 8 only in this in-memory save candidate. */
static int check_case(const char *archive, int16_t initial_hp, int injured)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot_before, snapshot_after;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    uint8_t *record, *raw_record, cls2 = 0xffu;
    uint8_t saved_record[16], saved_raw[16];
    DM2_V1_Hero snapshot_hero;
    uint32_t flask;
    int size, ok = 0, stage = 0;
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
        candidate->party.hero[1].item[9] != 0x2000 ||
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
    /* kind 8, power 0: ((8 + 6) << 9) = 0x1c00. */
    if (candidate->record_pools.source_words_big_endian) {
        record[2] = raw_record[2] = 0x1cu;
        record[3] = raw_record[3] = 0u;
    } else {
        record[2] = raw_record[2] = 0u;
        record[3] = raw_record[3] = 0x1cu;
    }
    candidate->party.hero[1].item[9] = -1;
    candidate->party.hero[0].curHP = initial_hp;
    candidate->party.hero[0].maxHP = 160;
    candidate->party.hero[0].bodyflag = injured ? 1 : 0;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_set_champion_inventory_object(0, 0, 0x2000u) != 0 ||
        dm2_v1_runtime_set_leader_hand_object(0x2000u) != 0 ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot_before) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools) goto done;
    record = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools,
                                             0x2000);
    raw_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        dungeon, 0x2000u, NULL, NULL, NULL);
    if (!record || !raw_record) goto done;
    memcpy(saved_record, record, (size_t)size);
    memcpy(saved_raw, raw_record, (size_t)size);
    stage = 3;
    if (injured) {
        if (dm2_v1_runtime_consume_potion_from_leader_hand() ||
            dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
            !dm2_v1_runtime_get_source_hero_state(0, &after) ||
            !dm2_v1_runtime_get_session_snapshot(&snapshot_after) ||
            after.cur_hp != before.cur_hp ||
            after.cur_mp != before.cur_mp ||
            after.cur_stamina != before.cur_stamina ||
            after.water != before.water ||
            after.poison != before.poison ||
            memcmp(snapshot_before.original_champion_records[0],
                   snapshot_after.original_champion_records[0],
                   DM2_V1_ORIGINAL_CHAMPION_RECORD_SIZE) != 0 ||
            memcmp(saved_record, record, (size_t)size) != 0 ||
            memcmp(saved_raw, raw_record, (size_t)size) != 0) goto done;
        ok = 1;
        goto done;
    }
    if (!dm2_v1_runtime_consume_potion_from_leader_hand() ||
        !dm2_v1_runtime_get_source_hero_state(0, &after) ||
        after.cur_hp != initial_hp + 20 ||
        after.cur_mp != before.cur_mp ||
        after.cur_stamina != before.cur_stamina ||
        after.water != before.water ||
        after.poison != before.poison ||
        after.poisoned != before.poisoned) goto done;
    flask = dm2_v1_runtime_get_leader_hand_object();
    if (flask == 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot_after) ||
        snapshot_after.original_leader_hand_object != flask ||
        !dm2_v1_skproject_query_cls2_from_record(
            (uint16_t)flask, pools, &cls2, &cls2_receipt) ||
        cls2 != 0x14u) goto done;
    memcpy(&snapshot_hero, snapshot_after.original_champion_records[0],
           sizeof(snapshot_hero));
    if (snapshot_hero.curHP != initial_hp + 20 ||
        snapshot_hero.bodyflag != 0) goto done;
    stage = 4;
    {
        const uint8_t *pool_flask = dm2_v1_record_pool_address(
            pools, (int16_t)flask);
        const uint8_t *raw_flask = dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)flask, NULL, NULL, NULL);
        if (!pool_flask || !raw_flask ||
            memcmp(pool_flask, raw_flask, (size_t)size) != 0) goto done;
    }
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS kind8 HP=%d injury=%d stage=%d\n",
                     initial_hp, injured, stage);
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
    if (!check_case(archive, 100, 0) ||
        !check_case(archive, 155, 0) ||
        !check_case(archive, 100, 1)) return 1;
    puts("PASS: DOS kind8 uninjured HP gain and injured rejection");
    return 0;
}
