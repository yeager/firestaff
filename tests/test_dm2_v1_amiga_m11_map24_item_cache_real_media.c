#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_startup_menu.h"
#include "asset_status_m12.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    DM2_V1_SessionState snapshot;
    uint8_t pixels[320u * 200u];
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
    for (int target_x = 6; target_x >= 5; --target_x) {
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
        if (target_x == 6 && (receipt.item_material_plan_required ||
            dm2_v1_runtime_last_item_material_trace_count() != 0)) goto fail;
    }
    stage = 6;
    if (!receipt.item_material_plan_required ||
        !receipt.item_material_plan_consumed ||
        receipt.item_material_plan_command_count != 86 ||
        dm2_v1_runtime_last_item_material_trace_count() != 86)
        goto fail;
    for (int target_x = 4; target_x >= 3; --target_x) {
        int moved = 0;
        for (int retry = 0; retry < 32; ++retry) {
            if (dm2_v1_runtime_move(3) == 0) { moved = 1; break; }
            dm2_v1_runtime_tick();
        }
        stage = 7;
        if (!moved || dm2_v1_runtime_get_party_x() != target_x ||
            dm2_v1_runtime_get_party_y() != 1) goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
        if (!view.dm2LastRuntimeFrameAccepted) goto fail;
    }
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    memset(&click, 0, sizeof(click));
    stage = 8;
    if (!dungeon || !floor_chain_contains(dungeon, 0x601eu) ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_route_viewport_click(115, 125, &click) ||
        !click.accepted || click.target_kind != 1u ||
        (uint16_t)click.object_id != 0x601eu ||
        M11_GameView_HandlePointerButton(&view, 115, 125,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x601eu ||
        floor_chain_contains(dungeon, 0x601eu) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0x601eu)
        goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, 115, 125,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    {
        DM2_V1_InterfaceRect hand_rect;
        stage = 9;
        /* Source RECTZONE_075 is decimal RAW4 0x4b. The only retail hero
         * occupies position 0, hence relative position 1 at party dir 3. */
        if (dm2_v1_runtime_get_active_champion_index() != -1 ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x4bu,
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
    if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_IGNORED ||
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
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        hero_before.cur_hp != hero_before.max_hp ||
        dm2_v1_runtime_get_leader_hand_object() != 0x601eu ||
        M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_CHAMPION_1_INVENTORY) != M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive ||
        dm2_v1_runtime_get_inventory_eye_champion_index() != 0 ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 0x221u,
            &mouth_rect) || !mouth_rect.valid ||
        mouth_rect.rect.x != 112 || mouth_rect.rect.y != 32 ||
        mouth_rect.rect.w != 16 || mouth_rect.rect.h != 16)
        goto fail;
    stage = 15;
    {
        DM2_V1_BootExpandedRectReceipt slot_rect;
        DM2_V1_BootExpandedRectReceipt backpack_rect;
        memset(&backpack_rect, 0, sizeof(backpack_rect));
        memset(&slot_rect, 0, sizeof(slot_rect));
        if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 0x1fbu,
                &slot_rect) || !slot_rect.valid ||
            slot_rect.rect.x != 12 || slot_rect.rect.y != 112 ||
            slot_rect.rect.w != 16 || slot_rect.rect.h != 16 ||
            dm2_v1_runtime_get_champion_inventory_object(0, 0) != 0u ||
            M11_GameView_HandlePointerButton(&view,
                slot_rect.rect.x + slot_rect.rect.w / 2,
                slot_rect.rect.y + slot_rect.rect.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            dm2_v1_runtime_get_champion_inventory_object(0, 0) != 0x601eu)
            goto fail;
        (void)M11_GameView_HandlePointerButtonRelease(&view,
            slot_rect.rect.x + slot_rect.rect.w / 2,
            slot_rect.rect.y + slot_rect.rect.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (M11_GameView_HandlePointerButton(&view,
                slot_rect.rect.x + slot_rect.rect.w / 2,
                slot_rect.rect.y + slot_rect.rect.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x601eu ||
            dm2_v1_runtime_get_champion_inventory_object(0, 0) != 0u)
            goto fail;
        stage = 16;
        if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 0x208u,
                &backpack_rect) || !backpack_rect.valid ||
            backpack_rect.rect.x != 132 || backpack_rect.rect.y != 72 ||
            backpack_rect.rect.w != 16 || backpack_rect.rect.h != 16 ||
            dm2_v1_runtime_get_champion_inventory_object(0, 13) != 0u ||
            M11_GameView_HandlePointerButton(&view,
                backpack_rect.rect.x + backpack_rect.rect.w / 2,
                backpack_rect.rect.y + backpack_rect.rect.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            dm2_v1_runtime_get_champion_inventory_object(0, 13) != 0x601eu)
            goto fail;
        (void)M11_GameView_HandlePointerButtonRelease(&view,
            backpack_rect.rect.x + backpack_rect.rect.w / 2,
            backpack_rect.rect.y + backpack_rect.rect.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (M11_GameView_HandlePointerButton(&view,
                backpack_rect.rect.x + backpack_rect.rect.w / 2,
                backpack_rect.rect.y + backpack_rect.rect.h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0x601eu ||
            dm2_v1_runtime_get_champion_inventory_object(0, 13) != 0u)
            goto fail;
    }
    stage = 17;
    if (M11_GameView_HandlePointerButton(&view,
            mouth_rect.rect.x - 1,
            mouth_rect.rect.y + mouth_rect.rect.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
        M11_GameView_HandlePointerButton(&view,
            mouth_rect.rect.x + mouth_rect.rect.w / 2,
            mouth_rect.rect.y + mouth_rect.rect.h / 2,
            DM1_V1_MOUSE_MASK_RIGHT_PC34) != M11_GAME_INPUT_IGNORED ||
        dm2_v1_runtime_get_leader_hand_object() != 0x601eu)
        goto fail;
    if (M11_GameView_HandlePointerButton(&view,
            mouth_rect.rect.x + mouth_rect.rect.w / 2,
            mouth_rect.rect.y + mouth_rect.rect.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        hero_after.cur_hp != hero_before.max_hp ||
        dm2_v1_runtime_get_active_champion_index() != 0 ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot))
        goto fail;
    {
        uint16_t flask = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
        const uint8_t *raw_record = dm2_v1_dungeon_get_thing_record(
            dungeon, flask, NULL, NULL, NULL);
        const uint8_t *pool_record = NULL;
        stage = 18;
        if (flask == 0xffffu || flask == 0x601eu ||
            snapshot.original_leader_hand_object != flask ||
            !dm2_v1_runtime_live_missile_selector_context(
                &live_dungeon, &pools, &loader) ||
            live_dungeon != dungeon || !pools || !loader ||
            !(pool_record = dm2_v1_record_pool_address(pools,
                (int16_t)flask)) || !raw_record ||
            memcmp(pool_record, raw_record, 4u) != 0 ||
            raw_record[2] != 0x14u || raw_record[3] != 0x00u)
            goto fail;
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: original Amiga map-24 pickup, action hand and potion mouth");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: Amiga map-24 item cache stage=%d\n", stage);
    return 1;
}
