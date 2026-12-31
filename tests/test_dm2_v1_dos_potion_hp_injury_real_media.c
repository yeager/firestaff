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
static int check_case(const char *archive, int16_t initial_hp, int power,
                      int16_t initial_bodyflag, uint32_t seed,
                      int16_t expected_hp, int16_t expected_bodyflag,
                      uint32_t expected_seed)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot_after;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    uint8_t *record, *raw_record, cls2 = 0xffu;
    DM2_V1_Hero snapshot_hero;
    uint32_t flask, live_seed, equipped_before;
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
    if (size < 4 || size > 16 ||
        (candidate->record_pools.source_words_big_endian ?
         (record[2] != 0x14u || record[3] != 0u) :
         (record[2] != 0u || record[3] != 0x14u))) goto done;
    /* kind 8: ((8 + 6) << 8) | power. */
    if (candidate->record_pools.source_words_big_endian) {
        record[2] = raw_record[2] = 0x0eu;
        record[3] = raw_record[3] = (uint8_t)power;
    } else {
        record[2] = raw_record[2] = (uint8_t)power;
        record[3] = raw_record[3] = 0x0eu;
    }
    candidate->party.hero[0].item[0] = -1;
    candidate->leader_hand_record = 0x2000;
    candidate->party.hero[0].curHP = initial_hp;
    candidate->party.hero[0].maxHP = 160;
    candidate->party.hero[0].bodyflag = initial_bodyflag;
    candidate->source_random_seed = seed;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(0, 0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2000u ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        !dm2_v1_runtime_get_source_rng_seed(&live_seed) ||
        live_seed != seed ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools) goto done;
    stage = 3;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0x2000u) goto done;
    if (!dm2_v1_runtime_consume_potion_from_leader_hand() ||
        !dm2_v1_runtime_get_source_hero_state(0, &after) ||
        !dm2_v1_runtime_get_source_rng_seed(&live_seed) ||
        live_seed != expected_seed ||
        after.cur_hp != expected_hp ||
        after.cur_mp != before.cur_mp ||
        after.cur_stamina != before.cur_stamina ||
        after.water != before.water ||
        after.poison != before.poison ||
        after.poisoned != before.poisoned) goto done;
    flask = dm2_v1_runtime_get_leader_hand_object();
    if (flask == 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot_after) ||
        snapshot_after.original_leader_hand_object != flask ||
        ((const DM2_ChampionRecord *)snapshot_after.champion_data[0])->inventory[0] != equipped_before ||
        !dm2_v1_skproject_query_cls2_from_record(
            (uint16_t)flask, pools, &cls2, &cls2_receipt) ||
        cls2 != 0x14u) goto done;
    memcpy(&snapshot_hero, snapshot_after.original_champion_records[0],
           sizeof(snapshot_hero));
    if (snapshot_hero.curHP != expected_hp ||
        snapshot_hero.bodyflag != expected_bodyflag) goto done;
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
    if (!ok) fprintf(stderr,
                     "FAIL: DOS kind8 HP=%d power=%d bodyflag=%d seed=%08x stage=%d\n",
                     initial_hp, power, initial_bodyflag, seed, stage);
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
    if (!check_case(archive, 100, 0, 0, 0x12345678u,
                    122, 0, 0x12345678u) ||
        /* Never above the maximum of 160 (SKULLWIN c_hero.cpp:3328). */
        !check_case(archive, 155, 0, 0, 0u,
                    160, 0, 0u) ||
        !check_case(archive, 100, 0, 1, 0u,
                    122, 0, 0x0000000bu) ||
        !check_case(archive, 100, 84, 1, 0u,
                    132, 0, 0x0bc9e3fau) ||
        !check_case(archive, 100, 0, 2, 0x4cb08541u,
                    122, 2, 0xd13da3cbu))
        return 1;
    puts("PASS: DOS kind8 HP, one-draw injury cure and ten-pass RNG bound");
    return 0;
}
