#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_test_shop_goods.h"
#include "asset_status_m12.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dm2_inventory_glyph_oracle.h"

/* The champion sheet's rectangles are inside the viewport, which starts this
 * far down the screen. */
#define VIEWPORT_Y 40

static int floor_chain_contains(const DM2_V1_DungeonData *dungeon,
                                int x, int y, uint16_t object)
{
    int link = dm2_v1_dungeon_get_first_thing(dungeon, 24, x, y);
    for (int count = 0; count < 256 && link >= 0 && link != 0xfffe; ++count) {
        if (((uint16_t)link & 0x3fffu) == (object & 0x3fffu)) return 1;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return 0;
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_DM2_AMIGA_ROOT");
    M12_AssetStatus assets;
    char selected[M12_ASSET_DATA_DIR_CAPACITY];
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    const DM2_V1_DungeonData *live_dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_ViewportM11FrameReceipt receipt;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    DM2_V1_RuntimeViewportClickReceipt click;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    DM2_V1_BootExpandedRectReceipt mouth_rect;
    DM2_V1_InterfaceRect mouth_blit;
    DM2_V1_SessionState snapshot;
    uint8_t pixels[320u * 200u];
    int click_x = -1, click_y = -1;
    int stage = 0, started = 0;

    if (!root || !root[0]) return 77;
    if (dm2_v1_runtime_get_source_leader_champion_index() != -1)
        goto fail;
    memset(&assets, 0, sizeof(assets));
    memset(selected, 0, sizeof(selected));
    M12_AssetStatus_ScanGame(&assets, root, "dm2");
    if (!M12_AssetStatus_ResolveRuntimeDataDirForVersion(
            &assets, "dm2", "amiga-en", selected, sizeof(selected)))
        goto fail;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = selected;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile)
        goto fail;
    started = 1;
    stage = 1;
    for (int tick = 0; tick < 10000 && view.dm2FmtownsSwooshActive;
         ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
    for (int tick = 0; tick < 20000 && !view.dm2FmtownsTitleFinished;
         ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, pixels, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    {
        static const int expected[4][4] = {
            {24, 115, 88, 21}, {112, 115, 88, 21},
            {112, 89, 72, 26}, {40, 89, 72, 26}
        };
        for (unsigned i = 0; i < 4u; ++i) {
            DM2_V1_BootExpandedRectReceipt zone;
            if (!dm2_v1_boot_query_expanded_rect_receipt(profile,
                    (uint16_t)(0x2f8u + i), &zone) || !zone.valid ||
                zone.rect.x != expected[i][0] ||
                zone.rect.y != expected[i][1] ||
                zone.rect.w != expected[i][2] ||
                zone.rect.h != expected[i][3])
                goto fail;
        }
    }
    if (!view.dm2FmtownsTitleFinished ||
        !view.dm2State.startup_menu_active ||
        !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        !menu.valid || menu.new_game.w <= 0 || menu.new_game.h <= 0)
        goto fail;
    stage = 2;
    if (M11_GameView_HandlePointer(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2, 1) !=
            M11_GAME_INPUT_REDRAW ||
        view.dm2State.startup_menu_active || !view.dm2State.level_loaded)
        goto fail;

    dm2_v1_runtime_set_position(41, 6, 21, 2);
    stage = 3;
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
        stage = 4;
        if (!moved || dm2_v1_runtime_get_party_x() != target_x ||
            dm2_v1_runtime_get_party_y() != 1) goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
        memset(&receipt, 0, sizeof(receipt));
        memset(&ownership, 0, sizeof(ownership));
        (void)dm2_v1_runtime_last_m11_frame_receipt(&receipt);
        (void)dm2_v1_runtime_last_frame_ownership(&ownership);
        stage = 5;
        if (!view.dm2LastRuntimeFrameAccepted || !receipt.valid ||
            !ownership.valid || ownership.blocked_material_draws != 0)
            goto fail;
        /* The counter hides the goods behind it (c_gui_vp.cpp:2905). */
        if (receipt.item_material_plan_command_count != 0 ||
            dm2_v1_runtime_last_item_material_trace_count() != 0) goto fail;
    }
    /* The shop table (creature type 59) fills (3,1) and blocks the way, so
     * the party is placed on the pile behind it, facing east. */
    stage = 6;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    if (dm2_v1_runtime_move(3) == 0 || dm2_v1_runtime_get_party_x() != 4 ||
        !dungeon || dm2_test_show_shop_goods(dungeon, 24, 2, 1) != 1)
        goto fail;
    dm2_v1_runtime_set_position(24, 2, 1, 1);
    M11_GameView_Draw(&view, pixels, 320, 200);
    memset(&receipt, 0, sizeof(receipt));
    stage = 7;
    if (!view.dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&receipt) || !receipt.valid ||
        !receipt.item_material_plan_required ||
        !receipt.item_material_plan_consumed ||
        receipt.item_material_plan_command_count != 36 ||
        dm2_v1_runtime_last_item_material_trace_count() != 36)
        goto fail;
    for (int y = 0; y < 200 && click_x < 0; ++y)
        for (int x = 0; x < 320; ++x) {
            DM2_V1_RuntimeViewportClickReceipt hit;
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                (uint16_t)hit.object_id == 0x601eu) {
                click_x = x;
                click_y = y;
                break;
            }
        }
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    memset(&click, 0, sizeof(click));
    stage = 8;
    if (!dungeon || !floor_chain_contains(dungeon, 2, 1, 0x601eu) ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        click_x < 0 ||
        !dm2_v1_runtime_route_viewport_click(click_x, click_y, &click) ||
        !click.accepted || click.target_kind != 1u ||
        (uint16_t)click.object_id != 0x601eu ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
        floor_chain_contains(dungeon, 2, 1, 0x601eu) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0x201eu)
        goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, click_x, click_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    {
        DM2_V1_InterfaceRect hand_rect;
        stage = 9;
        /* Source RECTZONE_074 is decimal RAW4 0x4a. The formation turns
         * with the party, so the only hero stays at relative position 0. */
        if (dm2_v1_runtime_get_active_champion_index() != -1 ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x4au,
                21, 21, &hand_rect) || hand_rect.w != 21 || hand_rect.h != 21 ||
            M11_GameView_HandlePointerButton(&view,
                hand_rect.x + hand_rect.w / 2,
                hand_rect.y + hand_rect.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_active_champion_index() != 0)
            goto fail;
    }
    stage = 10;
    if (M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_CHAMPION_1_INVENTORY) != M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0)
        goto fail;
    M11_GameView_Draw(&view, pixels, 320, 200);
    /* SKWINSPX draws CHARSHEET/0/37 and /32 after the status pass. The
     * sheet's RAW4 placements are inside the viewport, which starts at y=40. */
    if (!dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || !loader ||
        !inventory_glyph_matches(loader, pixels + 40u * 320u, 0x25,
            0x221u, 4u) ||
        !inventory_glyph_matches(loader, pixels + 40u * 320u, 0x20,
            0x222u, 4u)) goto fail;
    stage = 11;
    if (!view.dm2LastRuntimeFrameAccepted ||
        M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_CHAMPION_1_INVENTORY) != M11_GAME_INPUT_REDRAW ||
        view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != -1)
        goto fail;
    stage = 12;
    if (M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_CHAMPION_1_INVENTORY) != M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0 ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) !=
            M11_GAME_INPUT_REDRAW ||
        view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != -1)
        goto fail;
    stage = 13;
    /* The PC interface's inventory key opens and closes the sheet. */
    if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW ||
        view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != -1)
        goto fail;
    if (dm2_v1_runtime_get_source_leader_champion_index() != 0 ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_LEADER_INVENTORY) !=
            M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0 ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_LEADER_INVENTORY) !=
            M11_GAME_INPUT_REDRAW ||
        view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != -1)
        goto fail;
    stage = 14;
    memset(&mouth_rect, 0, sizeof(mouth_rect));
    memset(&mouth_blit, 0, sizeof(mouth_blit));
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        hero_before.cur_hp != hero_before.max_hp ||
        dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
        M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_CHAMPION_1_INVENTORY) != M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0 ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 0x221u,
            &mouth_rect) || !mouth_rect.valid ||
        mouth_rect.rect.x != 56 || mouth_rect.rect.y != 16 ||
        mouth_rect.rect.w != 16 || mouth_rect.rect.h != 16 ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x221u,
            mouth_rect.rect.w, mouth_rect.rect.h, &mouth_blit) ||
        mouth_blit.x != 56 || mouth_blit.y != 16 ||
        mouth_blit.w != 16 || mouth_blit.h != 16)
        goto fail;
    mouth_blit.y += VIEWPORT_Y;
    stage = 15;
    {
        DM2_V1_BootExpandedRectReceipt slot_rect;
        DM2_V1_BootExpandedRectReceipt backpack_rect;
        DM2_V1_InterfaceRect slot_blit, backpack_blit;
        uint8_t empty_slot_pixels[16u * 16u];
        int icon_differences = 0;
        memset(&slot_blit, 0, sizeof(slot_blit));
        memset(&backpack_blit, 0, sizeof(backpack_blit));
        memset(&backpack_rect, 0, sizeof(backpack_rect));
        memset(&slot_rect, 0, sizeof(slot_rect));
        if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 0x1fbu,
                &slot_rect) || !slot_rect.valid ||
            slot_rect.rect.x != 6 || slot_rect.rect.y != 56 ||
            slot_rect.rect.w != 16 || slot_rect.rect.h != 16 ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x1fbu,
                slot_rect.rect.w, slot_rect.rect.h, &slot_blit) ||
            slot_blit.x != 6 || slot_blit.y != 56 ||
            slot_blit.w != 16 || slot_blit.h != 16 ||
            /* The first champion brings his own things (startend.cpp:
             * 1138-1167); a click on a filled slot swaps them. */
            dm2_v1_runtime_get_champion_inventory_object(0, 0) != 0x1416u)
            goto fail;
        slot_blit.y += VIEWPORT_Y;
        M11_GameView_Draw(&view, pixels, 320, 200);
        if (!view.dm2LastRuntimeFrameAccepted) goto fail;
        for (int row = 0; row < 16; ++row)
            memcpy(empty_slot_pixels + (size_t)row * 16u,
                pixels + (size_t)(slot_blit.y + row) * 320u +
                    (size_t)slot_blit.x, 16u);
        if (
            M11_GameView_HandlePointerButton(&view,
                slot_blit.x + slot_blit.w / 2,
                slot_blit.y + slot_blit.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x1416u ||
            dm2_v1_runtime_get_champion_inventory_object(0, 0) != 0x201eu)
            goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
        if (!view.dm2LastRuntimeFrameAccepted) goto fail;
        for (int row = 0; row < 16; ++row)
            for (int column = 0; column < 16; ++column)
                icon_differences += pixels[
                    (size_t)(slot_blit.y + row) * 320u +
                    (size_t)(slot_blit.x + column)] !=
                    empty_slot_pixels[(size_t)row * 16u + (size_t)column];
        if (icon_differences == 0) goto fail;
        (void)M11_GameView_HandlePointerButtonRelease(&view,
            slot_blit.x + slot_blit.w / 2,
            slot_blit.y + slot_blit.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (M11_GameView_HandlePointerButton(&view,
                slot_blit.x + slot_blit.w / 2,
                slot_blit.y + slot_blit.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
            /* The first champion brings his own things (startend.cpp:
             * 1138-1167); a click on a filled slot swaps them. */
            dm2_v1_runtime_get_champion_inventory_object(0, 0) != 0x1416u)
            goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
        if (!view.dm2LastRuntimeFrameAccepted) goto fail;
        for (int row = 0; row < 16; ++row)
            if (memcmp(empty_slot_pixels + (size_t)row * 16u,
                    pixels + (size_t)(slot_blit.y + row) * 320u +
                        (size_t)slot_blit.x, 16u) != 0)
                goto fail;
        stage = 16;
        if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 0x208u,
                &backpack_rect) || !backpack_rect.valid ||
            backpack_rect.rect.x != 66 || backpack_rect.rect.y != 36 ||
            backpack_rect.rect.w != 16 || backpack_rect.rect.h != 16 ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x208u,
                backpack_rect.rect.w, backpack_rect.rect.h,
                &backpack_blit) ||
            backpack_blit.x != 66 || backpack_blit.y != 36 ||
            backpack_blit.w != 16 || backpack_blit.h != 16 ||
            dm2_v1_runtime_get_champion_inventory_object(0, 13) != 0x28beu)
            goto fail;
        backpack_blit.y += VIEWPORT_Y;
        if (M11_GameView_HandlePointerButton(&view,
                backpack_blit.x + backpack_blit.w / 2,
                backpack_blit.y + backpack_blit.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x28beu ||
            dm2_v1_runtime_get_champion_inventory_object(0, 13) != 0x201eu)
            goto fail;
        (void)M11_GameView_HandlePointerButtonRelease(&view,
            backpack_blit.x + backpack_blit.w / 2,
            backpack_blit.y + backpack_blit.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (M11_GameView_HandlePointerButton(&view,
                backpack_blit.x + backpack_blit.w / 2,
                backpack_blit.y + backpack_blit.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
            dm2_v1_runtime_get_champion_inventory_object(0, 13) != 0x28beu)
            goto fail;
        for (int slot = 14; slot <= 28; ++slot) {
            DM2_V1_BootExpandedRectReceipt rect;
            DM2_V1_InterfaceRect blit;
            int click_x, click_y;
            static const uint16_t brought[5] = {
                0x28bfu, 0x28c0u, 0x28c1u, 0x28c2u, 0x28d0u };
            const uint32_t before = slot <= 18 ? brought[slot - 14] : 0u;
            const uint32_t swapped = before ? before : 0xffffu;
            stage = 100 + slot;
            memset(&rect, 0, sizeof(rect));
            memset(&blit, 0, sizeof(blit));
            if (!dm2_v1_boot_query_expanded_rect_receipt(profile,
                    (uint16_t)(0x1fbu + slot), &rect) || !rect.valid ||
                rect.rect.x < 0 || rect.rect.y < 0 ||
                rect.rect.w != 16 || rect.rect.h != 16 ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(profile,
                    (uint16_t)(0x1fbu + slot), rect.rect.w,
                    rect.rect.h, &blit) ||
                blit.x < 0 || blit.y < 0 ||
                blit.w != 16 || blit.h != 16 ||
                blit.x + blit.w > 320 ||
                blit.y + blit.h > 200 - VIEWPORT_Y ||
                dm2_v1_runtime_get_champion_inventory_object(0, slot) != before)
                goto fail;
            click_x = blit.x + blit.w / 2;
            click_y = VIEWPORT_Y + blit.y + blit.h / 2;
            if (M11_GameView_HandlePointerButton(&view, click_x, click_y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                dm2_v1_runtime_get_leader_hand_object() != swapped ||
                dm2_v1_runtime_get_champion_inventory_object(0, slot) !=
                    0x201eu)
                goto fail;
            (void)M11_GameView_HandlePointerButtonRelease(&view,
                click_x, click_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
            if (M11_GameView_HandlePointerButton(&view, click_x, click_y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
                dm2_v1_runtime_get_champion_inventory_object(0, slot) != before)
                goto fail;
        }
    }
    stage = 18;
    if (M11_GameView_HandlePointerButton(&view,
            mouth_blit.x - 1,
            mouth_blit.y + mouth_blit.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
        !view.inventoryPanelActive ||
        /* A right click closes the sheet (event 0x0b, skuievnt.cpp:811). */
        M11_GameView_HandlePointerButton(&view,
            mouth_blit.x + mouth_blit.w / 2,
            mouth_blit.y + mouth_blit.h / 2,
            DM1_V1_MOUSE_MASK_RIGHT_PC34) != M11_GAME_INPUT_REDRAW ||
        view.inventoryPanelActive ||
        dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
        M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_CHAMPION_1_INVENTORY) != M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive)
        goto fail;
    if (M11_GameView_HandlePointerButton(&view,
            mouth_blit.x + mouth_blit.w / 2,
            mouth_blit.y + mouth_blit.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        hero_after.cur_hp != hero_before.max_hp ||
        /* The command panel went away with what its hand held
         * (SKULLWIN/c_hero.cpp:2513-2526). */
        dm2_v1_runtime_get_active_champion_index() != -1 ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot))
        goto fail;
    {
        uint16_t flask = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
        const uint8_t *raw_record = dm2_v1_dungeon_get_thing_record(
            dungeon, flask, NULL, NULL, NULL);
        const uint8_t *pool_record = NULL;
        stage = 19;
        /* Drinking turns the same DB8 record into the empty flask. */
        if (flask != 0x201eu ||
            snapshot.original_leader_hand_object != flask ||
            !dm2_v1_runtime_live_missile_selector_context(
                &live_dungeon, &pools, &loader) ||
            live_dungeon != dungeon || !pools || !loader ||
            !(pool_record = dm2_v1_record_pool_address(pools,
                (int16_t)flask)) || !raw_record ||
            memcmp(pool_record, raw_record, 4u) != 0 ||
            /* The loader holds the Amiga records little-endian. */
            raw_record[2] != 0x00u || raw_record[3] != 0x14u)
            goto fail;
    }
    stage = 20;
    {
        uint16_t flask = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
        int placed = -1;
        DM2_V1_BootExpandedRectReceipt viewport_rect;
        (void)M11_GameView_HandlePointerButtonRelease(&view,
            mouth_blit.x + mouth_blit.w / 2,
            mouth_blit.y + mouth_blit.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) !=
                M11_GAME_INPUT_REDRAW || view.inventoryPanelActive)
            goto fail;
        stage = 21;
        /* The pile is too crowded for a bare floor point; put the flask down
         * on the empty square before the shop table, facing west. */
        dm2_v1_runtime_set_position(24, 4, 1, 3);
        M11_GameView_Draw(&view, pixels, 320, 200);
        if (!view.dm2LastRuntimeFrameAccepted ||
            !dm2_v1_boot_query_expanded_rect_receipt(profile, 7u,
                &viewport_rect) || !viewport_rect.valid ||
            viewport_rect.rect.x != 0 || viewport_rect.rect.y != 40 ||
            viewport_rect.rect.w != 224 || viewport_rect.rect.h != 136 ||
            dm2_v1_runtime_get_party_x() != 4 ||
            dm2_v1_runtime_get_party_y() != 1 ||
            floor_chain_contains(dungeon, 4, 1, flask))
            goto fail;
        stage = 22;
        if (dm2_v1_runtime_route_viewport_click(64, 155, &click) ||
            dm2_v1_runtime_place_hand_on_floor(23, 155) ||
            dm2_v1_runtime_get_leader_hand_object() != flask ||
            floor_chain_contains(dungeon, 4, 1, flask)) goto fail;
        stage = 23;
        if (M11_GameView_HandlePointerButton(&view, 64, 155,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
            goto fail;
        stage = 24;
        if (dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            !floor_chain_contains(dungeon, 4, 1, flask)) goto fail;
        for (int link = dm2_v1_dungeon_get_first_thing(dungeon, 24, 4, 1),
                 count = 0;
             link >= 0 && link != 0xfffe && count++ < 256;
             link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link))
            if (((uint16_t)link & 0x3fffu) == (flask & 0x3fffu)) {
                placed = link;
                break;
            }
        if (placed < 0 ||
            ((unsigned)placed >> 14) !=
                (unsigned)(dm2_v1_runtime_get_party_dir() & 3)) goto fail;
        {
            const uint8_t *raw_record = dm2_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)placed, NULL, NULL, NULL);
            const uint8_t *pool_record = dm2_v1_record_pool_address(
                pools, (int16_t)placed);
            stage = 25;
            if (!raw_record || !pool_record ||
                memcmp(pool_record, raw_record, 4u) != 0) goto fail;
            stage = 26;
            if (!dm2_v1_runtime_get_session_snapshot(&snapshot) ||
                snapshot.original_leader_hand_object != 0xffffu) goto fail;
        }
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: original Amiga map-24 pickup, inventory, mouth and floor placement");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: Amiga map-24 item cache stage=%d\n", stage);
    return 1;
}
