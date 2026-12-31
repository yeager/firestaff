#include "dm2_v1_asset_loader.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_skproject_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byc.cpp:1147-1163 classifies a DB9/type-zero record as a
 * chest only when GDAT container text field 0x40 has no moneybox list. */
int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    const DM2_V1_SksaveGameLoadOwner *source;
    const uint8_t *chest, *child;
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_SkprojectQueryCls2Receipt child_cls2_receipt;
    DM2_V1_SkprojectQueryCls1Receipt child_cls1_receipt;
    DM2_V1_RuntimeInventoryIconSource icon;
    DM2_V1_QueryGdatSummaryImageReceipt icon_summary;
    DM2_V1_GdatGfxRawMaterialReceipt icon_material;
    char path[1024];
    uint16_t data_index = 0xffffu;
    uint8_t cls2 = 0xffu;
    uint8_t child_cls1 = 0xffu, child_cls2 = 0xffu;
    uint16_t held = 0xffffu, slots[8];
    uint16_t box, kid, other;
    int ok = 0, moneybox;

    if (!archive || !*archive) return 77;
    {
        FILE *media = fopen(archive, "rb");
        if (!media) return 77;
        fclose(media);
    }
    if (snprintf(path, sizeof(path), "%s::data/sksave2.bak", archive) >=
        (int)sizeof(path)) return 1;
    memset(&launch, 0, sizeof(launch));
    memset(&cls2_receipt, 0, sizeof(cls2_receipt));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    /* The chest is in champion 0's slot 12 and a moneybox in champion 1's
     * slot 22.  Loading numbers the records, so the handles are read there. */
    if (!source || source->state.champion_count <= 1) goto done;
    box = (uint16_t)source->heroes[0].item[12];
    other = (uint16_t)source->heroes[1].item[22];
    if ((box & 0x3c00u) != 0x2400u || (other & 0x3c00u) != 0x2400u ||
        !(chest = dm2_v1_record_pool_address(&source->record_pools,
                                             (int16_t)box)) ||
        (chest[4] & 0x06u) != 0u) goto done;
    kid = (uint16_t)(chest[2] | ((uint16_t)chest[3] << 8));
    if ((kid & 0x3c00u) != 0x1400u ||
        !(child = dm2_v1_record_pool_address(&source->record_pools,
                                             (int16_t)kid)) ||
        (uint16_t)(child[0] | ((uint16_t)child[1] << 8)) != 0xfffeu ||
        !dm2_v1_skproject_query_cls2_from_record(
            box, &source->record_pools, &cls2, &cls2_receipt) ||
        cls2 != 3u) goto done;
    if (!dm2_v1_skproject_query_cls1_from_record_ex(
            kid, &source->record_pools, &child_cls1, &child_cls1_receipt) ||
        !dm2_v1_skproject_query_cls2_from_record(
            kid, &source->record_pools, &child_cls2, &child_cls2_receipt))
        goto done;
    moneybox = dm2_v1_query_gdat_entry_data_index(
        dm2_v1_boot_asset_loader(launch.profile), 0x14, cls2, 5, 0x40,
        &data_index) && data_index != 0xffffu;
    if (moneybox) goto done;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        dm2_v1_runtime_set_leader_hand_object(box) != 0 ||
        !dm2_v1_runtime_get_eye_held_chest(&held, slots) ||
        held != box || slots[0] != kid) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != 0xffffu) goto done;
    memset(&icon_summary, 0, sizeof(icon_summary));
    memset(&icon_material, 0, sizeof(icon_material));
    if (!dm2_v1_runtime_get_eye_held_chest_icon_source(0, &icon) ||
        icon.source_record != kid || icon.category != child_cls1 ||
        icon.item_type != child_cls2 ||
        !dm2_v1_query_gdat_summary_image_receipt(
            dm2_v1_boot_asset_loader(launch.profile), icon.category,
            icon.item_type, icon.image_field, &icon_summary) ||
        !icon_summary.accepted ||
        !dm2_v1_gdat_image_raw_material_receipt(
            dm2_v1_boot_asset_loader(launch.profile), icon.category,
            icon.item_type, icon.image_field, &icon_material) ||
        !icon_material.accepted ||
        dm2_v1_runtime_get_eye_held_chest_icon_source(1, &icon)) goto done;
    if (dm2_v1_runtime_set_leader_hand_object(other) != 0 ||
        dm2_v1_runtime_get_eye_held_chest(&held, slots)) goto done;
    if (!dm2_v1_runtime_click_inventory_eye()) goto done;
    {
        int hero = dm2_v1_runtime_get_inventory_eye_champion_index();
        int slot = -1;
        uint32_t item, unrelated;
        int active_hero, active_hand;
        DM2_V1_ClickItemSlotReceipt click;
        if (hero < 0 || hero >= source->state.champion_count) goto done;
        for (int i = 2; i < 30; ++i)
            if (dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)hero, (uint8_t)i) != 0xffffu &&
                dm2_v1_runtime_get_champion_inventory_object(
                    (uint8_t)hero, (uint8_t)i) != 0u) {
                slot = i;
                break;
            }
        if (slot < 0) goto done;
        item = dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)hero, (uint8_t)slot);
        if (dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0) goto done;
        /* No command panel is open after a load (skgame.cpp:1749): open
         * another champion's, so that there is a hand to leave alone. */
        {
            int opened = 0;
            for (int h = 0; h < source->state.champion_count && !opened; ++h)
                for (int hand = 0; hand < 2 && h != hero && !opened; ++hand)
                    opened = dm2_v1_runtime_activate_action_hand(h, hand);
            if (!opened) goto done;
        }
        active_hero = dm2_v1_runtime_get_active_champion_index();
        active_hand = dm2_v1_runtime_get_active_hand();
        if (active_hero < 0 || active_hand < 0 || active_hand > 1) goto done;
        unrelated = dm2_v1_runtime_get_champion_inventory_object(
            (uint8_t)active_hero, (uint8_t)active_hand);
        memset(&click, 0, sizeof(click));
        if (!dm2_v1_runtime_click_item_slot((int16_t)(8 + slot), &click) ||
            dm2_v1_runtime_get_leader_hand_object() != item ||
            dm2_v1_runtime_get_champion_inventory_object(
                (uint8_t)active_hero, (uint8_t)active_hand) != unrelated) goto done;
    }
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!ok) {
        fputs("FAIL: authentic DOS backup chest census\n", stderr);
        return 1;
    }
    puts("PASS: authentic DOS chest owner, child, class and live survey slots");
    return 0;
}
