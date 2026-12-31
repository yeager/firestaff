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

static int child_count(const DM2_V1_DungeonData *dungeon,
                       uint16_t head, uint16_t *out_tail)
{
    uint16_t link = head;
    int count = 0;
    if (out_tail) *out_tail = 0xfffeu;
    while (link != 0xfffeu && count < 256) {
        int next = dm2_v1_dungeon_get_next_thing(dungeon, link);
        if (next < 0) return -1;
        if (out_tail) *out_tail = link;
        ++count;
        link = (uint16_t)next;
    }
    return link == 0xfffeu ? count : -1;
}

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

static int chest_pixel(int *out_x, int *out_y)
{
    DM2_V1_RuntimeViewportClickReceipt click;
    for (int y = 40; y < 176; ++y)
        for (int x = 0; x < 224; ++x)
            if (dm2_v1_runtime_route_viewport_click(x, y, &click) &&
                click.accepted && click.target_kind == 1u &&
                (((uint16_t)click.object_id & 0x3fffu) == 0x2401u) &&
                dm2_v1_runtime_floor_click_hits_chest_opening()) {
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
    DM2_V1_SessionState snapshot;
    const uint8_t *raw_chest, *pool_chest;
    uint8_t pixels[320u * 200u];
    uint16_t head, tail;
    int initial_count, x, y;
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
    raw_chest = dm2_v1_dungeon_get_thing_record(
        dungeon, 0x2401u, NULL, NULL, NULL);
    if (!dungeon || !view.dm2LastRuntimeFrameAccepted || !raw_chest ||
        (raw_chest[4] & 1u) != 0u || !chest_pixel(&x, &y)) goto fail;
    head = dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2);
    initial_count = child_count(dungeon, head, NULL);
    if (initial_count != 4) goto fail;
    if (M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        (raw_chest[4] & 1u) == 0u ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != head)
        goto fail;
    (void)M11_GameView_HandlePointerButtonRelease(&view, x, y,
        DM1_V1_MOUSE_MASK_LEFT_PC34);

    for (int remaining = initial_count; remaining > 0; --remaining) {
        stage = 3;
        M11_GameView_Draw(&view, pixels, 320, 200);
        head = dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2);
        if (!view.dm2LastRuntimeFrameAccepted ||
            child_count(dungeon, head, &tail) != remaining ||
            !chest_pixel(&x, &y) ||
            M11_GameView_HandlePointerButton(&view, x, y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            (uint16_t)dm2_v1_runtime_get_leader_hand_object() != tail ||
            child_count(dungeon,
                dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2),
                NULL) != remaining - 1) goto fail;
        (void)M11_GameView_HandlePointerButtonRelease(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        M11_GameView_Draw(&view, pixels, 320, 200);
        stage = 4;
        int placed_result = M11_GameView_HandlePointerButton(&view, 180, 130,
                DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (!view.dm2LastRuntimeFrameAccepted ||
            placed_result != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
            snapshot.original_leader_hand_object != 0xffffu ||
            !tile_has(dungeon, 15, 16, 6, tail) ||
            child_count(dungeon,
                dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2),
                NULL) != remaining - 1) {
            fprintf(stderr, "placement result=%d hand=%u remaining=%d\n",
                placed_result, dm2_v1_runtime_get_leader_hand_object(),
                remaining);
            goto fail;
        }
        (void)M11_GameView_HandlePointerButtonRelease(&view, 180, 130,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
    }

    stage = 5;
    M11_GameView_Draw(&view, pixels, 320, 200);
    if (!view.dm2LastRuntimeFrameAccepted ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != 0xfffeu ||
        !chest_pixel(&x, &y) ||
        M11_GameView_HandlePointerButton(&view, x, y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
        snapshot.original_leader_hand_object != 0xffffu ||
        dm2_v1_dungeon_read_record_u16(dungeon, raw_chest + 2) != 0xfffeu ||
        !dm2_v1_runtime_live_missile_selector_context(
            &live_dungeon, &pools, &loader) || live_dungeon != dungeon ||
        !pools || !loader ||
        !(pool_chest = dm2_v1_record_pool_address(pools, 0x2401)) ||
        memcmp(pool_chest, raw_chest, 8u) != 0) goto fail;
    M11_GameView_Shutdown(&view);
    puts("PASS: original Amiga floor chest empties through source clicks");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: Amiga empty chest stage=%d\n", stage);
    return 1;
}
