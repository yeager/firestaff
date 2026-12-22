#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byf.cpp:7093-7103,7188-7207. The record comes from the
 * original DOS save as an empty flask; only this in-memory candidate is
 * re-encoded as a potion. */
static int check_case(const char *archive, int16_t initial_water)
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
    uint32_t flask, equipped_before;
    char save[1024];
    int ok = 0, stage = 0;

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
    if ((uint16_t)(record[2] | ((uint16_t)record[3] << 8)) != 0x1400u &&
        (uint16_t)(record[3] | ((uint16_t)record[2] << 8)) != 0x1400u)
        goto done;
    /* kind 9, power 0: ((9 + 6) << 8) = 0x0f00. Keep pool and raw mirrors
     * in their original byte order; neither source archive is modified. */
    if (candidate->record_pools.source_words_big_endian) {
        record[2] = raw_record[2] = 0x0fu;
        record[3] = raw_record[3] = 0u;
    } else {
        record[2] = raw_record[2] = 0u;
        record[3] = raw_record[3] = 0x0fu;
    }
    candidate->party.hero[0].item[0] = -1;
    candidate->leader_hand_record = 0x2000;
    candidate->party.hero[0].water = initial_water;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        before.water != initial_water ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools) goto done;
    stage = 3;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    if (!dm2_v1_runtime_consume_potion_from_leader_hand()) {
        uint8_t before_cls2 = 0xffu;
        DM2_V1_SkprojectQueryCls2Receipt receipt;
        dm2_v1_skproject_query_cls2_from_record(0x2000u, pools,
                                               &before_cls2, &receipt);
        fprintf(stderr, "kind9 rejected cls2=%u hand=%u\n",
                before_cls2, dm2_v1_runtime_get_leader_hand_object());
        goto done;
    }
    if (!dm2_v1_runtime_get_source_hero_state(0, &after)) goto done;
    flask = dm2_v1_runtime_get_leader_hand_object();
    if (after.water != (initial_water + 1600 < 2048 ?
                        initial_water + 1600 : 2048) ||
        after.poison != before.poison ||
        after.poisoned != before.poisoned ||
        after.cur_hp != before.cur_hp ||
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
    if (!ok) fprintf(stderr, "FAIL: DOS kind9 water=%d stage=%d\n",
                     initial_water, stage);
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
    if (!check_case(archive, 0) || !check_case(archive, 700)) return 1;
    puts("PASS: DOS kind9 potion raises water and saturates at 2048");
    return 0;
}
