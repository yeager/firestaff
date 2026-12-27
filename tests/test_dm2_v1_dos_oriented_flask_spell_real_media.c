#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_item_ops_pc34_compat.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_spell.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINSPX/v5/skgdtqdb.cpp:1511-1535 finds a DB8 empty flask after
 * masking record orientation. skevents.cpp:2371-2402 turns that same record
 * into a potion. The retail SKSAVE2.BAK record stays in a private candidate;
 * its possession orientation changes only in the second fixture case. */
static int check_case(const char *archive, uint16_t handle, int flagged)
{
    char save[1024];
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSpellCastReceipt cast = {0};
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    DM2_V1_SessionState snapshot;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_SourceItemWeightReceipt weight_before, weight_after;
    const uint8_t runes[4] = {DM2_RUNE_YA, DM2_RUNE_YA, DM2_RUNE_BRO, 0};
    uint8_t after_runes[4] = {0};
    uint8_t before_record[4];
    uint8_t cls2 = 0xffu;
    uint32_t seed_before = 0u, seed_after = 0u;
    int equipped_weight = 0;
    int rune_count = 0, ok = 0, stage = 0, cast_result = 0;

    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
            (int)sizeof(save) ||
        !dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    stage = 1;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 1 ||
        candidate->party.hero[0].item[0] != 0x2000 ||
        candidate->party.hero[0].curHP <= 0 ||
        !dm2_v1_record_pool_address(&candidate->record_pools, 0x2000))
        goto done;
    if (flagged) {
        uint8_t *flask = dm2_v1_record_pool_address_mut(
            &candidate->record_pools, 0x2000);
        if (!flask) goto done;
        flask[3] |= 0x80u;
    }
    candidate->party.hero[0].item[0] = (int16_t)handle;
    candidate->party.hero[0].item[1] = -1;
    candidate->party.hero[0].curMP = 999;
    candidate->party.hero[0].maxMP = 999;
    for (int major = 0; major < 5; ++major)
        for (int minor = 0; minor < 4; ++minor)
            candidate->party.hero[0].skill[major][minor] = 1000000;
    candidate->leader_hand_record = -1;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_enter_spell_mode(0, 0) ||
        !dm2_v1_runtime_set_spell_runes(0, runes, 3) ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        dm2_v1_runtime_get_champion_inventory_object(0, 0) != handle ||
        !dm2_v1_runtime_get_source_rng_seed(&seed_before) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools || !dungeon || !loader ||
        !dm2_v1_skproject_query_cls2_from_record(handle, pools, &cls2,
            &cls2_receipt) || !cls2_receipt.valid || cls2 != 20u ||
        !dm2_v1_query_source_item_weight(handle, pools, loader,
            &weight_before) || !weight_before.valid ||
        !dm2_v1_record_pool_address(pools, (int16_t)handle)) goto done;
    memcpy(before_record,
        dm2_v1_record_pool_address(pools, (int16_t)handle),
        sizeof(before_record));
    stage = 3;
    cast_result = dm2_v1_runtime_cast_spell_player(0, -1, &cast);
    if (!cast_result ||
        !cast.valid || !cast.cast.valid || !cast.cast.cast_success ||
        !cast.applied || !cast.source_owner_available ||
        cast.mana_before != hero_before.cur_mp ||
        cast.mana_after >= cast.mana_before ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        hero_after.cur_mp != cast.mana_after ||
        !dm2_v1_runtime_get_source_rng_seed(&seed_after) ||
        seed_after == seed_before ||
        !dm2_v1_runtime_get_spell_runes(0, after_runes, 4, &rune_count) ||
        rune_count != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(0, 0) != handle ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[0])
            ->inventory[0] != handle ||
        !dm2_v1_skproject_query_cls2_from_record(handle, pools, &cls2,
            &cls2_receipt) || !cls2_receipt.valid || cls2 != 12u ||
        !dm2_v1_query_source_item_weight(handle, pools, loader,
            &weight_after) || !weight_after.valid ||
        weight_before.final_weight != 1 || weight_after.final_weight != 3 ||
        dm2_v1_record_pool_address(pools, (int16_t)handle)[3] !=
            (uint8_t)(flagged ? 0x8cu : 0x0cu) ||
        memcmp(before_record,
            dm2_v1_record_pool_address(pools, (int16_t)handle),
            sizeof(before_record)) == 0) goto done;
    for (int slot = 0; slot < DM2_NUM_ITEMS; ++slot) {
        uint16_t owned = ((const DM2_ChampionRecord *)
            snapshot.champion_data[0])->inventory[slot];
        DM2_V1_SourceItemWeightReceipt weight;
        int db;
        if (owned == 0xffffu) continue;
        db = dm2_v1_record_handle_pool((int16_t)owned);
        if (db < 5 || db > 10) continue;
        if (!dm2_v1_query_source_item_weight(owned, pools, loader, &weight) ||
            !weight.valid || weight.blocked) goto done;
        equipped_weight += weight.final_weight;
    }
    if (hero_after.weight != equipped_weight) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr,
        "FAIL: DOS flask spell handle=%04x flagged=%d stage=%d cast=%d valid=%d success=%d applied=%d owner=%d failure=%d spell=%d itemweight=%d/%d heroweight=%d/%d\n",
        handle, flagged, stage, cast_result, cast.valid, cast.cast.cast_success,
        cast.applied, cast.source_owner_available,
        cast.cast.failure.failure_class, cast.cast.spell_index,
        weight_before.final_weight, weight_after.final_weight,
        hero_before.weight, hero_after.weight);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    if (!archive || !archive[0]) return 77;
    if (!check_case(archive, 0x2000u, 0) ||
        !check_case(archive, 0xa000u, 0) ||
        !check_case(archive, 0x2000u, 1)) return 1;
    puts("PASS: original DOS flask accepts plain, oriented, and flagged candidates");
    return 0;
}
