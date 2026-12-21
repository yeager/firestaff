#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_inventory_glyph_oracle.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_skproject_core.h"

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
    for (int target_x = 6; target_x >= 5; --target_x) {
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
    }
    stage = 5;
    if (!receipt.item_material_plan_required ||
        !receipt.item_material_plan_consumed ||
        receipt.item_material_plan_command_count != 85 ||
        dm2_v1_runtime_last_item_material_trace_count() != 85 ||
        ownership.item_gdat_blits != 85) goto fail;
    for (int target_x = 4; target_x >= 3; --target_x) {
        int moved = 0;
        for (int retry = 0; retry < 32; ++retry) {
            if (dm2_v1_runtime_move(3) == 0) { moved = 1; break; }
            dm2_v1_runtime_tick();
        }
        stage = 6;
        if (!moved || dm2_v1_runtime_get_party_x() != target_x ||
            dm2_v1_runtime_get_party_y() != 1) goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
    }
    if (!dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader || !floor_chain_contains(dungeon, 0xa01du) ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            0xa01du, pools, &cls1, &cls1_receipt) || !cls1_receipt.valid ||
        !dm2_v1_skproject_query_cls2_from_record(
            0xa01du, pools, &cls2, &cls2_receipt) || !cls2_receipt.valid ||
        cls1 != 19u || cls2 != 14u) goto fail;
    {
        const uint8_t *record = dm2_v1_record_pool_address(pools, (int16_t)0xa01du);
        if (!record || !pools->source_words_big_endian ||
            record[2] != 0x8eu || record[3] != 0x0fu) goto fail;
    }
    stage = 7;
    for (int y = 40; y < 176 && click_x < 0; ++y)
        for (int x = 0; x < 224; ++x) {
            DM2_V1_RuntimeViewportClickReceipt hit;
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                ((uint16_t)hit.object_id & 0x3fffu) == 0x201du) {
                click_x = x;
                click_y = y;
                selected = (uint16_t)hit.object_id;
                break;
            }
        }
    if (click_x < 0 || selected != 0xa01du ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != selected ||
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
    if (!inventory_glyph_matches(loader, pixels, 0x25, 0x221u, 8u) ||
        !inventory_glyph_matches(loader, pixels, 0x20, 0x222u, 8u)) goto fail;
    if (M11_GameView_HandlePointerButton(&view,
            mouth_rect.rect.x + mouth_rect.rect.w / 2,
            mouth_rect.rect.y + mouth_rect.rect.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        goto fail;
    stage = 10;
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        hero_after.cur_hp != hero_before.max_hp ||
        dm2_v1_runtime_get_active_champion_index() != 0 ||
        dm2_v1_runtime_get_active_hand() != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
            hand_slot_before ||
        floor_chain_contains(dungeon, selected) ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot)) goto fail;
    {
        uint16_t flask = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
        uint8_t flask_cls1 = 0xffu, flask_cls2 = 0xffu;
        const uint8_t *pool_record, *raw_record;
        if (flask == 0xffffu || flask == selected ||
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
            pool_record[2] != 0x14u || pool_record[3] != 0x00u)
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
