#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int dm2_v1_runtime_test_floor_inventory_open_chest(void);

static int empty_chest_slot_matches(const DM2_V1_BootProfile *profile,
                                    const DM2_V1_AssetLoader *loader,
                                    const uint8_t *frame,
                                    const DM2_V1_InterfaceRect *slot)
{
    uint8_t *bg = NULL, *overlay = NULL, bg_palette[16], overlay_palette[16];
    DM2_V1_InterfaceRect bg_rect, overlay_rect;
    DM2_ImageFormat bg_format, overlay_format;
    uint32_t hash;
    int bw, bh, ow, oh, bsx, bsy, osx, osy, checked = 0, ok = 0;
    int16_t px, py;
    bg = dm2_v1_asset_load_image_field(loader, 0x14, 3, 0x10,
                                        &bw, &bh, &bg_format);
    overlay = dm2_v1_asset_load_image_field(loader, 0x14, 3, 0x12,
                                             &ow, &oh, &overlay_format);
    if (!bg || !overlay || !slot || !frame ||
        !dm2_v1_boot_query_blit_rect_details(profile, 0x5c, bw, bh,
                                              &bg_rect, &px, &py)) goto done;
    bsx = px; bsy = py;
    if (!dm2_v1_boot_query_blit_rect_details(profile, 0xe3, ow, oh,
                                              &overlay_rect, &px, &py)) goto done;
    osx = px; osy = py;
    if (!dm2_v1_asset_load_image_local_palette(loader, 0x14, 3, 0x10,
                                                bg_palette, &hash)) {
        if (bg_format != DM2_IMG_FMT_IMG9) goto done;
        for (int i = 0; i < 16; ++i) bg_palette[i] = (uint8_t)i;
    }
    if (!dm2_v1_asset_load_image_local_palette(loader, 0x14, 3, 0x12,
                                                overlay_palette, &hash)) {
        if (overlay_format != DM2_IMG_FMT_IMG9) goto done;
        for (int i = 0; i < 16; ++i) overlay_palette[i] = (uint8_t)i;
    }
    for (int y = slot->y; y < slot->y + slot->h; ++y)
        for (int x = slot->x; x < slot->x + slot->w; ++x) {
            int sx = bsx + x - bg_rect.x, sy = bsy + y - bg_rect.y;
            uint8_t index, expected;
            if (x < 0 || y < 0 || x >= 320 || y >= 200 ||
                x < bg_rect.x || y < bg_rect.y ||
                x >= bg_rect.x + bg_rect.w || y >= bg_rect.y + bg_rect.h ||
                sx < 0 || sy < 0 || sx >= bw || sy >= bh) continue;
            index = bg[(size_t)sy * (size_t)bw + sx];
            expected = index >= 16u ? index : bg_palette[index];
            sx = osx + x - overlay_rect.x;
            sy = osy + y - overlay_rect.y;
            if (x >= overlay_rect.x && y >= overlay_rect.y &&
                x < overlay_rect.x + overlay_rect.w &&
                y < overlay_rect.y + overlay_rect.h &&
                sx >= 0 && sy >= 0 && sx < ow && sy < oh) {
                index = overlay[(size_t)sy * (size_t)ow + sx];
                if (index != 10u)
                    expected = index >= 16u ? index : overlay_palette[index];
            }
            ++checked;
            if (frame[(size_t)y * 320 + x] != expected) goto done;
        }
    ok = checked > 0;
done:
    dm2_v1_asset_free_pixels(bg);
    dm2_v1_asset_free_pixels(overlay);
    return ok;
}

static int overfull_in_memory(const char *archive, const char *save)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    uint8_t *child, *chest;
    uint8_t child_copy[32];
    uint16_t extra[8], owner, slots[8];
    uint16_t box, kid;
    int count = 0, ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || dm2_v1_record_pool_record_size(5) > (int)sizeof(child_copy))
        goto done;
    /* The save has no spare DB5 records: add eight, before taking pointers
     * into the pool. */
    {
        DM2_V1_RecordPool *pool = &candidate->record_pools.pools[5];
        size_t bytes = (size_t)pool->record_count * pool->record_size;
        uint8_t *grown;
        if (!pool->bytes || pool->record_count > 1016 ||
            !(grown = realloc(pool->bytes, bytes + 8u * pool->record_size)))
            goto done;
        pool->bytes = grown;
        memset(grown + bytes, 0xff, 8u * (size_t)pool->record_size);
        pool->record_count += 8;
    }
    box = (uint16_t)candidate->party.hero[0].item[12];
    if ((box & 0x3c00u) != 0x2400u ||
        !(chest = dm2_v1_record_pool_address_mut(&candidate->record_pools,
                                                 (int16_t)box))) goto done;
    kid = (uint16_t)(chest[2] | ((uint16_t)chest[3] << 8));
    if ((kid & 0x3c00u) != 0x1400u ||
        !(child = dm2_v1_record_pool_address_mut(&candidate->record_pools,
                                                 (int16_t)kid)) ||
        (uint16_t)(child[0] | ((uint16_t)child[1] << 8)) != 0xfffeu)
        goto done;
    memcpy(child_copy, child, (size_t)dm2_v1_record_pool_record_size(5));
    for (int i = candidate->record_pools.pools[5].record_count - 1;
         i >= 0 && count < 8; --i) {
        uint16_t handle = (uint16_t)(0x1400u | (uint16_t)i);
        uint8_t *record = dm2_v1_record_pool_address_mut(
            &candidate->record_pools, (int16_t)handle);
        if (record && record[0] == 0xffu && record[1] == 0xffu)
            extra[count++] = handle;
    }
    if (count != 8) goto done;
    child[0] = (uint8_t)extra[0]; child[1] = (uint8_t)(extra[0] >> 8);
    for (int i = 0; i < 8; ++i) {
        uint16_t next = i == 7 ? 0xfffeu : extra[i + 1];
        uint8_t *record = dm2_v1_record_pool_address_mut(
            &candidate->record_pools, (int16_t)extra[i]);
        memcpy(record, child_copy, (size_t)dm2_v1_record_pool_record_size(5));
        record[0] = (uint8_t)next; record[1] = (uint8_t)(next >> 8);
    }
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        dm2_v1_runtime_set_leader_hand_object(kid) != 0 ||
        dm2_v1_runtime_set_champion_inventory_object(0, 12, 0xffffu) != 0 ||
        dm2_v1_runtime_set_champion_inventory_object(3, 1, box) != 0 ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != box || slots[0] != kid ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        slots[1] != extra[0] ||
        !dm2_v1_runtime_open_active_hand_chest() ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != box || slots[0] != kid) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != extra[i - 1]) goto done;
    if (!dm2_v1_runtime_test_floor_inventory_open_chest()) goto done;
    if (
        !dm2_v1_runtime_close_open_chest() ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        slots[0] != extra[7]) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != (i == 1 ? kid : extra[i - 2])) goto done;
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    const char *save_archive = getenv("FIRESTAFF_DM2_DOS_SAVE_ARCHIVE");
    DM2_V1_BootStartupLaunch launch;
    uint16_t owner = 0xffffu, slots[8];
    uint16_t box = 0, kid = 0, moneybox = 0;
    static uint8_t frame[320 * 200];
    DM2_V1_BootRuntimeRenderReceipt render;
    DM2_V1_InterfaceRect rect;
    DM2_V1_BootExpandedRectReceipt expanded;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    const DM2_V1_AssetLoader *loader;
    uint8_t *pixels = NULL, palette[16];
    uint32_t palette_hash = 0;
    int width = 0, height = 0, checked = 0;
    uint8_t icon_cls1 = 0xffu, icon_cls2 = 0xffu;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    const DM2_V1_SksaveGameLoadOwner *save_source;
    int16_t sx = 0, sy = 0;
    char save[1024];
    int ok = 0, stage = 0;
    if (!archive || !*archive) return 77;
    if (!save_archive || !*save_archive) save_archive = archive;
    { FILE *file = fopen(archive, "rb"); if (!file) return 77; fclose(file); }
    { FILE *file = fopen(save_archive, "rb"); if (!file) return 77; fclose(file); }
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", save_archive) >=
        (int)sizeof(save)) return 1;
    memset(&launch, 0, sizeof(launch));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    save_source = launch.profile->sksave_game_load_source;
    if (!save_source) goto done;
    /* The chest is in champion 0's slot 12 and a moneybox in champion 1's
     * slot 22.  Loading numbers the records, so the handles are read there. */
    {
        const uint8_t *record;
        box = (uint16_t)save_source->heroes[0].item[12];
        moneybox = (uint16_t)save_source->heroes[1].item[22];
        if ((box & 0x3c00u) != 0x2400u || (moneybox & 0x3c00u) != 0x2400u ||
            !(record = dm2_v1_record_pool_address(&save_source->record_pools,
                                                  (int16_t)box))) goto done;
        kid = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
    }
    if ((kid & 0x3c00u) != 0x1400u ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            kid, &save_source->record_pools,
            &icon_cls1, &cls1_receipt) ||
        !dm2_v1_skproject_query_cls2_from_record(
            kid, &save_source->record_pools,
            &icon_cls2, &cls2_receipt) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    /* The original save owns this chest in hero 0 slot 12. Move only the
     * in-memory session handle to that hero's action hand. */
    if (dm2_v1_runtime_set_leader_hand_object(kid) != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(0, 12) != box ||
        dm2_v1_runtime_set_champion_inventory_object(0, 12, 0xffffu) != 0 ||
        dm2_v1_runtime_set_champion_inventory_object(3, 1, box) != 0 ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        owner != box || slots[0] != kid ||
        dm2_v1_runtime_get_leader_hand_object() != kid) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != 0xffffu) goto done;
    loader = dm2_v1_boot_asset_loader(launch.profile);
    stage = 1;
    memset(&render, 0, sizeof(render));
    memset(frame, 0, sizeof(frame));
    if (!loader || !dm2_v1_boot_runtime_render_frame(
            launch.profile, frame, 320, 320, 200, NULL, NULL, &render) ||
        !render.v1_succeeded ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != box || slots[0] != kid ||
        !dm2_v1_asset_load_image_local_palette(
            loader, 0x14, 3, 0x10, palette, &palette_hash) ||
        !(pixels = dm2_v1_asset_load_image_field(
            loader, 0x14, 3, 0x10, &width, &height, &format)) ||
        !dm2_v1_boot_query_blit_rect_details(
            launch.profile, 0x5c, width, height, &rect, &sx, &sy) ||
        sx < 0 || sy < 0 || rect.x < 0 || rect.y < 0 ||
        rect.x + rect.w > 320 || rect.y + rect.h > 200 ||
        sx + rect.w > width || sy + rect.h > height) goto done;
    stage = 2;
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x) {
            uint8_t index = pixels[(size_t)(sy + y) * (size_t)width +
                                   (size_t)(sx + x)];
            /* Child and overlay pixels may cover the background. */
            if (x < 4 && y < 4) {
                uint8_t expected = index >= 16u ? index : palette[index];
                ++checked;
                if (frame[(size_t)(rect.y + y) * 320 + rect.x + x] !=
                    expected) {
                    memset(&expanded, 0, sizeof(expanded));
                    (void)dm2_v1_boot_query_expanded_rect_receipt(launch.profile, 0x5c, &expanded);
                    fprintf(stderr, "bg mismatch at %d,%d image=%u actual=%u expected=%u rect=%d,%d,%d,%d expanded=%d,%d,%d,%d format=%d\n",
                        x, y, index, frame[(size_t)(rect.y+y)*320+rect.x+x], expected,
                        rect.x, rect.y, rect.w, rect.h,
                        expanded.rect.x, expanded.rect.y, expanded.rect.w, expanded.rect.h, format);
                    goto done;
                }
            }
        }
    if (!checked) goto done;
    dm2_v1_asset_free_pixels(pixels);
    pixels = NULL;
    if (!(pixels = dm2_v1_asset_load_image_field(
            loader, 0x14, 3, 0x12, &width, &height, &format)) ||
        !dm2_v1_boot_query_blit_rect_details(
            launch.profile, 0xe3, width, height, &rect, &sx, &sy) ||
        sx < 0 || sy < 0 || rect.x < 0 || rect.y < 0 ||
        rect.x + rect.w > 320 || rect.y + rect.h > 200 ||
        sx + rect.w > width || sy + rect.h > height) goto done;
    if (!dm2_v1_asset_load_image_local_palette(
            loader, 0x14, 3, 0x12, palette, &palette_hash)) {
        if (format != DM2_IMG_FMT_IMG9) goto done;
        for (int i = 0; i < 16; ++i) palette[i] = (uint8_t)i;
    }
    checked = 0;
    for (int y = 0; y < rect.h && y < 16; ++y)
        for (int x = 0; x < rect.w; ++x) {
            uint8_t index = pixels[(size_t)(sy + y) * (size_t)width +
                                   (size_t)(sx + x)];
            if (index == 10u) continue;
            ++checked;
            if (frame[(size_t)(rect.y + y) * 320 + rect.x + x] !=
                (index >= 16u ? index : palette[index])) goto done;
        }
    if (!checked) goto done;
    stage = 3;
    dm2_v1_asset_free_pixels(pixels);
    pixels = NULL;
    /* Compare the original DOS fixture's selected base icon field. */
    if (!dm2_v1_asset_load_image_local_palette(
            loader, icon_cls1, icon_cls2, 0x18, palette, &palette_hash) ||
        !(pixels = dm2_v1_asset_load_image_field(
            loader, icon_cls1, icon_cls2, 0x18, &width, &height, &format)) ||
        !dm2_v1_boot_query_blit_rect_details(
            launch.profile, 0xe5, width, height, &rect, &sx, &sy) ||
        sx < 0 || sy < 0 || rect.x < 0 || rect.y < 0 ||
        rect.x + rect.w > 320 || rect.y + rect.h > 200 ||
        sx + rect.w > width || sy + rect.h > height) goto done;
    checked = 0;
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x) {
            uint8_t index = pixels[(size_t)(sy + y) * (size_t)width +
                                   (size_t)(sx + x)];
            uint8_t expected = index >= 16u ? index : palette[index];
            if (index == 12u) continue;
            ++checked;
            if (frame[(size_t)(rect.y + y) * 320 + rect.x + x] != expected)
                goto done;
        }
    if (!checked) goto done;
    dm2_v1_asset_free_pixels(pixels);
    pixels = NULL;
    if (!dm2_v1_runtime_get_open_chest(&owner, slots) ||
        !dm2_v1_runtime_open_active_hand_chest() ||
        !dm2_v1_runtime_open_active_hand_chest() ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != box || slots[0] != kid ||
        dm2_v1_runtime_get_leader_hand_object() != kid) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != 0xffffu) goto done;
    {
        DM2_V1_ClickItemSlotReceipt click;
        uint8_t icon_before[32 * 32];
        int changed = 0;
        if (rect.w > 32 || rect.h > 32) goto done;
        for (int y = 0; y < rect.h; ++y)
            memcpy(icon_before + y * rect.w,
                   frame + (rect.y + y) * 320 + rect.x, (size_t)rect.w);
        if (dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0 ||
            dm2_v1_runtime_set_champion_inventory_object(3, 1, box) != 0)
            goto done;
        memset(&click, 0, sizeof(click));
        stage = 5;
        if (!dm2_v1_runtime_click_item_slot(38, &click) ||
            dm2_v1_runtime_get_leader_hand_object() != kid ||
            !dm2_v1_runtime_get_open_chest(&owner, slots) ||
            slots[0] != 0xffffu) goto done;
        if (!dm2_v1_boot_runtime_render_frame(launch.profile, frame, 320,
                320, 200, NULL, NULL, &render) || !render.v1_succeeded)
            goto done;
        for (int y = 0; y < rect.h; ++y)
            for (int x = 0; x < rect.w; ++x)
                if (frame[(rect.y + y) * 320 + rect.x + x] !=
                    icon_before[y * rect.w + x]) ++changed;
        if (!changed) goto done;
        if (!empty_chest_slot_matches(launch.profile, loader, frame, &rect))
            goto done;
        stage = 6;
        if (!dm2_v1_runtime_click_item_slot(38, &click) ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            !dm2_v1_runtime_get_open_chest(&owner, slots) ||
            slots[0] != kid) goto done;
        if (!dm2_v1_boot_runtime_render_frame(launch.profile, frame, 320,
                320, 200, NULL, NULL, &render) || !render.v1_succeeded)
            goto done;
        for (int y = 0; y < rect.h; ++y)
            if (memcmp(icon_before + y * rect.w,
                       frame + (rect.y + y) * 320 + rect.x,
                       (size_t)rect.w) != 0) goto done;
        if (dm2_v1_runtime_click_item_slot(46, &click) ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            !dm2_v1_runtime_get_open_chest(&owner, slots) ||
            slots[0] != kid) goto done;
        stage = 7;
    }
    if (!dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        owner != box || slots[0] != kid) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != 0xffffu) goto done;
    if (!dm2_v1_runtime_close_open_chest() ||
        dm2_v1_runtime_close_open_chest() ||
        dm2_v1_runtime_get_open_chest(&owner, slots) ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        owner != box || slots[0] != kid ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu) goto done;
    stage = 8;
    if (!dm2_v1_runtime_open_active_hand_chest() ||
        dm2_v1_runtime_set_champion_inventory_object(3, 0, moneybox) != 0 ||
        !dm2_v1_runtime_activate_action_hand(3, 0) ||
        dm2_v1_runtime_get_open_chest(&owner, slots) ||
        !dm2_v1_boot_runtime_render_frame(launch.profile, frame, 320,
            320, 200, NULL, NULL, &render) || !render.v1_succeeded ||
        dm2_v1_runtime_get_open_chest(&owner, slots) ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != box || slots[0] != kid ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        owner != box || slots[0] != kid) goto done;
    /* Saving puts what an open chest holds back into it first; it was
     * missing from the saved game. */
    stage = 9;
    if (dm2_v1_runtime_sksave_ready()) {
        uint8_t *saved = NULL;
        size_t saved_size = 0u;
        const int written =
            dm2_v1_runtime_encode_sksave("CHEST", &saved, &saved_size);
        free(saved);
        if (!written || saved_size == 0u ||
            dm2_v1_runtime_get_open_chest(&owner, slots) ||
            !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
            owner != box || slots[0] != kid) goto done;
        puts("saved with the chest open");
    }
    if (dm2_v1_runtime_set_champion_inventory_object(3, 1, moneybox) != 0 ||
        dm2_v1_runtime_get_active_hand_chest(&owner, slots)) goto done;
    ok = 1;
done:
    dm2_v1_asset_free_pixels(pixels);
    if (!ok) fprintf(stderr, "action chest stage=%d render=%d checked=%d\n", stage, render.v1_succeeded, checked);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!ok || !overfull_in_memory(archive, save)) {
        fputs("FAIL: active action-hand chest owner or overfull tail\n", stderr);
        return 1;
    }
    puts("PASS: original DOS action-hand chest owner and cursor independence");
    return 0;
}
