/* Original DOS DB9 with no loadable class-specific chest overlay image. */
#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_test_shop_goods.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int find_pickup_click(int *out_x, int *out_y)
{
    DM2_V1_RuntimeViewportClickReceipt hit;
    for (int y = 40; y < 176; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                (uint16_t)hit.object_id == 0x240fu) {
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
    DM2_V1_DungeonData *dungeon = NULL;
    DM2_V1_SessionState snapshot;
    const DM2_V1_DungeonData *live_dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    const uint8_t *raw_container = NULL;
    const uint8_t *raw_predecessor;
    uint8_t frame[320 * 200];
    uint16_t tile_head, predecessor = 0xfffeu, successor = 0xfffeu;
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
    if (!dungeon ||
        (tile_head = dm2_v1_dungeon_get_first_thing(dungeon, 18, 3, 5)) ==
            0xfffeu ||
        !(raw_container = dm2_v1_dungeon_get_thing_record(
              dungeon, 0x240fu, NULL, NULL, NULL)) ||
        ((dm2_v1_dungeon_read_record_u16(dungeon, raw_container + 4) >> 1) &
            3u) != 0u ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_container + 2) != 0xfffeu ||
        !dm2_v1_runtime_floor_object_is_chest(0x240fu) ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu)
        goto fail;
    {
        uint16_t link = tile_head;
        for (int step = 0; step < 128 && link != 0xfffeu; ++step) {
            if (link == 0x240fu) {
                successor = dm2_v1_dungeon_get_next_thing(dungeon, link);
                break;
            }
            predecessor = link;
            link = dm2_v1_dungeon_get_next_thing(dungeon, link);
        }
        if (link != 0x240fu || predecessor == 0xfffeu) goto fail;
    }
    /* SKWINDOS/dm2byf.cpp:4196-4208 uses 0x14/1/0x48/CLS2 to decide
     * whether an empty-hand floor hit receives chest-open behavior. */
    {
        uint8_t cls2 = 0xffu;
        DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
        DM2_V1_GdatEntryQueryReceipt image_receipt;
        const DM2_V1_AssetLoader *asset = dm2_v1_boot_asset_loader(profile);
        if (!asset || !dm2_v1_runtime_live_missile_selector_context(
                &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
            !pools || !loader ||
            !dm2_v1_skproject_query_cls2_from_record(
                0x240fu, pools, &cls2, &cls2_receipt) || cls2 != 3u ||
            dm2_v1_query_gdat_entry_if_loadable(
                asset, 0x14, cls2, DM2_GDAT_ENTRY_TYPE_IMAGE, 0x48,
                &image_receipt)) goto fail;
    }
    stage = 1;
    if (dm2_test_show_shop_goods(dungeon, 18, 3, 5) != 1) goto fail;
    dm2_v1_runtime_set_position(18, 3, 5, 0);
    view.dm2State.party_x = 3;
    view.dm2State.party_y = 5;
    view.dm2State.party_dir = 0;
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!find_pickup_click(&click_x, &click_y) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x240fu ||
        dm2_v1_dungeon_get_first_thing(dungeon, 18, 3, 5) != tile_head ||
        dm2_v1_dungeon_get_next_thing(dungeon, predecessor) != successor ||
        dm2_v1_dungeon_get_next_thing(dungeon, 0x240fu) != 0xfffeu ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_container + 2) != 0xfffeu ||
        (raw_container[4] & 1u) != 0u ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0x240fu ||
        !dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader ||
        !(raw_predecessor = dm2_v1_dungeon_get_thing_record(
              dungeon, predecessor, NULL, NULL, NULL)) ||
        !dm2_v1_record_pool_address(pools, predecessor) ||
        memcmp(dm2_v1_record_pool_address(pools, predecessor),
               raw_predecessor, 2u) != 0 ||
        !dm2_v1_record_pool_address(pools, 0x240fu) ||
        memcmp(dm2_v1_record_pool_address(pools, 0x240fu),
               raw_container, 8u) != 0)
        goto fail;
    M11_GameView_Shutdown(&view);
    puts("PASS: original DOS chest without overlay is picked up without opening");
    return 0;
fail:
    fprintf(stderr, "FAIL: original DOS unloadable chest pickup stage=%d click=%d,%d\n",
            stage, click_x, click_y);
    if (started) M11_GameView_Shutdown(&view);
    return 1;
}
