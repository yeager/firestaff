#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_inventory_glyph_oracle.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_test_shop_goods.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The champion sheet's rectangles are inside the viewport, which starts this
 * far down the screen. */
#define VIEWPORT_Y 40

static int floor_chain_contains(const DM2_V1_DungeonData *dungeon,
                                uint16_t object)
{
    int link = dm2_v1_dungeon_get_first_thing(dungeon, 24, 2, 1);
    for (int count = 0; count < 256 && link >= 0 && link != 0xfffe; ++count) {
        if (((uint16_t)link & 0x3fffu) == (object & 0x3fffu)) return 1;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return 0;
}

int main(void)
{
    const char *retail = getenv("FIRESTAFF_DM2_MAC_EN_ZIP");
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_ViewportM11FrameReceipt receipt;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *live_dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    DM2_V1_SessionState snapshot;
    DM2_V1_BootExpandedRectReceipt mouth_rect;
    unsigned char pixels[320u * 200u];
    uint8_t cls1 = 0xffu, cls2 = 0xffu;
    uint16_t selected = 0u;
    uint32_t hand_slot_before = 0u;
    int click_x = -1, click_y = -1;
    int stage = 0, started = 0;

    if (!retail || !retail[0]) return 77;
    memset(&spec, 0, sizeof(spec));
    spec.title = "Dungeon Master II Macintosh";
    spec.gameId = "dm2";
    spec.dataDir = retail;
    spec.sourceId = "mac-en-retail";
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    spec.launcherOptionsBound = 1;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto fail;
    started = 1;
    M11_GameView_SetBootProbeMode(&view, 1);
    stage = 1;
    for (int draw = 0; draw < 3000 && view.dm2MacMovieActive; ++draw)
        M11_GameView_Draw(&view, pixels, 320, 200);
    if (view.dm2MacMovieActive ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) !=
            M11_GAME_INPUT_REDRAW ||
        M11_GameView_HandlePointerButton(
            &view, 100, 60, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || !view.dm2State.level_loaded)
        goto fail;
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    dungeon = profile ? (DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    stage = 2;
    if (!dungeon || !dungeon->record_graph_complete ||
        dm2_v1_dungeon_get_square_type(dungeon, 41, 6, 21) != 7 ||
        dm2_v1_dungeon_get_square_type(dungeon, 41, 6, 22) != 5 ||
        dm2_v1_dungeon_get_first_thing(dungeon, 41, 6, 22) != 0x0488)
        goto fail;

    /* Retail Mac shares the map-41 party DB1 entrance and map-24 item pile.
     * Move through the live teleporter instead of selecting map 24 directly. */
    dm2_v1_runtime_set_position(41, 6, 21, 2);
    if (dm2_v1_runtime_move(2) != 0 ||
        ((DM2_V1_GameState *)profile->dm2_state)->current_level != 24 ||
        dm2_v1_runtime_get_party_x() != 7 ||
        dm2_v1_runtime_get_party_y() != 1 ||
        dm2_v1_runtime_turn(1) != 0 ||
        dm2_v1_runtime_get_party_dir() != 3) goto fail;
    for (int target_x = 6; target_x >= 4; --target_x) {
        int moved = 0;
        for (int retry = 0; retry < 32; ++retry) {
            if (dm2_v1_runtime_move(3) == 0) { moved = 1; break; }
            dm2_v1_runtime_tick();
        }
        stage = 3;
        if (!moved || dm2_v1_runtime_get_party_x() != target_x ||
            dm2_v1_runtime_get_party_y() != 1) goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
        memset(&receipt, 0, sizeof(receipt));
        memset(&ownership, 0, sizeof(ownership));
        (void)dm2_v1_runtime_last_m11_frame_receipt(&receipt);
        (void)dm2_v1_runtime_last_frame_ownership(&ownership);
        stage = 4;
        if (!view.dm2LastRuntimeFrameAccepted || !receipt.valid ||
            !ownership.valid || ownership.blocked_material_draws != 0)
            goto fail;
        /* The counter hides the goods behind it (c_gui_vp.cpp:2905). */
        if (receipt.item_material_plan_command_count != 0 ||
            dm2_v1_runtime_last_item_material_trace_count() != 0) goto fail;
    }
    /* The shop table (creature type 59) fills (3,1) and blocks the way, so
     * the party is placed on the pile behind it, facing east. */
    stage = 5;
    if (dm2_v1_runtime_move(3) == 0 || dm2_v1_runtime_get_party_x() != 4 ||
        dm2_test_show_shop_goods(dungeon, 24, 2, 1) != 1) goto fail;
    dm2_v1_runtime_set_position(24, 2, 1, 1);
    M11_GameView_Draw(&view, pixels, 320, 200);
    memset(&receipt, 0, sizeof(receipt));
    memset(&ownership, 0, sizeof(ownership));
    stage = 6;
    if (!view.dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&receipt) || !receipt.valid ||
        !dm2_v1_runtime_last_frame_ownership(&ownership) || !ownership.valid ||
        ownership.blocked_material_draws != 0 ||
        !receipt.item_material_plan_required ||
        !receipt.item_material_plan_consumed ||
        receipt.item_material_plan_command_count != 36 ||
        dm2_v1_runtime_last_item_material_trace_count() != 36 ||
        ownership.item_gdat_blits != 36) goto fail;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader || !floor_chain_contains(dungeon, 0x601eu) ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            0x601eu, pools, &cls1, &cls1_receipt) || !cls1_receipt.valid ||
        !dm2_v1_skproject_query_cls2_from_record(
            0x601eu, pools, &cls2, &cls2_receipt) || !cls2_receipt.valid ||
        cls1 != 19u || cls2 != 14u) goto fail;
    {
        const uint8_t *record = dm2_v1_record_pool_address(pools, (int16_t)0x601eu);
        /* The loader holds the Macintosh records little-endian. */
        if (!record || pools->source_words_big_endian ||
            record[2] != 0x0fu || record[3] != 0x8eu) goto fail;
    }
    /* 0x601e is the potion the other editions' tests take. The Mac potion
     * 0xa01d lies under the rest of its pile and cannot be clicked from any
     * square next to it. */
    stage = 7;
    for (int y = 40; y < 176 && click_x < 0; ++y)
        for (int x = 0; x < 224; ++x) {
            DM2_V1_RuntimeViewportClickReceipt hit;
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                ((uint16_t)hit.object_id & 0x3fffu) == 0x201eu) {
                click_x = x;
                click_y = y;
                selected = (uint16_t)hit.object_id;
                break;
            }
        }
    if (click_x < 0 || selected != 0x601eu ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != (selected & 0x3fffu) ||
        floor_chain_contains(dungeon, selected) ||
        dm2_v1_runtime_route_viewport_click(click_x, click_y,
            &(DM2_V1_RuntimeViewportClickReceipt){0})) goto fail;
    stage = 8;
    hand_slot_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        hero_before.cur_hp <= 0 ||
        hero_before.cur_hp != hero_before.max_hp ||
        !dm2_v1_runtime_activate_action_hand(0, 0))
        goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, click_x, click_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (dm2_v1_runtime_get_active_champion_index() != 0 ||
        dm2_v1_runtime_get_active_hand() != 0) goto fail;
    stage = 9;
    if (M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_CHAMPION_1_INVENTORY) != M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0 ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 0x221u,
            &mouth_rect) || !mouth_rect.valid ||
        mouth_rect.rect.w <= 0 || mouth_rect.rect.h <= 0) goto fail;
    M11_GameView_Draw(&view, pixels, 320, 200);
    /* Macintosh C8 glyphs use direct indices, not a local palette. */
    if (!inventory_glyph_matches(loader, pixels + VIEWPORT_Y * 320u, 0x25,
            0x221u, 8u) ||
        !inventory_glyph_matches(loader, pixels + VIEWPORT_Y * 320u, 0x20,
            0x222u, 8u)) goto fail;
    {
        DM2_V1_BootExpandedRectReceipt slot_rect;
        DM2_V1_InterfaceRect slot_blit;
        uint32_t brought;
        int slot_x = 0, slot_y = 0;
        DM2_V1_RuntimeInventoryIconSource icon;
        DM2_V1_QueryGdatSummaryImageReceipt image;
        memset(&slot_rect, 0, sizeof(slot_rect));
        int rect_ok = dm2_v1_boot_query_expanded_rect_receipt(profile, 0x1ffu,
                &slot_rect);
        memset(&slot_blit, 0, sizeof(slot_blit));
        if (rect_ok && slot_rect.valid &&
            dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x1ffu,
                slot_rect.rect.w, slot_rect.rect.h, &slot_blit)) {
            slot_x = slot_blit.x + slot_blit.w / 2;
            slot_y = VIEWPORT_Y + slot_blit.y + slot_blit.h / 2;
        }
        /* The legs slot holds what the champion brought and refuses a
         * flask. */
        if (slot_x <= 0 ||
            M11_GameView_HandlePointerButton(&view, slot_x, slot_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
            dm2_v1_runtime_get_champion_inventory_object(0, 4) != 0x180du ||
            dm2_v1_runtime_get_leader_hand_object() !=
                (selected & 0x3fffu)) goto fail;
        /* The ready hand takes it. The first champion brings his own things
         * (startend.cpp:1138-1167); a click on a filled slot swaps them. */
        rect_ok = dm2_v1_boot_query_expanded_rect_receipt(profile, 0x1fbu,
            &slot_rect);
        if (!rect_ok || !slot_rect.valid ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x1fbu,
                slot_rect.rect.w, slot_rect.rect.h, &slot_blit)) goto fail;
        slot_x = slot_blit.x + slot_blit.w / 2;
        slot_y = VIEWPORT_Y + slot_blit.y + slot_blit.h / 2;
        brought = dm2_v1_runtime_get_champion_inventory_object(0, 0);
        int click = brought == 0x1416u ?
            M11_GameView_HandlePointerButton(&view, slot_x, slot_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) : M11_GAME_INPUT_IGNORED;
        if (!rect_ok || !slot_rect.valid ||
            click != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
                (selected & 0x3fffu) ||
            dm2_v1_runtime_get_leader_hand_object() != brought ||
            !dm2_v1_runtime_get_inventory_icon_source(0, 0, &icon) ||
            !dm2_v1_query_gdat_summary_image_receipt(loader,
                icon.category, icon.item_type, icon.image_field, &image)) goto fail;
        {
            DM2_V1_SessionState in_slot;
            if (!dm2_v1_runtime_get_session_snapshot(&in_slot) ||
                ((const DM2_ChampionRecord *)in_slot.champion_data[0])
                    ->inventory[0] != (selected & 0x3fffu)) goto fail;
        }
        /* The retail map-24 record lies on the floor with corner bit 14,
         * which the pickup drops. Verify its live inventory picture against
         * the original Mac GDAT, not merely the record transfer.
         * DRAW_ITEM_ICON uses the slot RAW4 rect. */
        {
            DM2_V1_InterfaceRect destination;
            DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
            uint8_t *icon_pixels;
            int width = 0, height = 0;
            int16_t source_x = 0, source_y = 0;
            int checked = 0;
            memset(&destination, 0, sizeof(destination));
            icon_pixels = dm2_v1_asset_load_image_field(loader,
                icon.category, icon.item_type, icon.image_field,
                &width, &height, &format);
            if (!icon_pixels || image.colors != 16u ||
                image.metadata.bits_per_pixel != 4u ||
                (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4) ||
                !dm2_v1_boot_query_blit_rect_details(profile, 0x1fbu,
                    width, height, &destination, &source_x, &source_y) ||
                source_x < 0 || source_y < 0 || destination.x < 0 ||
                destination.y < 0 || destination.w <= 0 || destination.h <= 0 ||
                source_x + destination.w > width ||
                source_y + destination.h > height ||
                destination.x + destination.w > 320 ||
                destination.y + destination.h > 200 - VIEWPORT_Y) {
                dm2_v1_asset_free_pixels(icon_pixels);
                goto fail;
            }
            M11_GameView_Draw(&view, pixels, 320, 200);
            for (int y = 0; y < destination.h; ++y)
                for (int x = 0; x < destination.w; ++x) {
                    uint8_t index = icon_pixels[(size_t)(source_y + y) *
                        (size_t)width + (size_t)(source_x + x)];
                    if (index == 0x0cu) continue;
                    if (index >= 16u ||
                        pixels[(size_t)(VIEWPORT_Y + destination.y + y) * 320u +
                            (size_t)(destination.x + x)] !=
                                image.palette16[index]) {
                        fprintf(stderr, "Mac icon mismatch x=%d y=%d index=%u actual=%u expected=%u\n",
                            x, y, index,
                            pixels[(size_t)(VIEWPORT_Y + destination.y + y) *
                                320u + (size_t)(destination.x + x)],
                            index < 16u ? image.palette16[index] : 0u);
                        dm2_v1_asset_free_pixels(icon_pixels);
                        goto fail;
                    }
                    ++checked;
                }
            dm2_v1_asset_free_pixels(icon_pixels);
            if (checked < 20) {
                fprintf(stderr, "Mac icon checked only %d pixels\n", checked);
                goto fail;
            }
        }
        M11_GameView_HandlePointerButtonRelease(&view, slot_x, slot_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (M11_GameView_HandlePointerButton(&view, slot_x, slot_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) goto fail;
        M11_GameView_HandlePointerButtonRelease(&view, slot_x, slot_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (dm2_v1_runtime_get_champion_inventory_object(0, 0) != brought ||
            dm2_v1_runtime_get_leader_hand_object() !=
                (selected & 0x3fffu)) goto fail;
        {
            DM2_V1_ItemFitForEquipReceipt fit;
            DM2_V1_ClickItemSlotReceipt source_click;
            const uint32_t pack =
                dm2_v1_runtime_get_champion_inventory_object(0, 13);
            memset(&source_click, 0, sizeof(source_click));
            if (!dm2_v1_is_item_fit_for_equip_receipt(loader, 19, 14,
                    13, 0, 0, &fit) || !fit.accepted || !fit.result ||
                pack != 0x28beu ||
                !dm2_v1_runtime_click_item_slot(21, &source_click) ||
                !source_click.handled || !source_click.item_swapped ||
                dm2_v1_runtime_get_champion_inventory_object(0, 13) !=
                    (selected & 0x3fffu) ||
                dm2_v1_runtime_get_leader_hand_object() != pack) goto fail;
            memset(&source_click, 0, sizeof(source_click));
            if (!dm2_v1_runtime_click_item_slot(21, &source_click) ||
                !source_click.handled || !source_click.item_swapped ||
                dm2_v1_runtime_get_champion_inventory_object(0, 13) != pack ||
                dm2_v1_runtime_get_leader_hand_object() !=
                    (selected & 0x3fffu)) goto fail;
        }
    }
    {
        DM2_V1_InterfaceRect mouth_blit;
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x221u,
                mouth_rect.rect.w, mouth_rect.rect.h, &mouth_blit) ||
            M11_GameView_HandlePointerButton(&view,
                mouth_blit.x + mouth_blit.w / 2,
                VIEWPORT_Y + mouth_blit.y + mouth_blit.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
            goto fail;
    }
    stage = 10;
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        hero_after.cur_hp != hero_before.max_hp ||
        /* The command panel went away with what its hand held
         * (SKULLWIN/c_hero.cpp:2513-2526). */
        dm2_v1_runtime_get_active_champion_index() != -1 ||
        dm2_v1_runtime_get_active_hand() != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
            hand_slot_before ||
        floor_chain_contains(dungeon, selected) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot)) goto fail;
    {
        uint16_t flask = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
        uint8_t flask_cls1 = 0xffu, flask_cls2 = 0xffu;
        const uint8_t *pool_record, *raw_record;
        /* Drinking turns the same DB8 record into the empty flask. */
        if (flask != (selected & 0x3fffu) ||
            snapshot.original_leader_hand_object != flask ||
            !dm2_v1_skproject_query_cls1_from_record_ex(flask, pools,
                &flask_cls1, &cls1_receipt) || !cls1_receipt.valid ||
            !dm2_v1_skproject_query_cls2_from_record(flask, pools,
                &flask_cls2, &cls2_receipt) || !cls2_receipt.valid ||
            flask_cls1 != 19u || flask_cls2 != 20u ||
            !(pool_record = dm2_v1_record_pool_address(pools,
                (int16_t)flask)) ||
            !(raw_record = dm2_v1_dungeon_get_thing_record(dungeon,
                flask, NULL, NULL, NULL)) ||
            memcmp(pool_record, raw_record, 4u) != 0 ||
            pool_record[2] != 0x00u || pool_record[3] != 0x14u)
            goto fail;
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: original Mac map-24 kind-8 pickup and M11 mouth use yield HP clamp and empty flask");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: Mac map-24 item cache stage=%d\n", stage);
    return 1;
}
