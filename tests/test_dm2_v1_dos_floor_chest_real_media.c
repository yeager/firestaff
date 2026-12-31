#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* opening: 1 = the lid or the inside, 0 = the rest of the chest. */
static int find_chest_click(int opening, int *out_x, int *out_y)
{
    DM2_V1_RuntimeViewportClickReceipt hit;
    for (int y = 40; y < 176; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                (uint16_t)hit.object_id == 0xe404u &&
                dm2_v1_runtime_floor_click_hits_chest_opening() == opening) {
                *out_x = x;
                *out_y = y;
                return 1;
            }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    const DM2_V1_DungeonData *live_dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    const uint8_t *raw_chest, *pool_chest, *raw_predecessor;
    DM2_V1_SessionState snapshot;
    uint8_t frame[320 * 200];
    uint16_t child, head, tail, predecessor = 0xfffeu;
    int click_x = -1, click_y = -1, stage = 0, started = 0;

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
    for (int tick = 0; tick < 220 && !view.dm2DosMveIntroComplete; ++tick)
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
    if (!dungeon || dm2_v1_dungeon_get_first_thing(dungeon, 22, 3, 6) !=
            0xe404u ||
        !(raw_chest = dm2_v1_dungeon_get_thing_record(
              dungeon, 0xe404u, NULL, NULL, NULL)) ||
        (raw_chest[4] & 1u) != 0u ||
        (child = dm2_v1_dungeon_read_record_u16(
              dungeon, raw_chest + 2)) == 0xfffeu ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu)
        goto fail;
    head = 0xe404u;
    tail = child;
    for (int step = 0; step < 256; ++step) {
        uint16_t next = dm2_v1_dungeon_get_next_thing(dungeon, tail);
        if (next == 0xfffeu) break;
        if (step == 255) goto fail;
        predecessor = tail;
        tail = next;
    }
    if (predecessor == 0xfffeu) goto fail;
    stage = 1;
    dm2_v1_runtime_set_position(22, 3, 6, 3);
    view.dm2State.party_x = 3;
    view.dm2State.party_y = 6;
    view.dm2State.party_dir = 3;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!find_chest_click(1, &click_x, &click_y) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        (raw_chest[4] & 1u) == 0u ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child ||
        dm2_v1_dungeon_get_first_thing(dungeon, 22, 3, 6) != head ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu)
        goto fail;
    stage = 2;
    (void)M11_GameView_HandlePointerButtonRelease(&view, click_x, click_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!find_chest_click(1, &click_x, &click_y) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != tail ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child ||
        dm2_v1_dungeon_get_next_thing(dungeon, predecessor) != 0xfffeu ||
        dm2_v1_dungeon_get_first_thing(dungeon, 22, 3, 6) != head ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != tail ||
        !dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader ||
        !(pool_chest = dm2_v1_record_pool_address(pools, 0xe404u)) ||
        memcmp(pool_chest, raw_chest, 8u) != 0 ||
        !(raw_predecessor = dm2_v1_dungeon_get_thing_record(
              dungeon, predecessor, NULL, NULL, NULL)) ||
        !dm2_v1_record_pool_address(pools, predecessor) ||
        memcmp(dm2_v1_record_pool_address(pools, predecessor),
               raw_predecessor, 2u) != 0)
        goto fail;
    stage = 3;
    (void)M11_GameView_HandlePointerButtonRelease(&view, click_x, click_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!find_chest_click(1, &click_x, &click_y) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child ||
        dm2_v1_dungeon_get_next_thing(dungeon, predecessor) != tail ||
        dm2_v1_dungeon_get_next_thing(dungeon, tail) != 0xfffeu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0xffffu ||
        memcmp(pool_chest, raw_chest, 8u) != 0 ||
        memcmp(dm2_v1_record_pool_address(pools, predecessor),
               raw_predecessor, 2u) != 0)
        goto fail;
    /* SKULLWIN/c_events.cpp:896-900: beside the inside of the open chest the
     * lid closes, and beside the lid of the closed one it is picked up. */
    for (stage = 4; stage < 6; ++stage) {
        (void)M11_GameView_HandlePointerButtonRelease(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        M11_GameView_Draw(&view, frame, 320, 200);
        if (!find_chest_click(0, &click_x, &click_y) ||
            M11_GameView_HandlePointerButton(&view, click_x, click_y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            (raw_chest[4] & 1u) != 0u ||
            (dm2_v1_runtime_get_leader_hand_object() & 0x3fffu) !=
                (stage == 4 ? 0x3fffu : 0x2404u) ||
            dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child ||
            memcmp(pool_chest, raw_chest, 8u) != 0)
            goto fail;
    }
    M11_GameView_Shutdown(&view);
    puts("PASS: original DOS floor chest opens, gives, takes, closes and is lifted");
    return 0;
fail:
    fprintf(stderr, "FAIL: original DOS floor chest stage=%d click=%d,%d\n",
            stage, click_x, click_y);
    if (started) M11_GameView_Shutdown(&view);
    return 1;
}
