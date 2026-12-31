#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_test_shop_goods.h"

#include <stdio.h>
#include <stdlib.h>

static int square_contains(const DM2_V1_DungeonData *dungeon, uint16_t object)
{
    int thing = dm2_v1_dungeon_get_first_thing(dungeon, 19, 2, 4);
    int found = 0;
    for (int step = 0; step < 256 && thing >= 0 && thing != 0xfffe; ++step) {
        if ((uint16_t)thing == object) found = 1;
        thing = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)thing);
    }
    return thing == 0xfffe ? found : -1;
}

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
    uint8_t frame[320 * 200];
    uint16_t water = 0u;
    uint16_t original_head = 0xfffeu;
    uint16_t predecessor = 0xfffeu;
    uint16_t successor = 0xfffeu;
    int x = -1, y = -1;
    int selected_party_x = -1;
    int started = 0;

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
    started = 1;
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
    if (!dungeon || square_contains(dungeon, 0x2835u) != 1 ||
        square_contains(dungeon, 0xe83eu) != 1) goto fail;
    if (dm2_v1_runtime_set_leader_hand_object(0xffffu) != 0) goto fail;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    {
        int chest_click = 0;
        dm2_v1_runtime_set_position(22, 3, 6, 3);
        view.dm2State.party_x = 3;
        view.dm2State.party_y = 6;
        view.dm2State.party_dir = 3;
        M11_GameView_Draw(&view, frame, 320, 200);
        for (int sy = 40; sy < 176 && !chest_click; ++sy)
            for (int sx = 0; sx < 224; ++sx)
                if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    (uint16_t)hit.object_id == 0xe404u) {
                    chest_click = 1;
                    break;
                }
        if (!chest_click) goto fail;
    }
    for (int pose = 0; pose < 2 && x < 0; ++pose) {
        int party_x = pose == 0 ? 3 : 1;
        int direction = pose == 0 ? 3 : 1;
        if (pose == 0 && dm2_test_show_shop_goods(dungeon, 19, 2, 4) != 1)
            goto fail;
        dm2_v1_runtime_set_position(19, party_x, 4, direction);
        view.dm2State.party_x = party_x;
        view.dm2State.party_y = 4;
        view.dm2State.party_dir = direction;
        M11_GameView_Draw(&view, frame, 320, 200);
        if (!dm2_v1_runtime_last_frame_ownership(&ownership) ||
            ownership.item_gdat_blits < 42) goto fail;
        for (int sy = 40; sy < 176 && x < 0; ++sy)
            for (int sx = 0; sx < 224; ++sx)
                if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                    hit.accepted && hit.target_kind == 1u &&
                    hit.map_x == 2 && hit.map_y == 4 &&
                    ((uint16_t)hit.object_id == 0x2835u ||
                     (uint16_t)hit.object_id == 0xe83eu)) {
                    water = (uint16_t)hit.object_id;
                    x = sx;
                    y = sy;
                    selected_party_x = party_x;
                    break;
                }
    }
    if (x < 0 || !water) goto fail;
    original_head = dm2_v1_dungeon_get_first_thing(dungeon, 19, 2, 4);
    successor = dm2_v1_dungeon_get_next_thing(dungeon, water);
    {
        uint16_t cursor = original_head;
        for (int step = 0; step < 256 && cursor != 0xfffeu; ++step) {
            uint16_t next = dm2_v1_dungeon_get_next_thing(dungeon, cursor);
            if (next == water) { predecessor = cursor; break; }
            cursor = next;
        }
    }
    if (predecessor == 0xfffeu || predecessor == water ||
        original_head == water || successor == 0xfffeu ||
        M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != water ||
        dm2_v1_dungeon_get_first_thing(dungeon, 19, 2, 4) != original_head ||
        dm2_v1_dungeon_get_next_thing(dungeon, predecessor) != successor ||
        dm2_v1_dungeon_get_next_thing(dungeon, water) != 0xfffeu ||
        square_contains(dungeon, water) != 0 ||
        square_contains(dungeon, water == 0x2835u ? 0xe83eu : 0x2835u) != 1 ||
        dm2_v1_runtime_route_viewport_click(x, y, &hit)) goto fail;
    M11_GameView_Shutdown(&view);
    printf("PASS: original DOS map-19 large pile water %04x transfers to hand from x=%d\n",
           water, selected_party_x);
    return 0;
fail:
    fprintf(stderr, "FAIL: DOS large-pile water pickup at %d,%d object=%04x hand=%04x\n",
            x, y, water, (unsigned)dm2_v1_runtime_get_leader_hand_object());
    if (started) M11_GameView_Shutdown(&view);
    return 1;
}
