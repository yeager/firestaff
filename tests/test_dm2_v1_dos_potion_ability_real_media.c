#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_party.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byf.cpp:7093-7122. Use the original save's DB8 record;
 * only this candidate's kind, power, and hero state are modified. */
static int check_case(const char *archive, int kind, int power, int capped)
{
    static const int ability_by_kind[] = {
        DM2_ABILITY_DEXTERITY, DM2_ABILITY_STRENGTH,
        DM2_ABILITY_WIZARDRY, DM2_ABILITY_VITALITY
    };
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    uint8_t *record, *raw_record, cls2 = 0xffu;
    uint16_t word;
    uint32_t flask, equipped_before;
    int expected, ok = 0, stage = 0;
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
    if (candidate->record_pools.source_words_big_endian ?
        (record[2] != 0x14u || record[3] != 0u) :
        (record[2] != 0u || record[3] != 0x14u)) goto done;
    word = (uint16_t)(((kind + 6) << 9) | power);
    if (candidate->record_pools.source_words_big_endian) {
        record[2] = raw_record[2] = (uint8_t)(word >> 8);
        record[3] = raw_record[3] = (uint8_t)word;
    } else {
        record[2] = raw_record[2] = (uint8_t)word;
        record[3] = raw_record[3] = (uint8_t)(word >> 8);
    }
    candidate->party.hero[1].item[9] = -1;
    candidate->leader_hand_record = 0x2000;
    for (int i = 0; i < DM2_NUM_ABILITIES; ++i) {
        candidate->party.hero[0].ability[i][DM2_CUR] =
            (int8_t)(capped && i == ability_by_kind[kind] ? 219 : 100);
        candidate->party.hero[0].ability[i][DM2_MAX] = 100;
    }
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools) goto done;
    stage = 3;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    if (!dm2_v1_runtime_consume_potion_from_leader_hand() ||
        !dm2_v1_runtime_get_source_hero_state(0, &after)) goto done;
    expected = capped ? 220 : 100 + (kind == 1 ? power / 35 + 5 :
                                         power / 25 + 8);
    for (int i = 0; i < DM2_NUM_ABILITIES; ++i) {
        if (after.ability_current[i] !=
            (i == ability_by_kind[kind] ? expected : 100)) goto done;
    }
    flask = dm2_v1_runtime_get_leader_hand_object();
    if (after.cur_hp != before.cur_hp ||
        after.cur_mp != before.cur_mp ||
        after.cur_stamina != before.cur_stamina ||
        after.water != before.water ||
        after.poison != before.poison ||
        after.poisoned != before.poisoned ||
        flask == 0xffffu ||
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
        int size = dm2_v1_record_pool_record_size(8);
        if (!pool_flask || !raw_flask || size < 4 ||
            memcmp(pool_flask, raw_flask, (size_t)size) != 0) goto done;
    }
    if (dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
        equipped_before) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS kind%d power%d cap%d stage%d\n",
                     kind, power, capped, stage);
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
    for (int kind = 0; kind < 4; ++kind)
        if (!check_case(archive, kind, 0, 0) ||
            !check_case(archive, kind, 255, 0) ||
            !check_case(archive, kind, 255, 1)) return 1;
    puts("PASS: DOS kinds0-3 adjust only their source ability and yield flasks");
    return 0;
}
