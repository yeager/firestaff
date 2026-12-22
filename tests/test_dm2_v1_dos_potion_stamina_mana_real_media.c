#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byf.cpp:7093-7103,7136-7159. Original DB8 0x2000 is
 * altered only in the candidate's in-memory pool and dungeon mirror. */
static int check_case(const char *archive, int kind, int power,
                      int16_t current, int16_t maximum, int16_t expected)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    uint8_t *record, *raw_record, cls2 = 0xffu;
    uint8_t saved_record[16], saved_raw[16];
    uint16_t word;
    uint32_t flask, equipped_before;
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
    word = (uint16_t)(((kind + 6) << 8) | power);
    if (candidate->record_pools.source_words_big_endian) {
        record[2] = raw_record[2] = (uint8_t)(word >> 8);
        record[3] = raw_record[3] = (uint8_t)word;
    } else {
        record[2] = raw_record[2] = (uint8_t)word;
        record[3] = raw_record[3] = (uint8_t)(word >> 8);
    }
    candidate->party.hero[0].item[0] = -1;
    candidate->leader_hand_record = 0x2000;
    if (kind == 5) {
        candidate->party.hero[0].curStamina = current;
        candidate->party.hero[0].maxStamina = maximum;
    } else {
        candidate->party.hero[0].curMP = current;
        candidate->party.hero[0].maxMP = maximum;
    }
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools) goto done;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    record = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools,
                                             0x2000);
    raw_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        dungeon, 0x2000u, NULL, NULL, NULL);
    if (!record || !raw_record) goto done;
    memcpy(saved_record, record, (size_t)size);
    memcpy(saved_raw, raw_record, (size_t)size);
    stage = 3;
    if (power == 35) {
        if (dm2_v1_runtime_consume_potion_from_leader_hand() ||
            dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
            !dm2_v1_runtime_get_source_hero_state(0, &after) ||
            after.cur_hp != before.cur_hp ||
            after.cur_mp != before.cur_mp ||
            after.cur_stamina != before.cur_stamina ||
            after.water != before.water ||
            after.poison != before.poison ||
            after.poisoned != before.poisoned ||
            memcmp(after.ability_current, before.ability_current,
                   sizeof(before.ability_current)) != 0 ||
            memcmp(saved_record, record, (size_t)size) != 0 ||
            memcmp(saved_raw, raw_record, (size_t)size) != 0) goto done;
        if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
            equipped_before) goto done;
        ok = 1;
        goto done;
    }
    if (!dm2_v1_runtime_consume_potion_from_leader_hand() ||
        !dm2_v1_runtime_get_source_hero_state(0, &after) ||
        (kind == 5 ? (after.cur_stamina != expected ||
                      after.cur_mp != before.cur_mp) :
                     (after.cur_mp != expected ||
                      after.cur_stamina != before.cur_stamina)) ||
        after.cur_hp != before.cur_hp ||
        after.water != before.water ||
        after.poison != before.poison ||
        after.poisoned != before.poisoned) goto done;
    flask = dm2_v1_runtime_get_leader_hand_object();
    if (flask == 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != flask ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] != equipped_before ||
        !dm2_v1_skproject_query_cls2_from_record(
            (uint16_t)flask, pools, &cls2, &cls2_receipt) ||
        cls2 != 0x14u) goto done;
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
    if (!ok) fprintf(stderr, "FAIL: DOS potion kind%d power%d stage%d\n",
                     kind, power, stage);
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
    if (!check_case(archive, 5, 0, 200, 800, 300) ||
        !check_case(archive, 5, 34, 200, 2380, 210) ||
        !check_case(archive, 5, 36, 200, 800, 197) ||
        !check_case(archive, 5, 35, 200, 800, 200) ||
        !check_case(archive, 7, 0, 20, 100, 28) ||
        !check_case(archive, 7, 255, 90, 100, 109) ||
        !check_case(archive, 7, 255, 890, 800, 895) ||
        !check_case(archive, 7, 35, 20, 100, 20)) return 1;
    puts("PASS: DOS kind5/7 potion formulas, flask and zero divisor guard");
    return 0;
}
