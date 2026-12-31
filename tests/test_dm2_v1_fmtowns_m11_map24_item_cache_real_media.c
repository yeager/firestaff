#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_dungeon_input_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_test_shop_goods.h"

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
    const char *archive = getenv("FIRESTAFF_DM2_FMTOWNS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_ViewportM11FrameReceipt receipt;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    DM2_V1_RuntimeViewportClickReceipt click;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    DM2_V1_DungeonInputOwner input_owner;
    DM2_V1_DungeonInputReceipt hand_route;
    DM2_V1_FmtownsUiRouteReceipt mouth_route;
    DM2_V1_SessionState snapshot;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *live_dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    uint8_t cls1 = 0xffu, cls2 = 0xffu;
    uint32_t hand_slot_before = 0u;
    uint8_t pixels[320u * 200u];
    int click_x = -1, click_y = -1;
    int stage = 0, started = 0;

    if (!archive || !archive[0]) return 77;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto fail;
    started = 1;
    M11_GameView_SetBootProbeMode(&view, 1);
    stage = 1;
    for (unsigned tick = 0; tick < 10000u &&
         !view.dm2FmtownsTitleFinished && !view.dm2FmtownsTitleRejected;
         ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, pixels, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (!view.dm2FmtownsTitleFinished || view.dm2FmtownsTitleRejected ||
        !view.dm2State.startup_menu_active ||
        !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        !menu.valid || menu.new_game.w <= 0 || menu.new_game.h <= 0)
        goto fail;
    stage = 2;
    /* New Game takes the first champion itself and enters the dungeon
     * (startend.cpp::DM2_GAME_LOAD). */
    if (M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        view.dm2State.startup_menu_active || !view.dm2State.level_loaded)
        goto fail;

    /* Original map-41 DB1 admits the party to the map-24 item corridor. */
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
    if (!dungeon || !floor_chain_contains(dungeon, 0x601eu) ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        click_x < 0 ||
        !dm2_v1_runtime_route_viewport_click(click_x, click_y, &click) ||
        !click.accepted || click.target_kind != 1u ||
        (uint16_t)click.object_id != 0x601eu)
        goto fail;
    stage = 9;
    if (M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        goto fail;
    stage = 10;
    if (
        dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
        floor_chain_contains(dungeon, 0x601eu) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0x201eu)
        goto fail;
    stage = 11;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || pools->source_words_big_endian ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            0x601eu, pools, &cls1, &cls1_receipt) || !cls1_receipt.valid ||
        !dm2_v1_skproject_query_cls2_from_record(
            0x601eu, pools, &cls2, &cls2_receipt) || !cls2_receipt.valid ||
        cls1 != 19u || cls2 != 14u) goto fail;
    {
        const uint8_t *record = dm2_v1_record_pool_address(pools, 0x601e);
        if (!record || record[2] != 0x0fu || record[3] != 0x8eu)
            goto fail;
    }
    hand_slot_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        hero_before.cur_hp != hero_before.max_hp ||
        hero_before.party_position != 1 ||
        dm2_v1_runtime_get_party_dir() != 1 ||
        !dm2_v1_dungeon_input_owner_init_fmtowns(&input_owner, profile))
        goto fail;
    memset(&hand_route, 0, sizeof(hand_route));
    if (!dm2_v1_dungeon_input_owner_route(&input_owner, 234, 45,
            DM1_V1_MOUSE_MASK_LEFT_PC34, NULL, NULL, &hand_route) ||
        !hand_route.accepted || hand_route.event_index != 116u ||
        M11_GameView_HandlePointerButton(&view, 234, 45,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_active_champion_index() != 0 ||
        dm2_v1_runtime_get_active_hand() != 0) goto fail;
    stage = 12;
    if (M11_GameView_HandleInput(&view,
            M12_MENU_INPUT_INVENTORY_TOGGLE) != M11_GAME_INPUT_REDRAW ||
        !view.inventoryPanelActive)
        goto fail;
    stage = 14;
    memset(&mouth_route, 0, sizeof(mouth_route));
    if (!dm2_v1_dungeon_input_owner_fmtowns_route_context(
            &input_owner, DM2_V1_FMTOWNS_UI_INVENTORY, 120, 40,
            DM1_V1_MOUSE_MASK_LEFT_PC34, &mouth_route) ||
        !mouth_route.accepted || mouth_route.candidate.event_index != 70u ||
        mouth_route.candidate.rect_id != 0x8221u ||
        mouth_route.native_rect.rect.x != 112 ||
        mouth_route.native_rect.rect.y != 32 ||
        mouth_route.native_rect.rect.w != 16 ||
        mouth_route.native_rect.rect.h != 16)
        goto fail;
    /* M11 draws FM Towns with the PC inventory sheet, so click the point
     * that the PC view routes to the mouth. */
    click_x = click_y = -1;
    stage = 15;
    {
        DM2_V1_DungeonInputOwner pc_owner;
        if (!dm2_v1_dungeon_input_owner_init(&pc_owner,
                profile->graphics_md5)) goto fail;
        for (int y = 0; y < 200 && click_x < 0; ++y)
            for (int x = 0; x < 224; ++x) {
                DM2_V1_DungeonInputReceipt route;
                if (dm2_v1_dungeon_input_owner_route_pc_view(
                        &pc_owner,
                        DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                        (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                        NULL, NULL, &route) && route.accepted &&
                    route.event_index == 70u) {
                    click_x = x;
                    click_y = y;
                    break;
                }
            }
    }
    if (click_x < 0 ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        goto fail;
    stage = 16;
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        /* A potion stops at full health (c_hero.cpp:3319-3331). */
        hero_after.cur_hp != hero_before.max_hp ||
        dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
            hand_slot_before ||
        floor_chain_contains(dungeon, 0x601eu) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot)) goto fail;
    {
        uint16_t flask = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
        uint8_t flask_cls1 = 0xffu, flask_cls2 = 0xffu;
        const uint8_t *pool_record, *raw_record;
        if (flask == 0xffffu ||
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
    puts("PASS: original FM Towns map-24 DB8 pickup and M11 mouth keep full HP and yield empty flask");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: FM Towns map-24 item cache stage=%d\n", stage);
    return 1;
}
