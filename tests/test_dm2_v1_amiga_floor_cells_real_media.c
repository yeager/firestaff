#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_startup_menu.h"
#include "asset_status_m12.h"
#include "dm2_test_shop_goods.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int find_floor_record(const DM2_V1_DungeonData *dungeon,
                             int x, int y, uint16_t object)
{
    int link = dm2_v1_dungeon_get_first_thing(dungeon, 24, x, y);
    for (int count = 0; count < 256 && link >= 0 && link != 0xfffe; ++count) {
        if (((uint16_t)link & 0x3fffu) == (object & 0x3fffu)) return link;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return -1;
}

/* The potion lies among a shop's goods, so the point is searched for. */
static int item_point(uint16_t object, int *out_x, int *out_y)
{
    DM2_V1_RuntimeViewportClickReceipt hit;
    for (int y = 40; y < 176; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &hit) &&
                hit.accepted && hit.target_kind == 1u &&
                (((uint16_t)hit.object_id ^ object) & 0x3fffu) == 0u) {
                *out_x = x;
                *out_y = y;
                return 1;
            }
    return 0;
}

static int test_cell(const M11_GameLaunchSpec *spec, int cell)
{
    M11_GameViewState view;
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootExpandedRectReceipt viewport, zone;
    DM2_V1_RuntimeViewportClickReceipt click;
    DM2_V1_SessionState snapshot;
    const DM2_V1_DungeonData *live_dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    uint8_t pixels[320u * 200u];
    int click_x = -1, click_y = -1;
    int potion_x = 0, potion_y = 0;
    int dest_x = cell < 2 ? 3 : 2;
    int stage = 0, started = 0, placed;

    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, spec) || !view.dm2BootProfile) goto fail;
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
    dm2_v1_runtime_set_position(41, 6, 21, 2);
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
        if (!moved || dm2_v1_runtime_get_party_x() != target_x ||
            dm2_v1_runtime_get_party_y() != 1) goto fail;
        M11_GameView_Draw(&view, pixels, 320, 200);
        if (!view.dm2LastRuntimeFrameAccepted) goto fail;
    }
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    /* The shopkeeper stands on the next square, so no step goes there.  The
     * party is placed on it for the clicks. */
    if (!dungeon ||
        ((dm2_v1_dungeon_get_first_thing(dungeon, 24, 3, 1) >> 10) & 15) != 4 ||
        dm2_v1_runtime_move(3) == 0 || dm2_v1_runtime_get_party_x() != 4 ||
        dm2_test_show_shop_goods(dungeon, 24, 2, 1) != 1) goto fail;
    dm2_v1_runtime_set_position(24, 3, 1, 3);
    M11_GameView_Draw(&view, pixels, 320, 200);
    if (!view.dm2LastRuntimeFrameAccepted) goto fail;
    if (cell == 2 && !dm2_v1_runtime_floor_object_is_chest(0x2402u))
        goto fail;
    stage = 3;
    if (!dungeon || find_floor_record(dungeon, 2, 1, 0x601eu) < 0 ||
        !item_point(0x601eu, &potion_x, &potion_y) ||
        M11_GameView_HandlePointerButton(&view, potion_x, potion_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x601eu ||
        find_floor_record(dungeon, 2, 1, 0x601eu) >= 0) goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, potion_x, potion_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_Draw(&view, pixels, 320, 200);
    stage = 4;
    if (!view.dm2LastRuntimeFrameAccepted ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 7u, &viewport) ||
        !viewport.valid || viewport.rect.x != 0 || viewport.rect.y != 40 ||
        viewport.rect.w != 224 || viewport.rect.h != 136 ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile,
            (uint16_t)(0x2f8u + cell), &zone) || !zone.valid) goto fail;
    if (cell == 2) {
        const uint8_t *map_container = dm2_v1_dungeon_get_thing_record(
            dungeon, 0x6405u, NULL, NULL, NULL);
        /* The original map-24 DB9 type-1 item is rendered at this opaque
         * c_rwbb point. SPX v4 skcore.cpp:3414 only takes the chest branch
         * for a type-0 container, then skuievnt.cpp:602-613 falls through
         * to the floor rectangle.  It lies among the shop's goods, so its
         * point is searched for. */
        if (!map_container ||
            ((dm2_v1_dungeon_read_record_u16(
                dungeon, map_container + 4) >> 1) & 3u) != 1u ||
            dm2_v1_runtime_floor_object_is_chest(0x6405u) ||
            !item_point(0x6405u, &click_x, &click_y) ||
            !dm2_v1_runtime_route_viewport_click(click_x, click_y, &click) ||
            !click.accepted || click.target_kind != 1u ||
            (((uint16_t)click.object_id & 0x3fffu) != 0x2405u)) goto fail;
    } else {
        for (int y = viewport.rect.y + zone.rect.y;
             y < viewport.rect.y + zone.rect.y + zone.rect.h && click_x < 0;
             ++y)
            for (int x = viewport.rect.x + zone.rect.x;
                 x < viewport.rect.x + zone.rect.x + zone.rect.w; ++x)
                if (!dm2_v1_runtime_route_viewport_click(x, y, &click)) {
                    click_x = x;
                    click_y = y;
                    break;
                }
    }
    if (click_x < 0 || click_y < 0 ||
        find_floor_record(dungeon, dest_x, 1, 0x601eu) >= 0) goto fail;
    stage = 5;
    if (M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0xffffu) goto fail;
    placed = find_floor_record(dungeon, dest_x, 1, 0x601eu);
    if (placed < 0 ||
        ((unsigned)placed >> 14) !=
            (unsigned)((dm2_v1_runtime_get_party_dir() + cell) & 3)) goto fail;
    stage = 6;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader) goto fail;
    {
        const uint8_t *raw_record = dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)placed, NULL, NULL, NULL);
        const uint8_t *pool_record = dm2_v1_record_pool_address(
            pools, (int16_t)placed);
        if (!raw_record || !pool_record ||
            memcmp(raw_record, pool_record, 4u) != 0) goto fail;
    }
    M11_GameView_Shutdown(&view);
    return 1;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: Amiga floor cell %d stage=%d\n", cell, stage);
    return 0;
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_DM2_AMIGA_ROOT");
    M12_AssetStatus assets;
    char selected[M12_ASSET_DATA_DIR_CAPACITY];
    M11_GameLaunchSpec spec;
    if (!root || !root[0]) return 77;
    memset(&assets, 0, sizeof(assets));
    memset(selected, 0, sizeof(selected));
    M12_AssetStatus_ScanGame(&assets, root, "dm2");
    if (!M12_AssetStatus_ResolveRuntimeDataDirForVersion(
            &assets, "dm2", "amiga-en", selected, sizeof(selected))) return 1;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = selected;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    for (int cell = 1; cell <= 3; ++cell)
        if (!test_cell(&spec, cell)) return 1;
    puts("PASS: original Amiga floor cells 1-3 place held potion");
    return 0;
}
