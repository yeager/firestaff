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

static int tile_has(const DM2_V1_DungeonData *dungeon,
                    int map, int x, int y, uint16_t object)
{
    int link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (int count = 0; count < 256 && link >= 0 && link != 0xfffe;
         ++count) {
        if (((uint16_t)link & 0x3fffu) == (object & 0x3fffu)) return 1;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return 0;
}

static int chest_has_eight(const DM2_V1_DungeonData *dungeon, uint16_t head)
{
    int link = head;
    for (int count = 0; count < 8; ++count) {
        if (link < 0 || link == 0xfffe) return 0;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return link == 0xfffe;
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
    const uint8_t *raw_chest, *pool_chest, *raw_item, *pool_item;
    uint8_t pixels[320u * 200u];
    uint16_t chest_head;
    int stage = 0, started = 0, potion_x = 0, potion_y = 0, chest_x = 0, chest_y = 0;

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
    if (!dungeon || dm2_test_show_shop_goods(dungeon, 24, 2, 1) != 1)
        goto fail;
    dm2_v1_runtime_set_position(14, 5, 13, 1);
    M11_GameView_Draw(&view, pixels, 320, 200);
    raw_chest = dm2_v1_dungeon_get_thing_record(
        dungeon, 0x240eu, NULL, NULL, NULL);
    if (!dungeon || !view.dm2LastRuntimeFrameAccepted || !raw_chest ||
        (raw_chest[4] & 1u) != 0u) goto fail;
    chest_head = dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2);
    if (!chest_has_eight(dungeon, chest_head)) goto fail;
    /* This container is a quiver (class 3).  It has no lid picture, so it
     * cannot be opened on the floor. */
    /* A party that comes to a level on a creature's square pushes it away,
     * so this one enters the level elsewhere first. */
    dm2_v1_runtime_set_position(24, 0, 0, 3);
    dm2_v1_runtime_set_position(24, 3, 1, 3);
    M11_GameView_Draw(&view, pixels, 320, 200);
    if (!dungeon || !view.dm2LastRuntimeFrameAccepted ||
        !tile_has(dungeon, 24, 2, 1, 0x601eu) ||
        !item_point(0x601eu, &potion_x, &potion_y) ||
        M11_GameView_HandlePointerButton(&view, potion_x, potion_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
        tile_has(dungeon, 24, 2, 1, 0x601eu)) goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, potion_x, potion_y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);

    stage = 3;
    dm2_v1_runtime_set_position(14, 5, 13, 1);
    M11_GameView_Draw(&view, pixels, 320, 200);
    if (!view.dm2LastRuntimeFrameAccepted ||
        (raw_chest[4] & 1u) != 0u ||
        !item_point(0x240eu, &chest_x, &chest_y) ||
        !dm2_v1_runtime_route_viewport_click(chest_x, chest_y, &click) ||
        !click.accepted || click.target_kind != 1u ||
        (((uint16_t)click.object_id & 0x3fffu) != 0x240eu)) goto fail;
    if (tile_has(dungeon, 14, 5, 13, 0x601eu) ||
        tile_has(dungeon, 14, 6, 13, 0x601eu)) goto fail;

    stage = 4;
    if (M11_GameView_HandlePointerButton(&view, chest_x, chest_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0xffffu ||
        (raw_chest[4] & 1u) != 0u ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != chest_head ||
        !chest_has_eight(dungeon, chest_head) ||
        tile_has(dungeon, 14, 5, 13, 0x601eu) ||
        !tile_has(dungeon, 14, 6, 13, 0x601eu)) goto fail;
    stage = 5;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader ||
        !(raw_item = dm2_v1_dungeon_get_thing_record(
            dungeon, 0x601eu, NULL, NULL, NULL)) ||
        !(pool_item = dm2_v1_record_pool_address(pools, 0x601e)) ||
        !(pool_chest = dm2_v1_record_pool_address(pools, 0x240e)) ||
        memcmp(pool_item, raw_item, 2u) != 0 ||
        memcmp(pool_chest, raw_chest, 8u) != 0) goto fail;
    M11_GameView_Shutdown(&view);
    puts("PASS: held click on full Amiga chest places item on chest tile");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: Amiga full chest held stage=%d\n", stage);
    return 1;
}
