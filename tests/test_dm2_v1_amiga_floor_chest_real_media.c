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

static int child_chain_contains(const DM2_V1_DungeonData *dungeon,
                                uint16_t head, uint16_t object)
{
    int link = head;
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
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    const DM2_V1_DungeonData *live_dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_RuntimeViewportClickReceipt click;
    DM2_V1_SessionState snapshot;
    const uint8_t *raw_chest, *pool_chest, *raw_tail, *pool_tail;
    uint8_t pixels[320u * 200u];
    uint16_t child_head, tail;
    int click_x = -1, click_y = -1;
    int stage = 0, started = 0;

    if (!root || !root[0]) return 77;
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
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto fail;
    started = 1;
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    stage = 1;
    for (int tick = 0; tick < 10000 && view.dm2FmtownsSwooshActive;
         ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
    for (int tick = 0; tick < 20000 && !view.dm2FmtownsTitleFinished;
         ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, pixels, 320, 200);
    if (!view.dm2FmtownsTitleFinished ||
        !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        !menu.valid ||
        M11_GameView_HandlePointer(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2, 1) !=
            M11_GAME_INPUT_REDRAW || !view.dm2State.level_loaded) goto fail;

    stage = 2;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    dm2_v1_runtime_set_position(15, 15, 6, 1);
    M11_GameView_Draw(&view, pixels, 320, 200);
    if (!dungeon || !view.dm2LastRuntimeFrameAccepted ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_floor_object_is_chest(0x2401u) ||
        !dm2_v1_runtime_route_viewport_click(75, 145, &click) ||
        !click.accepted || click.target_kind != 1u ||
        (((uint16_t)click.object_id & 0x3fffu) != 0x2401u)) goto fail;
    raw_chest = dm2_v1_dungeon_get_thing_record(
        dungeon, 0x2401u, NULL, NULL, NULL);
    if (!raw_chest || (raw_chest[4] & 1u) != 0u) goto fail;
    child_head = dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2);
    tail = child_head;
    for (int count = 0; count < 256 && tail != 0xfffeu; ++count) {
        int next = dm2_v1_dungeon_get_next_thing(dungeon, tail);
        if (next == 0xfffe) break;
        if (next < 0 || count == 255) goto fail;
        tail = (uint16_t)next;
    }
    if (child_head == 0xfffeu || tail == 0xfffeu) goto fail;

    stage = 3;
    if (M11_GameView_HandlePointerButton(&view, 75, 145,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        (raw_chest[4] & 1u) == 0u ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child_head)
        goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, 75, 145,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(&view, pixels, 320, 200);
    stage = 4;
    if (!view.dm2LastRuntimeFrameAccepted) goto fail;
    for (int y = 40; y < 176 && click_x < 0; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &click) &&
                click.accepted && click.target_kind == 1u &&
                (((uint16_t)click.object_id & 0x3fffu) == 0x2401u) &&
                dm2_v1_runtime_floor_click_hits_chest_opening()) {
                click_x = x;
                click_y = y;
                break;
            }
    if (click_x < 0) goto fail;
    stage = 5;
    if (M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        (uint16_t)dm2_v1_runtime_get_leader_hand_object() != tail ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != tail ||
        child_chain_contains(dungeon,
            dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2), tail))
        goto fail;
    stage = 6;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader ||
        !(pool_chest = dm2_v1_record_pool_address(pools, 0x2401)) ||
        memcmp(pool_chest, raw_chest, 4u) != 0) goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, click_x, click_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(&view, pixels, 320, 200);
    stage = 7;
    if (!view.dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_route_viewport_click(click_x, click_y, &click) ||
        !click.accepted || click.target_kind != 1u ||
        (((uint16_t)click.object_id & 0x3fffu) != 0x2401u) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0xffffu ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != child_head ||
        !child_chain_contains(dungeon, child_head, tail) ||
        !(raw_tail = dm2_v1_dungeon_get_thing_record(
            dungeon, tail, NULL, NULL, NULL)) ||
        !(pool_tail = dm2_v1_record_pool_address(pools, (int16_t)tail)) ||
        memcmp(pool_tail, raw_tail, 2u) != 0 ||
        memcmp(pool_chest, raw_chest, 4u) != 0) goto fail;
    M11_GameView_Shutdown(&view);
    puts("PASS: original Amiga floor chest opens and round-trips its last child");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: Amiga floor chest stage=%d\n", stage);
    return 1;
}
