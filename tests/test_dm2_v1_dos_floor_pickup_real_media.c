#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_RuntimeViewportClickReceipt hit;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    DM2_V1_SessionState snapshot;
    uint32_t equipped_before;
    uint8_t frame[320 * 200];
    int x = -1, y = -1;

    if (!archive || !*archive) return 77;
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto fail;
    M11_GameView_SetBootProbeMode(&view, 1);
    for (int i = 0; i < 220 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, frame, 320, 200);
    M11_GameView_Draw(&view, frame, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (!profile || !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
        goto fail;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    /* No record or resource is injected. SKProject c_gui_vp.cpp:3961-4002
     * draws the front item but suppresses its direction-0 click zone. */
    if (!dungeon || dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) != 0x2831)
        goto fail;
    dm2_v1_runtime_set_position(9, 1, 7, 0);
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!dm2_v1_runtime_last_frame_ownership(&ownership) ||
        ownership.item_gdat_blits < 1) goto fail;
    for (int sy = 40; sy < 176; ++sy)
        for (int sx = 0; sx < 224; ++sx)
            if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                hit.target_kind == 1 && hit.object_id == 0x2831)
                goto fail;
    /* SKProject c_gui_vp.cpp:5403-5416 draws source cell 0 after the
     * distant cells, allowing the same original item to be picked up. */
    dm2_v1_runtime_set_position(9, 1, 6, 0);
    view.dm2State.party_x = 1;
    view.dm2State.party_y = 6;
    view.dm2State.party_dir = 0;
    M11_GameView_Draw(&view, frame, 320, 200);
    for (int sy = 40; sy < 176 && x < 0; ++sy)
        for (int sx = 0; sx < 224; ++sx)
            if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                hit.target_kind == 1 && hit.object_id == 0x2831) {
                x = sx;
                y = sy;
                break;
            }
    if (x < 0 || dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x2831u ||
        dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) == 0x2831)
        goto fail;
    equipped_before = dm2_v1_runtime_get_champion_inventory_object(0, 0);
    if (equipped_before == 0xffffu || equipped_before == 0x2831u ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] !=
            equipped_before) goto fail;
    /* A rejected front-floor click must retain the detached item and the
     * occupied action hand. Find an original floor/wall pair in this map. */
    {
        DM2_V1_BootExpandedRectReceipt scene, zone;
        int rejected = 0;
        for (int cy = 1; cy + 1 < dungeon->level_heights[9] && !rejected; ++cy)
            for (int cx = 1; cx + 1 < dungeon->level_widths[9] && !rejected; ++cx)
                for (int dir = 0; dir < 4 && !rejected; ++dir) {
                    static const int dx[4] = {0, 1, 0, -1};
                    static const int dy[4] = {-1, 0, 1, 0};
                    int tx = cx + dx[dir], ty = cy + dy[dir];
                    uint16_t target_head;
                    if (dm2_v1_dungeon_get_square_type(dungeon, 9, cx, cy) != 1 ||
                        dm2_v1_dungeon_get_square_type(dungeon, 9, tx, ty) != 0)
                        continue;
                    dm2_v1_runtime_set_position(9, cx, cy, dir);
                    view.dm2State.party_x = cx;
                    view.dm2State.party_y = cy;
                    view.dm2State.party_dir = dir;
                    M11_GameView_Draw(&view, frame, 320, 200);
                    if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 7u, &scene) ||
                        !dm2_v1_boot_query_expanded_rect_receipt(profile, 0x2fau, &zone))
                        goto fail;
                    target_head = dm2_v1_dungeon_get_first_thing(dungeon, 9, tx, ty);
                    for (int sy = zone.rect.y; sy < zone.rect.y + zone.rect.h && !rejected; ++sy)
                        for (int sx = zone.rect.x; sx < zone.rect.x + zone.rect.w; ++sx) {
                            int px = sx + scene.rect.x, py = sy + scene.rect.y;
                            if (dm2_v1_runtime_route_viewport_click(px, py, &hit)) continue;
                            (void)M11_GameView_HandlePointerButton(&view, px, py,
                                DM1_V1_MOUSE_MASK_LEFT_PC34);
                            if (dm2_v1_runtime_get_leader_hand_object() != 0x2831u ||
                                dm2_v1_dungeon_get_first_thing(dungeon, 9, tx, ty) != target_head ||
                                dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
                                    equipped_before ||
                                !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
                                snapshot.original_leader_hand_object != 0x2831u ||
                                ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] !=
                                    equipped_before) goto fail;
                            rejected = 1;
                            break;
                        }
                }
        if (!rejected) goto fail;
    }
    dm2_v1_runtime_set_position(9, 1, 7, 0);
    view.dm2State.party_x = 1;
    view.dm2State.party_y = 7;
    M11_GameView_Draw(&view, frame, 320, 200);
    {
        DM2_V1_BootExpandedRectReceipt scene, zone;
        int placed = 0;
        if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 7u, &scene))
            goto fail;
        for (int cell = 2; cell < 4 && !placed; ++cell) {
            if (!dm2_v1_boot_query_expanded_rect_receipt(
                    profile, (uint16_t)(0x2f8u + cell), &zone)) goto fail;
            for (int sy = zone.rect.y; sy < zone.rect.y + zone.rect.h && !placed; ++sy)
                for (int sx = zone.rect.x; sx < zone.rect.x + zone.rect.w; ++sx) {
                    int px = sx + scene.rect.x, py = sy + scene.rect.y;
                    if (dm2_v1_runtime_route_viewport_click(px, py, &hit)) continue;
                    if (M11_GameView_HandlePointerButton(&view, px, py,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
                        continue;
                    if (dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
                        dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
                            equipped_before ||
                        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
                        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] !=
                            equipped_before ||
                        dm2_v1_dungeon_get_first_thing(dungeon, 9, 1, 6) !=
                            (uint16_t)(0x2831u | ((unsigned)cell << 14)))
                        goto fail;
                    placed = 1;
                    break;
                }
        }
        if (!placed) {
            fprintf(stderr, "No floor placement scene=%d,%d %dx%d lastZone=%d,%d %dx%d\n",
                    scene.rect.x, scene.rect.y, scene.rect.w, scene.rect.h,
                    zone.rect.x, zone.rect.y, zone.rect.w, zone.rect.h);
            goto fail;
        }
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: DOS retail floor item transfers to the leader hand and back");
    return 0;
fail:
    fprintf(stderr, "FAIL: DOS retail floor pickup at %d,%d hand=%04x\n",
            x, y, (unsigned)dm2_v1_runtime_get_leader_hand_object());
    M11_GameView_Shutdown(&view);
    return 1;
}
