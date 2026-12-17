#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <stdlib.h>

static int verify_wall_control(M11_GameViewState *view,
                               DM2_V1_DungeonData *dungeon, uint8_t *frame,
                               unsigned kind)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int attempts = 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int link, dir, type;
                const uint8_t *record;
                unsigned data, flags;
                if (dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 0)
                    continue;
                link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                record = dm2_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)link, &type, NULL, NULL);
                if (!record || type != 3 ||
                    (dm2_v1_dungeon_read_record_u16(dungeon, record + 2) & 0x7fu) != kind)
                    continue;
                flags = dm2_v1_dungeon_read_record_u16(dungeon, record + 4);
                if (kind == 0x18u && (flags & 1u)) continue;
                data = dm2_v1_dungeon_read_record_u16(dungeon, record + 2) >> 7;
                dir = ((unsigned)link >> 14) & 3;
                if (data > 8u || dm2_v1_dungeon_get_square_type(
                        dungeon, map, x + dx[dir], y + dy[dir]) != 1) continue;
                if (++attempts > 32) return 0;
    dm2_v1_runtime_set_position(map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
                dm2_v1_runtime_tick();
                M11_GameView_Draw(view, frame, 320, 200);
                for (int sy = 0; sy < 200; ++sy) {
                    for (int sx = 0; sx < 320; ++sx) {
                        DM2_V1_RuntimeViewportClickReceipt hit;
                        if (!dm2_v1_runtime_route_viewport_click(sx, sy, &hit) ||
                            hit.target_kind != 4 || hit.view_slot != DM2_SQ_D0C ||
                            (uint16_t)hit.object_id != (uint16_t)link) continue;
                        if (M11_GameView_HandlePointerButton(view, sx, sy,
                                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW)
                            return 0;
                        if (kind == 0x17u)
                            return ((dm2_v1_dungeon_read_record_u16(dungeon, record + 4) ^
                                     flags) & 4u) != 0u;
                        if (!(dm2_v1_dungeon_read_record_u16(dungeon, record + 4) & 1u))
                            return 0;
                        for (unsigned tick = 0; tick < data + 3u; ++tick)
                            dm2_v1_runtime_tick();
                        return !(dm2_v1_dungeon_read_record_u16(dungeon, record + 4) & 1u);
                    }
                }
            }
        }
    }
    return 0;
}

/* Use a retail key and key hole. The test selects a detached-link retail
 * record as the hand fixture; the normal click path owns both transfers. */
static int verify_key_hole(M11_GameViewState *view, DM2_V1_BootProfile *profile,
                           DM2_V1_DungeonData *dungeon, uint8_t *frame)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    for (int map = 0; map < dungeon->level_count; ++map) {
        uint8_t graphics[16];
        int count = dm2_v1_dungeon_get_map_wall_gfx_list(dungeon, map, graphics, 16);
        if (count <= 0) continue;
        for (int y = 1; y < dungeon->level_heights[map] - 1; ++y)
            for (int x = 1; x < dungeon->level_widths[map] - 1; ++x) {
                int type, link, dir, ordinal;
                uint16_t required, key = 0xffffu;
                const uint8_t *record;
                unsigned flags;
                if (dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 0) continue;
                link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                record = dm2_v1_dungeon_get_thing_record(dungeon, (uint16_t)link, &type, NULL, NULL);
                if (!record || type != 3 ||
                    (dm2_v1_dungeon_read_record_u16(dungeon, record + 2) & 127u) != 0x1au)
                    continue;
                flags = dm2_v1_dungeon_read_record_u16(dungeon, record + 4);
                ordinal = (flags >> 12) & 15;
                dir = ((unsigned)link >> 14) & 3;
                if ((flags & 4u) || ordinal <= 0 || ordinal > count ||
                    dm2_v1_dungeon_get_square_type(dungeon, map, x + dx[dir], y + dy[dir]) != 1 ||
                    !dm2_v1_query_gdat_entry_data_index(loader, DM2_GDAT_CATEGORY_WALL_GFX,
                        graphics[ordinal - 1], DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0e, &required))
                    continue;
                /* Select a DB5, DB6 or DB10 record with an END link. */
                for (int sy = 0; sy < dungeon->level_heights[map] && key == 0xffffu; ++sy)
                    for (int sx = 0; sx < dungeon->level_widths[map] && key == 0xffffu; ++sx) {
                        uint16_t cursor = (uint16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, sx, sy);
                        for (int n = 0; cursor != 0xfffeu && cursor != 0xffffu && n < 128; ++n) {
                            int db;
                            const uint8_t *item = dm2_v1_dungeon_get_thing_record(dungeon, cursor, &db, NULL, NULL);
                            uint16_t next, distinctive;
                            DM2_V1_SkprojectDistinctiveItemtypeReceipt receipt;
                            if (!item) break;
                            next = dm2_v1_dungeon_read_record_u16(dungeon, item);
                            if ((db == 5 || db == 6 || db == 10) && next == 0xfffeu &&
                                dm2_v1_skproject_get_distinctive_itemtype(cursor,
                                    dm2_v1_dungeon_read_record_u16(dungeon, item + 2) & 127u,
                                    &distinctive, &receipt) && distinctive == required)
                                key = cursor;
                            cursor = next;
                        }
                    }
                if (key == 0xffffu) continue;
                if (dm2_v1_runtime_set_leader_hand_object(key) != 0) return 0;
    dm2_v1_runtime_set_position(map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
                for (int pass = 0; pass < 2; ++pass) {
                    int hit_x = -1, hit_y = -1;
                    dm2_v1_runtime_tick();
                    M11_GameView_Draw(view, frame, 320, 200);
                    for (int py = 0; py < 200 && hit_x < 0; ++py)
                        for (int px = 0; px < 320; ++px) {
                            DM2_V1_RuntimeViewportClickReceipt hit;
                            if (dm2_v1_runtime_route_viewport_click(px, py, &hit) &&
                                hit.target_kind == 4 && (uint16_t)hit.object_id == (uint16_t)link) {
                                hit_x = px;
                                hit_y = py;
                                break;
                            }
                        }
                    if (hit_x < 0 || M11_GameView_HandlePointerButton(view, hit_x, hit_y,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                        !!(dm2_v1_dungeon_read_record_u16(dungeon, record + 4) & 4u) != !pass ||
                        (pass == 0 ? dm2_v1_runtime_get_leader_hand_object() != 0xffffu :
                         dm2_v1_runtime_get_leader_hand_object() != (key & 0x3fffu)))
                        return 0;
                }
                return 1;
            }
    }
    return 0;
}

static int verify_alcove(M11_GameViewState *view, DM2_V1_BootProfile *profile,
                         DM2_V1_DungeonData *dungeon, uint8_t *frame, int record_type)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    for (int map = 0; map < dungeon->level_count; ++map) {
        uint8_t graphics[16];
        int count = dm2_v1_dungeon_get_map_wall_gfx_list(dungeon, map, graphics, 16);
        if (count <= 0) continue;
        for (int y = 1; y < dungeon->level_heights[map] - 1; ++y)
            for (int x = 1; x < dungeon->level_widths[map] - 1; ++x) {
                int type, link, dir, ordinal, wall_index;
                uint16_t kind, item = 0xffffu;
                const uint8_t *record;
                if (dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 0) continue;
                link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                record = dm2_v1_dungeon_get_thing_record(dungeon, (uint16_t)link, &type, NULL, NULL);
                if (!record || type != record_type) continue;
                if (type == 3) {
                    ordinal = (dm2_v1_dungeon_read_record_u16(dungeon, record + 4) >> 12) & 15;
                    if (ordinal <= 0 || ordinal > count) continue;
                    wall_index = graphics[ordinal - 1];
                } else {
                    unsigned word = dm2_v1_dungeon_read_record_u16(dungeon, record + 2);
                    unsigned usage = ((word >> 3) >> 8) & 31;
                    if (((word >> 1) & 3u) != 1u ||
                        (usage != 0 && usage != 2 && usage != 5 && usage != 13)) continue;
                    wall_index = (word >> 3) & 255;
                }
                dir = ((unsigned)link >> 14) & 3;
                if (dm2_v1_dungeon_get_square_type(dungeon, map, x + dx[dir], y + dy[dir]) != 1 ||
                    !dm2_v1_query_gdat_entry_data_index(dm2_v1_boot_asset_loader(profile),
                        DM2_GDAT_CATEGORY_WALL_GFX, wall_index,
                        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0a, &kind) || kind != 1)
                    continue;
                for (int yy = 0; yy < dungeon->level_heights[map] && item == 0xffffu; ++yy)
                    for (int xx = 0; xx < dungeon->level_widths[map] && item == 0xffffu; ++xx) {
                        int db;
                        uint16_t candidate = (uint16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, xx, yy);
                        const uint8_t *raw = dm2_v1_dungeon_get_thing_record(dungeon, candidate, &db, NULL, NULL);
                        if (raw && db >= 5 && db <= 10 &&
                            dm2_v1_dungeon_read_record_u16(dungeon, raw) == 0xfffeu)
                            item = candidate;
                    }
                if (item == 0xffffu) continue;
                if (dm2_v1_runtime_set_leader_hand_object(item) != 0) return 0;
                dm2_v1_runtime_set_position(map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
                {
                uint8_t empty_frame[320 * 200];
                for (int pass = 0; pass < 2; ++pass) {
                    int hx = -1, hy = -1;
                    if (!pass) dm2_v1_runtime_tick();
                    M11_GameView_Draw(view, frame, 320, 200);
                    if (pass == 0) {
                        for (int row = 33; row < 169; ++row)
                            for (int col = 0; col < 224; ++col)
                                empty_frame[row * 320 + col] = frame[row * 320 + col];
                    } else {
                        int changed = 0;
                        for (int row = 33; row < 169; ++row)
                            for (int col = 0; col < 224; ++col)
                                changed += empty_frame[row * 320 + col] != frame[row * 320 + col];
                        if (!changed) {
                            fprintf(stderr, "alcove item absent from viewport\n");
                            return 0;
                        }
                    }
                    for (int py = 0; py < 200 && hx < 0; ++py)
                        for (int px = 0; px < 320; ++px) {
                            DM2_V1_RuntimeViewportClickReceipt hit;
                            if (dm2_v1_runtime_route_viewport_click(px, py, &hit) &&
                                hit.target_kind == 4 && (uint16_t)hit.object_id == (uint16_t)link) {
                                hx = px; hy = py; break;
                            }
                        }
                    if (hx < 0 || M11_GameView_HandlePointerButton(view, hx, hy,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                        dm2_v1_runtime_get_leader_hand_object() !=
                            (pass ? (item & 0x3fffu) : 0xffffu)) {
                        fprintf(stderr, "alcove map=%d x=%d y=%d pass=%d hit=%d hand=%04x item=%04x\n",
                            map, x, y, pass, hx, (unsigned)dm2_v1_runtime_get_leader_hand_object(), item);
                        return 0;
                    }
                }
                }
                return 1;
            }
    }
    fprintf(stderr, "no retail alcove found\n");
    return 0;
}

/* Prepare an occupied key hole without a wall item in the private
 * new-game candidate, then exercise the normal source interaction. */
static int verify_missing_key(const char *archive)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_BootNewDungeonReceipt load;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_DungeonData *dungeon;
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    uint16_t selected = 0xffffu, recycled = 0xffffu;
    int recycle_map = -1, recycle_x = -1, recycle_y = -1;
    int map = -1, x = -1, y = -1, dir = -1, ok = 0, stage = 0;
    uint8_t frame[320 * 200];
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) || !launch.profile ||
        !dm2_v1_boot_load_new_dungeon(launch.profile, &load) ||
        !dm2_v1_boot_prepare_new_game_world(launch.profile)) goto done;
    stage = 1;
    candidate = launch.profile->game_load_runtime_session_candidate;
    dungeon = launch.profile->dungeon_data;
    if (!candidate || !dungeon) goto done;
    for (int m = 0; m < dungeon->level_count && selected == 0xffffu; ++m)
        for (int yy = 1; yy < dungeon->level_heights[m] - 1 && selected == 0xffffu; ++yy)
            for (int xx = 1; xx < dungeon->level_widths[m] - 1 && selected == 0xffffu; ++xx) {
                int type, link, facing;
                uint8_t *raw, *live;
                if (dm2_v1_dungeon_get_square_type(dungeon, m, xx, yy) != 0) continue;
                link = dm2_v1_dungeon_get_first_thing(dungeon, m, xx, yy);
                raw = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)link, &type, NULL, NULL);
                if (!raw || type != 3 ||
                    (dm2_v1_dungeon_read_record_u16(dungeon, raw + 2) & 127u) != 0x1au)
                    continue;
                facing = ((unsigned)link >> 14) & 3;
                if (dm2_v1_dungeon_get_square_type(dungeon, m, xx + dx[facing], yy + dy[facing]) != 1)
                    continue;
                live = dm2_v1_record_pool_address_mut(&candidate->record_pools, (int16_t)link);
                if (!live || candidate->record_pools.source_words_big_endian) goto done;
                raw[4] |= 4u;
                live[4] |= 4u;
                selected = (uint16_t)link;
                map = m; x = xx; y = yy; dir = facing;
            }
    if (selected == 0xffffu) goto done;
    /* The original dungeon can have no spare DB10 slots. Mark one ground
     * item recyclable in the fixture, preserving its source ownership. */
    {
        int prepared = 0;
        for (int m = 0; m < dungeon->level_count && !prepared; ++m) {
            if (m == map) continue;
            for (int yy = 0; yy < dungeon->level_heights[m] && !prepared; ++yy)
                for (int xx = 0; xx < dungeon->level_widths[m] && !prepared; ++xx) {
                    int type, link = dm2_v1_dungeon_get_first_thing(dungeon, m, xx, yy);
                    uint8_t *raw = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
                        dungeon, (uint16_t)link, &type, NULL, NULL);
                    uint8_t *live;
                    if (!raw || type != 10 ||
                        !(live = dm2_v1_record_pool_address_mut(&candidate->record_pools, (int16_t)link)))
                        continue;
                    raw[2] &= (uint8_t)~0x80u;
                    live[2] &= (uint8_t)~0x80u;
                    recycled = (uint16_t)link;
                    recycle_map = m; recycle_x = xx; recycle_y = yy;
                    prepared = 1;
                }
        }
        if (!prepared) goto done;
    }
    if (!dm2_v1_boot_commit_new_game_session(launch.profile)) goto done;
    stage = 2;
    dm2_v1_runtime_set_position(map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
    dm2_v1_runtime_tick();
    stage = 3;
    {
        int result = dm2_v1_runtime_render_frame((dir + 2) & 3, x + dx[dir], y + dy[dir],
                                                 frame, 320, 320, 200);
        if (result != 0) { fprintf(stderr, "render result=%d\n", result); goto done; }
    }
    for (int py = 0; py < 200 && !ok; ++py)
        for (int px = 0; px < 320 && !ok; ++px) {
            DM2_V1_RuntimeViewportClickReceipt hit;
            DM2_V1_RuntimeMacWallButtonReceipt action;
            if (dm2_v1_runtime_route_viewport_click(px, py, &hit) &&
                hit.target_kind == 4 && (uint16_t)hit.object_id == selected) {
                int result = dm2_v1_runtime_activate_mac_wall_target(
                    hit.target_index, hit.rect.y + hit.rect.h / 2, &action);
                const uint8_t *raw = dm2_v1_dungeon_get_thing_record(
                    dungeon, selected, NULL, NULL, NULL);
                ok = result && action.accepted && raw &&
                    !(dm2_v1_dungeon_read_record_u16(dungeon, raw + 4) & 4u) &&
                    dm2_v1_runtime_get_leader_hand_object() == (recycled & 0x3fffu) &&
                    (uint16_t)dm2_v1_dungeon_get_first_thing(
                        dungeon, recycle_map, recycle_x, recycle_y) != recycled;
                goto done;
            }
        }
done:
    if (!ok) fprintf(stderr, "Missing key stage=%d selected=%04x map=%d\n", stage, selected, map);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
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
    uint8_t frame[320 * 200];
    int passed = 0;

    if (!archive || !*archive) return 77;
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto done;
    M11_GameView_SetBootProbeMode(&view, 1);
    for (int i = 0; i < 220 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, frame, 320, 200);
    M11_GameView_Draw(&view, frame, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (!profile || !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) goto done;
    dungeon = (DM2_V1_DungeonData *)profile->dungeon_data;
    if (!dungeon) goto done;
    {
        /* Retail map 7 has a closed, button-operated door at (12,4).
         * The test-only pose does not alter its record or timer queue. */
        int raw = dm2_v1_dungeon_get_tile_raw(dungeon, 7, 12, 4);
        int x = -1, y = -1;
        if (raw < 0 || raw >> 5 != 4 || (raw & 7) != 4) goto done;
        dm2_v1_runtime_set_position(7, 12, 5, 0);
        dm2_v1_runtime_tick();
        M11_GameView_Draw(&view, frame, 320, 200);
        for (int sy = 0; sy < 200 && x < 0; ++sy)
            for (int sx = 0; sx < 320; ++sx)
                if (dm2_v1_runtime_route_viewport_click(sx, sy, &hit) &&
                    hit.target_kind == 4 && hit.object_id == -1 &&
                    hit.view_slot == DM2_SQ_D1C) {
                    x = sx;
                    y = sy;
                    break;
                }
        if (x < 0 || M11_GameView_HandlePointerButton(&view, x, y,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) goto done;
        {
            DM2_V1_RuntimeDoorRenderReceipt door = {0};
            M11_GameView_Draw(&view, frame, 320, 200);
            if (!dm2_v1_runtime_last_door_render_receipt(&door) ||
                !door.door_button_state) {
                fprintf(stderr, "button receipt valid=%d state=%d slot=%d\n",
                        door.valid, door.door_button_state, door.view_square);
                goto done;
            }
        }
        dm2_v1_runtime_tick();
        {
            DM2_V1_RuntimeDoorRenderReceipt door = {0};
            M11_GameView_Draw(&view, frame, 320, 200);
            if (!dm2_v1_runtime_last_door_render_receipt(&door) ||
                door.door_button_state) goto done;
        }
        for (int tick = 1; tick < 12; ++tick) dm2_v1_runtime_tick();
        passed = (dm2_v1_dungeon_get_tile_raw(dungeon, 7, 12, 4) & 7) != (raw & 7);
        if (passed && (!verify_wall_control(&view, dungeon, frame, 0x18u) ||
                       !verify_wall_control(&view, dungeon, frame, 0x17u) ||
                       !verify_key_hole(&view, profile, dungeon, frame) ||
                       !verify_alcove(&view, profile, dungeon, frame, 3) ||
                       !verify_alcove(&view, profile, dungeon, frame, 2))) {
            fputs("FAIL: DOS retail wall controls did not change state\n", stderr);
            passed = 0;
        }
    }
done:
    M11_GameView_Shutdown(&view);
    if (!passed) {
        fputs("FAIL: DOS retail door button did not move its door\n", stderr);
        return 1;
    }
    if (!verify_missing_key(archive)) {
        fputs("FAIL: occupied key hole without a materialized key\n", stderr);
        return 1;
    }
    puts("PASS: DOS retail door, wall controls, key holes and alcoves");
    return 0;
}
