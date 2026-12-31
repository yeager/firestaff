#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_shop_stock_census_real_media.h"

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
                    dm2_v1_runtime_set_position(
                        map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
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
                {
                    uint32_t equipped_before =
                        dm2_v1_runtime_get_champion_inventory_object(0, 0);
                    DM2_V1_SessionState snapshot;
                    if (equipped_before == 0xffffu ||
                        equipped_before == (key & 0x3fffu) ||
                        dm2_v1_runtime_set_cursor_hand_object(key) != 0)
                        return 0;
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
                         dm2_v1_runtime_get_leader_hand_object() != (key & 0x3fffu)) ||
                        dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
                            equipped_before ||
                        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
                        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] !=
                            equipped_before)
                        return 0;
                }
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
                {
                    uint32_t equipped_before =
                        dm2_v1_runtime_get_champion_inventory_object(0, 0);
                    DM2_V1_SessionState snapshot;
                    if (equipped_before == 0xffffu ||
                        equipped_before == (item & 0x3fffu) ||
                        dm2_v1_runtime_set_cursor_hand_object(item) != 0)
                        return 0;
                dm2_v1_runtime_set_position(
                    map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
                {
                for (int pass = 0; pass < 2; ++pass) {
                    int hx = -1, hy = -1;
                    if (!pass) dm2_v1_runtime_tick();
                    M11_GameView_Draw(view, frame, 320, 200);
                    /* This candidate may be fully clipped by its wall
                     * rectangle. The map-7 placement regression verifies
                     * a source-visible alcove item separately. */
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
                            (pass ? (item & 0x3fffu) : 0xffffu) ||
                        dm2_v1_runtime_get_champion_inventory_object(0, 0) !=
                            equipped_before ||
                        !dm2_v1_runtime_get_session_snapshot(&snapshot) ||
                        ((const DM2_ChampionRecord *)snapshot.champion_data[0])->inventory[0] !=
                            equipped_before) {
                        fprintf(stderr, "alcove map=%d x=%d y=%d pass=%d hit=%d hand=%04x item=%04x\n",
                            map, x, y, pass, hx, (unsigned)dm2_v1_runtime_get_leader_hand_object(), item);
                        return 0;
                    }
                }
                }
                }
                return 1;
            }
    }
    fprintf(stderr, "no retail alcove found\n");
    return 0;
}

/* A real-media SHOP_GLASS exercise is optional because some platform media
 * do not contain a type-2 WALL_GFX entry. When present, require the rendered
 * navigation board to cycle live stock in both source directions.
 */
static int shop_current_stock_item(DM2_V1_DungeonData *dungeon,
                                   uint16_t panel_handle,
                                   int map)
{
    const DM2_V1_DungeonData *active_dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    const uint8_t *panel_record;
    uint16_t w6;
    int x, y, link;
    if (!dungeon || !dm2_v1_runtime_live_missile_selector_context(
            &active_dungeon, &pools, &loader) || !pools || !loader ||
        active_dungeon != dungeon)
        return -1;
    panel_record = dm2_v1_record_pool_address(pools, (int16_t)panel_handle);
    if (!panel_record) return -1;
    w6 = dm2_v1_dungeon_read_record_u16(dungeon, panel_record + 6);
    x = (w6 >> 6) & 0x1f;
    y = (w6 >> 11) & 0x1f;
    link = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (int n = 0; link >= 0 && n < 64; ++n) {
        int db = -1;
        const uint8_t *record = dm2_v1_record_pool_address(
            pools, (int16_t)link);
        if (!record)
            record = dm2_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)link, &db, NULL, NULL);
        else
            db = dm2_v1_record_handle_pool((int16_t)link);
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

static int verify_shop_glass_target(M11_GameViewState *view,
                                    DM2_V1_BootProfile *profile,
                                    DM2_V1_DungeonData *dungeon,
                                    uint8_t *frame)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    unsigned shop_panels = 0u;
    unsigned rendered_target_seen = 0u;
    if (!view || !profile || !dungeon || !loader ||
        !dungeon->record_graph_complete) return 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        uint8_t graphics[16];
        int graphic_count = dm2_v1_dungeon_get_map_wall_gfx_list(
            dungeon, map, graphics, 16);
        if (graphic_count <= 0) continue;
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int walk = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                int budget = 256;
                while (walk != DM2_V1_RECORD_HANDLE_END &&
                       walk != DM2_V1_RECORD_HANDLE_NULL && budget-- > 0) {
                    int type = -1;
                    const uint8_t *record = dm2_v1_dungeon_get_thing_record(
                        dungeon, (uint16_t)walk, &type, NULL, NULL);
                    if (record && type == 3 &&
                        (dm2_v1_dungeon_read_record_u16(dungeon, record + 2) &
                            0x7fu) == DM2_ACTUATOR_SHOP_PANEL) {
                        int ordinal = (dm2_v1_dungeon_read_record_u16(
                            dungeon, record + 4) >> 12) & 15;
                        uint16_t gfx_type = 0u;
                        if (ordinal > 0 && ordinal <= graphic_count &&
                            dm2_v1_asset_load_word_value(
                                loader, DM2_GDAT_CATEGORY_WALL_GFX,
                                graphics[ordinal - 1], 0x0a, &gfx_type) &&
                            gfx_type == 2u) {
                            int face = ((uint16_t)walk >> 14) & 3;
                            int px = x + dx[face];
                            int py = y + dy[face];
                            ++shop_panels;
                            if (px >= 0 && py >= 0 &&
                                px < dungeon->level_widths[map] &&
                                py < dungeon->level_heights[map] &&
                                dm2_v1_dungeon_get_square_type(
                                    dungeon, map, px, py) == 1) {
                                dm2_v1_runtime_set_position(
                                    map, px, py, (face + 2) & 3);
                                dm2_v1_runtime_tick();
                                M11_GameView_Draw(view, frame, 320, 200);
                                {
                                    uint16_t w6 = dm2_v1_dungeon_read_record_u16(
                                        dungeon, record + 6);
                                    int shop_x = (w6 >> 6) & 0x1f;
                                    int shop_y = (w6 >> 11) & 0x1f;
                                    int item_link =
                                        dm2_v1_dungeon_get_first_thing(
                                            dungeon, map, shop_x, shop_y);
                                    uint16_t drawn_stock = 0xffffu;
                                    for (int n = 0; item_link >= 0 && n < 64;
                                         ++n) {
                                        int item_db = -1;
                                        const uint8_t *item_record =
                                            dm2_v1_dungeon_get_thing_record(
                                                dungeon, (uint16_t)item_link,
                                                &item_db, NULL, NULL);
                                        if (!item_record) break;
                                        if (item_db == 3 &&
                                            (dm2_v1_dungeon_read_record_u16(
                                                dungeon, item_record + 2) &
                                                0x7fu) == 0x30u) {
                                            drawn_stock = (uint16_t)(
                                                (dm2_v1_dungeon_read_record_u16(
                                                    dungeon, item_record + 2) >>
                                                    7) & 0x01ffu);
                                            break;
                                        }
                                        item_link =
                                            dm2_v1_dungeon_get_next_thing(
                                                dungeon, (uint16_t)item_link);
                                    }
                                    printf("DOS SHOP_GLASS drawn panel=%04x w4=%04x stock=%03x\n",
                                           (uint16_t)walk,
                                           dm2_v1_dungeon_read_record_u16(
                                               dungeon, record + 4),
                                           drawn_stock);
                                }
                                int stock_before = shop_current_stock_item(
                                    dungeon, (uint16_t)walk, map);
                                for (int sy = 0; sy < 200; ++sy) {
                                    for (int sx = 0; sx < 320; ++sx) {
                                        DM2_V1_RuntimeViewportClickReceipt hit;
                                        if (!dm2_v1_runtime_route_viewport_click(
                                                sx, sy, &hit) ||
                                            hit.target_kind != 4u ||
                                            (uint16_t)hit.object_id !=
                                                (uint16_t)walk)
                                            continue;
                                        rendered_target_seen = 1u;
                                        int upper_x = -1, upper_y = -1;
                                        int lower_x = -1;
                                        for (int iy = hit.rect.y;
                                             iy < hit.rect.y + hit.rect.h; ++iy) {
                                            for (int ix = hit.rect.x;
                                                 ix < hit.rect.x + hit.rect.w;
                                                 ++ix) {
                                                DM2_V1_RuntimeViewportClickReceipt pixel;
                                                if (!dm2_v1_runtime_route_viewport_click(
                                                        ix, iy, &pixel) ||
                                                    pixel.target_index !=
                                                        hit.target_index)
                                                    continue;
                                                int direction =
                                                    dm2_v1_runtime_mac_shop_click_direction(
                                                        hit.target_index, iy);
                                                if (direction > 0 && upper_x < 0) {
                                                    upper_x = ix;
                                                    upper_y = iy;
                                                }
                                                if (direction < 0 && lower_x < 0) {
                                                    lower_x = ix;
                                                }
                                            }
                                        }
                                        if (upper_x < 0 || lower_x < 0)
                                            continue;
                                        uint32_t hand_before =
                                            dm2_v1_runtime_get_leader_hand_object();
                                        if (dm2_v1_runtime_set_leader_hand_object(
                                                0xffffu) != 0)
                                            return 0;
                                        M11_GameInputResult upper_result =
                                            upper_x >= 0 && lower_x >= 0
                                            ? M11_GameView_HandlePointerButton(
                                                view, upper_x, upper_y,
                                                DM1_V1_MOUSE_MASK_LEFT_PC34)
                                            : M11_GAME_INPUT_IGNORED;
                                        if (upper_result == M11_GAME_INPUT_REDRAW) {
                                            dm2_v1_runtime_tick();
                                            M11_GameView_Draw(view, frame,
                                                              320, 200);
                                            int stock_after_upper =
                                                shop_current_stock_item(
                                                    dungeon, (uint16_t)walk,
                                                    map);
                                            if (stock_before < 0 ||
                                                stock_after_upper < 0 ||
                                                stock_after_upper == stock_before) {
                                                (void)dm2_v1_runtime_set_leader_hand_object(
                                                    hand_before);
                                                fprintf(stderr,
                                                    "FAIL: upper SHOP_GLASS click did not advance stock (before=%d after=%d)\n",
                                                    stock_before,
                                                    stock_after_upper);
                                                return 0;
                                            }
                                            int lower_after_x = -1;
                                            int lower_after_y = -1;
                                            for (int py2 = 0;
                                                 py2 < 200 && lower_after_x < 0;
                                                 ++py2) {
                                                for (int px2 = 0; px2 < 320;
                                                     ++px2) {
                                                    DM2_V1_RuntimeViewportClickReceipt after_hit;
                                                    if (!dm2_v1_runtime_route_viewport_click(
                                                            px2, py2,
                                                            &after_hit) ||
                                                        after_hit.target_kind != 4u ||
                                                        (uint16_t)after_hit.object_id !=
                                                            (uint16_t)walk ||
                                                        dm2_v1_runtime_mac_shop_click_direction(
                                                            after_hit.target_index,
                                                            py2) >= 0)
                                                        continue;
                                                    lower_after_x = px2;
                                                    lower_after_y = py2;
                                                    break;
                                                }
                                            }
                                            M11_GameInputResult lower_result =
                                                lower_after_x >= 0
                                                ? M11_GameView_HandlePointerButton(
                                                    view, lower_after_x,
                                                    lower_after_y,
                                                    DM1_V1_MOUSE_MASK_LEFT_PC34)
                                                : M11_GAME_INPUT_IGNORED;
                                            if (lower_result == M11_GAME_INPUT_REDRAW) {
                                                dm2_v1_runtime_tick();
                                                M11_GameView_Draw(view, frame,
                                                                  320, 200);
                                                int stock_after_lower =
                                                    shop_current_stock_item(
                                                        dungeon, (uint16_t)walk,
                                                        map);
                                                (void)dm2_v1_runtime_set_leader_hand_object(
                                                    hand_before);
                                                if (stock_after_lower !=
                                                    stock_before) {
                                                    fprintf(stderr,
                                                        "FAIL: lower SHOP_GLASS click did not reverse stock (before=%d upper=%d lower=%d)\n",
                                                        stock_before,
                                                        stock_after_upper,
                                                        stock_after_lower);
                                                    return 0;
                                                }
                                                printf("PASS: authentic DOS SHOP_GLASS stock navigation cycles %03x -> %03x -> %03x\n",
                                                       stock_before,
                                                       stock_after_upper,
                                                       stock_after_lower);
                                                return 1;
                                            }
                                            printf("DOS SHOP_GLASS after upper: lower=(%d,%d) lower-result=%d\n",
                                                   lower_after_x, lower_after_y,
                                                   lower_result);
                                        }
                                        if (upper_x >= 0 && lower_x >= 0) {
                                            printf("DOS SHOP_GLASS upper click result=%d\n",
                                                   upper_result);
                                        }
                                        if (upper_x >= 0 && lower_x >= 0) {
                                            (void)dm2_v1_runtime_set_leader_hand_object(
                                                hand_before);
                                            fprintf(stderr,
                                                "FAIL: DOS SHOP_GLASS rendered both directions but did not accept navigation clicks (panel=%04x)\n",
                                                (uint16_t)walk);
                                            return 0;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    walk = dm2_v1_dungeon_get_next_thing(
                        dungeon, (uint16_t)walk);
                }
            }
        }
    }
    if (shop_panels == 0u) {
        puts("SKIP: DOS retail media has no resolvable SHOP_GLASS type-2 surface");
        return -1;
    }
    if (rendered_target_seen) {
        fprintf(stderr,
            "FAIL: DOS SHOP_GLASS panel target lacked both source directions (panels=%u)\n",
            shop_panels);
        return 0;
    }
    {
        DM2_V1_RuntimeFrameOwnershipReceipt ownership;
        memset(&ownership, 0, sizeof(ownership));
        (void)dm2_v1_runtime_last_frame_ownership(&ownership);
        if (ownership.wall_ornament_plan_status_code == 14u) {
            if (ownership.wall_ornament_material_required_mask == 0u ||
                ownership.wall_ornament_material_required_mask !=
                    ownership.wall_ornament_material_consumed_mask) {
                fputs("FAIL: empty-stock SHOP_GLASS did not consume its remaining source artwork\n",
                      stderr);
                return 0;
            }
            puts("SKIP: DOS type-2 panels have no renderable current stock item; shop input remains unverified");
            return -1;
        }
    }
    fprintf(stderr,
        "FAIL: DOS SHOP_GLASS panels=%u published no source merchandise target\n",
        shop_panels);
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
    /* The pool has free records, so an item on another level stays where it
     * is even when the recycler could take it (c_record.cpp:544-1074). */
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
                dm2_v1_runtime_set_position(
                    map, x + dx[dir], y + dy[dir], (dir + 2) & 3);
    dm2_v1_runtime_tick();
    stage = 3;
    {
        int result = dm2_v1_runtime_render_frame((dir + 2) & 3, x + dx[dir], y + dy[dir],
                                                 frame, 320, 320, 200);
        if (result != 0) { fprintf(stderr, "render result=%d\n", result); goto done; }
        {
            DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
            DM2_V1_ViewportM11FrameReceipt receipt = {0};
            if (!dm2_v1_runtime_last_frame_ownership(&ownership) ||
                !dm2_v1_runtime_last_m11_frame_receipt(&receipt) ||
                !ownership.real_gdat_evidence_valid ||
                !receipt.door_material_plan_consumed ||
                receipt.door_material_plan_command_count <= 0) {
                fprintf(stderr, "FAIL: door evidence valid=%d consumed=%d commands=%d\n",
                        ownership.real_gdat_evidence_valid, receipt.door_material_plan_consumed,
                        receipt.door_material_plan_command_count);
                goto done;
            }
        }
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
                    (dm2_v1_runtime_get_leader_hand_object() & 0x3c00u) ==
                        (recycled & 0x3c00u) &&
                    dm2_v1_runtime_get_leader_hand_object() !=
                        (recycled & 0x3fffu) &&
                    (uint16_t)dm2_v1_dungeon_get_first_thing(
                        dungeon, recycle_map, recycle_x, recycle_y) == recycled;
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
    {
        /* CTest names an archive per edition. Without the file, skip. */
        FILE *file = fopen(archive, "rb");
        if (!file) return 77;
        fclose(file);
    }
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
    dm2_v1_test_report_shop_stock_census(profile, "DOS");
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
        /* A click belongs to the coming turn of the main loop, after that
         * turn's timers, and the release timer is one tick later
         * (SKULLWIN/startend.cpp:831-880), so the button is down for one
         * whole tick. */
        dm2_v1_runtime_tick();
        dm2_v1_runtime_tick();
        {
            DM2_V1_RuntimeDoorRenderReceipt door = {0};
            M11_GameView_Draw(&view, frame, 320, 200);
            if (!dm2_v1_runtime_last_door_render_receipt(&door) ||
                door.door_button_state) goto done;
        }
        for (int tick = 2; tick < 12; ++tick) dm2_v1_runtime_tick();
        passed = (dm2_v1_dungeon_get_tile_raw(dungeon, 7, 12, 4) & 7) != (raw & 7);
        if (passed && (!verify_wall_control(&view, dungeon, frame, 0x18u) ||
                       !verify_wall_control(&view, dungeon, frame, 0x17u) ||
                       !verify_key_hole(&view, profile, dungeon, frame) ||
                       !verify_alcove(&view, profile, dungeon, frame, 3) ||
                       !verify_alcove(&view, profile, dungeon, frame, 2))) {
            fputs("FAIL: DOS retail wall controls did not change state\n", stderr);
            passed = 0;
        }
        if (passed && verify_shop_glass_target(&view, profile, dungeon, frame) == 0)
            passed = 0;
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
