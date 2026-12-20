/* Opt-in M11 regression for the authentic DM2 FM Towns startup and New Game. */

#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_shop_stock_census_real_media.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int shop_stock_item(DM2_V1_BootProfile *profile)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    const uint8_t *panel;
    uint16_t w6;
    int link;
    if (!profile || !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader ||
        dungeon != profile->dungeon_data ||
        !(panel = dm2_v1_record_pool_address(pools, (int16_t)0x4c6e)))
        return -1;
    w6 = dm2_v1_dungeon_read_record_u16(dungeon, panel + 6);
    link = dm2_v1_dungeon_get_first_thing(
        dungeon, 24, (w6 >> 6) & 0x1f, (w6 >> 11) & 0x1f);
    for (int n = 0; link >= 0 && n < 64; ++n) {
        int db = dm2_v1_record_handle_pool((int16_t)link);
        const uint8_t *record = dm2_v1_record_pool_address(
            pools, (int16_t)link);
        if (!record) return -1;
        if (db == 3 &&
            (dm2_v1_dungeon_read_record_u16(dungeon, record + 2) & 0x7fu) ==
                DM2_ACTUATOR_FLOOR_TYPE_SHOP)
            return (dm2_v1_dungeon_read_record_u16(dungeon, record + 2) >> 7) &
                0x01ffu;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return -1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_FMTOWNS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_StartupMenuPointerLayout layout;
    DM2_V1_BootRuntimeReceipt runtime;
    uint8_t framebuffer[M11_FB_WIDTH * M11_FB_HEIGHT];
    unsigned int tick;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM2_FMTOWNS_ARCHIVE is not set");
        return 77;
    }
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) {
        fputs("FAIL: DM2 FM Towns retail archive did not enter M11\n", stderr);
        return 1;
    }

    /* SKWINSPX startend.cpp::DM2_INIT:600-608 calls SHOW_MENU_SCREEN and then
     * DM2_GAME_LOAD. Advance the authenticated Timer-A stream to that SKULL
     * handoff without substituting a host title or PC startup surface. */
    M11_GameView_SetBootProbeMode(&view, 1);
    for (tick = 0; tick < 10000u && !view.dm2FmtownsTitleFinished &&
                    !view.dm2FmtownsTitleRejected; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view.dm2FmtownsTitleFinished || view.dm2FmtownsTitleRejected ||
        !view.dm2State.startup_menu_active || view.dm2State.level_loaded) {
        fprintf(stderr,
                "FAIL: Towns SWOOSH/TITLE did not hand off to SKULL menu "
                "(ticks=%u finished=%d rejected=%d menu=%d level=%d)\n",
                tick, view.dm2FmtownsTitleFinished,
                view.dm2FmtownsTitleRejected,
                view.dm2State.startup_menu_active,
                view.dm2State.level_loaded);
        M11_GameView_Shutdown(&view);
        return 1;
    }

    memset(&layout, 0, sizeof(layout));
    if (!dm2_v1_boot_startup_menu_pointer_layout(
            (DM2_V1_BootProfile *)view.dm2BootProfile, &layout) ||
        !layout.valid || layout.new_game.w <= 0 || layout.new_game.h <= 0) {
        fputs("FAIL: Towns SKULL GDAT has no New Game rectangle\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    printf("DM2 FM Towns New Game rect: %d,%d %dx%d\n",
           layout.new_game.x, layout.new_game.y,
           layout.new_game.w, layout.new_game.h);
    if (
        M11_GameView_HandlePointerButton(
            &view, layout.new_game.x + layout.new_game.w / 2,
            layout.new_game.y + layout.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !view.dm2State.startup_menu_active || view.dm2State.level_loaded ||
        !dm2_v1_boot_prepared_new_game_world_readonly(
            (DM2_V1_BootProfile *)view.dm2BootProfile)) {
        fputs("FAIL: Towns SKULL New Game did not retain source GAME_LOAD preselection\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }

    /* SKWINSPX startend.cpp::DM2_INIT:605-608 enters DM2_GAME_LOAD after the
     * menu. Its preselected mirror remains on the original entrance viewport;
     * clicking resolves that object through the authenticated Towns owner. */
    if (M11_GameView_HandlePointerButton(
            &view, 100, 60, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        view.dm2State.startup_menu_active || !view.dm2State.level_loaded) {
        fputs("FAIL: Towns GAME_LOAD mirror selection did not start a party\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(&runtime, 0, sizeof(runtime));
    if (!dm2_v1_runtime_weather_chain_started() ||
        !dm2_v1_boot_runtime_capture(
            (DM2_V1_BootProfile *)view.dm2BootProfile, &runtime) ||
        !runtime.runtime_ready || runtime.current_level != 0) {
        fputs("FAIL: Towns first mirror did not publish the source map-0 runtime\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view.dm2LastRuntimeFrameAccepted ||
        !view.dm2LastRuntimeRealAssetsReady ||
        !view.dm2LastRuntimeNoCoreFallbacks ||
        view.dm2LastRuntimeFallbackDrawCount != 0) {
        DM2_V1_RuntimeFrameOwnershipReceipt ownership;
        DM2_V1_ViewportM11FrameReceipt frame;
        memset(&ownership, 0, sizeof(ownership));
        memset(&frame, 0, sizeof(frame));
        (void)dm2_v1_runtime_last_frame_ownership(&ownership);
        (void)dm2_v1_runtime_last_m11_frame_receipt(&frame);
        fprintf(stderr,
                "FAIL: Towns map-0 runtime frame was not admitted "
                "(accepted=%d real=%d noFallbacks=%d fallbackDraws=%d "
                "outdoor=%d full=%d planes=%d scene=%d/%d walls=%d/%d "
                "mask=%08x/%08x m11=%d/%d required=%d blocked=%d)\n",
                view.dm2LastRuntimeFrameAccepted,
                view.dm2LastRuntimeRealAssetsReady,
                view.dm2LastRuntimeNoCoreFallbacks,
                view.dm2LastRuntimeFallbackDrawCount,
                ownership.is_outdoor, ownership.full_gdat_frame_valid,
                ownership.floor_ceiling_materials_complete,
                ownership.gdat_scene_control_ready,
                ownership.gdat_scene_control_consumed,
                ownership.wall_gdat_blits,
                ownership.gdat_wall_material_plan_consumed,
                ownership.wall_source_cell_required_mask,
                ownership.wall_source_cell_consumed_mask,
                frame.valid, frame.m11_consume_frame,
                frame.source_materials_required,
                ownership.blocked_material_draws);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    dm2_v1_test_report_shop_stock_census(
        (const DM2_V1_BootProfile *)view.dm2BootProfile, "FM Towns");
    {
        int upper_x = -1, upper_y = -1;
        int lower_x = -1, lower_y = -1;
        int stock_before, stock_after, stock_final;
        M11_GameInputResult click_result;
        DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
        /* The original map-41 teleporter loads map-24 graphics; the party
         * then stands on the authenticated floor east of SHOP_GLASS 0x4c6e.
         * The save/archive remains unchanged. */
        dm2_v1_runtime_set_position(41, 6, 21, 2);
        if (dm2_v1_runtime_move(2) != 0) goto fail;
        dm2_v1_runtime_set_position(24, 4, 2, 3);
        view.dm2State.party_x = 4;
        view.dm2State.party_y = 2;
        view.dm2State.party_dir = 3;
        dm2_v1_runtime_tick();
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!view.dm2LastRuntimeFrameAccepted ||
            ((DM2_V1_GameState *)profile->dm2_state)->current_level != 24 ||
            dm2_v1_dungeon_get_square_type(
                (const DM2_V1_DungeonData *)profile->dungeon_data,
                24, 4, 2) != 1) goto fail;
        for (int y = 0; y < 200 && upper_x < 0; ++y)
            for (int x = 0; x < 320; ++x) {
                DM2_V1_RuntimeViewportClickReceipt hit;
                memset(&hit, 0, sizeof(hit));
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 4u &&
                    (uint16_t)hit.object_id == 0x4c6eu &&
                    dm2_v1_runtime_mac_shop_click_direction(
                        hit.target_index, y) > 0) {
                    upper_x = x;
                    upper_y = y;
                    break;
                }
            }
        stock_before = shop_stock_item(profile);
        if (upper_x < 0 || stock_before < 0 ||
            dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0) goto fail;
        click_result = M11_GameView_HandlePointerButton(&view, upper_x,
            upper_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (click_result == M11_GAME_INPUT_REDRAW) {
            dm2_v1_runtime_tick();
            M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        }
        stock_after = shop_stock_item(profile);
        if (click_result != M11_GAME_INPUT_REDRAW ||
            stock_after < 0 || stock_after == stock_before) goto fail;
        (void)M11_GameView_HandlePointerButtonRelease(&view, upper_x, upper_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        for (int y = 0; y < 200 && lower_x < 0; ++y)
            for (int x = 0; x < 320; ++x) {
                DM2_V1_RuntimeViewportClickReceipt hit;
                memset(&hit, 0, sizeof(hit));
                if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                    hit.accepted && hit.target_kind == 4u &&
                    (uint16_t)hit.object_id == 0x4c6eu &&
                    dm2_v1_runtime_mac_shop_click_direction(
                        hit.target_index, y) < 0) {
                    lower_x = x;
                    lower_y = y;
                    break;
                }
            }
        if (lower_x < 0 ||
            M11_GameView_HandlePointerButton(&view, lower_x, lower_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
            goto fail;
        dm2_v1_runtime_tick();
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        stock_final = shop_stock_item(profile);
        if (stock_final != stock_before ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu) goto fail;
        printf("FM Towns SHOP_GLASS navigation: %d -> %d -> %d\n",
            stock_before, stock_after, stock_final);
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: DM2 FM Towns New Game, map-0 runtime and live SHOP_GLASS navigation");
    return 0;
fail:
    M11_GameView_Shutdown(&view);
    fputs("FAIL: FM Towns original SHOP_GLASS click\n", stderr);
    return 1;
}
