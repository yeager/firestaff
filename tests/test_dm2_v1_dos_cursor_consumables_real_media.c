#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TEST_WATER
#define TEST_WATER 0
#endif

static uint16_t read_w2(const uint8_t *record, int big_endian)
{
    return big_endian ? (uint16_t)((record[2] << 8) | record[3]) :
        (uint16_t)(record[2] | (record[3] << 8));
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_DungeonData *dungeon;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_SessionState snapshot;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_SkprojectItemChargeReceipt charge_receipt;
    uint16_t chosen = 0xffffu, food_value = 0, field = 0, word_before = 0;
    uint8_t *record, cls1, cls2;
    uint32_t equipped_before;
    int owner_hero = -1, owner_slot = -1, ok = 0, stage = 0;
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
    loader = dm2_v1_boot_asset_loader(launch.profile);
    if (!candidate || !loader || candidate->party.hero[0].curHP <= 0) goto done;
    for (int h = 0; h < candidate->party.heros_in_party && chosen == 0xffffu; ++h) {
        for (int slot = 0; slot < 30; ++slot) {
            int16_t item = candidate->party.hero[h].item[slot];
            if (item < 0 || dm2_v1_record_handle_pool(item) < 5 ||
                dm2_v1_record_handle_pool(item) > 10 ||
                !(record = dm2_v1_record_pool_address_mut(
                    &candidate->record_pools, item)) ||
                !dm2_v1_skproject_query_cls1_from_record_ex(
                    (uint16_t)item, &candidate->record_pools, &cls1,
                    &cls1_receipt) || !cls1_receipt.valid ||
                !dm2_v1_skproject_query_cls2_from_record(
                    (uint16_t)item, &candidate->record_pools, &cls2,
                    &cls2_receipt) || !cls2_receipt.valid)
                continue;
            food_value = 0;
            (void)dm2_v1_query_gdat_entry_data_index(loader, cls1, cls2,
                DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 3, &food_value);
            if (TEST_WATER) {
                field = 0;
                if (dm2_v1_record_handle_pool(item) != 5 &&
                    dm2_v1_record_handle_pool(item) != 6 &&
                    dm2_v1_record_handle_pool(item) != 10) continue;
                if (!dm2_v1_query_gdat_entry_data_index(loader, cls1, cls2,
                    DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0, &field) ||
                    !(field & 1u) || food_value != 0) continue;
                word_before = read_w2(record,
                    candidate->record_pools.source_words_big_endian);
                if (dm2_v1_skproject_add_item_charge((uint16_t)item,
                        &word_before, 0, &charge_receipt) == 0 ||
                    !charge_receipt.valid) continue;
                word_before = read_w2(record,
                    candidate->record_pools.source_words_big_endian);
            } else if ((int16_t)food_value == 0) continue;
            chosen = (uint16_t)item;
            owner_hero = h;
            owner_slot = slot;
            break;
        }
    }
    if (chosen == 0xffffu) goto done;
    candidate->party.hero[owner_hero].item[owner_slot] = -1;
    candidate->leader_hand_record = (int16_t)chosen;
    if (TEST_WATER) candidate->party.hero[0].water = 0;
    else candidate->party.hero[0].food = 0;
    stage = 2;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        /* What the hero holds decides which hand can act (c_input.cpp:161). */
        (!dm2_v1_runtime_activate_action_hand(0, 0) &&
         !dm2_v1_runtime_activate_action_hand(0, 1)) ||
        dm2_v1_runtime_get_leader_hand_object() != chosen ||
        !dm2_v1_runtime_get_source_hero_state(0, &before) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !pools || !dungeon) goto done;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == chosen) goto done;
    stage = 3;
    if (TEST_WATER) {
        if (!dm2_v1_runtime_drink_water_from_leader_hand() ||
            dm2_v1_runtime_get_leader_hand_object() != chosen) goto done;
    } else {
        if (!dm2_v1_runtime_consume_food_from_leader_hand() ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu) goto done;
    }
    stage = 4;
    if (!dm2_v1_runtime_get_source_hero_state(0, &after) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        dm2_v1_runtime_get_champion_inventory_object(0, 0) != equipped_before ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] !=
            equipped_before) goto done;
    if (TEST_WATER) {
        stage = 5;
        const uint8_t *after_record = dm2_v1_record_pool_address(
            pools, (int16_t)chosen);
        const uint8_t *raw_record = dm2_v1_dungeon_get_thing_record(
            dungeon, chosen, NULL, NULL, NULL);
        uint16_t after_word;
        if (!after_record || !raw_record || after.water != 0x320 ||
            snapshot.original_leader_hand_object != chosen) goto done;
        after_word = read_w2(after_record, pools->source_words_big_endian);
        if (after_word != read_w2(raw_record,
                pools->source_words_big_endian)) goto done;
        if (dm2_v1_skproject_add_item_charge(chosen, &after_word, 0,
                &charge_receipt) + 1u !=
            dm2_v1_skproject_add_item_charge(chosen, &word_before, 0,
                &charge_receipt)) goto done;
    } else {
        const uint8_t *after_record = dm2_v1_record_pool_address(
            pools, (int16_t)chosen);
        const uint8_t *raw_record = dm2_v1_dungeon_get_thing_record(
            dungeon, chosen, NULL, NULL, NULL);
        int expected = (int16_t)food_value;
        if (expected > 0x800) expected = 0x800;
        if (after.food != expected ||
            snapshot.original_leader_hand_object != 0xffffu ||
            !after_record || !raw_record ||
            after_record[0] != 0xffu || after_record[1] != 0xffu ||
            memcmp(after_record, raw_record,
                (size_t)dm2_v1_record_pool_record_size(
                    dm2_v1_record_handle_pool((int16_t)chosen))) != 0)
            goto done;
    }
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!ok) fprintf(stderr, "FAIL: DOS cursor-only %s stage=%d item=%04x\n",
                     TEST_WATER ? "water" : "food", stage, chosen);
    else printf("PASS: authentic DOS cursor-only %s event70\n",
                TEST_WATER ? "water" : "food");
    return ok ? 0 : 1;
}
