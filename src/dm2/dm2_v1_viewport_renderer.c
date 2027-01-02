/*
 * dm2_v1_viewport_renderer.c — DM2 V1 Viewport Rendering Pipeline
 *
 * Phase 3: DM2 viewport, UI chrome, items, outdoor/indoor presentation.
 *
 * Architecture:
 *   DM2 viewport is 320×200 game pixels, same as DM1/CSB.
 *   Status bar: top 28px  (champion health/magic/conditions)
 *   Dungeon view: 320×144px (walls, floor, creatures, items)
 *   Action strip: bottom 28px (action icons: Attack/Cast/Use/Drop/Move)
 *   Portrait panel: right 80×144px (champion portraits)
 *
 * DM2 differs from DM1:
 *   - Rooms vs corridors (DM2 is not a dungeon-corridor game)
 *   - Different wall set indices (G2107/G3060 variants)
 *   - Outdoor mode (sky gradient, weather, buildings)
 *   - Different UI chrome (gold counter, no champion portrait panel)
 *
 * Source: SKULL.ASM T560  — dungeon viewport rendering
 *         SKULL.ASM T600  — outdoor viewport rendering
 *         SKULL.ASM T520  — party/movement tick
 *         ReDMCSB DUNGEON.C — draw order, wall bitmap selection
 *         ReDMCSB DUNVIEW.C:575-586 — G0163 wall frame table
 *         ReDMCSB DUNVIEW.C:148-165  — wall set indices
 *         ReDMCSB DUNVIEW.C:2962-3047 — F0098 DrawFloorAndCeiling
 *         ReDMCSB DUNVIEW.C:3048-3070 — F0100 DrawWallSetBitmap
 *         ReDMCSB DUNVIEW.C:3082-3095 — F0102 DrawDoorBitmap
 *         ReDMCSB DUNVIEW.C:3940-4015 — F0108 DrawFloorOrnament
 *         ReDMCSB DUNVIEW.C:4016-4050 — F0109 DrawDoorOrnament
 *         ReDMCSB DUNVIEW.C:4119-4270 — F0110 DrawDoorButton, F0111 DrawDoor
 *         ReDMCSB DUNVIEW.C:4351-4382 — F0112 DrawCeilingPit
 *         SKULLWIN/SKWIN/c_gui_vp.cpp — viewport blit order
 *         docs/dm2/dm2_graphics.md — drawing pipeline audit
 *         docs/dm2/dm2_walls.md — wall/door/floor rendering specifics
 *         docs/dm2/dm2_palette.md — DM2 palette system
 */

#include "dm2_v1_kana_text.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_modern_tap.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_data_tables_pc34_compat.h"
#include "dm2_v1_weather_gdat.h"
#include "dm2_v1_update_weather_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "dm2_v1_gdat_wall_m11_command.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_v1_gfx_main_pc34_compat.h"
#include "dm2_v1_world_model.h"
#include "dm2_v1_wall_ornament.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_viewport_tables.h"
#include "dm2_v1_gfx_blit_pc34_compat.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static uint32_t dm2_v1_viewport_indexed_pixel_hash(const uint8_t *pixels,
                                                    int width,
                                                    int height,
                                                    int stride);
static int dm2_v1_scene_plane_flip_from_position(
    const DM2_V1_ViewportState *s, uint8_t kind);
static uint8_t dm2_v1_hud_text_palette_color(DM2_V1_ViewportState *s,
                                             uint8_t logical_color);
static int dm2_v1_render_hud_source_font(
    DM2_V1_ViewportState *s, const DM2_V1_ViewportRect *rect,
    const char *text, uint8_t foreground, uint8_t background,
    int transparent_background);

static void dm2_v1_render_shop_name(
    DM2_V1_ViewportState *s, const DM2_V1_WallOrnamentRender *entry);

/* SKULLWIN/c_gfx_blit.cpp:963-1065 stretch16/stretch256: the source pixel of
 * destination pixel v when `source` pixels are drawn as `size` pixels. The
 * step has seven fraction bits and sampling starts half a step in. The
 * original mirrors the stretched picture, so a mirrored column is
 * size - 1 - v. */
static int dm2_v1_stretch_source(int v, int source, int size)
{
    const int step = (source << 7) / size;
    return (step / 2 + v * step) >> 7;
}

/* The same for a picture that is clipped: dst_rect starts at `first` in the
 * picture of `size` pixels. The result counts from the start of the source
 * picture. */
int dm2_v1_stretch_clipped(int v, int first, int source, int size, int mirror)
{
    v += first;
    return dm2_v1_stretch_source(mirror ? size - 1 - v : v, source, size);
}

static int dm2_v1_viewport_graphics_flip_parity(
    const DM2_V1_ViewportState *s)
{
    if (!s) return 0;
    return (int)(((int64_t)s->party_x + s->party_y + s->party_dir +
        s->gdat_scene_map_offset_x + s->gdat_scene_map_offset_y +
        s->gdat_scene_map_flip_seed) & 1);
}

/* Exact SKProject dm2data.cpp::table1d7029, read by
 * c_gui_vp.cpp::DM2_DRAW_DUNGEON_TILES. */
static const uint8_t s_dm2_draw_dungeon_tiles_cells[20] = {
    0x13u, 0x14u, 0x11u, 0x12u, 0x10u,
    0x0eu, 0x0fu, 0x0cu, 0x0du, 0x0bu,
    0x09u, 0x0au, 0x07u, 0x08u, 0x06u,
    0x04u, 0x05u, 0x03u, 0x01u, 0x02u
};

/* Inverse coordinates from SKProject dm2data.cpp::table1d6ad0. */
static const int8_t s_dm2_source_lateral_by_cell[23] = {
     0, -1,  1,  0, -1,  1,  0, -1,  1, -2,  2,  0,
    -1,  1, -2,  2,  0, -1,  1, -2,  2, -3,  3
};
static const int8_t s_dm2_source_forward_by_cell[23] = {
    0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 3,
    3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4
};
/* SKProject dm2data.cpp::table1d6dd3 disables static-object drawing for
 * source cells 9 and 10; cells above 15 are rejected by DRAW_STATIC_OBJECT. */
static const uint8_t s_dm2_static_object_cell_enabled[16] = {
    1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u,
    1u, 0u, 0u, 1u, 1u, 1u, 1u, 1u
};

static uint32_t dm2_v1_wall_hash_bytes(uint32_t hash, const uint8_t *bytes,
                                        size_t size)
{
    for (size_t i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static uint32_t dm2_v1_wall_command_geometry_hash(
    const DM2_V1_GdatWallM11Command *command)
{
    uint32_t hash;

    if (!command) return 0u;
    hash = dm2_v1_wall_hash_bytes(2166136261u,
                                  (const uint8_t *)&command->source_x,
                                  sizeof(command->source_x) +
                                  sizeof(command->source_y) +
                                  sizeof(command->source_width) +
                                  sizeof(command->source_height) +
                                  sizeof(command->destination_x) +
                                  sizeof(command->destination_y) +
                                  sizeof(command->destination_width) +
                                  sizeof(command->destination_height));
    {
        uint32_t rect_number = command->rect_number;
        hash = dm2_v1_wall_hash_bytes(hash, (const uint8_t *)&rect_number,
                                      sizeof(rect_number));
    }
    {
        uint32_t mirror_flip = command->mirror_flip;
        hash = dm2_v1_wall_hash_bytes(hash, (const uint8_t *)&mirror_flip,
                                      sizeof(mirror_flip));
    }
    {
        uint32_t movement_active = command->movement_active;
        hash = dm2_v1_wall_hash_bytes(hash, (const uint8_t *)&movement_active,
                                      sizeof(movement_active));
    }
    {
        uint32_t movement_query_offset_y =
            (uint8_t)command->movement_query_offset_y;
        hash = dm2_v1_wall_hash_bytes(hash,
                                      (const uint8_t *)&movement_query_offset_y,
                                      sizeof(movement_query_offset_y));
    }
    hash = dm2_v1_wall_hash_bytes(hash,
                                  (const uint8_t *)&command->rect_table_hash,
                                  sizeof(command->rect_table_hash));
    hash = dm2_v1_wall_hash_bytes(hash,
                                  (const uint8_t *)&command->rect_row_hash,
                                  sizeof(command->rect_row_hash));
    hash = dm2_v1_wall_hash_bytes(hash,
                                  (const uint8_t *)&command->metadata_hash,
                                  sizeof(command->metadata_hash));
    hash = dm2_v1_wall_hash_bytes(hash,
                                  (const uint8_t *)&command->material_receipt_hash,
                                  sizeof(command->material_receipt_hash));
    return hash;
}

/* ── Lighting helper: DM2 object illumination decay ──────────────── */
/* ReDMCSB DUNVIEW.C F0115:4960-5037 uses a per-view depth scale table for
 * object sprites; outside the valid depth window objects are not drawn. We
 * model the same boundary as a hard light-radius clip, where distance values
 * at or beyond the source radius extinguish to zero. */
uint8_t dm2_v1_viewport_object_light_level(uint8_t base_light_level,
                                           int distance_tiles,
                                           const DM2_CreatureSprite *source)
{
    if (!source) return base_light_level;
    if (source->light_radius == 0) return 0;
    if (distance_tiles < 0) return base_light_level;
    if (distance_tiles >= (int)source->light_radius) return 0;

    return (uint8_t)((int)base_light_level *
                     ((int)source->light_radius - distance_tiles) /
                     (int)source->light_radius);
}

#include "dm2_modern_tap.inc"

int dm2_v1_viewport_g1_tile_class_to_square_type(uint8_t tile_class)
{
    /* skproject/SKWIN/DME.h::tileTypeIndex: these are G1 byte-square
     * classes, not DM2_SquareType enum values. Class seven is the map-exit /
     * perimeter-wall class (GET_TILE_VALUE returns 0xE0 for a closed edge),
     * so it is rendered by the same source WALL pass as class zero. */
    switch (tile_class) {
    case 0u: return DM2_SQUARE_WALL;
    case 1u: return DM2_SQUARE_FLOOR;
    case 4u: return DM2_SQUARE_DOOR;
    case 5u: return DM2_SQUARE_TELEPORTER;
    case 7u: return DM2_SQUARE_WALL;
    default: return -1;
    }
}

int dm2_v1_viewport_g1_stair_direct_platform(int platform)
{
    /* Mega CD uses GDAT fallback composition for graphics sets without
     * direct stair fields. Do not bind the direct-only renderer there. */
    switch (platform) {
    case DM2_PLATFORM_PC_EN:
    case DM2_PLATFORM_PC_FR:
    case DM2_PLATFORM_PC_JEWEL:
    case DM2_PLATFORM_FMTOWNS_JA:
    case DM2_PLATFORM_MAC_EN:
    case DM2_PLATFORM_MAC_FR:
    case DM2_PLATFORM_AMIGA_EN:
        return 1;
    default:
        return 0;
    }
}

int dm2_v1_viewport_g1_stair_source_platform(
    int platform, const DM2_V1_AssetLoader *loader,
    const DM2_V1_DungeonData *dungeon)
{
    if (platform != DM2_PLATFORM_MEGACD_JA)
        return dm2_v1_viewport_g1_stair_direct_platform(platform);
    /* The Japanese Mega CD has missing direct GRAPHICSSET stair fields.
     * SKWINSPX skguivwp.cpp:468-526 selects the mirrored fallback.
     * Admit only the source-bound BE map layout verified with its GDAT v5;
     * the loader's 0x3093 cbMapData block has a two-byte trailer. */
    if (!loader || !loader->loaded || !loader->data || !loader->big_endian ||
        loader->gdat_version != 5u || !dungeon || !dungeon->raw_data ||
        dungeon->square_bytes != 1 || !dungeon->words_big_endian ||
        !dungeon->source_words_big_endian || !dungeon->raw_map_data_source_bound ||
        dungeon->raw_map_data_byte_count != 0x3093u ||
        dungeon->raw_map_data_base < 4 || dungeon->raw_size < 4 ||
        dungeon->raw_data[2] != 0x30u || dungeon->raw_data[3] != 0x93u)
        return 0;
    return dungeon->raw_map_data_base <= dungeon->raw_size &&
        (uint32_t)(dungeon->raw_size - dungeon->raw_map_data_base) ==
            dungeon->raw_map_data_byte_count + 2u;
}

int dm2_v1_viewport_g1_stair_tile_type(int square_bytes, int raw)
{
    /* SKWINSPX skguivwp.cpp:2660-2672, SUMMARIZE_STONE_ROOM
     * case 3. Bit 3 selects the axis later in DRAW_DUNGEON_TILES. */
    if (square_bytes != 1 || raw < 0 || raw > 255 || (raw >> 5) != 3)
        return -1;
    return (raw & 4) ? DM2_SQUARE_STAIRS_DOWN : DM2_SQUARE_STAIRS_UP;
}

int dm2_v1_viewport_project_map_to_sprite(
    int map_x,
    int map_y,
    int party_dir,
    int party_x,
    int party_y,
    DM2_V1_ViewportSpritePlacement *out)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    static const int y_by_depth[4] = { 98, 84, 72, 62 };
    static const int lateral_step_by_depth[4] = { 48, 40, 30, 22 };
    const int center_x = 112;
    int dir;
    int right;
    int rel_x;
    int rel_y;
    int forward;
    int lateral;
    int depth;

    if (!out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    dir = party_dir & 3;
    right = (dir + 1) & 3;
    rel_x = map_x - party_x;
    rel_y = map_y - party_y;
    forward = rel_x * dx[dir] + rel_y * dy[dir];
    lateral = rel_x * dx[right] + rel_y * dy[right];

    if (forward < 1 || forward > 4 || lateral < -2 || lateral > 2) {
        return 0;
    }

    /* skproject/SKWIN renders missiles and creature-carried map chips through
     * the visible cell order before DRAW_MAP_CHIP scales the selected sprite.
     * This helper owns Firestaff's bounded first-person placement contract for
     * those runtime-produced map-coordinate overlays. */
    depth = forward - 1;
    out->visible = 1;
    out->depth = depth;
    out->screen_x = center_x + lateral * lateral_step_by_depth[depth];
    out->screen_y = y_by_depth[depth];
    return 1;
}

int dm2_v1_viewport_static_object_cell_for_map(
    int map_x,
    int map_y,
    int party_dir,
    int party_x,
    int party_y,
    int *out_cell,
    int *out_pass)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    /* Inverse of SKProject dm2data.cpp::table1d6ad0. Keep all source cells
     * addressable here, including the ±2 lanes that have no DM2_ViewSquare;
     * individual source draw plans apply their own cell eligibility. */
    int dir;
    int right;
    int rel_x;
    int rel_y;
    int forward;
    int lateral;
    int cell = -1;
    int pass;

    if (out_cell) *out_cell = -1;
    if (out_pass) *out_pass = -1;
    dir = party_dir & 3;
    right = (dir + 1) & 3;
    rel_x = map_x - party_x;
    rel_y = map_y - party_y;
    forward = rel_x * dx[dir] + rel_y * dy[dir];
    lateral = rel_x * dx[right] + rel_y * dy[right];

    if (forward < 0 || forward > 4 || lateral < -3 || lateral > 3) {
        return 0;
    }
    for (int candidate = 0; candidate < 23; ++candidate) {
        if (s_dm2_source_forward_by_cell[candidate] == forward &&
            s_dm2_source_lateral_by_cell[candidate] == lateral) {
            cell = candidate;
            break;
        }
    }
    if (cell < 0) return 0;
    /* SKProject c_gui_vp.cpp:5416 draws the party square after the twenty
     * table1d7029 cells. Cell zero therefore owns source pass 20. */
    pass = cell == 0 ? 20 :
        dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
    if (pass < 0) return 0;
    if (out_cell) *out_cell = cell;
    if (out_pass) *out_pass = pass;
    return 1;
}

/* DRAW_ITEM (c_gui_vp.cpp:2193-2206) treats only containers of type 0 to 7
 * as chests, which can stand open and are mirrored.  A bag is like any other
 * thing. */
int dm2_v1_viewport_static_object_kind(int category, int item_type)
{
    return category == 0x14 && item_type >= 8 ? 0x15 : category;
}

int dm2_v1_viewport_static_object_source_plan(
    int source_cell, int source_pass, int item_category,
    int object_direction, int container_open, int draw_slot,
    int view_dir,
    uint16_t record_list_ordinal, uint32_t visibility_mask_5x5,
    DM2_V1_StaticObjectSourcePlan *out)
{
    /* skproject SkGlobal.cpp glbTabYAxisDistance (_4976_412d) for cells
     * 0..15.  DRAW_PUT_DOWN_ITEM returns early when the distance exceeds 3,
     * so D4 cells (16..22) never draw static objects. */
    static const int8_t y_distance_by_cell[16] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3
    };
    /* skproject SkGlobal.cpp glbTabXAxisDistance (_4976_4116) for cells
     * 0..15; DRAW_ITEM consumes it for the chest mirror rule (bp08). */
    static const int8_t x_distance_by_cell[16] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2, 0, -1, 1, -2, 2
    };
    static const uint8_t position_5x5_by_direction[4] = { 6, 8, 18, 16 };
    /* skproject SkGlobal.cpp _4976_418e rows 0..3 (distance stretch). */
    static const uint8_t stretch_by_distance[17] = {
        0x60, 0x57, 0x4e, 0x47, 0x40, 0x3a, 0x34, 0x2f, 0x2b,
        0x27, 0x23, 0x1f, 0x1c, 0x1a, 0x17, 0x15, 0x13
    };
    static const int8_t slot_delta[8] = { 0, 1, 2, 3, 0, -3, -2, -1 };
    static const uint8_t slot_axis[16][2] = {
        { 2, 5 }, { 0, 6 }, { 5, 7 }, { 3, 0 },
        { 7, 1 }, { 1, 2 }, { 6, 3 }, { 3, 3 },
        { 5, 5 }, { 2, 6 }, { 7, 7 }, { 1, 0 },
        { 3, 1 }, { 6, 2 }, { 1, 3 }, { 5, 3 }
    };
    int position_5x5;
    int y_distance;
    int vertical_row;
    int relative_direction;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    /* Cell 0 is SKProject c_gui_vp.cpp:5416's late player-tile pass; D4
     * cells 16..22 remain beyond DRAW_PUT_DOWN_ITEM's distance guard. */
    if (source_cell < 0 || source_cell > 15 ||
        source_pass != (source_cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(source_cell)) ||
        (item_category < 0x10 || item_category > 0x15) ||
        draw_slot < 0 || draw_slot >= 16) {
        return 0;
    }

    /* SKWIN/SkWinCore.cpp DRAW_ITEM (tt == 0) anchors the object at
     * QUERY_OBJECT_5x5_POS(rl, _4976_5aa0), the record direction rotated into
     * view space.  For the four corner anchors of _4976_4a04 that rotation is
     * exactly _4976_4a04[(object_direction - view_dir) & 3]. */
    relative_direction = (object_direction - view_dir) & 3;
    position_5x5 = position_5x5_by_direction[relative_direction];
    /* DRAW_STATIC_OBJECT visits only fifteen positions for source cell 0.
     * Reject a hidden anchor before it can enter the fallback draw order. */
    if (dm2_v1_viewport_static_object_display_index(
            source_cell, position_5x5) < 0)
        return 0;
    y_distance = y_distance_by_cell[source_cell];
    vertical_row = 4 - position_5x5 / 5;
    if (vertical_row < 1 || vertical_row > 3) {
        return 0;
    }

    /* DRAW_STATIC_OBJECT filters by its source-owned 5x5 visibility mask before
     * calling DRAW_PUT_DOWN_ITEM.  The caller supplies the mask from the runtime
     * record scan; a zero mask or a missing position bit keeps the plan
     * evidence-only and fail-closed until real game data is available. */
    out->source_cell = source_cell;
    out->source_pass = source_pass;
    out->position_5x5 = position_5x5;
    out->clip_rect_id = 0x8000 | (5000 + source_cell * 25 + position_5x5);
    out->y_distance = y_distance;
    /* SKULLWIN/c_gui_vp.cpp DM2_DRAW_ITEM reads the byte at
     * 1 + 4 * distance + row, so the back row continues into the next
     * distance and is drawn smaller than the front row. */
    out->stretch_factor64 =
        stretch_by_distance[1 + 4 * y_distance + vertical_row];
    out->image_field = (item_category == 0x14 && container_open) ? 4 : 0;
    /* SKWIN/SkWinCore.cpp DRAW_ITEM bp08: a chest mirrors when the cell's
     * x-axis distance is 0 and the anchor sits right of centre (bp16 > 2), or
     * unconditionally when the cell is on the right side (bp14 == 1).  Left
     * and far-side cells never mirror through this rule. */
    out->flip_mirror = item_category == 0x14 &&
        ((x_distance_by_cell[source_cell] == 0 && position_5x5 % 5 > 2) ||
         x_distance_by_cell[source_cell] == 1);
    /* SKWIN/SkWinCore.cpp DRAW_ITEM lines 23961-23966 and QUERY_TEMP_PICST:
     * yy accumulates _4976_41de[_4976_41b0[vv][0]] and becomes the offx added
     * to the GDAT image x-offset (ExtendedPicture.w28); si accumulates
     * _4976_41de[_4976_41b0[vv][1]] and becomes the offy added to the
     * y-offset (w30).  DME.h:1829-1830 names w28 x-offset and w30 y-offset. */
    out->slot_x_offset = slot_delta[slot_axis[draw_slot][0]];
    out->slot_y_offset = slot_delta[slot_axis[draw_slot][1]];
    out->object_direction = object_direction & 3;
    out->record_list_ordinal = record_list_ordinal;
    out->draw_slot = (uint8_t)draw_slot;
    out->visibility_mask_5x5 = visibility_mask_5x5;
    return 1;
}

int dm2_v1_viewport_possession_slot_placement(
    const DM2_V1_ViewportSpritePlacement *base,
    int possession_slot,
    DM2_V1_ViewportSpritePlacement *out)
{
    int slot;

    if (!base || !out || !base->visible) {
        if (out) memset(out, 0, sizeof(*out));
        return 0;
    }
    slot = possession_slot;
    if (slot < 0) {
        slot = 0;
    }
    *out = *base;
    /* skproject walks Creature::possession in chain order and draws each
     * dbWeapon..dbMiscellaneous_item as a separate map-chip overlay.  The
     * bounded Firestaff bridge keeps stable per-slot separation until the
     * exact source placement table is fully decoded. */
    out->screen_x = base->screen_x + slot * 6;
    out->screen_y = base->screen_y + slot * 4;
    return 1;
}

int dm2_v1_viewport_calc_stretched_size(int value, int factor64)
{
    /* skproject/SKWIN/SkWinCore.cpp CALC_STRETCHED_SIZE:
     * (i16(val * fact64) + (fact64 >> 1)) >> 6. */
    return (int)(((int16_t)(value * factor64) + (factor64 >> 1)) >> 6);
}

int dm2_v1_viewport_rotate_5x5_pos(int pos5x5, int dir)
{
    int x;
    int y;
    int tmp;

    if (pos5x5 < 0 || pos5x5 > 24) {
        return -1;
    }
    x = (pos5x5 % 5) - 2;
    y = (pos5x5 / 5) - 2;
    switch (dir & 3) {
    case 1:
        tmp = x;
        x = y;
        y = -tmp;
        break;
    case 2:
        x = -x;
        y = -y;
        break;
    case 3:
        tmp = x;
        x = -y;
        y = tmp;
        break;
    default:
        break;
    }
    return x + ((y + 2) * 5) + 2;
}

int dm2_v1_viewport_creature_blit_rect_id(int cell_pos,
                                          int pos5x5,
                                          int dir)
{
    int rotated = dm2_v1_viewport_rotate_5x5_pos(pos5x5, dir);

    /* SKProject DM2_DRAW_DUNGEON_TILES passes the actual visible-cell index
     * (table1d7029 values 0..20) to QUERY_CREATURE_BLIT_RECTI. The earlier
     * 0..3 restriction only covered the near Rect14 item subset and silently
     * rejected valid creature clip rectangles at the other view cells. */
    if (cell_pos < 0 || cell_pos > 22 || pos5x5 < 0 || pos5x5 > 24 ||
        dir < 0 || dir > 3 || rotated < 0) {
        return -1;
    }
    /* skproject/SKWIN/SkWinCore.cpp QUERY_CREATURE_BLIT_RECTI returns
     * ROTATE_5x5_POS(pos, dir) + cellPos * 25 + 5000. */
    return rotated + (cell_pos * 25) + 5000;
}

int dm2_v1_viewport_object_5x5_pos(int object_direction, int view_dir)
{
    /* skproject/SKWIN/SkWinCore.cpp QUERY_OBJECT_5x5_POS: dbWeapon ..
     * dbMiscellaneous_item records anchor at _4976_4a04[Dir()] rotated by the
     * view direction (_4976_5aa0).  _4976_4a04 = {6, 8, 18, 16} (n,e,s,w). */
    static const uint8_t anchor_by_direction[4] = { 6, 8, 18, 16 };

    if (object_direction < 0 || view_dir < 0) {
        return -1;
    }
    return dm2_v1_viewport_rotate_5x5_pos(
        anchor_by_direction[object_direction & 3], view_dir & 3);
}

uint32_t dm2_v1_viewport_static_object_visibility_bit(int object_direction,
                                                      int view_dir)
{
    /* skproject/SKWIN/SkWinCore.cpp line 45370:
     * (*_4976_5be2)[cellPos] |= U32(1) << QUERY_OBJECT_5x5_POS(record, view);
     * DRAW_STATIC_OBJECT tests this bit before DRAW_PUT_DOWN_ITEM. */
    int pos = dm2_v1_viewport_object_5x5_pos(object_direction, view_dir);

    if (pos < 0 || pos > 24) {
        return 0u;
    }
    return 1u << (unsigned)pos;
}

int dm2_v1_viewport_dir_from_5x5_pos(int pos5x5)
{
    /* skproject/SKWIN/SkWinCore.cpp DIR_FROM_5x5_POS. */
    switch (pos5x5) {
    case 6:  return 0; /* north west */
    case 8:  return 1; /* north east */
    case 18: return 2; /* south east */
    case 16: return 3; /* south west */
    case 12: return 4; /* center */
    default: return -1;
    }
}

int dm2_v1_viewport_static_object_display_order(int cell_pos,
                                                uint8_t out_order[25])
{
    /* skproject/SKWIN/SkWinCore.cpp DRAW_STATIC_OBJECT lines 47160-47174 and
     * SkGlobal.cpp tlbDisplayOrderLeft/_4976_439a, tlbDisplayOrderRight/
     * _4976_43b3, tlbDisplayOrderCenter/_4976_43cc.  The order is selected by
     * the sign of glbTabXAxisDistance[cell_pos]; cell 0 iterates only the
     * first 15 entries. */
    static const uint8_t order_left[25] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
        13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24
    };
    static const uint8_t order_right[25] = {
        4, 3, 2, 1, 0, 9, 8, 7, 6, 5, 14, 13, 12,
        11, 10, 19, 18, 17, 16, 15, 24, 23, 22, 21, 20
    };
    static const uint8_t order_center[25] = {
        0, 4, 1, 3, 2, 5, 9, 6, 8, 7, 10, 14, 11,
        13, 12, 15, 19, 16, 18, 17, 20, 24, 21, 23, 22
    };
    /* skproject SkGlobal.cpp glbTabXAxisDistance (_4976_4116) cells 0..15;
     * DRAW_STATIC_OBJECT rejects cells above 15 before any order lookup. */
    static const int8_t x_axis_by_cell[16] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2, 0, -1, 1, -2, 2
    };
    const uint8_t *order;
    int count;

    if (!out_order || cell_pos < 0 || cell_pos > 15) {
        return 0;
    }
    if (x_axis_by_cell[cell_pos] < 0) {
        order = order_left;
    } else if (x_axis_by_cell[cell_pos] > 0) {
        order = order_right;
    } else {
        order = order_center;
    }
    count = (cell_pos == 0) ? 15 : 25;
    memcpy(out_order, order, (size_t)count);
    return count;
}

int dm2_v1_viewport_static_object_draw_positions(
    int cell_pos, uint32_t visibility_mask_5x5, uint8_t out_positions[25])
{
    /* skproject/SKWIN/SkWinCore.cpp DRAW_STATIC_OBJECT lines 47174-47190:
     * walk the source display order and keep the positions whose
     * visibility-mask bit is set; each survivor fires DRAW_PUT_DOWN_ITEM. */
    uint8_t order[25];
    int count;
    int kept = 0;
    int i;

    if (!out_positions) {
        return 0;
    }
    count = dm2_v1_viewport_static_object_display_order(cell_pos, order);
    for (i = 0; i < count; ++i) {
        if ((visibility_mask_5x5 & (1u << order[i])) != 0u) {
            out_positions[kept++] = order[i];
        }
    }
    return kept;
}

int dm2_v1_viewport_creature_occupancy_5x5(int anchor5x5,
                                           int creature_dir,
                                           int party_dir)
{
    /* skproject/SKWIN/SkWinCore.cpp QUERY_CREATURE_5x5_POS: a creature whose
     * info slot is 0xff centres at 12; otherwise its 5x5 anchor rotates by
     * (party_dir - creature_dir) & 3. */
    if (anchor5x5 == 0xff) {
        return 12;
    }
    if (anchor5x5 < 0 || anchor5x5 > 24 || creature_dir < 0 ||
        party_dir < 0) {
        return -1;
    }
    return dm2_v1_viewport_rotate_5x5_pos(
        anchor5x5, (party_dir - creature_dir) & 3);
}

int dm2_v1_viewport_occupancy_grid_coords(int cell_pos,
                                          int pos5x5,
                                          int *out_x,
                                          int *out_y)
{
    /* skproject/SKWIN/SkWinCore.cpp DRAW_STATIC_OBJECT lines 47179-47185:
     * the _4976_5aa4 grid coordinate of display position bp08 is
     * (_4976_43f5[cell][0] + _4976_4415[bp08][0],
     *  _4976_43f5[cell][1] - _4976_4415[bp08][1]) and _4976_4415 is the
     * identity (pos % 5, pos / 5) split.  SkGlobal.cpp _4976_43f5 cells 0-15. */
    static const uint8_t grid_base[16][2] = {
        { 8, 4 }, { 4, 4 }, { 12, 4 }, { 8, 8 },
        { 4, 8 }, { 12, 8 }, { 8, 12 }, { 4, 12 },
        { 12, 12 }, { 0, 12 }, { 16, 12 }, { 8, 16 },
        { 4, 16 }, { 12, 16 }, { 0, 16 }, { 16, 16 }
    };

    if (!out_x || !out_y || cell_pos < 0 || cell_pos > 15 ||
        pos5x5 < 0 || pos5x5 > 24) {
        return 0;
    }
    *out_x = grid_base[cell_pos][0] + pos5x5 % 5;
    *out_y = grid_base[cell_pos][1] - pos5x5 / 5;
    return 1;
}

int dm2_v1_viewport_static_object_display_index(int cell_pos,
                                                int pos5x5)
{
    uint8_t order[25];
    int count = dm2_v1_viewport_static_object_display_order(cell_pos, order);

    for (int i = 0; i < count; ++i) {
        if (order[i] == pos5x5) {
            return i;
        }
    }
    return -1;
}

static int dm2_v1_indoor_live_missile_event_before(
    const DM2_V1_IndoorLiveMissileEvent *a,
    const DM2_V1_IndoorLiveMissileEvent *b)
{
    if (a->source_pass != b->source_pass)
        return a->source_pass < b->source_pass;
    if (a->display_index != b->display_index)
        return a->display_index < b->display_index;
    return a->live.source.chain_ordinal < b->live.source.chain_ordinal;
}

/* SKProject skguivwp.cpp::DM2_DRAW_DUNGEON_TILES sets skip00964 (and thus
 * calls DRAW_STATIC_OBJECT) only for these normalized 5-bit tile types.
 * The party square is handled by the separate DRAW_PLAYER_TILE pass. */
static int dm2_v1_indoor_source_static_object_tile(int tile_type)
{
    return (tile_type >= 1 && tile_type <= 5) || tile_type == 16 ||
           tile_type == 18 || tile_type == 19;
}

int dm2_v1_viewport_build_indoor_live_missile_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_IndoorLiveMissilePlan *out_plan)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    DM2_V1_G1VisibleMapCell visible_cells[20];
    DM2_V1_G1VisibleMapCell center_cell;
    DM2_V1_RuntimeVisibleMissileSnapshot snapshots[
        DM2_V1_MAX_INDOOR_LIVE_MISSILES];
    DM2_V1_RuntimeVisibleMissileSnapshot center_snapshots[
        DM2_V1_MAX_INDOOR_LIVE_MISSILES];
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    size_t visible_count = 0u;
    size_t snapshot_count = 0u;
    size_t center_count = 0u;
    int map;
    int dir;

    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!s) return 0;
    out_plan->valid = 1;
    if (s->is_outdoor) return 1;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader) {
        out_plan->valid = 0;
        return 0;
    }
    map = s->dungeon_level;
    if (map < 0 || map >= dungeon->level_count ||
        dungeon->level_widths[map] <= 0 ||
        dungeon->level_heights[map] <= 0) {
        out_plan->valid = 0;
        return 0;
    }
    dir = s->party_dir & 3;

    /* SKProject DRAW_DUNGEON_TILES source walk. DRAW_STATIC_OBJECT rejects
     * cells >15 and table1d6dd3 rejects cells 9 and 10. */
    for (size_t i = 0u; i < sizeof(s_dm2_draw_dungeon_tiles_cells); ++i) {
        int cell = s_dm2_draw_dungeon_tiles_cells[i];
        int map_x;
        int map_y;
        int tile_type;
        if (cell > 15 || !s_dm2_static_object_cell_enabled[cell]) continue;
        map_x = s->party_x + dx[dir] *
            s_dm2_source_forward_by_cell[cell] -
            dy[dir] * s_dm2_source_lateral_by_cell[cell];
        map_y = s->party_y + dy[dir] *
            s_dm2_source_forward_by_cell[cell] +
            dx[dir] * s_dm2_source_lateral_by_cell[cell];
        if (map_x < 0 || map_y < 0 ||
            map_x >= dungeon->level_widths[map] ||
            map_y >= dungeon->level_heights[map]) continue;
        tile_type = dm2_v1_dungeon_get_square_type(
            dungeon, map, map_x, map_y);
        if (tile_type < 0 ||
            !dm2_v1_indoor_source_static_object_tile(tile_type)) continue;
        visible_cells[visible_count].x = (int16_t)map_x;
        visible_cells[visible_count].y = (int16_t)map_y;
        ++visible_count;
    }
    memset(snapshots, 0, sizeof(snapshots));
    for (size_t i = 0u; i < visible_count; ++i) {
        DM2_V1_RuntimeVisibleMissileSnapshot cell_snapshots[
            DM2_V1_MAX_INDOOR_LIVE_MISSILES];
        size_t cell_count = 0u;
        if (!dm2_v1_runtime_snapshot_visible_missile_chains(
                map, &visible_cells[i], 1u, (uint8_t)dir,
                cell_snapshots, DM2_V1_MAX_INDOOR_LIVE_MISSILES,
                &cell_count)) {
            /* A malformed chain in one visible cell must not suppress a
             * valid missile in another cell. The lower snapshot remains
             * atomic; expose the skipped cell as a partial viewport plan. */
            out_plan->partial = 1;
            continue;
        }
        if (cell_count > DM2_V1_MAX_INDOOR_LIVE_MISSILES - snapshot_count) {
            out_plan->valid = 0;
            return 0;
        }
        memcpy(snapshots + snapshot_count, cell_snapshots,
               cell_count * sizeof(*snapshots));
        snapshot_count += cell_count;
    }

    /* DM2_DRAW_PLAYER_TILE calls the center-cell static-object pass after
     * all 20 table1d7029 cells, so it is queried separately and assigned the
     * final painter pass rather than appended to the source table. */
    center_cell.x = (int16_t)s->party_x;
    center_cell.y = (int16_t)s->party_y;
    memset(center_snapshots, 0, sizeof(center_snapshots));
    if (!dm2_v1_runtime_snapshot_visible_missile_chains(
            map, &center_cell, 1u, (uint8_t)dir, center_snapshots,
            DM2_V1_MAX_INDOOR_LIVE_MISSILES - snapshot_count,
            &center_count) ||
        snapshot_count + center_count > DM2_V1_MAX_INDOOR_LIVE_MISSILES) {
        out_plan->valid = 0;
        return 0;
    }
    for (size_t i = 0u; i < center_count; ++i)
        snapshots[snapshot_count + i] = center_snapshots[i];
    snapshot_count += center_count;

    for (size_t i = 0u; i < snapshot_count; ++i) {
        const DM2_V1_RuntimeVisibleMissileSnapshot *live = &snapshots[i];
        DM2_V1_IndoorLiveMissileEvent event;
        DM2_V1_G1DirectMissileReceipt missile_receipt;
        int source_cell;
        int source_pass;
        int display_index;
        memset(&event, 0, sizeof(event));
        if (live->source.x == s->party_x &&
            live->source.y == s->party_y) {
            source_cell = 0;
            source_pass = 20;
        } else if (!dm2_v1_viewport_static_object_cell_for_map(
                       live->source.x, live->source.y, dir,
                       s->party_x, s->party_y,
                       &source_cell, &source_pass) ||
                   source_cell > 15 ||
                   !s_dm2_static_object_cell_enabled[source_cell]) {
            out_plan->partial = 1;
            continue;
        }
        display_index = dm2_v1_viewport_static_object_display_index(
            source_cell, live->source.view_position_5x5);
        if (display_index < 0) continue;
        if (!live->timer_valid) out_plan->partial = 1;
        event.live = *live;
        if (!dm2_v1_runtime_live_missile_selector_receipt(
                live->source.object_id, &missile_receipt,
                &event.selector) ||
            !missile_receipt.valid ||
            missile_receipt.object_id != live->source.object_id ||
            !event.selector.valid || !event.selector.identity_hash ||
            event.selector.missile_object_id != live->source.object_id) {
            /* SKProject c_gui_vp.cpp::DM2_DRAW_FLYING_ITEM resolves the
             * linked object's class and image selector before either the
             * TEMP_PICST or DRAW_ITEM route. An unresolved DB14 is not a
             * source draw call; omit it and expose the incomplete chain. */
            out_plan->partial = 1;
            continue;
        }
        event.source_cell = (int16_t)source_cell;
        event.source_pass = (int16_t)source_pass;
        event.display_index = (int16_t)display_index;
        if (out_plan->event_count >=
                (int)DM2_V1_MAX_INDOOR_LIVE_MISSILES) {
            out_plan->valid = 0;
            out_plan->event_count = 0;
            return 0;
        }
        out_plan->events[out_plan->event_count++] = event;
    }

    for (int i = 1; i < out_plan->event_count; ++i) {
        DM2_V1_IndoorLiveMissileEvent event = out_plan->events[i];
        int j = i;
        while (j > 0 && dm2_v1_indoor_live_missile_event_before(
                   &event, &out_plan->events[j - 1])) {
            out_plan->events[j] = out_plan->events[j - 1];
            --j;
        }
        out_plan->events[j] = event;
    }
    return 1;
}

int dm2_v1_viewport_build_indoor_live_missile_draw_plan(
    const DM2_V1_IndoorLiveMissilePlan *missile_plan,
    const uint8_t creature_draw_success[
        DM2_V1_INDOOR_STATIC_OBJECT_PASS_COUNT]
        [DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT],
    DM2_V1_IndoorLiveMissileDrawPlan *out_plan)
{
    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!missile_plan || !missile_plan->valid || !creature_draw_success ||
        missile_plan->event_count < 0 ||
        missile_plan->event_count > (int)DM2_V1_MAX_INDOOR_LIVE_MISSILES) {
        return 0;
    }
    out_plan->valid = 1;
    out_plan->partial = missile_plan->partial;

    for (int i = 0; i < missile_plan->event_count; ++i) {
        const DM2_V1_IndoorLiveMissileEvent *event =
            &missile_plan->events[i];
        int expected_pass;
        if (event->source_cell < 0 || event->source_cell > 15 ||
            event->source_pass < 0 ||
            event->source_pass >= DM2_V1_INDOOR_STATIC_OBJECT_PASS_COUNT ||
            event->live.source.view_position_5x5 > 24u ||
            !event->selector.valid || !event->selector.identity_hash ||
            event->selector.missile_object_id !=
                event->live.source.object_id) {
            out_plan->valid = 0;
            out_plan->event_count = 0;
            return 0;
        }
        expected_pass = event->source_cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                event->source_cell);
        if (expected_pass != event->source_pass ||
            dm2_v1_viewport_static_object_display_index(
                event->source_cell,
                event->live.source.view_position_5x5) !=
                event->display_index) {
            out_plan->valid = 0;
            out_plan->event_count = 0;
            return 0;
        }
        if (i > 0) {
            const DM2_V1_IndoorLiveMissileEvent *previous =
                &missile_plan->events[i - 1];
            if (event->source_pass < previous->source_pass ||
                (event->source_pass == previous->source_pass &&
                 (event->display_index < previous->display_index ||
                  (event->display_index == previous->display_index &&
                   event->live.source.chain_ordinal <
                       previous->live.source.chain_ordinal)))) {
                out_plan->valid = 0;
                out_plan->event_count = 0;
                return 0;
            }
        }
    }

    /* SKProject commit 2c59a2c5a7978923ff5c822c15c3479e4d448493,
     * SKWINSPX/src/v5/skguivwp.cpp::DM2_DRAW_STATIC_OBJECT lines 4365-4418:
     * walk one of three display-order tables per source cell. After an
     * accepted creature draw, scan the preceding seven iterations in
     * ascending order, test the missile mask by 5x5 position, then test the
     * current slot. The live G1 chain receipt supplies the mask's DB14
     * positions without consulting the legacy projectile drain. */
    for (int pass = 0;
         pass < DM2_V1_INDOOR_STATIC_OBJECT_PASS_COUNT; ++pass) {
        int cell = -1;
        uint8_t order[DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT];
        int slot_count;
        uint32_t missile_mask = 0u;
        for (int i = 0; i < missile_plan->event_count; ++i) {
            const DM2_V1_IndoorLiveMissileEvent *event =
                &missile_plan->events[i];
            if (event->source_pass != pass) continue;
            if (cell < 0) cell = event->source_cell;
            else if (cell != event->source_cell) {
                out_plan->valid = 0;
                out_plan->event_count = 0;
                return 0;
            }
            missile_mask |= 1u << event->live.source.view_position_5x5;
        }
        if (cell < 0) continue;
        slot_count = dm2_v1_viewport_static_object_display_order(
            cell, order);
        if (slot_count <= 0) {
            out_plan->partial = 1;
            continue;
        }
        if (slot_count > DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT) {
            out_plan->valid = 0;
            out_plan->event_count = 0;
            return 0;
        }

        for (int slot_index = 0; slot_index < slot_count; ++slot_index) {
            const uint8_t current_position = order[slot_index];
            /* The source subtracts seven into an unsigned 16-bit index.
             * Slots below seven wrap and therefore skip the replay loop. */
            if (slot_index >= 7 && creature_draw_success[pass][slot_index]) {
                int first_replay = slot_index - 7;
                for (int replay = first_replay; replay < slot_index; ++replay) {
                    const uint8_t position = order[replay];
                    if ((missile_mask & (1u << position)) == 0u) continue;
                    for (int i = 0; i < missile_plan->event_count; ++i) {
                        const DM2_V1_IndoorLiveMissileEvent *missile =
                            &missile_plan->events[i];
                        DM2_V1_IndoorLiveMissileDrawEvent *draw;
                        if (missile->source_pass != pass ||
                            missile->live.source.view_position_5x5 != position)
                            continue;
                        if (out_plan->event_count >=
                            (int)DM2_V1_MAX_INDOOR_LIVE_MISSILE_DRAWS) {
                            out_plan->valid = 0;
                            out_plan->event_count = 0;
                            return 0;
                        }
                        draw = &out_plan->events[out_plan->event_count++];
                        draw->missile_event_index = (uint16_t)i;
                        draw->source_pass = (int16_t)pass;
                        /* The replay call occurs after the current creature
                         * slot; replay_slot_index identifies the older
                         * missile position being revisited. */
                        draw->display_index = (int16_t)slot_index;
                        draw->draw_kind =
                            DM2_V1_INDOOR_LIVE_MISSILE_DRAW_CREATURE_REPLAY;
                        draw->replay_slot_index = (uint8_t)replay;
                    }
                }
            }

            if ((missile_mask & (1u << current_position)) != 0u) {
                for (int i = 0; i < missile_plan->event_count; ++i) {
                    const DM2_V1_IndoorLiveMissileEvent *missile =
                        &missile_plan->events[i];
                    DM2_V1_IndoorLiveMissileDrawEvent *draw;
                    if (missile->source_pass != pass ||
                        missile->live.source.view_position_5x5 != current_position)
                        continue;
                    if (out_plan->event_count >=
                        (int)DM2_V1_MAX_INDOOR_LIVE_MISSILE_DRAWS) {
                        out_plan->valid = 0;
                        out_plan->event_count = 0;
                        return 0;
                    }
                    draw = &out_plan->events[out_plan->event_count++];
                    draw->missile_event_index = (uint16_t)i;
                    draw->source_pass = (int16_t)pass;
                    draw->display_index = (int16_t)slot_index;
                    draw->draw_kind =
                        DM2_V1_INDOOR_LIVE_MISSILE_DRAW_CURRENT;
                    draw->replay_slot_index = (uint8_t)slot_index;
                }
            }
        }
    }
    if (missile_plan->partial) out_plan->partial = 1;
    return 1;
}

int dm2_v1_viewport_flying_item_scale64(int y_distance,
                                        int dir_from_5x5)
{
    /* skproject/SKWIN/SkWinCore.cpp DRAW_FLYING_ITEM line 47013 and
     * SkGlobal.cpp _4976_41a9 (7 entries).  A negative table index blocks
     * the source draw (`if (bp16 < 0) continue`). */
    static const uint8_t scale_by_band[7] = {
        0x40, 0x34, 0x2b, 0x23, 0x1c, 0x17, 0x13
    };
    int band = (y_distance << 1) - (dir_from_5x5 >> 1);

    if (band < 0 || band > 6) {
        return -1;
    }
    return scale_by_band[band];
}

int dm2_v1_viewport_flying_item_image_field(int frame_class,
                                            int timer_direction,
                                            int view_dir,
                                            int tile_x,
                                            int tile_y,
                                            int x_distance,
                                            int dir_from_5x5,
                                            int cls1_is_spell,
                                            int *out_flip)
{
    /* skproject/SKWIN/SkWinCore.cpp DRAW_FLYING_ITEM lines 47024-47096: the
     * _48ae_011a frame class (bp0c) selects the base field; the missile
     * timer direction parity (bp0a) picks side-on 0x0c vs front frames; the
     * tile parity (bp1e+bp20), the cell x distance (bp1c) and the direction
     * drive the mirror bits si (masked by bp06 by the caller). */
    int di = dir_from_5x5;
    int bp13;
    int si = 0;

    if (out_flip) *out_flip = 0;
    if (di < 0) return -1;
    if (frame_class == 3) {
        bp13 = 8;
    } else if ((timer_direction & 1) != (view_dir & 1)) {
        bp13 = 0xc;
        if (frame_class == 0) {
            if (di == 0 || di == 3) {
                si |= 1;
            }
            if (((tile_x + tile_y) & 1) == 0) {
                si ^= 1;
            }
        } else if (((view_dir + 1) & 3) == timer_direction) {
            si |= 1;
        }
    } else {
        if (frame_class == 0) {
            if (((tile_x + tile_y) & 1) != 0) {
                si |= 2;
                bp13 = (di < 2) ? 8 : 9;
            } else {
                bp13 = (di >= 2) ? 8 : 9;
            }
        } else if (frame_class == 2 ||
                   (frame_class == 1 && timer_direction != view_dir)) {
            bp13 = 8;
        } else {
            bp13 = 10;
        }
        if (x_distance < 1 &&
            (x_distance != 0 || (di != 1 && di != 2))) {
            si |= 1;
        }
        if ((di & 1) != 0 && cls1_is_spell) {
            si |= 2;
        }
    }
    if (out_flip) *out_flip = si;
    return bp13;
}

int dm2_v1_viewport_interface_rect14_placement(
    const uint8_t row14[14],
    int cell_pos,
    int distance_stretch_factor64,
    DM2_V1_InterfaceRect14Placement *out)
{
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!row14 || cell_pos < 0 || cell_pos > 3 ||
        row14[0] > 24u || distance_stretch_factor64 <= 0) {
        return 0;
    }

    /* skproject/SKWIN/SkWinCore.cpp QUERY_CREATURE_PICST consumes
     * _4976_5a98[row][0] as the 5x5 anchor, [1] as a signed side offset,
     * [2..5] as direction image fields, [6..9] via CALC_STRETCHED_SIZE,
     * and [10..13] as per-direction flags. */
    out->valid = 1;
    out->base_5x5 = row14[0];
    out->lateral_offset = (int8_t)row14[1];
    out->cell_pos = (uint16_t)cell_pos;
    for (int dir = 0; dir < 4; ++dir) {
        int rect_id = dm2_v1_viewport_creature_blit_rect_id(
            cell_pos, row14[0], dir);
        if (rect_id < 0) {
            memset(out, 0, sizeof(*out));
            return 0;
        }
        out->blit_rect_id[dir] = (uint16_t)rect_id;
        out->image_field[dir] = row14[2 + dir];
        out->stretch_source[dir] = row14[6 + dir];
        out->stretched_size[dir] = (uint16_t)
            dm2_v1_viewport_calc_stretched_size(row14[6 + dir],
                                                distance_stretch_factor64);
        out->flags[dir] = row14[10 + dir];
    }
    return 1;
}

int dm2_v1_viewport_enrich_static_object_source_plan_with_rect14(
    const uint8_t *rows,
    uint32_t row_count,
    uint32_t table_hash,
    int object_direction,
    int party_dir,
    DM2_V1_StaticObjectSourcePlan *plan)
{
    int expected_rect_id;
    int view_dir;
    uint32_t row_hash;
    uint32_t placement_hash;
    const uint8_t *matched;

    if (!plan || !rows || row_count == 0u || table_hash == 0u ||
        plan->source_cell < 0 || plan->source_cell > 3 ||
        plan->position_5x5 < 0 || plan->position_5x5 > 24 ||
        plan->clip_rect_id == 0) {
        return 0;
    }

    expected_rect_id = plan->clip_rect_id & 0x7fff;
    view_dir = (party_dir - object_direction) & 3;
    matched = NULL;
    for (uint32_t r = 0; r < row_count; ++r) {
        const uint8_t *row = rows + (size_t)r * 14u;
        int rect_id;

        if (row[0] > 24u) continue;
        /* The source plan stores the view-relative 5x5 anchor (already
         * rotated by object direction).  Match the Rect14 row that shares
         * that anchor; the per-direction fields are then indexed by the
         * view-relative direction. */
        if ((int)row[0] != plan->position_5x5) continue;
        rect_id = dm2_v1_viewport_creature_blit_rect_id(
            plan->source_cell, (int)row[0], 0);
        if (rect_id >= 0 && rect_id == expected_rect_id) {
            matched = row;
            break;
        }
    }
    if (!matched) return 0;

    /* SKWIN/SkWinCore.cpp DRAW_ITEM uses _4976_5a98[row][2+reldir] as the
     * image field index, [6+reldir] as the CALC_STRETCHED_SIZE source, and
     * [10+reldir] as per-direction flags (bit 0 = horizontal mirror). */
    plan->rect14_applied = 1;
    plan->rect14_image_field = matched[2 + view_dir];
    plan->rect14_scale64 = (int)matched[6 + view_dir];
    plan->rect14_lateral_offset = (int8_t)matched[1];
    plan->rect14_flip_mirror = (int)(matched[10 + view_dir] & 1u);

    row_hash = dm2_v1_wall_hash_bytes(2166136261u, matched, 14u);
    placement_hash = row_hash;
    placement_hash = dm2_v1_wall_hash_bytes(
        placement_hash, (const uint8_t *)&expected_rect_id,
        sizeof(expected_rect_id));
    placement_hash = dm2_v1_wall_hash_bytes(
        placement_hash, (const uint8_t *)&plan->rect14_scale64,
        sizeof(plan->rect14_scale64));
    placement_hash = dm2_v1_wall_hash_bytes(
        placement_hash, (const uint8_t *)&plan->rect14_flip_mirror,
        sizeof(plan->rect14_flip_mirror));
    placement_hash = dm2_v1_wall_hash_bytes(
        placement_hash, (const uint8_t *)&plan->rect14_lateral_offset,
        sizeof(plan->rect14_lateral_offset));

    plan->rect14_row_hash = row_hash ? row_hash : 1u;
    plan->rect14_placement_hash = placement_hash ? placement_hash : 1u;
    (void)table_hash; /* table provenance is carried by the caller's receipt. */
    return 1;
}

int dm2_v1_viewport_build_hud_chrome_plan(
    int is_outdoor,
    DM2_V1_HudChromeRenderPlan *out_plan)
{
    static const uint8_t icon_x[DM2_V1_HUD_ACTION_ICON_COUNT] =
        { 20, 70, 120, 170, 220 };
    const int action_y = DM2_VP_HEIGHT - DM2_VP_CHROME_BOT;
    const int panel_x = 240;

    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    out_plan->outdoor = is_outdoor ? 1 : 0;
    out_plan->top_bar_rect =
        (DM2_V1_ViewportRect){ 0, 0, DM2_VP_WIDTH, DM2_VP_CHROME_TOP };
    out_plan->top_divider_rect =
        (DM2_V1_ViewportRect){ 0, DM2_VP_CHROME_TOP, DM2_VP_WIDTH, 1 };
    out_plan->action_strip_rect =
        (DM2_V1_ViewportRect){ 0, action_y, DM2_VP_WIDTH, DM2_VP_CHROME_BOT };
    out_plan->action_divider_rect =
        (DM2_V1_ViewportRect){ 0, action_y - 1, DM2_VP_WIDTH, 1 };
    out_plan->gold_box_rect =
        (DM2_V1_ViewportRect){ DM2_VP_WIDTH - 40, action_y + 4, 36, 16 };
    out_plan->gold_coin_rect =
        (DM2_V1_ViewportRect){ out_plan->gold_box_rect.x + 2,
                               out_plan->gold_box_rect.y + 2, 12, 12 };
    out_plan->gold_label_rect =
        (DM2_V1_ViewportRect){ out_plan->gold_box_rect.x + 16,
                               out_plan->gold_box_rect.y + 3, 14, 7 };
    /* skproject SKULLWIN/c_gdatfile.cpp DM2_LOAD_GDAT_INTERFACE_00_02
     * loads interface category 1/image 0/field 7 before the runtime HUD
     * is drawn.  Firestaff keeps these as renderer-private GDAT keys so
     * the asset provider can resolve real GRAPHICS.DAT surfaces. */
    out_plan->top_bar_gdat_index =
        dm2_v1_viewport_hud_core_graphic_index(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR);
    out_plan->action_strip_gdat_index =
        dm2_v1_viewport_hud_core_graphic_index(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_STRIP);
    out_plan->gold_box_gdat_index =
        dm2_v1_viewport_hud_core_graphic_index(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_GOLD_BOX);
    out_plan->action_icon_count = DM2_V1_HUD_ACTION_ICON_COUNT;
    for (int i = 0; i < out_plan->action_icon_count; ++i) {
        DM2_V1_HudIconRender *icon = &out_plan->action_icons[i];
        icon->frame_rect =
            (DM2_V1_ViewportRect){ icon_x[i], action_y + 6, 20, 16 };
        icon->fill_rect =
            (DM2_V1_ViewportRect){ icon->frame_rect.x + 2,
                                   icon->frame_rect.y + 2, 16, 12 };
        icon->gdat_index = dm2_v1_viewport_hud_action_icon_graphic_index(i);
    }
    if (!out_plan->outdoor) {
        out_plan->portrait_separator_dark_rect =
            (DM2_V1_ViewportRect){ panel_x, DM2_VP_CHROME_TOP, 1,
                                   DM2_VP_HEIGHT - DM2_VP_CHROME_TOP -
                                       DM2_VP_CHROME_BOT };
        out_plan->portrait_separator_light_rect =
            (DM2_V1_ViewportRect){ panel_x + 1, DM2_VP_CHROME_TOP, 1,
                                   DM2_VP_HEIGHT - DM2_VP_CHROME_TOP -
                                       DM2_VP_CHROME_BOT };
        out_plan->portrait_panel_rect =
            (DM2_V1_ViewportRect){ panel_x + 2, DM2_VP_CHROME_TOP,
                                   DM2_VP_WIDTH - (panel_x + 2),
                                   DM2_VP_HEIGHT - DM2_VP_CHROME_TOP -
                                       DM2_VP_CHROME_BOT };
        out_plan->portrait_panel_gdat_index =
            dm2_v1_viewport_hud_core_graphic_index(
                DM2_V1_VIEWPORT_GFX_HUD_CORE_PORTRAIT_PANEL);
        out_plan->champion_slot_count = DM2_V1_HUD_CHAMPION_SLOT_COUNT;
        for (int slot = 0; slot < out_plan->champion_slot_count; ++slot) {
            int py = DM2_VP_CHROME_TOP + 2 + slot * 36;
            DM2_V1_HudChampionSlotRender *champ =
                &out_plan->champion_slots[slot];
            champ->frame_rect =
                (DM2_V1_ViewportRect){ panel_x + 4, py,
                                       DM2_VP_WIDTH - 8 - (panel_x + 4),
                                       28 };
            champ->fill_rect =
                (DM2_V1_ViewportRect){ panel_x + 6, py + 2,
                                       DM2_VP_WIDTH - 6 - (panel_x + 6),
                                       22 };
        }
    }
    return 1;
}

static uint8_t dm2_v1_hud_clamp_pct(int pct)
{
    if (pct < 0) {
        return 0;
    }
    if (pct > 100) {
        return 100;
    }
    return (uint8_t)pct;
}

static int dm2_v1_hud_name_marker_width(const char *name)
{
    int len = 0;
    if (!name) {
        return 0;
    }
    while (len < DM2_V1_HUD_CHAMPION_NAME_MAX && name[len]) {
        ++len;
    }
    return len * 3;
}

static DM2_V1_ViewportRect dm2_v1_hud_bar_fill(
    const DM2_V1_ViewportRect *bar,
    uint8_t pct)
{
    DM2_V1_ViewportRect fill = { 0, 0, 0, 0 };
    if (!bar || bar->w <= 0 || bar->h <= 0) {
        return fill;
    }
    fill = *bar;
    /* The authenticated DM2 status table uses 5x26 source rectangles for
     * Health/Stamina/Mana. At the 320-wide render scale these are 2x13
     * vertical bars, so their fill level is represented by height. Keep the
     * horizontal fallback bars width-scaled. */
    if (bar->h > bar->w) {
        fill.h = (bar->h * (int)dm2_v1_hud_clamp_pct((int)pct)) / 100;
    } else {
        fill.w = (bar->w * (int)dm2_v1_hud_clamp_pct((int)pct)) / 100;
    }
    return fill;
}

/* SKWINSPX/src/v5/skguidrw.cpp:198-225 calls DM2_SCALE_RECT with
 * width 10000 and the stat ratio as height. skxrect.cpp:493-525
 * anchors the resulting rectangle through the original RAW4 graph. */
static int dm2_v1_hud_stat_fill(
    const DM2_V1_ViewportState *s, int slot, int stat,
    DM2_V1_ViewportRect *bar, uint8_t pct,
    DM2_V1_ViewportRect *out)
{
    const DM2_V1_HudChampionState *hero;
    const DM2_V1_InterfaceRect *source;
    DM2_V1_InterfaceRect full, scaled;
    int height;
    uint16_t scale;

    if (!s || !bar || !out || slot < 0 ||
        slot >= DM2_V1_HUD_CHAMPION_SLOT_COUNT || stat < 0 || stat >= 3)
        return 0;
    hero = &s->hud_party.champions[slot];
    if (!hero->stat_scale_source_bound || !s->asset_profile) {
        *out = dm2_v1_hud_bar_fill(bar, pct);
        return 1;
    }
    memset(out, 0, sizeof(*out));
    scale = hero->stat_scale[stat];
    if (scale > 10000u || !s->gdat_interface_hud_layout ||
        !(s->gdat_interface_hud_layout->status_valid_mask[slot] & (1u << stat)))
        return 0;
    source = &s->gdat_interface_hud_layout->status[slot][stat];
    height = (int)((uint32_t)source->h * scale / 10000u);
    if (source->w <= 0 || source->h <= 0 || !s->asset_profile ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            (const DM2_V1_BootProfile *)s->asset_profile,
            (uint16_t)(193 + slot + stat * 4), source->w, source->h, &full))
        return 0;
    /* QUERY_BLIT_RECT already returns screen coordinates. The expanded
     * table's anchor coordinates cannot simply be halved for scaled bars. */
    *bar = (DM2_V1_ViewportRect){full.x, full.y, full.w, full.h};
    if (bar->x < 0 || bar->y < 0 || bar->w <= 0 || bar->h <= 0 ||
        bar->x + bar->w > DM2_VP_WIDTH ||
        bar->y + bar->h > DM2_VP_HEIGHT) return 0;
    if (scale == 0u) return 1;
    if (height == 0) height = 1;
    if (
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            (const DM2_V1_BootProfile *)s->asset_profile,
            (uint16_t)(193 + slot + stat * 4), source->w, height, &scaled))
        return 0;
    *out = (DM2_V1_ViewportRect){scaled.x, scaled.y, scaled.w, scaled.h};
    return out->x >= bar->x && out->y >= bar->y &&
        out->x + out->w <= bar->x + bar->w &&
        out->y + out->h <= bar->y + bar->h;
}

int dm2_v1_viewport_build_hud_chrome_plan_for_party(
    int is_outdoor,
    const DM2_V1_HudPartyState *party,
    DM2_V1_HudChromeRenderPlan *out_plan)
{
    if (!dm2_v1_viewport_build_hud_chrome_plan(is_outdoor, out_plan)) {
        return 0;
    }
    if (!party || out_plan->outdoor) {
        return 1;
    }
    for (int slot = 0; slot < out_plan->champion_slot_count; ++slot) {
        DM2_V1_HudChampionSlotRender *dst =
            &out_plan->champion_slots[slot];
        const DM2_V1_HudChampionState *src = NULL;
        int py = dst->frame_rect.y;
        int marker_w;

        if (slot < party->champion_count &&
            slot < DM2_V1_HUD_CHAMPION_SLOT_COUNT) {
            src = &party->champions[slot];
        }
        if (!src || !src->occupied) {
            continue;
        }

        dst->occupied = 1;
        dst->leader = src->leader || slot == party->leader_index;
        dst->hp_pct = dm2_v1_hud_clamp_pct((int)src->hp_pct);
        dst->stamina_pct = dm2_v1_hud_clamp_pct((int)src->stamina_pct);
        dst->mana_pct = dm2_v1_hud_clamp_pct((int)src->mana_pct);
        if (src->stat_bar_color_source_bound && src->stat_bar_color < 16u) {
            dst->stat_bar_color = src->stat_bar_color;
            dst->stat_bar_color_source_bound = 1;
        }
        /* skproject passes Champion::HeroType directly to
         * DRAW_CHAMPION_PICTURE. Do not fold it into a local ordinal. */
        dst->portrait_index = src->portrait_index;
        dst->portrait_type_source_bound = src->portrait_type_source_bound;
        dst->state_source_bound = src->state_source_bound;
        memcpy(dst->name, src->name, sizeof(dst->name));
        dst->name[DM2_V1_HUD_CHAMPION_NAME_MAX] = '\0';
        dst->leader_mark_rect =
            (DM2_V1_ViewportRect){ dst->frame_rect.x + 2, py + 3, 3, 3 };
        dst->portrait_rect =
            (DM2_V1_ViewportRect){ dst->frame_rect.x + 4, py + 4, 18, 18 };
        marker_w = dm2_v1_hud_name_marker_width(src->name);
        dst->name_marker_rect =
            (DM2_V1_ViewportRect){ dst->frame_rect.x + 26, py + 2,
                                   marker_w, marker_w > 0 ? 6 : 0 };
        dst->hp_bar_rect =
            (DM2_V1_ViewportRect){ dst->frame_rect.x + 26, py + 9, 34, 3 };
        dst->stamina_bar_rect =
            (DM2_V1_ViewportRect){ dst->frame_rect.x + 26, py + 14, 34, 3 };
        dst->mana_bar_rect =
            (DM2_V1_ViewportRect){ dst->frame_rect.x + 26, py + 19, 34, 3 };
        dst->hp_fill_rect = dm2_v1_hud_bar_fill(&dst->hp_bar_rect,
                                                dst->hp_pct);
        dst->stamina_fill_rect = dm2_v1_hud_bar_fill(&dst->stamina_bar_rect,
                                                     dst->stamina_pct);
        dst->mana_fill_rect = dm2_v1_hud_bar_fill(&dst->mana_bar_rect,
                                                  dst->mana_pct);
    }
    return 1;
}

/* ── Transparency color (ReDMCSB DEFS.H C10_COLOR_FLESH = 10)
 * Used as skip color in wall blits. ── */
/* DM2_DRAW_ICON_PICT_ENTRY without an alpha mask (c_gui_draw.cpp:58) draws
 * every color of the wooden panels and arrows, 10 too. */
#define DM2_V1_ICON_OPAQUE (-1)
#define DM2_COLOR_TRANSPARENT  10

/* ── Viewport geometry ────────────────────────────────────────────── */
#define DM2_BLACK_AREA_TOP    0
#define DM2_BLACK_AREA_H     37
#define DM2_CEILING_Y         0
#define DM2_CEILING_H        29
#define DM2_FLOOR_Y          66
#define DM2_FLOOR_H          70
#define DM2_WALL_ZONE_D3_Y   25
#define DM2_WALL_ZONE_D2_Y   20
#define DM2_WALL_ZONE_D1_Y    9
#define DM2_WALL_ZONE_D0_Y    0

/* ── Wall frame table (12 entries, D3C..D0R) ─────────────────────────
 * Derived from ReDMCSB DUNVIEW.C G0163_aauc_Graphic558_Frame_Walls[12][8]
 * (lines 575-586), same as DM1. DM2 uses the same geometry constants.
 *
 * Index mapping (DUNVIEW.C:581-594):
 *   D3C=0, D3L=1, D3R=2, D2C=3, D2L=4, D2R=5,
 *   D1C=6, D1L=7, D1R=8, D0C=9, D0L=10, D0R=11
 *
 * Frame format: { X1, X2, Y1, Y2, ByteWidth, Height, X, Y }
 * Source: DUNVIEW.C:581-594 (G0163)
 * ─────────────────────────────────────────────────────────────────── */

const DM2_WallFrame g_dm2_wall_frames[DM2_SQ_COUNT] = {
    /* D3C */ {  74, 149, 25,  75,  64,  51,  18, 0 },
    /* D3L */ {   0,  83, 25,  75,  64,  51,  32, 0 },
    /* D3R */ { 139, 223, 25,  75,  64,  51,   0, 0 },
    /* D2C */ {  60, 163, 20,  90,  72,  71,  16, 0 },
    /* D2L */ {   0,  74, 20,  90,  72,  71,  61, 0 },
    /* D2R */ { 149, 223, 20,  90,  72,  71,   0, 0 },
    /* D1C */ {  32, 191,  9, 119, 128, 111,  48, 0 },
    /* D1L */ {   0,  63,  9, 119, 128, 111, 192, 0 },
    /* D1R */ { 160, 223,  9, 119, 128, 111,   0, 0 },
    /* D0C */ {   0, 223,  0, 135, 224, 136,   0, 0 },
    /* D0L */ {   0,  31,  0, 135,  16, 136,   0, 0 },
    /* D0R */ { 192, 223,  0, 135,  16, 136,   0, 0 },
};

/* DM2 wall set index table — negative = derived offset from wall set base.
 * Source: DUNVIEW.C:140-144, G3011-G3015 (I34E section).
 * DM2 uses different set indices than DM1 (G3060 variant, lines 170-175). */
static const int16_t __attribute__((unused)) s_dm2_wall_set [12] = {
    /* D3C */ -7,   /* G3060_i_WallSet_Wall_D3C */
    /* D3L */ -8,   /* G3061_i_WallSet_Wall_D3L */
    /* D3R */ -9,   /* G3062_i_WallSet_Wall_D3R */
    /* D2C */ -10,  /* G3063_i_WallSet_Wall_D2C */
    /* D2L */ -11,  /* G3064_i_WallSet_Wall_D2L */
    /* D2R */ -12,  /* G3065_i_WallSet_Wall_D2R */
    /* D1C */ -13,  /* G3066_i_WallSet_Wall_D1C */
    /* D1L */ -14,  /* G3067_i_WallSet_Wall_D1L (DM2-specific) */
    /* D1R */ -15,  /* G3068_i_WallSet_Wall_D1R (DM2-specific) */
    /* D0C */   0,
    /* D0L */ -16,  /* G3014_i_WallSet_Wall_D0L */
    /* D0R */ -17,  /* G3015_i_WallSet_Wall_D0R */
};

/* DM2 flipped wall set — horizontally mirrored L↔R per depth group.
 * Source: DUNVIEW.C:159-168, G3049-G3059 (WallSetFlipped). */
static const int16_t __attribute__((unused)) s_dm2_wall_set_flipped [12] = {
    /* D3C */ -18,  /* G3049_i_WallSetFlipped_Wall_D3C */
    /* D3L */ -19,  /* G3050_i_WallSetFlipped_Wall_D3L */
    /* D3R */ -20,  /* G3051_i_WallSetFlipped_Wall_D3R */
    /* D2C */ -21,  /* G3052_i_WallSetFlipped_Wall_D2C */
    /* D2L */ -22,  /* G3053_i_WallSetFlipped_Wall_D2L */
    /* D2R */ -23,  /* G3054_i_WallSetFlipped_Wall_D2R */
    /* D1C */ -24,  /* G3055_i_WallSetFlipped_Wall_D1C */
    /* D1L */ -25,  /* G3056_i_WallSetFlipped_Wall_D1L */
    /* D1R */ -26,  /* G3057_i_WallSetFlipped_Wall_D1R */
    /* D0C */   0,
    /* D0L */ -27,  /* G3058_i_WallSetFlipped_Wall_D0L */
    /* D0R */ -28,  /* G3059_i_WallSetFlipped_Wall_D0R */
};

/* DM2 door frame indices.
 * Source: DUNVIEW.C:148-157, G2116-G2119, G2196.
 * Different from DM1: DM2 door frames are larger/more ornate. */
static const int16_t __attribute__((unused)) s_dm2_door_frames [6] = {
    /* Top row (D1R,D1L,D1LCR,D2R,D2L,D2LCR) */
    /* DM2 door frame indices differ from DM1 (G2116=front D0C, etc.) */
    -35,  /* G2116_DoorFrameFrontD0C (DM2: larger door frames) */
    -33,  /* G2196_DoorFrameRightD1C */
    -34,  /* G2117_DoorFrameLeftD1C */
    -32,  /* G2118_DoorFrameLeftD2C */
    -30,  /* G2119_DoorFrameLeftD3C */
    -31,  /* G21xx_DoorFrameRightD2C (DM2 extension) */
};

/* ── Internal state ───────────────────────────────────────────────── */

/* Cached wall/floor/ceiling graphic index pairs (DM2 uses -1/-2 like DM1).
 * Source: DUNVIEW.C:126-127, G2108_Floor=-1, G2109_Ceiling=-2 */
#define DM2_GRAPHIC_FLOOR   DM2_V1_VIEWPORT_GFX_FLOOR
#define DM2_GRAPHIC_CEILING DM2_V1_VIEWPORT_GFX_CEILING

int dm2_v1_viewport_scene_material_graphic_index(int graphicsset_index,
                                                  int material_field)
{
    if (graphicsset_index < 0 || graphicsset_index > 0xff ||
        (material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_FLOOR &&
         material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_CEILING)) {
        return 0;
    }
    return DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_BASE -
           (graphicsset_index << 8) - material_field;
}

int dm2_v1_viewport_scene_material_graphic_address(int gdat_index,
                                                    int *out_graphicsset_index,
                                                    int *out_material_field)
{
    int packed = DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_BASE - gdat_index;
    int material_field = packed & 0xff;
    int graphicsset_index = (packed >> 8) & 0xff;

    if (!out_graphicsset_index || !out_material_field || packed < 0 ||
        packed > 0x0f01 ||
        gdat_index > DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_BASE ||
        (material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_FLOOR &&
         material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_CEILING)) {
        return 0;
    }
    *out_graphicsset_index = graphicsset_index;
    *out_material_field = material_field;
    return 1;
}

int dm2_v1_viewport_weather_environment_graphic_index(int graphicsset_index,
                                                       int environment_field)
{
    if (graphicsset_index < 0 || graphicsset_index > 0xff ||
        environment_field < (int)DM2_V1_WEATHER_BOLT_CMD_BASE ||
        environment_field > (int)DM2_V1_WEATHER_RAIN_STORM_CMD) {
        return 0;
    }
    return DM2_V1_VIEWPORT_GFX_WEATHER_ENVIRONMENT_BASE -
           (graphicsset_index << 8) - environment_field;
}

int dm2_v1_viewport_weather_environment_graphic_address(
    int gdat_index, int *out_graphicsset_index, int *out_environment_field)
{
    int packed = DM2_V1_VIEWPORT_GFX_WEATHER_ENVIRONMENT_BASE - gdat_index;
    int environment_field = packed & 0xff;
    int graphicsset_index = (packed >> 8) & 0xff;

    if (!out_graphicsset_index || !out_environment_field || packed < 0 ||
        packed > 0xff6c ||
        gdat_index > DM2_V1_VIEWPORT_GFX_WEATHER_ENVIRONMENT_BASE ||
        environment_field < (int)DM2_V1_WEATHER_BOLT_CMD_BASE ||
        environment_field > (int)DM2_V1_WEATHER_RAIN_STORM_CMD) {
        return 0;
    }
    *out_graphicsset_index = graphicsset_index;
    *out_environment_field = environment_field;
    return 1;
}

int dm2_v1_viewport_teleporter_map_chip_graphic_index(void)
{
    return DM2_V1_VIEWPORT_GFX_TELEPORTER_MAP_CHIP;
}

int dm2_v1_viewport_floor_gfx_map_chip_graphic_index(int floor_gfx_index)
{
    if (floor_gfx_index < 0 || floor_gfx_index > 0xff) return 0;
    return DM2_V1_VIEWPORT_GFX_FLOOR_GFX_MAP_CHIP_BASE - floor_gfx_index;
}

int dm2_v1_viewport_floor_gfx_map_chip_graphic_address(
    int gdat_index, int *out_floor_gfx_index)
{
    int index = DM2_V1_VIEWPORT_GFX_FLOOR_GFX_MAP_CHIP_BASE - gdat_index;

    if (!out_floor_gfx_index || index < 0 || index > 0xff ||
        gdat_index > DM2_V1_VIEWPORT_GFX_FLOOR_GFX_MAP_CHIP_BASE) {
        return 0;
    }
    *out_floor_gfx_index = index;
    return 1;
}

int dm2_v1_viewport_wall_gfx_map_chip_graphic_index(int wall_gfx_index)
{
    if (wall_gfx_index < 0 || wall_gfx_index > 0xff) return 0;
    return DM2_V1_VIEWPORT_GFX_WALL_GFX_MAP_CHIP_BASE - wall_gfx_index;
}

int dm2_v1_viewport_wall_gfx_map_chip_graphic_address(
    int gdat_index, int *out_wall_gfx_index)
{
    int index = DM2_V1_VIEWPORT_GFX_WALL_GFX_MAP_CHIP_BASE - gdat_index;

    if (!out_wall_gfx_index || index < 0 || index > 0xff ||
        gdat_index > DM2_V1_VIEWPORT_GFX_WALL_GFX_MAP_CHIP_BASE) {
        return 0;
    }
    *out_wall_gfx_index = index;
    return 1;
}

int dm2_v1_viewport_door_map_chip_graphic_index(int door_gfx_index)
{
    if (door_gfx_index < 0 || door_gfx_index > 0xff) return 0;
    return DM2_V1_VIEWPORT_GFX_DOOR_MAP_CHIP_BASE - door_gfx_index;
}

int dm2_v1_viewport_door_map_chip_graphic_address(
    int gdat_index, int *out_door_gfx_index)
{
    int index = DM2_V1_VIEWPORT_GFX_DOOR_MAP_CHIP_BASE - gdat_index;

    if (index < 0 || index > 0xff) return 0;
    if (out_door_gfx_index) *out_door_gfx_index = index;
    return 1;
}

int dm2_v1_viewport_dialogue_box_graphic_index(void)
{
    return DM2_V1_VIEWPORT_GFX_DIALOGUE_BOX;
}

/* ── Palette color constants (ReDMCSB DEFS.H color indices) ───────── */
enum DM2_ColorIndex {
    DM2_COL_BLACK   = 0,
    DM2_COL_DKGRAY  = 1,
    DM2_COL_MIDGRAY = 7,
    DM2_COL_LTGRAY  = 8,
    DM2_COL_ORANGE  = 9,  /* SKWIN/defines.h COLOR_ORANGE */
    DM2_COL_FLESH   = 10,  /* C10_COLOR_FLESH = transparency */
    DM2_COL_WHITE   = 15,
    /* DM2 outdoor sky gradient */
    DM2_COL_SKY_DEEP = 9,
    DM2_COL_SKY_CYAN = 3,
    DM2_COL_GROUND   = 6,
};

static int dm2_v1_viewport_draw_width(const DM2_V1_ViewportState *s);
static int dm2_v1_viewport_draw_height(const DM2_V1_ViewportState *s);

static void dm2_v1_fill_rect(DM2_V1_ViewportState *s,
                             const DM2_V1_ViewportRect *rect,
                             uint8_t color)
{
    int x0;
    int y0;
    int x1;
    int y1;

    if (!s || !s->framebuffer || s->fb_stride <= 0 || !rect ||
        rect->w <= 0 || rect->h <= 0) {
        return;
    }
    x0 = rect->x < 0 ? 0 : rect->x;
    y0 = rect->y < 0 ? 0 : rect->y;
    x1 = rect->x + rect->w;
    y1 = rect->y + rect->h;
    /* RECT_7 is a real 224x136 scratch surface for the PC and FM Towns
     * dungeon pass.  Do not use the 320x200 interface bounds here: a HUD
     * rectangle clipped to those dimensions can otherwise overwrite the
     * rows after the compact page and return as repeated dungeon bands. */
    if (x1 > dm2_v1_viewport_draw_width(s)) x1 = dm2_v1_viewport_draw_width(s);
    if (y1 > dm2_v1_viewport_draw_height(s)) y1 = dm2_v1_viewport_draw_height(s);
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    for (int y = y0; y < y1; ++y) {
        memset(s->framebuffer + y * s->fb_stride + x0, color,
               (size_t)(x1 - x0));
    }
}

/* SKWIN/SkWinCore.cpp::_44c8_1aca + DRAW_GRAY_OVERLAY.  The source writes a
 * 4bpp checker pattern with nibble 0 as the overlay colour and nibble 0xf as
 * transparent, alternating the row phase.  The indexed Towns framebuffer
 * uses the mounted interface palette, so the equivalent source colour is
 * palette entry COLOR_BLACK; this is not a host opacity or flat fill. */
int dm2_v1_viewport_apply_gray_overlay_pixels(
    DM2_V1_ViewportState *s, const DM2_V1_ViewportRect *rect,
    const DM2_V1_InterfaceRect *group)
{
    uint8_t black;
    int local_x;
    int local_y;
    int phase;
    int x0;
    int y0;
    int x1;
    int y1;

    if (!s || !s->framebuffer || !rect || !group ||
        !s->gdat_interface_palette_ready || rect->w <= 0 ||
        rect->h <= 0 || group->w <= 0) return 0;
    /* DRAW_GRAY_OVERLAY computes its initial phase in the source group. */
    local_x = rect->x - group->x;
    local_y = rect->y - group->y;
    phase = (local_y ^ (local_y * group->w + local_x)) & 1;
    black = s->gdat_interface_palette16[0];
    x0 = rect->x < 0 ? 0 : rect->x;
    y0 = rect->y < 0 ? 0 : rect->y;
    x1 = rect->x + rect->w;
    y1 = rect->y + rect->h;
    if (x1 > dm2_v1_viewport_draw_width(s)) x1 = dm2_v1_viewport_draw_width(s);
    if (y1 > dm2_v1_viewport_draw_height(s)) y1 = dm2_v1_viewport_draw_height(s);
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            /* The source alternates the packed row pattern after each row.
             * Its phase belongs to the group bitmap, even when the icon
             * starts at an odd coordinate or is clipped by the framebuffer. */
            if (((phase + x - rect->x + y - rect->y) & 1) == 0) {
                s->framebuffer[y * s->fb_stride + x] = black;
            }
        }
    }
    ++s->gdat_interface_palette_consumed_count;
    return 1;
}

static void dm2_v1_apply_source_gray_overlay(
    DM2_V1_ViewportState *s, const DM2_V1_ViewportRect *rect)
{
    DM2_V1_InterfaceRect group;
    if (!s || !s->asset_profile ||
        !dm2_v1_boot_query_scale_rect(
            (const DM2_V1_BootProfile *)s->asset_profile,
            11u, 10000, 10000, &group)) return;
    (void)dm2_v1_viewport_apply_gray_overlay_pixels(s, rect, &group);
}

static int dm2_v1_render_source_sleeping_squad_overlay(DM2_V1_ViewportState *s)
{
    DM2_V1_BootExpandedRectReceipt panel;
    DM2_V1_InterfaceRect group;
    DM2_V1_ViewportRect rect;
    const DM2_V1_BootProfile *profile;
    if (!s || !s->gdat_interface_palette_ready || !s->asset_profile) return 0;
    profile = (const DM2_V1_BootProfile *)s->asset_profile;
    /* DRAW_SQUAD_POS_INTERFACE uses expanded RECT_47 in button group 2. */
    if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 47u, &panel) ||
        !panel.valid || !panel.receipt_hash ||
        panel.rect.x < 0 || panel.rect.y < 0 ||
        !dm2_v1_boot_query_scale_rect(profile, 11u, 10000, 10000, &group))
        return 0;
    rect = (DM2_V1_ViewportRect){
        panel.rect.x, panel.rect.y, panel.rect.w, panel.rect.h
    };
    return dm2_v1_viewport_apply_gray_overlay_pixels(s, &rect, &group);
}

/* ── Initialization ───────────────────────────────────────────────── */

static void dm2_v1_viewport_reset_source_click_targets(
    DM2_V1_ViewportState *s)
{
    if (!s) return;
    s->source_click_target_count = 0u;
    s->source_floor_click_target_count = 0u;
    memset(s->source_click_item_pixels, 0,
           sizeof(s->source_click_item_pixels));
    memset(s->source_floor_click_pixels, 0,
           sizeof(s->source_floor_click_pixels));
    for (int i = 0; i < DM2_V1_VIEWPORT_CLICK_TARGET_COUNT; ++i) {
        memset(&s->source_click_targets[i], 0,
               sizeof(s->source_click_targets[i]));
        s->source_click_targets[i].object_id = -1;
        s->source_click_targets[i].map_x = -1;
        s->source_click_targets[i].map_y = -1;
    }
}

/* c_events.cpp:711-945 draws each DB5..DB10 candidate and tests its alpha
 * mask before DM2_events_121e_013a can take it.  Record the same decoded
 * DRAW_ITEM pixels beside the c_rwbb entry; rectangle admission alone would
 * pick up an item through a transparent part of its image. */
static void dm2_v1_viewport_append_source_floor_item_target(
    DM2_V1_ViewportState *s, const DM2_V1_ItemRender *item,
    const DM2_V1_ItemAssetBlit *blit, const uint8_t *pixels)
{
    DM2_V1_ViewportClickTarget *target;
    DM2_V1_ViewportClickTarget *zone = NULL;
    int forward_x, forward_y, view_slot, group;
    uint16_t ordinal;
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };

    if (!s || !item || !blit || !pixels || !s->source_materials_required ||
        !item->source_static_object_admitted ||
        !(item->source_g1_weapon || item->source_g1_container ||
          item->source_g1_misc) ||
        item->object_id == 0xffffu ||
        blit->dst_rect.w <= 0 || blit->dst_rect.h <= 0 ||
        blit->frame_w <= 0 || blit->frame_h <= 0 || blit->src_stride <= 0 ||
        s->source_floor_click_target_count >= DM2_MAX_ITEMS_PER_SQ)
        return;
    forward_x = s->party_x + dx[s->party_dir & 3];
    forward_y = s->party_y + dy[s->party_dir & 3];
    if (item->map_x == s->party_x && item->map_y == s->party_y)
        view_slot = 0;
    else if (item->map_x == forward_x && item->map_y == forward_y)
        view_slot = 3;
    else
        return;
    /* SKProject c_gui_vp.cpp:3943-4002 compares each record's relative
     * direction with the 5x5 draw-slot direction, but publishes an ordinary
     * floor zone at source cell 3 only for directions 2 and 3. The static
     * source plan has already matched that record to its draw slot. */
    if (item->source_static_object_cell == 3 &&
        (((item->direction - s->party_dir) & 3) <= 1))
        return;
    {
        int blocked = 0;
        if (!dm2_v1_runtime_floor_item_creature_blocks_click(
                s->dungeon_level, item->map_x, item->map_y,
                (uint16_t)item->direction, &blocked) || blocked)
            return;
    }
    group = (view_slot == 3 ? 4 : 0) + (item->direction & 3);

    /* SKProject c_events.cpp:1404-1664 tests c_rwbb zones first, then
     * :734-970 scans every floor record and keeps the last opaque hit.
     * Multiple items share one source zone; they do not consume its 13
     * c_rwbb entries. */
    for (int i = 0; i < s->source_click_target_count; ++i) {
        DM2_V1_ViewportClickTarget *candidate = &s->source_click_targets[i];
        if (candidate->target_kind == 1u &&
            candidate->click_mask_ordinal == 0u &&
            candidate->view_slot == (uint8_t)view_slot &&
            (((uint16_t)candidate->object_id >> 14) & 3u) ==
                (unsigned)(item->direction & 3)) {
            zone = candidate;
            break;
        }
    }
    if (!zone) {
        if (s->source_click_target_count >= DM2_V1_VIEWPORT_CLICK_TARGET_COUNT)
            return;
        zone = &s->source_click_targets[s->source_click_target_count++];
        memset(zone, 0, sizeof(*zone));
        zone->x = (int16_t)blit->dst_rect.x;
        zone->y = (int16_t)blit->dst_rect.y;
        zone->w = (int16_t)blit->dst_rect.w;
        zone->h = (int16_t)blit->dst_rect.h;
        /* The first thing in a corner gets at least 14 by 11 pixels
         * (SKULLWIN/c_gui_vp.cpp:3816-3892). */
        if (blit->dst_rect.h < 15) {
            if (blit->dst_rect.h < 11) zone->h = 11;
            zone->y = (int16_t)(zone->y + blit->dst_rect.h / 2 - 7);
        }
        if (blit->dst_rect.w < 14) {
            zone->w = 14;
            zone->x = (int16_t)(zone->x + blit->dst_rect.w / 2 - 7);
        }
        zone->object_id = (int16_t)item->object_id;
        zone->view_slot = (uint8_t)view_slot;
        zone->target_kind = 1u;
    } else {
        int x0 = zone->x < blit->dst_rect.x ? zone->x : blit->dst_rect.x;
        int y0 = zone->y < blit->dst_rect.y ? zone->y : blit->dst_rect.y;
        int x1 = zone->x + zone->w > blit->dst_rect.x + blit->dst_rect.w
            ? zone->x + zone->w : blit->dst_rect.x + blit->dst_rect.w;
        int y1 = zone->y + zone->h > blit->dst_rect.y + blit->dst_rect.h
            ? zone->y + zone->h : blit->dst_rect.y + blit->dst_rect.h;
        zone->x = (int16_t)x0;
        zone->y = (int16_t)y0;
        zone->w = (int16_t)(x1 - x0);
        zone->h = (int16_t)(y1 - y0);
    }
    ordinal = (uint16_t)(s->source_floor_click_target_count + 1u);
    target = &s->source_floor_click_targets[s->source_floor_click_target_count++];
    memset(target, 0, sizeof(*target));
    target->x = (int16_t)blit->dst_rect.x;
    target->y = (int16_t)blit->dst_rect.y;
    target->w = (int16_t)blit->dst_rect.w;
    target->h = (int16_t)blit->dst_rect.h;
    target->object_id = (int16_t)item->object_id;
    target->view_slot = (uint8_t)view_slot;
    target->target_kind = 1u;
    target->click_mask_ordinal = 0u;
    target->map_x = (int16_t)item->map_x;
    target->map_y = (int16_t)item->map_y;
    for (int y = 0; y < blit->dst_rect.h; ++y) {
        int fy = blit->dst_rect.y + y;
        int sy = blit->frame_y + ((blit->flip_mirror & 2)
            ? dm2_v1_stretch_source(blit->dst_rect.h - 1 - y, blit->frame_h, blit->dst_rect.h)
            : dm2_v1_stretch_source(y, blit->frame_h, blit->dst_rect.h));
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s))
            continue;
        for (int x = 0; x < blit->dst_rect.w; ++x) {
            int fx = blit->dst_rect.x + x;
            int rx = dm2_v1_stretch_source(x, blit->frame_w, blit->dst_rect.w);
            int sx = blit->frame_x + ((blit->flip_mirror & 1)
                ? dm2_v1_stretch_source(blit->dst_rect.w - 1 - x, blit->frame_w, blit->dst_rect.w) : rx);
            if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s) ||
                sx < 0 || sy < 0 ||
                sx >= blit->src_stride) continue;
            if (blit->transparent_color >= 0 &&
                pixels[sy * blit->src_stride + sx] ==
                    (uint8_t)blit->transparent_color) continue;
            s->source_floor_click_pixels[group][fy * DM2_VP_WIDTH + fx] = ordinal;
        }
    }
}

/* A SHOP_GLASS click belongs to its rendered navigation board, which exposes
 * both stock directions even when the current merchandise image is absent.
 * Never publish a generic wall rectangle without this source surface.
 */
static void dm2_v1_viewport_append_source_shop_target(
    DM2_V1_ViewportState *s,
    const DM2_V1_WallOrnamentRender *ornament)
{
    const DM2_V1_SourceImageRender *image;
    DM2_V1_ViewportClickTarget *target;
    const uint8_t *pixels;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t ordinal;
    int width = 0, height = 0;
    int transparent;

    if (!s || !ornament || !ornament->shop_glass_pair_valid ||
        !ornament->shop_glass_render_pending || !s->source_materials_required ||
        !s->asset_loader ||
        ornament->shop_wall_actuator ==
            (uint16_t)DM2_V1_RECORD_HANDLE_NULL ||
        s->source_click_target_count >= DM2_V1_VIEWPORT_CLICK_TARGET_COUNT)
        return;
    image = &ornament->shop_navigation;
    if (!image->valid || image->dst_rect.w <= 0 || image->dst_rect.h <= 0 ||
        image->dst_rect.x < 0 || image->dst_rect.y < 0 ||
        (unsigned)image->dst_rect.x + (unsigned)image->dst_rect.w >
            (unsigned)dm2_v1_viewport_draw_width(s) ||
        (unsigned)image->dst_rect.y + (unsigned)image->dst_rect.h >
            (unsigned)dm2_v1_viewport_draw_height(s) ||
        image->src_rect.x < 0 || image->src_rect.y < 0 ||
        image->src_rect.w <= 0 || image->src_rect.h <= 0)
        return;

    pixels = dm2_v1_asset_load_image_field(
        s->asset_loader, image->category, image->index, image->field,
        &width, &height, &format);
    if (!pixels || width != image->width || height != image->height ||
        image->src_rect.x + image->src_rect.w > width ||
        image->src_rect.y + image->src_rect.h > height ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9)) {
        dm2_v1_asset_free_pixels((uint8_t *)pixels);
        return;
    }

    ordinal = (uint8_t)(s->source_click_target_count + 1u);
    target = &s->source_click_targets[s->source_click_target_count++];
    target->x = (int16_t)image->dst_rect.x;
    target->y = (int16_t)image->dst_rect.y;
    target->w = (int16_t)image->dst_rect.w;
    target->h = (int16_t)image->dst_rect.h;
    target->object_id = (int16_t)ornament->shop_wall_actuator;
    target->view_slot = (uint8_t)ornament->view_square;
    target->map_x = ornament->source_map_x;
    target->map_y = ornament->source_map_y;
    target->target_kind = 4u;
    target->click_mask_ordinal = ordinal;
    target->source_frame_y = (int16_t)image->src_rect.y;
    target->source_frame_h = (int16_t)image->src_rect.h;
    target->source_image_h = (int16_t)image->height;
    transparent = image->colorkey ? (int)image->colorkey :
        (s->gdat_scene_control_ready ? (int)s->gdat_scene_colorkey
                                     : DM2_COLOR_TRANSPARENT);

    for (int y = 0; y < image->dst_rect.h; ++y) {
        int fy = image->dst_rect.y + y;
        int sy = dm2_v1_stretch_clipped(y, image->stretch.y, height,
            image->stretch.h, (image->mirror_flip & 2u) != 0u);
        for (int x = 0; x < image->dst_rect.w; ++x) {
            int fx = image->dst_rect.x + x;
            int sx = dm2_v1_stretch_clipped(x, image->stretch.x, width,
                image->stretch.w, (image->mirror_flip & 1u) != 0u);
            if (pixels[sy * width + sx] != (uint8_t)transparent)
                s->source_click_item_pixels[fy * DM2_VP_WIDTH + fx] = ordinal;
        }
    }
    dm2_v1_asset_free_pixels((uint8_t *)pixels);
}

/* SKProject c_events.cpp creature pick path queries the front tile's depth-3
 * picture, then accepts only an opaque source pixel. Publish the exact
 * decoded creature blit so CLICK_VWPT can apply the same alpha-mask gate. */
static void dm2_v1_viewport_append_source_creature_target(
    DM2_V1_ViewportState *s, const DM2_CreatureSprite *creature,
    const DM2_V1_CreatureAssetBlit *blit, const uint8_t *pixels,
    int source_image_w)
{
    DM2_V1_ViewportClickTarget *target;
    int ordinal;
    if (!s || !creature || !blit || !pixels || !s->source_materials_required ||
        creature->source_kind != 2u || !creature->source_material_proven ||
        creature->object_id == 0u || creature->object_id == 0xffffu ||
        blit->dst_rect.w <= 0 || blit->dst_rect.h <= 0 ||
        blit->frame_w <= 0 || blit->frame_h <= 0 || blit->src_stride <= 0 ||
        s->source_click_target_count >= DM2_V1_VIEWPORT_CLICK_TARGET_COUNT)
        return;

    ordinal = (int)s->source_click_target_count;
    target = &s->source_click_targets[s->source_click_target_count++];
    target->x = (int16_t)blit->dst_rect.x;
    target->y = (int16_t)blit->dst_rect.y;
    target->w = (int16_t)blit->dst_rect.w;
    target->h = (int16_t)blit->dst_rect.h;
    target->object_id = (int16_t)creature->object_id;
    target->view_slot = 3u; /* source front-tile creature hit path */
    target->target_kind = 5u;
    target->click_mask_ordinal = (uint8_t)(ordinal + 1);
    target->source_frame_x = (int16_t)blit->frame_x;
    target->source_frame_w = (int16_t)blit->frame_w;
    target->source_image_w = (int16_t)source_image_w;
    target->source_flip_x = (uint8_t)(blit->flip_mirror & 1);
    target->map_x = creature->map_x;
    target->map_y = creature->map_y;

    for (int y = 0; y < blit->dst_rect.h; ++y) {
        int fy = blit->dst_rect.y + y;
        int sy = blit->frame_y + ((blit->flip_mirror & 2)
            ? dm2_v1_stretch_source(blit->dst_rect.h - 1 - y, blit->frame_h, blit->dst_rect.h)
            : dm2_v1_stretch_source(y, blit->frame_h, blit->dst_rect.h));
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
        for (int x = 0; x < blit->dst_rect.w; ++x) {
            int fx = blit->dst_rect.x + x;
            int rx = dm2_v1_stretch_source(x, blit->frame_w, blit->dst_rect.w);
            int sx = blit->frame_x + ((blit->flip_mirror & 1)
                ? dm2_v1_stretch_source(blit->dst_rect.w - 1 - x, blit->frame_w, blit->dst_rect.w) : rx);
            if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s) ||
                sx < 0 || sy < 0 || sx >= blit->src_stride) continue;
            if (blit->transparent_color >= 0 &&
                pixels[sy * blit->src_stride + sx] ==
                    (uint8_t)blit->transparent_color) continue;
            s->source_click_item_pixels[fy * DM2_VP_WIDTH + fx] =
                (uint8_t)(ordinal + 1);
        }
    }
}

void dm2_v1_viewport_init(DM2_V1_ViewportState *s,
                          uint8_t *framebuffer,
                          int      fb_stride)
{
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->framebuffer = framebuffer;
    s->fb_stride   = fb_stride > 0 ? fb_stride : DM2_VP_WIDTH;
    s->surface_snapshot.framebuffer = framebuffer;
    s->surface_snapshot.width = DM2_VP_WIDTH;
    s->surface_snapshot.height = DM2_VP_HEIGHT;
    s->surface_snapshot.stride = (uint16_t)s->fb_stride;
    s->surface_snapshot.resolution = 8u;
    s->surface_snapshot.generation = 1u;
    /* Position, level, weather, clock and RNG are supplied by the live
     * source-owned runtime immediately after this allocation.  Keep the
     * zeroed state unavailable until that handoff instead of carrying the
     * former Hall-of-Champions/noon fixture values. */
    s->dirty        = 1;
    s->last_hud_core_gdat_hash = 2166136261u;
    /* SKProject skguivwp.cpp::DM2_DRAW_VIEWPORT resets the first nine
     * c_rwbb entries before rendering. A newly allocated Firestaff viewport
     * has no rendered source frame, so retain the complete 13-slot shape but
     * expose zero targets and the source null ObjectID. */
    dm2_v1_viewport_reset_source_click_targets(s);

    /* Initialize all view squares to empty */
    for (int i = 0; i < DM2_SQ_COUNT; i++) {
        s->squares[i].square_type   = DM2_SQUARE_FLOOR;
        s->squares[i].flags        = DM2_SQF_NONE;
        s->squares[i].light_level  = 15;  /* full light */
        s->squares[i].door_open_pct = 0;
        s->squares[i].sprite_depth = i;   /* depth = square index */
    }

    /* Initialize sprite pools */
    s->creature_count  = 0;
    s->item_count      = 0;
    s->carried_item_present = 0;
    s->projectile_count = 0;

}

void dm2_v1_viewport_set_render_dungeon_backbuffer_only(
    DM2_V1_ViewportState *s, int enabled)
{
    if (!s) return;
    s->render_dungeon_backbuffer_only = enabled ? 1 : 0;
}

int dm2_v1_viewport_set_surface_dimensions(DM2_V1_ViewportState *s,
                                           int width, int height)
{
    if (!s || !s->surface_snapshot.framebuffer || width <= 0 || height <= 0 ||
        s->fb_stride < width || width > UINT16_MAX || height > UINT16_MAX) {
        return 0;
    }
    s->surface_snapshot.width = (uint16_t)width;
    s->surface_snapshot.height = (uint16_t)height;
    ++s->surface_snapshot.generation;
    if (!s->surface_snapshot.generation) ++s->surface_snapshot.generation;
    return 1;
}

/* SKProject skguivwp.cpp::DM2_DRAW_DEFAULT_DOOR_BUTTON appends one c_rwbb
 * entry only after drawing a source door button whose table1d6ed3 rectno is
 * 3 or 4.  Its b_0b is 4, b_0a is the rendered view cell and w_08 is -1.
 * Keep that exact metadata beside the rendered Firestaff surface; it is not
 * a permission to route 0x50 until the GAME_LOAD c_input consumer exists. */
static void dm2_v1_viewport_append_source_door_button_target(
    DM2_V1_ViewportState *s,
    const DM2_V1_DoorRender *door,
    const DM2_V1_ViewportRect *rect)
{
    DM2_V1_ViewportClickTarget *target;
    const int rectno = door
        ? dm2_v1_viewport_door_button_rectno_for_square(door->view_square)
        : 0;

    if (!s || !door || !rect || rect->w <= 0 || rect->h <= 0 ||
        (rectno != 3 && rectno != 4) ||
        s->source_click_target_count >= DM2_V1_VIEWPORT_CLICK_TARGET_COUNT) {
        return;
    }
    target = &s->source_click_targets[s->source_click_target_count++];
    target->x = (int16_t)rect->x;
    target->y = (int16_t)rect->y;
    target->w = (int16_t)rect->w;
    target->h = (int16_t)rect->h;
    target->object_id = -1; /* source c_rwbb::w_08 */
    target->view_slot = (uint8_t)door->view_square; /* source b_0a */
    target->target_kind = 4u; /* source b_0b */
}

int dm2_v1_viewport_bind_surface(DM2_V1_ViewportState *s, uint8_t *framebuffer,
                                 int stride)
{
    if (!s || !framebuffer || stride < DM2_VP_WIDTH) return 0;
    s->framebuffer = framebuffer;
    s->fb_stride = stride;
    s->surface_snapshot.framebuffer = framebuffer;
    s->surface_snapshot.width = DM2_VP_WIDTH;
    s->surface_snapshot.height = DM2_VP_HEIGHT;
    s->surface_snapshot.stride = (uint16_t)stride;
    s->surface_snapshot.resolution = 8u;
    ++s->surface_snapshot.generation;
    if (!s->surface_snapshot.generation) ++s->surface_snapshot.generation;
    return 1;
}

int dm2_v1_viewport_surface_snapshot(const DM2_V1_ViewportState *s,
                                     DM2_V1_ViewportSurfaceSnapshot *out)
{
    if (!s || !out || !s->surface_snapshot.framebuffer ||
        !s->surface_snapshot.generation) return 0;
    *out = s->surface_snapshot;
    return 1;
}

void dm2_v1_viewport_set_party(DM2_V1_ViewportState *s,
                                int dir, int x, int y)
{
    if (!s) return;
    s->party_dir = (dir & 3);
    s->party_x   = x;
    s->party_y   = y;
    s->dirty     = 1;
}

void dm2_v1_viewport_set_outdoor(DM2_V1_ViewportState *s, int is_outdoor)
{
    if (!s) return;
    if (s->is_outdoor != (is_outdoor ? 1 : 0)) {
        s->is_outdoor = is_outdoor ? 1 : 0;
        s->dirty = 1;
    }
}

void dm2_v1_viewport_set_g1_first_map_runtime(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1FirstMapRuntimeReceipt *receipt)
{
    if (!s || !receipt || !receipt->committed ||
        !receipt->incomplete_world || receipt->object_count != 0 ||
        receipt->blocked_record_reads != 0) {
        return;
    }
    s->g1_first_map_runtime = *receipt;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_map0_teleporter_transition(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1TeleporterTransitionReceipt *receipt)
{
    if (!s || !receipt || !receipt->committed ||
        !receipt->incomplete_world || receipt->source_map != 0 ||
        receipt->generic_record_reads != 0 ||
        receipt->blocked_record_reads != 0) {
        return;
    }
    s->g1_map0_teleporter_transition = *receipt;
    s->dirty = 1;
}

void dm2_v1_viewport_set_level(DM2_V1_ViewportState *s, int level)
{
    if (!s) return;
    s->dungeon_level = level;
    s->dirty = 1;
}

void dm2_v1_viewport_set_time(DM2_V1_ViewportState *s, float time_of_day)
{
    if (!s) return;
    s->time_of_day = (time_of_day < 0) ? 0 : (time_of_day > 1 ? 1 : time_of_day);
    s->dirty = 1;
}

int dm2_v1_hud_party_bind_towns_event_hero(
    DM2_V1_HudPartyState *party, int event_hero_index)
{
    /* SKWINSPX/v5/skguidr5.cpp:1085,4760 uses eventqueue.event_heroidx.
     * party.curactevhero is the last-drawn hero, updated later at :5589. */
    if (!party || party->champion_count <= 0 ||
        party->champion_count > DM2_V1_HUD_CHAMPION_SLOT_COUNT ||
        event_hero_index < 0 || event_hero_index >= party->champion_count)
        return 0;
    party->leader_index = event_hero_index;
    for (int slot = 0; slot < party->champion_count; ++slot)
        party->champions[slot].leader = slot == event_hero_index;
    return 1;
}

void dm2_v1_viewport_set_hud_party(DM2_V1_ViewportState *s,
                                   const DM2_V1_HudPartyState *party)
{
    if (!s) {
        return;
    }
    memset(&s->hud_party, 0, sizeof(s->hud_party));
    s->hud_party_valid = 0;
    if (party) {
        s->hud_party = *party;
        if (s->hud_party.champion_count < 0) {
            s->hud_party.champion_count = 0;
        }
        if (s->hud_party.champion_count > DM2_V1_HUD_CHAMPION_SLOT_COUNT) {
            s->hud_party.champion_count = DM2_V1_HUD_CHAMPION_SLOT_COUNT;
        }
        if (s->hud_party.leader_index < 0 ||
            s->hud_party.leader_index >= s->hud_party.champion_count) {
            s->hud_party.leader_index = 0;
        }
        s->hud_party_valid = 1;
    }
    s->dirty = 1;
}

void dm2_v1_viewport_set_hud_hand_action_source(
    DM2_V1_ViewportState *s,
    const DM2_V1_HudHandActionSource *source)
{
    if (!s) return;
    memset(&s->hud_hand_action_source, 0, sizeof(s->hud_hand_action_source));
    memset(s->hud_hand_action_sources, 0, sizeof(s->hud_hand_action_sources));
    s->hud_hand_action_source_count = 0u;
    dm2_v1_viewport_add_hud_hand_action_source(s, source);
}

void dm2_v1_viewport_add_hud_hand_action_source(
    DM2_V1_ViewportState *s,
    const DM2_V1_HudHandActionSource *source)
{
    DM2_V1_HudHandActionSource accepted;
    int expected_entry;
    int expected_rectno;

    if (!s) return;
    if (!source || !source->valid ||
        source->player_index >= DM2_V1_HUD_CHAMPION_SLOT_COUNT ||
        source->possession_index > 1u || source->left_or_right > 1u ||
        source->player_position > 3u || source->party_direction > 3u ||
        source->map_load_token == 0u || source->scene_control_hash == 0u ||
        source->palette_hash == 0u || source->raw4_hash == 0u ||
        source->source_rect.x < 0 || source->source_rect.y < 0 ||
        source->source_rect.w <= 0 || source->source_rect.h <= 0 ||
        source->destination_rect.x < 0 || source->destination_rect.y < 0 ||
        source->destination_rect.w <= 0 || source->destination_rect.h <= 0 ||
        source->destination_rect.x + source->destination_rect.w >
            DM2_VP_WIDTH ||
        source->destination_rect.y + source->destination_rect.h >
            DM2_VP_HEIGHT) {
        s->dirty = 1;
        return;
    }
    expected_entry = ((int)source->possession_index << 1) +
        (int)source->left_or_right + 2;
    expected_rectno = (source->possession_index == 1u ? 0x46 : 0x4a) +
        (((int)source->player_position + 4 -
          (int)source->party_direction) & 3);
    if (source->gdat_category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
        source->gdat_subcategory != 4u ||
        source->gdat_entry != (uint8_t)expected_entry ||
        source->rectno != (uint8_t)expected_rectno) {
        s->dirty = 1;
        return;
    }
    accepted = *source;
    s->hud_hand_action_source = accepted;
    for (uint8_t i = 0u; i < s->hud_hand_action_source_count; ++i) {
        DM2_V1_HudHandActionSource *existing =
            &s->hud_hand_action_sources[i];
        if (existing->player_index == accepted.player_index &&
            existing->possession_index == accepted.possession_index) {
            *existing = accepted;
            s->dirty = 1;
            return;
        }
    }
    if (s->hud_hand_action_source_count < 8u) {
        s->hud_hand_action_sources[s->hud_hand_action_source_count++] =
            accepted;
    }
    s->dirty = 1;
}

void dm2_v1_viewport_set_asset_provider(DM2_V1_ViewportState *s,
                                        DM2_V1_ViewportAssetFetch fetch,
                                        void *user)
{
    if (!s) return;
    s->asset_fetch = fetch;
    s->asset_user = user;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_door_overlay_material_plan(
    DM2_V1_ViewportState *s,
    const DM2_V1_GdatDoorOverlayM11CommandPlan *plan)
{
    if (!s) return;
    s->gdat_door_overlay_material_plan = plan;
    s->gdat_door_overlay_material_plan_consumed_count = 0;
}

void dm2_v1_viewport_set_asset_palette_provider(
    DM2_V1_ViewportState *s,
    DM2_V1_ViewportAssetPaletteFetch fetch,
    void *user)
{
    if (!s) return;
    s->asset_palette_fetch = fetch;
    s->asset_palette_user = user;
    s->active_asset_palette_ready = 0;
    s->active_asset_palette_hash = 0u;
    memset(s->active_asset_palette16, 0,
           sizeof(s->active_asset_palette16));
    s->dirty = 1;
}

void dm2_v1_viewport_set_door_surface_view_provider(
    DM2_V1_ViewportState *s,
    DM2_V1_ViewportDoorSurfaceViewFetch fetch,
    void *user)
{
    if (!s) return;
    s->door_surface_view_fetch = fetch;
    s->door_surface_view_user = user;
    s->dirty = 1;
}

void dm2_v1_viewport_set_asset_loader(
    DM2_V1_ViewportState *s,
    const DM2_V1_AssetLoader *loader)
{
    if (!s) return;
    s->asset_loader = loader;
    s->dirty = 1;
}

void dm2_v1_viewport_set_source_materials_required(
    DM2_V1_ViewportState *s, int required)
{
    if (!s) return;
    s->source_materials_required = required ? 1 : 0;
    if (s->source_materials_required) {
        const uint8_t light = s->gdat_c_light_receipt_ready
            ? s->gdat_c_light_level : 0u;
        for (int i = 0; i < DM2_SQ_COUNT; ++i) {
            s->squares[i].light_level = light;
        }
    }
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_scene_control(
    DM2_V1_ViewportState *s,
    int ready,
    int graphicsset_index,
    uint32_t hash,
    uint16_t scene_colorkey,
    uint16_t scene_flags,
    uint16_t ambient_light,
    uint16_t highest_light_level,
    uint16_t void_random_fall,
    uint16_t animated_floor,
    uint16_t scene_rain,
    uint16_t misty_map,
    uint16_t thunder_position,
    uint16_t ambient_darkness)
{
    int valid;
    if (!s) return;
    /* UPDATE_GFXSET owns both the selected GRAPHICSSET and its command hash.
     * A missing/invalid selector must not quietly become renderer set zero. */
    valid = ready && graphicsset_index >= 0 && graphicsset_index <= 0xff &&
        hash != 0u;
    s->gdat_scene_control_ready = valid ? 1 : 0;
    s->gdat_scene_material_index = valid ? graphicsset_index : 0;
    s->gdat_scene_control_hash = valid ? hash : 0u;
    s->gdat_scene_colorkey = valid ? scene_colorkey : 0u;
    s->gdat_scene_flags = valid ? scene_flags : 0u;
    s->gdat_ambient_light = valid ? ambient_light : 0u;
    s->gdat_highest_light_level = valid ? highest_light_level : 0u;
    s->gdat_void_random_fall = valid ? void_random_fall : 0u;
    s->gdat_animated_floor = valid ? animated_floor : 0u;
    s->gdat_scene_rain = valid ? scene_rain : 0u;
    s->gdat_misty_map = valid ? misty_map : 0u;
    s->gdat_thunder_position = valid ? thunder_position : 0u;
    s->gdat_ambient_darkness = valid ? ambient_darkness : 0u;
    /* The live light plan is derived from this same UPDATE_GFXSET
     * transaction (RECALC_LIGHT_LEVEL).  When the receipt goes missing the
     * plan must not linger from the previous scene owner. */
    if (!valid) {
        s->gdat_scene_light_floor = 0u;
        s->gdat_scene_light_search_depth = 0u;
        s->gdat_scene_light_recompute_enabled = 0;
    }
    /* UPDATE_GFXSET replaces the active scene as one transaction. A retained
     * plane plan from an earlier map/style cannot remain drawable after its
     * G1 control owner changes. */
    if (s->gdat_scene_material_plan &&
        (!s->gdat_scene_control_ready ||
         s->gdat_scene_material_plan->graphicsset !=
             (uint8_t)s->gdat_scene_material_index ||
         s->gdat_scene_material_plan->command_hash !=
             s->gdat_scene_control_hash)) {
        s->gdat_scene_material_plan = NULL;
    }
    s->gdat_scene_material_plan_rejected = 0;
    if (s->gdat_wall_material_plan &&
        (!s->gdat_scene_control_ready ||
         s->gdat_wall_material_plan->graphicsset !=
             (uint8_t)s->gdat_scene_material_index ||
         s->gdat_wall_material_plan_scene_control_hash !=
             s->gdat_scene_control_hash)) {
        s->gdat_wall_material_plan = NULL;
        s->gdat_wall_material_plan_scene_control_hash = 0u;
    }
    /* A c_light result has no meaning after UPDATE_GFXSET changes its owning
     * source transaction.  Do not retain it across a map/style handoff. */
    if (!s->gdat_scene_control_ready ||
        s->gdat_c_light_scene_control_hash != s->gdat_scene_control_hash) {
        s->gdat_c_light_receipt_ready = 0;
        s->gdat_c_light_level = 0u;
        s->gdat_c_light_scene_control_hash = 0u;
        s->gdat_c_light_source_state_hash = 0u;
        s->gdat_c_light_receipt_hash = 0u;
    }
    s->dirty = 1;
}

void dm2_v1_viewport_set_c_light_receipt(
    DM2_V1_ViewportState *s,
    const DM2_V1_CLightM11Receipt *receipt)
{
    int valid;

    if (!s) return;
    valid = receipt && receipt->valid && receipt->receipt_hash != 0u &&
        receipt->source_state_hash != 0u &&
        s->gdat_scene_control_ready &&
        receipt->graphicsset == (uint8_t)s->gdat_scene_material_index &&
        receipt->scene_control_hash == s->gdat_scene_control_hash;
    s->gdat_c_light_receipt_ready = valid ? 1 : 0;
    s->gdat_c_light_level = valid ? receipt->light_level : 0u;
    s->gdat_c_light_scene_control_hash = valid
        ? receipt->scene_control_hash : 0u;
    s->gdat_c_light_source_state_hash = valid
        ? receipt->source_state_hash : 0u;
    s->gdat_c_light_receipt_hash = valid ? receipt->receipt_hash : 0u;
    if (s->source_materials_required) {
        for (int i = 0; i < DM2_SQ_COUNT; ++i) {
            s->squares[i].light_level = s->gdat_c_light_level;
        }
    }
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_scene_material_plan(
    DM2_V1_ViewportState *s,
    const DM2_V1_GdatSceneM11CommandPlan *plan)
{
    int attached;
    int sidecar_bound;

    if (!s) return;
    /* The material pair is only meaningful as the same source transaction
     * that produced the current G1 MapGraphicsStyle control receipt.  The
     * QUERY_BLIT_RECT and c_gui_vp draw-order sidecars are part of that
     * transaction, so reject stale or edited sidecars before M11 can retain
     * the plan pointer. */
    sidecar_bound = plan && plan->query_blit_rect.valid &&
        plan->query_blit_rect_hash != 0u &&
        plan->query_blit_rect_hash ==
            dm2_v1_gdat_scene_query_blit_rect_hash(&plan->query_blit_rect) &&
        dm2_v1_gdat_scene_m11_command_plan_draw_order_valid(plan);
    attached = plan && plan->valid &&
        s->gdat_scene_control_ready &&
        plan->graphicsset == (uint8_t)s->gdat_scene_material_index &&
        plan->command_hash == s->gdat_scene_control_hash &&
        sidecar_bound;
    s->gdat_scene_material_plan = attached ? plan : NULL;
    s->gdat_scene_material_plan_rejected = plan && !attached ? 1 : 0;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_scene_movement_active(
    DM2_V1_ViewportState *s, int active)
{
    if (!s) return;
    s->gdat_scene_movement_active = active ? 1 : 0;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_scene_map_origin(
    DM2_V1_ViewportState *s, int map_offset_x, int map_offset_y)
{
    if (!s) return;
    s->gdat_scene_map_offset_x = map_offset_x;
    s->gdat_scene_map_offset_y = map_offset_y;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_scene_map_flip_seed(
    DM2_V1_ViewportState *s, int map_flip_seed)
{
    if (!s) return;
    s->gdat_scene_map_flip_seed = map_flip_seed & 0x3f;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_wall_material_plan(
    DM2_V1_ViewportState *s, const DM2_V1_GdatWallM11CommandPlan *plan)
{
    if (!s) return;
    /* DM2_DRAW_WALL consumes the GRAPHICSSET chosen by UPDATE_GFXSET.  A
     * standalone plan has no live G1 owner and must not become a substitute
     * for the active map's source transaction. */
    s->gdat_wall_material_plan = plan && plan->valid &&
        plan->command_count > 0 && plan->command_hash != 0u &&
        s->gdat_scene_control_ready &&
        plan->graphicsset == (uint8_t)s->gdat_scene_material_index ? plan : NULL;
    s->gdat_wall_material_plan_scene_control_hash =
        s->gdat_wall_material_plan ? s->gdat_scene_control_hash : 0u;
    s->gdat_wall_material_plan_consumed_count = 0;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_wall_ornament_material_plan(
    DM2_V1_ViewportState *s,
    const DM2_V1_WallOrnamentRenderPlan *plan)
{
    if (!s) return;
    /* DM2 DRAW_WALL_ORNATE placement is owned by the runtime/loader; the
     * renderer must not invent a destination rectangle.  Accept only a
     * validated plan and clear it on the next source state change. */
    s->gdat_wall_ornament_material_plan =
        plan && plan->valid && plan->ornament_count > 0 ? plan : NULL;
    s->dirty = 1;
}

int dm2_v1_viewport_wall_ornament_visible(int source_cell,
                                           int see_thru_walls)
{
    /* SKWIN/SkWinCore.cpp::DRAW_WALL_ORNATE: cellPos 3 is the D1 front wall;
     * DM2_EXTENDED_MODE hides its ornament while ttySeeThruWalls is active. */
    return !(see_thru_walls != 0 && source_cell == 3);
}

void dm2_v1_viewport_set_gdat_hud_material_plan(
    DM2_V1_ViewportState *s,
    const DM2_V1_GdatHudM11CommandPlan *plan)
{
    if (!s) return;
    s->gdat_hud_material_plan = plan;
    s->gdat_hud_material_plan_consumed_count = 0;
    s->dirty = 1;
}

void dm2_v1_viewport_set_moneybox_panel(
    DM2_V1_ViewportState *s, uint16_t object_id, uint8_t container_cls2,
    const int16_t coin_order[10], const int16_t coin_counts[10],
    const uint16_t coin_values[10], const uint16_t money_item_ids[10])
{
    if (!s) return;
    s->moneybox_panel_active = 0;
    s->moneybox_object_id = 0xffffu;
    s->moneybox_container_cls2 = 0xffu;
    memset(s->moneybox_coin_order, 0xff,
           sizeof(s->moneybox_coin_order));
    memset(s->moneybox_coin_counts, 0, sizeof(s->moneybox_coin_counts));
    memset(s->moneybox_coin_values, 0, sizeof(s->moneybox_coin_values));
    memset(s->moneybox_item_ids, 0, sizeof(s->moneybox_item_ids));
    s->moneybox_panel_draw_hash = 0u;
    s->moneybox_panel_draw_count = 0;
    if (object_id == 0xffffu || container_cls2 == 0xffu || !coin_order ||
        !coin_counts || !coin_values || !money_item_ids) return;
    memcpy(s->moneybox_coin_order, coin_order,
           sizeof(s->moneybox_coin_order));
    memcpy(s->moneybox_coin_counts, coin_counts,
           sizeof(s->moneybox_coin_counts));
    memcpy(s->moneybox_coin_values, coin_values,
           sizeof(s->moneybox_coin_values));
    memcpy(s->moneybox_item_ids, money_item_ids,
           sizeof(s->moneybox_item_ids));
    s->moneybox_object_id = object_id;
    s->moneybox_container_cls2 = container_cls2;
    s->moneybox_panel_active = 1;
    s->dirty = 1;
}

void dm2_v1_viewport_set_chest_panel(
    DM2_V1_ViewportState *s, uint16_t object_id, uint8_t container_cls2,
    const uint8_t categories[8], const uint8_t types[8],
    const uint8_t fields[8])
{
    if (!s) return;
    s->chest_panel_active = 0;
    s->chest_panel_draw_hash = 0u;
    s->chest_panel_draw_count = 0;
    if (object_id == 0xffffu || container_cls2 == 0xffu ||
        !categories || !types || !fields) return;
    memcpy(s->chest_panel_categories, categories, 8);
    memcpy(s->chest_panel_types, types, 8);
    memcpy(s->chest_panel_fields, fields, 8);
    s->chest_panel_object_id = object_id;
    s->chest_panel_cls2 = container_cls2;
    s->chest_panel_active = 1;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_dialogue_box_host_command(
    DM2_V1_ViewportState *s,
    const DM2_V1_DialogueBoxHostCommand *command,
    int active)
{
    if (!s) return;
    memset(&s->gdat_dialogue_box_command, 0,
           sizeof(s->gdat_dialogue_box_command));
    s->gdat_dialogue_box_active = 0;
    s->gdat_dialogue_box_consumed_count = 0;
    s->gdat_dialogue_box_consumed_hash = 0u;
    if (!active || !command || !command->valid || !command->draw.valid ||
        command->draw.gdat_category != DM2_GDAT_CATEGORY_DIALOG_BOXES ||
        command->draw.gdat_index != DM2_V1_DIALOGUE_BOX_INDEX ||
        command->draw.gdat_field != DM2_V1_DIALOGUE_BOX_FIELD ||
        command->draw.expanded_rect_index != DM2_V1_DIALOGUE_BOX_RECT_INDEX ||
        command->draw.plan_hash == 0u || command->command_hash == 0u ||
        command->rect.w <= 0 || command->rect.h <= 0) return;
    s->gdat_dialogue_box_command = *command;
    s->gdat_dialogue_box_active = 1;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_dialogue_open_panel_host_command(
    DM2_V1_ViewportState *s,
    const DM2_V1_DialogueOpenPanelHostCommand *command,
    int active)
{
    if (!s) return;
    memset(&s->gdat_dialogue_open_panel_command, 0,
           sizeof(s->gdat_dialogue_open_panel_command));
    s->gdat_dialogue_open_panel_active = 0;
    s->gdat_dialogue_open_panel_consumed_count = 0;
    s->gdat_dialogue_open_panel_consumed_hash = 0u;
    if (!active || !command || !command->valid || !command->draw.valid ||
        !command->draw.material.valid ||
        command->draw.material.metadata.bits_per_pixel != 4u ||
        command->draw.material.palette_hash == 0u ||
        command->draw.version_text_size !=
            DM2_V1_DIALOGUE_OPEN_PANEL_VERSION_TEXT_SIZE ||
        command->draw.version_text_hash == 0u ||
        memcmp(command->draw.version_text,
               DM2_V1_DIALOGUE_OPEN_PANEL_VERSION_TEXT,
               DM2_V1_DIALOGUE_OPEN_PANEL_VERSION_TEXT_SIZE) != 0 ||
        !command->draw.text[0] || !command->draw.text[1] ||
        command->draw.text_size[0] == 0u || command->draw.text_size[1] == 0u ||
        command->draw.text_hash[0] == 0u || command->draw.text_hash[1] == 0u ||
        command->draw.panel_rect_index != DM2_V1_DIALOGUE_OPEN_PANEL_RECT_INDEX ||
        command->draw.save_list_rect_index !=
            DM2_V1_DIALOGUE_OPEN_PANEL_SAVE_LIST_RECT ||
        command->panel_rect.w <= 0 || command->panel_rect.h <= 0 ||
        command->save_list_rect.w <= 0 || command->save_list_rect.h <= 0 ||
        command->save_list_selected_row > 9u ||
        command->version_text_rect.w <= 0 || command->version_text_rect.h <= 0 ||
        command->primary_text_rect.w <= 0 || command->primary_text_rect.h <= 0 ||
        command->secondary_text_rect.w <= 0 || command->secondary_text_rect.h <= 0 ||
        command->command_hash == 0u) return;
    s->gdat_dialogue_open_panel_command = *command;
    for (unsigned int i = 0u; i < DM2_V1_DIALOGUE_OPEN_PANEL_TEXT_COUNT; ++i) {
        s->gdat_dialogue_open_panel_command.draw.text[i] =
            s->gdat_dialogue_open_panel_command.draw.decoded_text[i];
    }
    s->gdat_dialogue_open_panel_active = 1;
    s->dirty = 1;
}

void dm2_v1_viewport_set_scene_map_load_token(
    DM2_V1_ViewportState *s, uint32_t source_map_load_token)
{
    if (!s) return;
    s->gdat_scene_map_load_token = source_map_load_token;
    s->dirty = 1;
}

static int dm2_v1_viewport_scene_bind_matches(
    const DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return s && s->gdat_scene_control_ready &&
        source_map_load_token != 0u &&
        source_scene_control_hash != 0u &&
        s->gdat_scene_map_load_token == source_map_load_token &&
        s->gdat_scene_control_hash == source_scene_control_hash;
}

int dm2_v1_viewport_bind_static_graphicsset_scene_record(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    DM2_V1_GraphicsSetStaticSceneReceipt *scene;
    if (!dm2_v1_viewport_scene_bind_matches(
            s, source_map_load_token, source_scene_control_hash)) {
        return 0;
    }
    scene = &s->gdat_static_scene_record;
    memset(scene, 0, sizeof(*scene));
    scene->valid = 1;
    scene->map_load_token = source_map_load_token;
    scene->scene_control_hash = source_scene_control_hash;
    scene->graphicsset = (uint8_t)s->gdat_scene_material_index;
    scene->scene_colorkey = s->gdat_scene_colorkey;
    scene->scene_flags = s->gdat_scene_flags;
    scene->ambient_light = s->gdat_ambient_light;
    scene->highest_light_level = s->gdat_highest_light_level;
    scene->ambient_darkness = s->gdat_ambient_darkness;
    scene->material_category = DM2_GDAT_CATEGORY_GRAPHICSSET;
    scene->floor_field = DM2_GDAT_GFXSET_FLOOR;
    scene->ceiling_field = DM2_GDAT_GFXSET_CEIL;
    scene->door_frame_front_d1_field = DM2_GDAT_GFXSET_DOOR_FRAME_FRONT_D1;
    scene->door_frame_d1c_field = DM2_GDAT_GFXSET_DOOR_FRAME_D1C;
    scene->door_frame_d2c_field = DM2_GDAT_GFXSET_DOOR_FRAME_D2C;
    s->dirty = 1;
    return 1;
}

static int dm2_v1_viewport_bind_static_scene_flag(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash,
    uint32_t *token_slot,
    uint32_t *hash_slot,
    int *owned_slot)
{
    if (!token_slot || !hash_slot || !owned_slot ||
        !dm2_v1_viewport_scene_bind_matches(
            s, source_map_load_token, source_scene_control_hash)) {
        return 0;
    }
    *token_slot = source_map_load_token;
    *hash_slot = source_scene_control_hash;
    *owned_slot = 1;
    s->dirty = 1;
    return 1;
}

int dm2_v1_viewport_bind_static_scene_light_control(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_light_map_load_token,
        &s->gdat_static_light_scene_control_hash,
        &s->gdat_static_light_control_owned);
}

int dm2_v1_viewport_bind_static_scene_ambient_light_control(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_ambient_light_map_load_token,
        &s->gdat_static_ambient_light_scene_control_hash,
        &s->gdat_static_ambient_light_control_owned);
}

int dm2_v1_viewport_bind_static_scene_ambient_darkness_control(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_ambient_darkness_map_load_token,
        &s->gdat_static_ambient_darkness_scene_control_hash,
        &s->gdat_static_ambient_darkness_control_owned);
}

int dm2_v1_viewport_bind_static_scene_flags_control(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_scene_flags_map_load_token,
        &s->gdat_static_scene_flags_scene_control_hash,
        &s->gdat_static_scene_flags_control_owned);
}

int dm2_v1_viewport_bind_static_scene_colorkey_control(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_scene_colorkey_map_load_token,
        &s->gdat_static_scene_colorkey_scene_control_hash,
        &s->gdat_static_scene_colorkey_control_owned);
}

int dm2_v1_viewport_bind_static_scene_floor_material(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_scene_floor_material_map_load_token,
        &s->gdat_static_scene_floor_material_scene_control_hash,
        &s->gdat_static_scene_floor_material_owned);
}

int dm2_v1_viewport_bind_static_scene_ceiling_material(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_scene_ceiling_material_map_load_token,
        &s->gdat_static_scene_ceiling_material_scene_control_hash,
        &s->gdat_static_scene_ceiling_material_owned);
}

int dm2_v1_viewport_bind_static_scene_wall_material(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash,
    int view_square)
{
    const int field = dm2_v1_viewport_wall_field_for_square(view_square);

    if (field < 0 ||
        !dm2_v1_viewport_bind_static_scene_flag(
            s, source_map_load_token, source_scene_control_hash,
            &s->gdat_static_scene_wall_material_map_load_token,
            &s->gdat_static_scene_wall_material_scene_control_hash,
            &s->gdat_static_scene_wall_material_owned)) {
        return 0;
    }
    s->gdat_static_scene_wall_material_mask |=
        (uint16_t)(1u << (unsigned)view_square);
    s->gdat_static_scene_wall_material_view_square = (uint8_t)view_square;
    s->gdat_static_scene_wall_material_field = (uint8_t)field;
    return 1;
}

int dm2_v1_viewport_bind_static_scene_all_wall_materials(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    uint16_t mask = 0u;

    if (!dm2_v1_viewport_scene_bind_matches(
            s, source_map_load_token, source_scene_control_hash)) {
        return 0;
    }
    for (int view_square = 0; view_square < DM2_SQ_COUNT; ++view_square) {
        if (dm2_v1_viewport_wall_field_for_square(view_square) >= 0) {
            mask |= (uint16_t)(1u << (unsigned)view_square);
        }
    }
    if (!mask ||
        !dm2_v1_viewport_bind_static_scene_flag(
            s, source_map_load_token, source_scene_control_hash,
            &s->gdat_static_scene_wall_material_map_load_token,
            &s->gdat_static_scene_wall_material_scene_control_hash,
            &s->gdat_static_scene_wall_material_owned)) {
        return 0;
    }
    s->gdat_static_scene_wall_material_mask = mask;
    s->gdat_static_scene_wall_material_view_square = 0u;
    s->gdat_static_scene_wall_material_field = 0u;
    return 1;
}

int dm2_v1_viewport_bind_static_scene_door_frame_material(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_scene_door_frame_material_map_load_token,
        &s->gdat_static_scene_door_frame_material_scene_control_hash,
        &s->gdat_static_scene_door_frame_material_owned);
}

int dm2_v1_viewport_bind_static_scene_door_frame_d1c_material(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_scene_door_frame_d1c_material_map_load_token,
        &s->gdat_static_scene_door_frame_d1c_material_scene_control_hash,
        &s->gdat_static_scene_door_frame_d1c_material_owned);
}

int dm2_v1_viewport_bind_static_scene_door_frame_d2c_material(
    DM2_V1_ViewportState *s,
    uint32_t source_map_load_token,
    uint32_t source_scene_control_hash)
{
    return dm2_v1_viewport_bind_static_scene_flag(
        s, source_map_load_token, source_scene_control_hash,
        &s->gdat_static_scene_door_frame_d2c_material_map_load_token,
        &s->gdat_static_scene_door_frame_d2c_material_scene_control_hash,
        &s->gdat_static_scene_door_frame_d2c_material_owned);
}

int dm2_v1_viewport_set_floor_gfx_viewport_ownership(
    DM2_V1_ViewportState *s,
    const DM2_V1_FloorGfxViewportOwnershipReceipt *ownership)
{
    if (!s || !ownership || !ownership->valid || !ownership->viewport_owned ||
        ownership->map_load_token != s->gdat_scene_map_load_token ||
        ownership->gdat_category != DM2_GDAT_CATEGORY_FLOOR_GFX) {
        return 0;
    }
    s->floor_gfx_viewport_ownership = *ownership;
    s->dirty = 1;
    return 1;
}

int dm2_v1_viewport_floor_gfx_render_plan_receipt(
    const DM2_V1_ViewportState *s,
    DM2_V1_ViewportFloorGfxRenderPlanReceipt *out_receipt)
{
    const DM2_V1_GraphicsSetStaticSceneReceipt *scene;
    const DM2_V1_FloorGfxViewportOwnershipReceipt *floor;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!s || !s->gdat_scene_control_ready) return 0;
    scene = &s->gdat_static_scene_record;
    floor = &s->floor_gfx_viewport_ownership;
    if (!scene->valid ||
        scene->map_load_token != s->gdat_scene_map_load_token ||
        scene->scene_control_hash != s->gdat_scene_control_hash ||
        scene->graphicsset != (uint8_t)s->gdat_scene_material_index ||
        !floor->valid || !floor->viewport_owned ||
        floor->map_load_token != s->gdat_scene_map_load_token ||
        floor->gdat_category != DM2_GDAT_CATEGORY_FLOOR_GFX) {
        return 0;
    }
    out_receipt->valid = 1;
    out_receipt->static_scene_control_owned = 1;
    out_receipt->static_light_control_owned = 1;
    out_receipt->static_ambient_light_control_owned = 1;
    out_receipt->static_ambient_darkness_control_owned = 1;
    out_receipt->static_scene_flags_control_owned = 1;
    out_receipt->static_scene_colorkey_control_owned = 1;
    out_receipt->static_scene_floor_material_owned = 1;
    out_receipt->static_scene_ceiling_material_owned = 1;
    out_receipt->static_scene_door_frame_material_owned = 1;
    out_receipt->static_scene_door_frame_d1c_material_owned = 1;
    out_receipt->static_scene_door_frame_d2c_material_owned = 1;
    out_receipt->map_load_token = s->gdat_scene_map_load_token;
    out_receipt->gdat_category = floor->gdat_category;
    out_receipt->floor_ornate_source_index = floor->floor_ornate_source_index;
    out_receipt->animated_frame_route = floor->animated_frame_route;
    out_receipt->scene_control_hash = s->gdat_scene_control_hash;
    out_receipt->scene_colorkey = s->gdat_scene_colorkey;
    out_receipt->scene_flags = s->gdat_scene_flags;
    out_receipt->outdoor_scene =
        (s->gdat_scene_flags & DM2_V1_GDAT_SCENE_FLAG_OUTDOOR) != 0u;
    out_receipt->scene_floor_material_category = scene->material_category;
    out_receipt->scene_floor_material_graphicsset = scene->graphicsset;
    out_receipt->scene_floor_material_field = scene->floor_field;
    out_receipt->scene_ceiling_material_category = scene->material_category;
    out_receipt->scene_ceiling_material_graphicsset = scene->graphicsset;
    out_receipt->scene_ceiling_material_field = scene->ceiling_field;
    out_receipt->scene_door_frame_material_category = scene->material_category;
    out_receipt->scene_door_frame_material_graphicsset = scene->graphicsset;
    out_receipt->scene_door_frame_material_field =
        scene->door_frame_front_d1_field;
    out_receipt->scene_door_frame_d1c_material_category =
        scene->material_category;
    out_receipt->scene_door_frame_d1c_material_graphicsset =
        scene->graphicsset;
    out_receipt->scene_door_frame_d1c_material_field =
        scene->door_frame_d1c_field;
    out_receipt->scene_door_frame_d2c_material_category =
        scene->material_category;
    out_receipt->scene_door_frame_d2c_material_graphicsset =
        scene->graphicsset;
    out_receipt->scene_door_frame_d2c_material_field =
        scene->door_frame_d2c_field;
    out_receipt->ambient_light = s->gdat_ambient_light;
    out_receipt->highest_light_level = s->gdat_highest_light_level;
    out_receipt->ambient_darkness = s->gdat_ambient_darkness;
    return 1;
}

void dm2_v1_viewport_scene_light_control(uint16_t highest_light_level,
                                         uint16_t ambient_darkness,
                                         uint8_t *out_light_floor,
                                         uint8_t *out_search_depth,
                                         int *out_recompute_enabled)
{
    uint16_t light_floor = highest_light_level;
    uint16_t search_depth = ambient_darkness;
    if (light_floor > 5u) light_floor = 5u;
    if (search_depth > 8u) search_depth = 8u;
    if (out_light_floor) *out_light_floor = (uint8_t)light_floor;
    if (out_search_depth) *out_search_depth = (uint8_t)search_depth;
    if (out_recompute_enabled) {
        *out_recompute_enabled = (light_floor != 0u || search_depth != 0u) ? 1 : 0;
    }
}

void dm2_v1_viewport_set_gdat_weather_renderer_receipt(
    DM2_V1_ViewportState *s,
    uint8_t graphicsset_index,
    const DM2_V1_WeatherRendererReceipt *receipt)
{
    if (!s) return;
    s->gdat_weather_renderer_receipt = receipt && receipt->valid &&
        receipt->renderer_hash != 0u && receipt->command_count <= 2u
        ? receipt : NULL;
    s->gdat_weather_renderer_graphicsset =
        s->gdat_weather_renderer_receipt ? graphicsset_index : 0u;
    s->gdat_weather_renderer_consumed_hash = 0u;
    s->gdat_weather_renderer_consumed_command_count = 0u;
    s->asset_weather_drawn_count = 0;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_interface_palette(
    DM2_V1_ViewportState *s,
    int ready,
    uint32_t hash,
    const uint8_t palette16[16])
{
    if (!s) return;
    s->gdat_interface_palette_ready = ready && hash != 0u && palette16;
    s->gdat_interface_palette_hash =
        s->gdat_interface_palette_ready ? hash : 0u;
    if (s->gdat_interface_palette_ready) {
        memcpy(s->gdat_interface_palette16, palette16,
               sizeof(s->gdat_interface_palette16));
    } else {
        memset(s->gdat_interface_palette16, 0,
               sizeof(s->gdat_interface_palette16));
    }
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_interface_text_palette(
    DM2_V1_ViewportState *s,
    int ready,
    uint32_t hash,
    const uint8_t palette16[16])
{
    if (!s) return;
    s->gdat_interface_text_palette_ready = ready && hash != 0u && palette16;
    s->gdat_interface_text_palette_hash =
        s->gdat_interface_text_palette_ready ? hash : 0u;
    if (s->gdat_interface_text_palette_ready) {
        memcpy(s->gdat_interface_text_palette16, palette16,
               sizeof(s->gdat_interface_text_palette16));
    } else {
        memset(s->gdat_interface_text_palette16, 0,
               sizeof(s->gdat_interface_text_palette16));
    }
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_interface_font(
    DM2_V1_ViewportState *s,
    const uint8_t *rows,
    uint32_t hash)
{
    if (!s) return;
    s->gdat_interface_font_rows = rows;
    s->gdat_interface_font_hash = rows && hash != 0u ? hash : 0u;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_creature_map_chip_materials(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1CreatureMapChipRuntimeReceipt *receipt)
{
    if (!s) return;
    s->g1_creature_map_chip_materials =
        receipt && receipt->valid ? receipt : NULL;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_creature_v5_materials(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1CreatureV5RuntimeReceipt *receipt)
{
    if (!s) return;
    s->g1_creature_v5_materials =
        receipt && receipt->valid ? receipt : NULL;
    s->dirty = 1;
}

int dm2_v1_g1_creature_v5_material_matches(
    const DM2_V1_G1CreatureV5RuntimeReceipt *receipt,
    uint16_t object_id, int map_x, int map_y, int creature_type,
    int image_field, int width, int height,
    uint32_t palette_hash, uint32_t decoded_hash)
{
    if (!receipt || !receipt->valid || object_id == 0xfffeu ||
        creature_type < 0 || creature_type > 0xff || image_field < 0 ||
        image_field > 0xff || width <= 0 || height <= 0 ||
        palette_hash == 0u || decoded_hash == 0u) {
        return 0;
    }
    for (int i = 0; i < receipt->count && i < DM2_V1_G1_CREATURE_V5_MAX;
         ++i) {
        const DM2_V1_G1CreatureV5Material *material =
            &receipt->materials[i];
        if (material->object_id == object_id &&
            material->map_x == map_x && material->map_y == map_y &&
            material->creature_type == (uint8_t)creature_type &&
            material->image_field == (uint8_t)image_field &&
            material->width == width && material->height == height &&
            material->palette_hash == palette_hash &&
            material->decoded_hash == decoded_hash) {
            return 1;
        }
    }
    return 0;
}

void dm2_v1_viewport_set_g1_weapon_map_chip_materials(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1WeaponMapChipRuntimeReceipt *receipt)
{
    if (!s) return;
    s->g1_weapon_map_chip_materials = receipt && receipt->valid ? receipt : NULL;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_container_map_chip_materials(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1ContainerMapChipRuntimeReceipt *receipt)
{
    if (!s) return;
    s->g1_container_map_chip_materials =
        receipt && receipt->valid ? receipt : NULL;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_scene_creature_material(
    DM2_V1_ViewportState *s, int ready, int map_x, int map_y,
    int creature_type, int gdat_index, int width, int height, int stride,
    uint32_t palette_hash)
{
    if (!s) return;
    s->g1_scene_creature_material_ready =
        ready && creature_type >= 0 && creature_type <= 0xff &&
        gdat_index != 0 && width > 0 && height > 0 && stride >= width &&
        palette_hash != 0u;
    s->g1_scene_creature_material_map_x = map_x;
    s->g1_scene_creature_material_map_y = map_y;
    s->g1_scene_creature_material_type = creature_type;
    s->g1_scene_creature_material_gdat_index = gdat_index;
    s->g1_scene_creature_material_width = width;
    s->g1_scene_creature_material_height = height;
    s->g1_scene_creature_material_stride = stride;
    s->g1_scene_creature_material_pixels = NULL;
    s->g1_scene_creature_material_pixel_hash = 0u;
    memset(s->g1_scene_creature_material_palette16, 0,
           sizeof(s->g1_scene_creature_material_palette16));
    s->g1_scene_creature_material_palette_hash = palette_hash;
    s->g1_scene_creature_material_consumed_count = 0;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_scene_creature_material_direct(
    DM2_V1_ViewportState *s, int ready, int map_x, int map_y,
    int creature_type, int gdat_index, const uint8_t *pixels,
    int width, int height, int stride, const uint8_t palette16[16],
    uint32_t palette_hash, uint32_t expected_pixel_hash)
{
    dm2_v1_viewport_set_g1_scene_creature_material(
        s, ready, map_x, map_y, creature_type, gdat_index, width, height,
        stride, palette_hash);
    if (!s) return;
    if (!s->g1_scene_creature_material_ready || !pixels || !palette16) {
        s->g1_scene_creature_material_ready = 0;
        return;
    }
    s->g1_scene_creature_material_pixels = pixels;
    s->g1_scene_creature_material_pixel_hash =
        dm2_v1_viewport_indexed_pixel_hash(pixels, width, height, stride);
    if (s->g1_scene_creature_material_pixel_hash == 0u ||
        (expected_pixel_hash != 0u &&
         s->g1_scene_creature_material_pixel_hash != expected_pixel_hash)) {
        s->g1_scene_creature_material_ready = 0;
        return;
    }
    memcpy(s->g1_scene_creature_material_palette16, palette16,
           sizeof(s->g1_scene_creature_material_palette16));
}

void dm2_v1_viewport_set_g1_scene_item_material_direct(
    DM2_V1_ViewportState *s, int ready, int item_category, int item_type,
    int gdat_index, uint16_t object_id, int map_x, int map_y,
    const uint8_t *pixels, int width, int height, int stride,
    const uint8_t palette16[16], uint32_t palette_hash,
    uint32_t expected_pixel_hash)
{
    if (!s) return;
    s->g1_scene_item_material_ready =
        ready && item_category >= 0x10 && item_category <= 0x15 &&
        item_type >= 0 && item_type <= 0xff && gdat_index != 0 &&
        object_id != 0xfffeu && pixels && width > 0 && height > 0 &&
        stride >= width && palette16 && palette_hash != 0u &&
        expected_pixel_hash != 0u;
    s->g1_scene_item_material_category = item_category;
    s->g1_scene_item_material_type = item_type;
    s->g1_scene_item_material_gdat_index = gdat_index;
    s->g1_scene_item_material_object_id = object_id;
    s->g1_scene_item_material_map_x = map_x;
    s->g1_scene_item_material_map_y = map_y;
    s->g1_scene_item_material_width = width;
    s->g1_scene_item_material_height = height;
    s->g1_scene_item_material_stride = stride;
    s->g1_scene_item_material_pixels = NULL;
    s->g1_scene_item_material_pixel_hash = 0u;
    memset(s->g1_scene_item_material_palette16, 0,
           sizeof(s->g1_scene_item_material_palette16));
    s->g1_scene_item_material_palette_hash = 0u;
    s->g1_scene_item_material_raw_gfx256_hash = 0u;
    s->g1_scene_item_material_raw_gfx256_receipt_hash = 0u;
    s->g1_scene_item_material_raw4_hash = 0u;
    s->g1_scene_item_material_raw4_receipt_hash = 0u;
    s->g1_scene_item_material_consumed_count = 0;
    if (!s->g1_scene_item_material_ready) return;
    s->g1_scene_item_material_pixel_hash =
        dm2_v1_viewport_indexed_pixel_hash(pixels, width, height, stride);
    if (s->g1_scene_item_material_pixel_hash != expected_pixel_hash) {
        s->g1_scene_item_material_ready = 0;
        return;
    }
    s->g1_scene_item_material_pixels = pixels;
    memcpy(s->g1_scene_item_material_palette16, palette16,
           sizeof(s->g1_scene_item_material_palette16));
    s->g1_scene_item_material_palette_hash = palette_hash;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_scene_static_item_material_direct(
    DM2_V1_ViewportState *s, int ready, int item_category, int item_type,
    int gdat_index, uint16_t object_id, int map_x, int map_y,
    const uint8_t *pixels, int width, int height, int stride,
    const uint8_t palette16[16], uint32_t palette_hash,
    uint32_t expected_pixel_hash, uint32_t raw_gfx256_hash,
    uint32_t raw_gfx256_receipt_hash, uint32_t raw4_hash,
    uint32_t raw4_receipt_hash)
{
    dm2_v1_viewport_set_g1_scene_item_material_direct(s, ready, item_category,
        item_type, gdat_index, object_id, map_x, map_y, pixels, width, height,
        stride, palette16, palette_hash, expected_pixel_hash);
    if (!s || !s->g1_scene_item_material_ready || !raw_gfx256_hash ||
        !raw_gfx256_receipt_hash || !raw4_hash || !raw4_receipt_hash) {
        if (s) s->g1_scene_item_material_ready = 0;
        return;
    }
    s->g1_scene_item_material_raw_gfx256_hash = raw_gfx256_hash;
    s->g1_scene_item_material_raw_gfx256_receipt_hash = raw_gfx256_receipt_hash;
    s->g1_scene_item_material_raw4_hash = raw4_hash;
    s->g1_scene_item_material_raw4_receipt_hash = raw4_receipt_hash;
}

void dm2_v1_viewport_set_g1_scene_static_item_materials_direct(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1SceneStaticItemMaterial *materials,
    int material_count)
{
    int i;

    if (!s) return;
    memset(s->g1_scene_static_item_materials, 0,
           sizeof(s->g1_scene_static_item_materials));
    s->g1_scene_static_item_material_count = 0;
    s->g1_scene_static_item_material_consumed_count = 0;
    if (!materials || material_count <= 0 ||
        material_count > DM2_V1_G1_SCENE_STATIC_ITEM_MATERIAL_MAX) {
        return;
    }
    for (i = 0; i < material_count; ++i) {
        const DM2_V1_G1SceneStaticItemMaterial *source = &materials[i];
        DM2_V1_G1SceneStaticItemMaterial *target =
            &s->g1_scene_static_item_materials[i];
        uint32_t pixel_hash;

        if (!source->ready ||
            (source->item_category < 0x10 || source->item_category > 0x15) ||
            source->item_type < 0 || source->item_type > 0xff ||
            source->gdat_index == 0 || source->object_id == 0xfffeu ||
            !source->pixels || source->width <= 0 || source->height <= 0 ||
            source->stride < source->width || source->palette_hash == 0u ||
            source->pixel_hash == 0u || source->raw_gfx256_hash == 0u ||
            source->raw_gfx256_receipt_hash == 0u || source->raw4_hash == 0u ||
            source->raw4_receipt_hash == 0u) {
            memset(s->g1_scene_static_item_materials, 0,
                   sizeof(s->g1_scene_static_item_materials));
            return;
        }
        pixel_hash = dm2_v1_viewport_indexed_pixel_hash(
            source->pixels, source->width, source->height, source->stride);
        if (pixel_hash == 0u || pixel_hash != source->pixel_hash) {
            memset(s->g1_scene_static_item_materials, 0,
                   sizeof(s->g1_scene_static_item_materials));
            return;
        }
        *target = *source;
    }
    s->g1_scene_static_item_material_count = material_count;
    s->dirty = 1;
}

static const DM2_V1_G1SceneStaticItemMaterial *
dm2_v1_viewport_find_g1_scene_static_item_material(
    const DM2_V1_ViewportState *s, const DM2_V1_ItemRender *item)
{
    int i;

    if (!s || !item || !item->source_static_object_admitted ||
        item->source_gdat_field == 0xf9u) return NULL;
    for (i = 0; i < s->g1_scene_static_item_material_count; ++i) {
        const DM2_V1_G1SceneStaticItemMaterial *material =
            &s->g1_scene_static_item_materials[i];
        if (material->ready &&
            material->item_category == item->item_category &&
            material->item_type == item->item_type &&
            material->gdat_index == item->gdat_index &&
            material->object_id == item->object_id &&
            material->map_x == item->map_x && material->map_y == item->map_y &&
            material->raw_gfx256_hash == item->source_static_object_raw_gfx256_hash &&
            material->raw_gfx256_receipt_hash ==
                item->source_static_object_raw_gfx256_receipt_hash &&
            material->raw4_hash == item->source_static_object_raw4_hash &&
            material->raw4_receipt_hash ==
                item->source_static_object_raw4_receipt_hash) {
            return material;
        }
    }
    return NULL;
}

void dm2_v1_viewport_set_g1_scene_wall_button_material_direct(
    DM2_V1_ViewportState *s, int ready, int gdat_index,
    int wall_gfx_index, int field, int map_x, int map_y,
    uint16_t object_id, const uint8_t *pixels, int width, int height,
    int stride, const uint8_t palette16[16], uint32_t palette_hash,
    uint32_t expected_pixel_hash, uint16_t raw_index,
    const uint8_t *raw_bytes, size_t raw_byte_count, uint32_t raw_hash,
    uint32_t raw_receipt_hash)
{
    if (!s) return;
    s->g1_scene_wall_button_material_ready =
        ready && gdat_index != 0 && wall_gfx_index >= 0 &&
        wall_gfx_index <= 0xff && field == 1 && object_id != 0xfffeu &&
        pixels && width > 0 && height > 0 && stride >= width && palette16 &&
        palette_hash != 0u && expected_pixel_hash != 0u && raw_bytes &&
        raw_byte_count != 0u && raw_byte_count <= (size_t)INT_MAX &&
        raw_hash != 0u && raw_receipt_hash != 0u &&
        dm2_v1_viewport_indexed_pixel_hash(raw_bytes, (int)raw_byte_count,
                                           1, (int)raw_byte_count) == raw_hash;
    s->g1_scene_wall_button_material_gdat_index = gdat_index;
    s->g1_scene_wall_button_material_wall_gfx_index = wall_gfx_index;
    s->g1_scene_wall_button_material_field = field;
    s->g1_scene_wall_button_material_map_x = map_x;
    s->g1_scene_wall_button_material_map_y = map_y;
    s->g1_scene_wall_button_material_object_id = object_id;
    s->g1_scene_wall_button_material_width = width;
    s->g1_scene_wall_button_material_height = height;
    s->g1_scene_wall_button_material_stride = stride;
    s->g1_scene_wall_button_material_pixels = NULL;
    s->g1_scene_wall_button_material_pixel_hash = 0u;
    memset(s->g1_scene_wall_button_material_palette16, 0,
           sizeof(s->g1_scene_wall_button_material_palette16));
    s->g1_scene_wall_button_material_palette_hash = 0u;
    s->g1_scene_wall_button_material_raw_index = 0u;
    s->g1_scene_wall_button_material_raw_bytes = NULL;
    s->g1_scene_wall_button_material_raw_byte_count = 0u;
    s->g1_scene_wall_button_material_raw_hash = 0u;
    s->g1_scene_wall_button_material_receipt_hash = 0u;
    s->g1_scene_wall_button_material_consumed_count = 0;
    if (!s->g1_scene_wall_button_material_ready) return;
    s->g1_scene_wall_button_material_pixel_hash =
        dm2_v1_viewport_indexed_pixel_hash(pixels, width, height, stride);
    if (s->g1_scene_wall_button_material_pixel_hash != expected_pixel_hash) {
        s->g1_scene_wall_button_material_ready = 0;
        return;
    }
    s->g1_scene_wall_button_material_pixels = pixels;
    memcpy(s->g1_scene_wall_button_material_palette16, palette16,
           sizeof(s->g1_scene_wall_button_material_palette16));
    s->g1_scene_wall_button_material_palette_hash = palette_hash;
    s->g1_scene_wall_button_material_raw_index = raw_index;
    s->g1_scene_wall_button_material_raw_bytes = raw_bytes;
    s->g1_scene_wall_button_material_raw_byte_count = raw_byte_count;
    s->g1_scene_wall_button_material_raw_hash = raw_hash;
    s->g1_scene_wall_button_material_receipt_hash = raw_receipt_hash;
    s->dirty = 1;
}

void dm2_v1_viewport_set_g1_wall_gfx_materials(
    DM2_V1_ViewportState *s,
    const DM2_V1_G1TextWallGfxRuntimeReceipt *text_receipt,
    const DM2_V1_G1ActuatorWallGfxRuntimeReceipt *actuator_receipt)
{
    if (!s) return;
    s->g1_text_wall_gfx_materials =
        text_receipt && text_receipt->valid ? text_receipt : NULL;
    s->g1_actuator_wall_gfx_materials =
        actuator_receipt && actuator_receipt->valid ? actuator_receipt : NULL;
    s->dirty = 1;
}

void dm2_v1_viewport_set_gdat_interface_hud_layout(
    DM2_V1_ViewportState *s,
    const DM2_V1_InterfaceHudLayout *layout)
{
    if (!s) return;
    s->gdat_interface_hud_layout = layout && layout->valid ? layout : NULL;
    s->dirty = 1;
}

int dm2_v1_viewport_hud_dynamic_overlay_ready(
    const DM2_V1_ViewportState *s,
    const DM2_V1_HudChampionSlotRender *champion,
    int champion_slot)
{
    /* SKWIN/SkWinCore.cpp draws the active champion data through the expanded
     * dt04 rectangles, the interface palette, and QUERY_FONT's dt07 rows.
     * All four inputs must stay boot/session-owned in a source-only frame. */
    return s && champion && champion_slot >= 0 &&
        champion_slot < (int)DM2_V1_INTERFACE_HUD_CHAMPION_COUNT &&
        champion->state_source_bound &&
        champion->stat_bar_color_source_bound &&
        champion->stat_bar_color < 16u &&
        s->gdat_interface_hud_layout &&
        (s->gdat_interface_hud_layout->portrait_valid_mask &
            (uint8_t)(1u << champion_slot)) &&
        (s->gdat_interface_hud_layout->name_valid_mask &
            (uint8_t)(1u << champion_slot)) &&
        s->gdat_interface_hud_layout->status_valid_mask[champion_slot] == 0x07u &&
        s->gdat_interface_palette_ready &&
        s->gdat_interface_palette_hash != 0u &&
        s->gdat_interface_font_rows &&
        s->gdat_interface_font_hash != 0u;
}

void dm2_v1_viewport_set_gdat_interface_rect14(
    DM2_V1_ViewportState *s,
    const uint8_t *rows,
    uint32_t row_count,
    uint32_t hash)
{
    if (!s) return;
    /* skproject/SKWIN/SkWinCore.cpp QUERY_CREATURE_PICST consumes the
     * LOAD_GDAT_INTERFACE_00_0A table only after runtime has checked its
     * host receipt. An empty or unhashed buffer is never a drawable owner. */
    s->gdat_interface_rect14_rows = rows && row_count > 0u && hash != 0u
        ? rows : NULL;
    s->gdat_interface_rect14_row_count =
        s->gdat_interface_rect14_rows ? row_count : 0u;
    s->gdat_interface_rect14_hash =
        s->gdat_interface_rect14_rows ? hash : 0u;
    s->dirty = 1;
}

/* ── Wall frame lookup ────────────────────────────────────────────── */

const DM2_WallFrame *dm2_v1_get_wall_frame(int view_square)
{
    if (view_square < 0 || view_square >= DM2_SQ_COUNT) return NULL;
    return &g_dm2_wall_frames[view_square];
}

int dm2_v1_viewport_wall_field_for_square(int view_square)
{
    int cell;
    if (view_square < 0 || view_square >= DM2_SQ_COUNT) return -1;
    if (g_dm2_wall_frames[view_square].byte_width == 0 ||
        g_dm2_wall_frames[view_square].height == 0) {
        return -1;
    }
    cell = dm2_v1_viewport_skproject_cell_for_square(view_square);
    if (cell < 0) return -1;
    /* SKULLWIN/c_gui_vp.cpp::DM2_DRAW_WALL uses cell+0x22 through cell 15,
     * then shares GRAPHICSSET field 0x32 for source cells 16..22. */
    return DM2_V1_VIEWPORT_GFX_WALL_FIELD_FIRST +
        (cell < 16 ? cell : 0x10);
}

int dm2_v1_viewport_draw_dungeon_tiles_pass_for_square(int view_square)
{
    int cell;
    if (view_square < 0 || view_square >= DM2_SQ_COUNT ||
        dm2_v1_viewport_wall_field_for_square(view_square) <
            DM2_V1_VIEWPORT_GFX_WALL_FIELD_FIRST) {
        return -1;
    }
    cell = dm2_v1_viewport_skproject_cell_for_square(view_square);
    /* Cell zero is the player tile and is handled by the later front-tile
     * route; all other mapped cells belong to table1d7029. */
    if (cell == 0) return -1;
    return dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
}

int dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(int skproject_cell)
{
    if (skproject_cell < 0 || skproject_cell > 0xff) return -1;
    for (int pass = 0; pass < (int)(sizeof(s_dm2_draw_dungeon_tiles_cells) /
                                    sizeof(s_dm2_draw_dungeon_tiles_cells[0]));
         ++pass) {
        if (s_dm2_draw_dungeon_tiles_cells[pass] == (uint8_t)skproject_cell) {
            return pass;
        }
    }
    return -1;
}

int dm2_v1_viewport_wall_graphic_index_for_square(int view_square)
{
    return dm2_v1_viewport_wall_graphic_index_for_graphicsset(
        DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET, view_square);
}

int dm2_v1_viewport_wall_graphic_index_for_graphicsset(int graphicsset_index,
                                                        int view_square)
{
    int field = dm2_v1_viewport_wall_field_for_square(view_square);

    if (field < 0 || graphicsset_index < 0 || graphicsset_index > 0xff) {
        return 0;
    }
    /* ReDMCSB lineage: SkWinCore.cpp DRAW_WALL lines 47466-47474 queries
     * GDAT_CATEGORY_GRAPHICSSET with the live iMapGfx for each wall cell. */
    if (graphicsset_index == DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET) {
        return DM2_V1_VIEWPORT_GFX_WALL_FIELD_BASE - field;
    }
    return DM2_V1_VIEWPORT_GFX_WALL_GRAPHICSSET_BASE -
           (graphicsset_index << 8) - field;
}

int dm2_v1_viewport_wall_graphic_address(int gdat_index,
                                         int *out_graphicsset_index,
                                         int *out_field)
{
    int packed;
    int graphicsset_index;
    int field;

    if (!out_graphicsset_index || !out_field) return 0;
    if (gdat_index <= DM2_V1_VIEWPORT_GFX_WALL_FIELD_BASE -
                          DM2_V1_VIEWPORT_GFX_WALL_FIELD_FIRST &&
        gdat_index > DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE) {
        field = DM2_V1_VIEWPORT_GFX_WALL_FIELD_BASE - gdat_index;
        *out_graphicsset_index = DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET;
        *out_field = field;
        return 1;
    }
    packed = DM2_V1_VIEWPORT_GFX_WALL_GRAPHICSSET_BASE - gdat_index;
    graphicsset_index = (packed >> 8) & 0xff;
    field = packed & 0xff;
    if (packed < 0 || packed > 0xff3f ||
        gdat_index > DM2_V1_VIEWPORT_GFX_WALL_GRAPHICSSET_BASE ||
        field < DM2_V1_VIEWPORT_GFX_WALL_FIELD_FIRST || field >= 0x40) {
        return 0;
    }
    *out_graphicsset_index = graphicsset_index;
    *out_field = field;
    return 1;
}

int dm2_v1_viewport_build_wall_panel_render_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_WallPanelRenderPlan *out_plan)
{
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    /* DRAW_WALL reads glbMapGraphicsSet. The planner is also consumed by
     * M11 before viewport drawing, so it must reject an absent G1 owner here
     * rather than encode the former renderer-default graphics set. */
    if (s && s->source_materials_required && !s->gdat_scene_control_ready) {
        return 0;
    }
    out_plan->party_direction = s ? (s->party_dir & 3) : 0;
    /* The source scheduler owns the wall traversal. Do not reuse the DM1
     * depth ordering: DM2_DRAW_DUNGEON_TILES walks table1d7029 and invokes
     * DRAW_WALL_TILE for a cell only at that pass. */
    for (int step = 0; step < (int)(sizeof(s_dm2_draw_dungeon_tiles_cells) /
                                    sizeof(s_dm2_draw_dungeon_tiles_cells[0]));
         ++step) {
        int cell = s_dm2_draw_dungeon_tiles_cells[step];
        int square = -1;
        const DM2_WallFrame *frame;
        const DM2_V1_GdatWallM11Command *source_command = NULL;
        int graphicsset_index = s && s->gdat_scene_control_ready
            ? s->gdat_scene_material_index
            : DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET;
        int gdat_index;
        DM2_V1_WallPanelRender *row;

        for (int candidate = 0; candidate < DM2_SQ_COUNT; ++candidate) {
            if (dm2_v1_viewport_skproject_cell_for_square(candidate) == cell) {
                square = candidate;
                break;
            }
        }
        frame = square >= 0 ? dm2_v1_get_wall_frame(square) : NULL;
        gdat_index = square >= 0
            ? dm2_v1_viewport_wall_graphic_index_for_graphicsset(
                graphicsset_index, square)
            : 0;

        /* G1/c_map has already projected this source cell into the matching
         * logical frame. In source-required mode, absent terrain is not
         * permission to draw the generic GRAPHICSSET panel. */
        if (s && s->source_materials_required &&
            (s->gdat_wall_material_plan || s->skproject_wall_cell_mask != 0u)) {
            if ((s->skproject_wall_cell_mask & (UINT32_C(1) << cell)) == 0u)
                continue;
            if (s->gdat_wall_material_plan) {
                for (int j = 0; j < s->gdat_wall_material_plan->command_count; ++j) {
                    if (s->gdat_wall_material_plan->commands[j].skproject_cell == cell) {
                        source_command = &s->gdat_wall_material_plan->commands[j];
                        break;
                    }
                }
            }
            if (!source_command) continue;
            gdat_index = source_command->field;
        } else if (square < 0) {
            continue;
        } else if (s && s->source_materials_required &&
                   (s->squares[square].flags & DM2_SQF_HAS_WALL) == 0u) {
            continue;
        }
        /* Cell zero is not listed by table1d7029 and reaches the front tile
         * through its separate source route. */
        if ((!source_command && (!frame || frame->byte_width == 0 || frame->height == 0)) ||
            gdat_index == 0 ||
            out_plan->panel_count >= DM2_V1_WALL_PANEL_RENDER_MAX) {
            continue;
        }
        row = &out_plan->panels[out_plan->panel_count++];
        row->render_step = step;
        row->view_square = square;
        row->skproject_cell = cell;
        row->gdat_index = gdat_index;
        row->src_rect = source_command ? (DM2_V1_ViewportRect){
            source_command->source_x, source_command->source_y,
            source_command->source_width, source_command->source_height
        } : (DM2_V1_ViewportRect){
            frame->blit_x,
            frame->blit_y,
            frame->byte_width,
            frame->height
        };
        row->dst_rect = source_command ? (DM2_V1_ViewportRect){
            source_command->destination_x, source_command->destination_y,
            source_command->destination_width, source_command->destination_height
        } : (DM2_V1_ViewportRect){
            frame->left_x,
            frame->top_y,
            frame->right_x - frame->left_x + 1,
            frame->bottom_y - frame->top_y + 1
        };
        /* SKWIN c_gui_vp.cpp::DM2_DRAW_WALL resolves this cell's GDAT
         * image before blitting. The plan intentionally has no colour
         * fallback: an unresolved source image is a no-draw condition. */
        out_plan->selected_cell_mask |= UINT32_C(1) << cell;
        if (square >= 0)
            out_plan->selected_square_mask |= (uint16_t)(1u << (unsigned)square);
    }
    return 1;
}

int dm2_v1_viewport_door_frame_field_for_square(int view_square)
{
    switch (view_square) {
    case DM2_SQ_D0C:
        return DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FRONT;
    case DM2_SQ_D1C:
        return DM2_V1_VIEWPORT_GFX_DOOR_FRAME_D1C;
    case DM2_SQ_D2C:
        return DM2_V1_VIEWPORT_GFX_DOOR_FRAME_D2C;
    default:
        return -1;
    }
}

int dm2_v1_viewport_door_top_frame_source(int view_square, int *out_field,
                                          int *out_rect_number)
{
    /* SKULLWIN/dm2data.cpp table1d6efd and table1d6f0b, indexed by
     * table1d6ad0 cell. DRAW_DOOR_FRAMES tests the top-frame flag first. */
    static const int fields[14] = {
        -1, -1, -1, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, -1, -1, -1, -1, -1
    };
    static const int rects[14] = {
        0, 0, 0, 0x2f2, 0x2f1, 0x2f3, 0x2ef, 0x2ee, 0x2f0, 0, 0, 0, 0, 0
    };
    int cell = dm2_v1_viewport_skproject_cell_for_square(view_square);
    if (!out_field || !out_rect_number || cell < 0 || cell >= 14 ||
        fields[cell] < 0 || !rects[cell]) return 0;
    *out_field = fields[cell];
    *out_rect_number = rects[cell];
    return 1;
}

int dm2_v1_viewport_door_frame_graphic_index_for_square(int view_square)
{
    int field = dm2_v1_viewport_door_frame_field_for_square(view_square);
    if (field < 0) return 0;
    return DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - field;
}

int dm2_v1_viewport_door_frame_graphic_index_for_graphicsset(
    int graphicsset_index, int view_square)
{
    int field = dm2_v1_viewport_door_frame_field_for_square(view_square);

    if (field < 0 || graphicsset_index < 0 || graphicsset_index > 0xff) {
        return 0;
    }
    if (graphicsset_index == DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET) {
        return DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - field;
    }
    return DM2_V1_VIEWPORT_GFX_DOOR_FRAME_GRAPHICSSET_BASE -
        (graphicsset_index << 8) - field;
}

int dm2_v1_viewport_door_side_frame_source_for_movement(
    int view_square, int side, int movement_active,
    int *out_graphicsset_field, int *out_rect_number, int *out_mirror_flip,
    int *out_offset_x, int *out_offset_y)
{
    /* SKWIN/skval1.h: tlbGraphicsDoorSideFrames[14][2]. */
    static const uint8_t side_frames[14][2] = {
        { 0xd3u, 0xd4u }, { 0xffu, 0xffu }, { 0xffu, 0xffu },
        { 0x07u, 0x08u }, { 0xffu, 0xd5u }, { 0xd6u, 0xffu },
        { 0x09u, 0x0au }, { 0xffu, 0xd7u }, { 0xd8u, 0xffu },
        { 0xffu, 0xffu }, { 0xffu, 0xffu }, { 0x0bu, 0x0cu },
        { 0x0du, 0x0eu }, { 0x0fu, 0x10u }
    };
    static const uint8_t movement_cells[14] = {
        0x00u, 0x02u, 0x01u, 0x03u, 0x05u, 0x04u, 0x06u,
        0x08u, 0x07u, 0x0au, 0x09u, 0x0bu, 0x0du, 0x0cu
    };
    int cell;
    int material_cell;
    int material_side;
    uint8_t field;

    if (!out_graphicsset_field || !out_rect_number || !out_mirror_flip ||
        !out_offset_x || !out_offset_y || side < 0 || side > 1) return 0;
    cell = dm2_v1_viewport_skproject_cell_for_square(view_square);
    if (cell < 0 || cell >= 14) return 0;
    /* SKULLWIN c_gui_vp.cpp:2390-2404: v1e12d0 selects table1d6b2c[cell],
     * then left reads table1d6ee1[row][1] and right reads [row][0]. */
    material_cell = movement_active ? movement_cells[cell] : cell;
    material_side = movement_active ? 1 - side : side;
    field = side_frames[material_cell][material_side];
    if (field == 0xffu) return 0;
    *out_graphicsset_field = field;
    *out_rect_number = 5000 + cell * 25 + (side == 0 ? 10 : 14);
    /* DRAW_DOOR_FRAMES: left uses QUERY_TEMP_PICST(0,...,rect,4), right
     * uses QUERY_TEMP_PICST(1,...,rect,3), then applies these offsets. */
    *out_mirror_flip = side == 0 ? 0 : 1;
    *out_offset_x = side == 0 ? -2 : 2;
    *out_offset_y = 4;
    return 1;
}

int dm2_v1_viewport_door_side_frame_source(int view_square, int side,
                                           int *out_graphicsset_field,
                                           int *out_rect_number,
                                           int *out_mirror_flip,
                                           int *out_offset_x,
                                           int *out_offset_y)
{
    return dm2_v1_viewport_door_side_frame_source_for_movement(
        view_square, side, 0, out_graphicsset_field, out_rect_number,
        out_mirror_flip, out_offset_x, out_offset_y);
}

int dm2_v1_viewport_door_panel_field_for_square(int view_square)
{
    switch (view_square) {
    case DM2_SQ_D0C:
        return DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FRONT;
    case DM2_SQ_D1C:
    case DM2_SQ_D1L:
    case DM2_SQ_D1R:
        return DM2_V1_VIEWPORT_GFX_DOOR_PANEL_D1C;
    case DM2_SQ_D2C:
    case DM2_SQ_D2L:
    case DM2_SQ_D2R:
        return DM2_V1_VIEWPORT_GFX_DOOR_PANEL_D2C;
    case DM2_SQ_D3C:
    case DM2_SQ_D3L:
    case DM2_SQ_D3R:
    case DM2_SQ_D3L2:
    case DM2_SQ_D3R2:
        return 2;
    default:
        return -1;
    }
}

int dm2_v1_viewport_door_panel_graphic_index_for_square(int view_square)
{
    int field = dm2_v1_viewport_door_panel_field_for_square(view_square);
    if (field < 0) return 0;
    return DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_BASE - field;
}

int dm2_v1_viewport_door_panel_graphic_index_for_record(int view_square,
                                                        int door_gfx_index,
                                                        int opening_dir)
{
    int field = dm2_v1_viewport_door_panel_field_for_square(view_square);
    int record_field;
    if (field < 0) return 0;
    if (door_gfx_index < 0) door_gfx_index = 0;
    if (door_gfx_index > 0xff) door_gfx_index = 0xff;
    /* skproject SKWIN/SkWinCore.cpp lines 46405-46431 fetch the panel from
     * GDAT_CATEGORY_DOORS using glbMapDoorType[DoorType()]. Lines 46580-46606
     * use OpeningDir() to select the split/position path for moving panels. */
    record_field = field & DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_MASK;
    record_field |= (opening_dir & 1) <<
        DM2_V1_VIEWPORT_GFX_DOOR_PANEL_OPENING_SHIFT;
    record_field |= (door_gfx_index & 0xff) <<
        DM2_V1_VIEWPORT_GFX_DOOR_PANEL_INDEX_SHIFT;
    return DM2_V1_VIEWPORT_GFX_DOOR_RECORD_PANEL_FIELD_BASE - record_field;
}

int dm2_v1_viewport_door_ornate_graphic_index(int door_ornate_index,
                                              int view_square)
{
    int field = dm2_v1_viewport_door_panel_field_for_square(view_square);
    int packed;
    if (field < 0 || door_ornate_index <= 0) return 0;
    if (door_ornate_index > 0xff) door_ornate_index = 0xff;
    /* skproject SKWIN/SkWinCore.cpp lines 46477-46510 draws Door::OrnateIndex()
     * through GDAT_CATEGORY_DOOR_GFX after the base door panel. */
    packed = ((door_ornate_index & 0xff) <<
              DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT) |
             (field & DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_FIELD_MASK);
    return DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE - packed;
}

int dm2_v1_viewport_door_destroyed_mask_graphic_index(int door_gfx_index,
                                                      int view_square)
{
    int field = dm2_v1_viewport_door_panel_field_for_square(view_square);
    int packed;
    if (field < 0) return 0;
    if (door_gfx_index < 0) door_gfx_index = 0;
    if (door_gfx_index > 0xff) door_gfx_index = 0xff;
    /* skproject SKWIN/SkWinCore.cpp lines 46513-46535 overlays the destroyed
     * mask from GDAT_CATEGORY_DOORS when tile door state is 5. */
    packed = ((door_gfx_index & 0xff) <<
              DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT) |
             (field & DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_FIELD_MASK);
    return DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE - packed;
}

int dm2_v1_viewport_door_button_field_for_state(int pushed)
{
    /* skproject SKWIN/SkWinCore.cpp DRAW_DOOR_FRAMES line ~46342 calls
     * DRAW_DEFAULT_DOOR_BUTTON(GDAT_CATEGORY_DOOR_BUTTONS, 0,
     * door->ButtonState() * 5, iViewportCell). */
    return pushed ? DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_PUSHED
                  : DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_RELEASED;
}

int dm2_v1_viewport_door_button_graphic_index_for_state(int pushed)
{
    int field = dm2_v1_viewport_door_button_field_for_state(pushed);
    return DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_FIELD_BASE - field;
}

int dm2_v1_viewport_door_open_pct_from_state(int door_state,
                                             int explicit_open_pct)
{
    int source_pct;

    if (door_state < 0 || door_state > 5) {
        door_state = 4; /* unknown state -> closed, fail-closed */
    }
    source_pct = dm2_v1_creature_door_open_pct_from_state(door_state);
    /* An explicit runtime percentage is authoritative for animation frames.
     * When the caller leaves it at zero, derive the percentage from the
     * source state table so OPEN (0), partial states (1..3), CLOSED (4) and
     * DESTROYED (5) all carry the correct panel visibility. */
    if (explicit_open_pct > 0 && explicit_open_pct <= 100) {
        return explicit_open_pct;
    }
    return source_pct;
}

static const int8_t s_dm2_square_to_skproject_cell[DM2_SQ_COUNT] = {
    /* c_map.cpp table1d6ad0 coordinates for the twelve frame slots. */
    /* D3C */ 11, /* D3L */ 12, /* D3R */ 13,
    /* D2C */  6, /* D2L */  7, /* D2R */  8,
    /* D1C */  3, /* D1L */  4, /* D1R */  5,
    /* D0C */  0, /* D0L */  1, /* D0R */  2,
};

static const int8_t s_dm2_skproject_rectno_door_button[14] = {
    /* skproject SKWINSPX/src/v4/kskval1.h line 62:
     * tlbRectnoDoorButton =
     *   {4,-1,-1,3,-1,-1,2,-1,-1,-1,-1,1,-1,0}. */
     4, -1, -1,  3, -1, -1,  2,
    -1, -1, -1, -1,  1, -1,  0,
};

int dm2_v1_viewport_skproject_cell_for_square(int view_square)
{
    if (view_square < 0 || view_square >= DM2_SQ_COUNT) return -1;
    return s_dm2_square_to_skproject_cell[view_square];
}

int dm2_v1_viewport_door_button_rectno_for_square(int view_square)
{
    int cell = dm2_v1_viewport_skproject_cell_for_square(view_square);
    if (cell < 0 || cell >= (int)(sizeof s_dm2_skproject_rectno_door_button /
                                  sizeof s_dm2_skproject_rectno_door_button[0])) {
        return -1;
    }
    return s_dm2_skproject_rectno_door_button[cell];
}

int dm2_v1_viewport_door_button_clickable_for_square(int view_square)
{
    int rectno = dm2_v1_viewport_door_button_rectno_for_square(view_square);
    /* skproject SKWIN/SkWinCore.cpp DRAW_DEFAULT_DOOR_BUTTON lines
     * ~46261-46264 calls MAKE_BUTTON_CLICKABLE only for rectno 3 and 4. */
    return rectno == 3 || rectno == 4;
}

int dm2_v1_viewport_wall_button_graphic_index(int wall_gfx_index,
                                              int wall_gfx_field)
{
    int packed;
    if (wall_gfx_index < 0 || wall_gfx_index > 0xFF ||
        wall_gfx_field < 0 || wall_gfx_field > 0xFF) {
        return 0;
    }
    packed = (wall_gfx_index << DM2_V1_VIEWPORT_GFX_WALL_BUTTON_INDEX_SHIFT) |
             (wall_gfx_field & DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_MASK);
    return DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_BASE - packed;
}

int dm2_v1_viewport_creature_graphic_index(int creature_type,
                                           int frame_index)
{
    int packed;
    if (creature_type < 0 || creature_type > 0xFF ||
        frame_index < 0 || frame_index > 0xFF) {
        return 0;
    }
    packed = (creature_type << DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT) |
             (frame_index & DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_MASK);
    return DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_BASE - packed;
}

int dm2_v1_viewport_creature_field_graphic_index(int creature_type,
                                                 int image_field)
{
    int packed;
    if (creature_type < 0 || creature_type > 0xff ||
        image_field < 0 || image_field > 0xff) return 0;
    packed = (creature_type << DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT) |
             (image_field & DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_MASK);
    return DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE - packed;
}

int dm2_v1_viewport_item_graphic_index(int item_category,
                                       int item_type,
                                       int frame_index)
{
    int packed;
    if (item_category <= 0 || item_category > 0xFF ||
        item_type < 0 || item_type > 0xFF ||
        frame_index < 0 || frame_index > 0xFF) {
        return 0;
    }
    packed = (item_category << DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) |
             (item_type << DM2_V1_VIEWPORT_GFX_ITEM_INDEX_SHIFT) |
             (frame_index & DM2_V1_VIEWPORT_GFX_ITEM_FIELD_MASK);
    return DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - packed;
}

int dm2_v1_viewport_select_carried_item_image_field(uint16_t selector,
                                                    uint32_t object_index,
                                                    uint32_t game_tick,
                                                    int party_direction,
                                                    uint8_t *out_image_field)
{
    uint16_t frame_count;
    uint16_t mode;
    uint8_t field = 0x18u;

    if (!out_image_field || party_direction < 0 || party_direction > 3) {
        return 0;
    }
    frame_count = selector & 0x000fu;
    if (frame_count == 0u) {
        *out_image_field = field;
        return 1;
    }
    /* _2405_014a delegates this to IS_ITEM_FIT_FOR_EQUIP, whose record and
     * action context is not yet owned by the leader cursor. */
    if ((selector & 0x8000u) != 0u) {
        return 0;
    }
    mode = (selector >> 8) & 0x001fu;
    switch (mode) {
    case 0u:
        field = (uint8_t)(field + (game_tick % frame_count));
        break;
    case 2u:
        field = (uint8_t)(field + party_direction);
        break;
    case 5u:
        field = (uint8_t)(field +
                          ((game_tick + object_index) % frame_count));
        break;
    default:
        /* Modes 1/3/4/6 read random or record charge state. */
        return 0;
    }
    *out_image_field = field;
    return 1;
}

int dm2_v1_viewport_item_category_for_db_pool(int db_pool)
{
    switch (db_pool) {
    case 5:  return 0x10; /* WEAPON */
    case 6:  return 0x11; /* CLOTH */
    case 7:  return 0x12; /* SCROLL */
    case 10: return 0x15; /* MISC */
    default: return 0;
    }
}

int dm2_v1_viewport_projectile_graphic_index(int projectile_category,
                                             int projectile_type,
                                             int frame_index)
{
    int packed;
    if (projectile_category <= 0 || projectile_category > 0xFF ||
        projectile_type < 0 || projectile_type > 0xFF ||
        frame_index < 0 || frame_index > 0xFF) {
        return 0;
    }
    packed = (projectile_category << DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) |
             (projectile_type << DM2_V1_VIEWPORT_GFX_PROJECTILE_INDEX_SHIFT) |
             (frame_index & DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_MASK);
    return DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - packed;
}

int dm2_v1_viewport_hud_portrait_graphic_index(int portrait_index)
{
    int packed;
    if (portrait_index < 0 || portrait_index > 255) {
        return 0;
    }
    /* skproject SKWIN/SkWinCore.cpp T560 draws the right-side status
     * portraits through UI GDAT image queries.  Firestaff packs the
     * source HeroType into a renderer-private index. The source gate owns
     * validation; this packing must not narrow the 8-bit record field. */
    packed = (portrait_index << DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_INDEX_SHIFT) |
             DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD;
    return DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_BASE - packed;
}

int dm2_v1_viewport_hud_core_graphic_index(int field)
{
    if (field < 0 || field > DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK) {
        return 0;
    }
    return DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE - field;
}

int dm2_v1_viewport_hud_hand_action_graphic_index(int possession_index,
                                                   int left_or_right)
{
    int entry;
    if (possession_index < 0 || possession_index > 1 ||
        left_or_right < 0 || left_or_right > 1) {
        return 0;
    }
    entry = (possession_index << 1) + left_or_right + 2;
    return DM2_V1_VIEWPORT_GFX_HUD_HAND_ACTION_BASE - entry;
}

int dm2_v1_viewport_hud_hand_action_graphic_address(
    int gdat_index,
    int *out_possession_index,
    int *out_left_or_right,
    int *out_entry)
{
    int entry = DM2_V1_VIEWPORT_GFX_HUD_HAND_ACTION_BASE - gdat_index;
    if (!out_possession_index || !out_left_or_right || !out_entry ||
        entry < 2 || entry > 5) {
        return 0;
    }
    *out_entry = entry;
    *out_possession_index = (entry - 2) >> 1;
    *out_left_or_right = (entry - 2) & 1;
    return 1;
}

int dm2_v1_viewport_hud_action_icon_graphic_index(int icon_index)
{
    if (icon_index < 0 || icon_index >= DM2_V1_HUD_ACTION_ICON_COUNT) {
        return 0;
    }
    return dm2_v1_viewport_hud_core_graphic_index(
        DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_ICON_BASE + icon_index);
}

int dm2_v1_viewport_map_chip_frame_width(int src_w, int src_h)
{
    if (src_w <= 0 || src_h <= 0) return 0;
    /* skproject SKWIN/SkWinCore.cpp DRAW_CHIP_OF_MAGIC_MAP lines
     * 1001-1037 selects source X as glbMagicMapWidth * frame. DM2's
     * startup constants set glbMagicMapWidth/glbMagicMapHeight to 7, and
     * QUERY_DUNGEON_MAP_CHIP_PICT returns atlas_width / glbMagicMapWidth.
     * Use square tiles for decoded atlases and keep single bitmap fixtures
     * unchanged. */
    if (src_w > src_h && (src_w % src_h) == 0) return src_h;
    return src_w;
}

int dm2_v1_viewport_map_chip_frame_count(int src_w, int src_h)
{
    int frame_w = dm2_v1_viewport_map_chip_frame_width(src_w, src_h);
    if (frame_w <= 0 || src_w <= 0) return 0;
    return src_w / frame_w;
}

int dm2_v1_viewport_map_chip_frame_index(int requested_frame,
                                         int frame_count)
{
    if (frame_count <= 0) return 0;
    if (requested_frame < 0) return 0;
    return requested_frame % frame_count;
}

int dm2_v1_viewport_projectile_frame_for_direction(int requested_frame,
                                                   int projectile_direction,
                                                   int party_direction,
                                                   int frame_count)
{
    int rel;
    if (frame_count <= 0) return 0;
    /* skproject SKWIN/SkWinCore.cpp DRAW_MAP_CHIP lines 1525-1575 uses
     * directional missile frames when QUERY_DUNGEON_MAP_CHIP_PICT reports
     * more than three 7px frames. The source chooses a base missile frame
     * near 3 plus a view-relative direction term before DRAW_CHIP_OF_MAGIC_MAP
     * slices the atlas. Keep short atlases on their requested animation frame. */
    if (frame_count <= 3) {
        return dm2_v1_viewport_map_chip_frame_index(requested_frame,
                                                   frame_count);
    }
    rel = ((projectile_direction & 3) - (party_direction & 3)) & 3;
    return dm2_v1_viewport_map_chip_frame_index(3 + rel, frame_count);
}

int dm2_v1_viewport_projectile_frame_for_map_chip(int requested_frame,
                                                  int projectile_direction,
                                                  int object_direction,
                                                  int party_direction,
                                                  int frame_count,
                                                  int frame_class)
{
    static const int8_t s_skproject_missile_frame_adjust[16] = {
        0, 0, 2, 2,
        0, 2, 2, 0,
        0, 0, -2, -2,
        0, -2, -2, 0
    };
    int motion_rel;
    int object_rel;
    int frame;

    if (frame_count <= 0) return 0;
    if (frame_count <= 3) {
        return dm2_v1_viewport_map_chip_frame_index(requested_frame,
                                                   frame_count);
    }

    /* skproject SKWIN/SkWinCore.cpp `_48ae_011a` lines 10168-10198
     * classifies missile map-chip image coverage. DRAW_MAP_CHIP lines
     * 10691-10718 applies `_4976_3fa8` only for class 1; the other source
     * cases collapse to frame 0 or the base-front frame 3. */
    switch ((uint8_t)frame_class) {
    case DM2_V1_PROJECTILE_FRAME_CLASS_DIRECTIONAL:
        motion_rel = ((projectile_direction & 3) - (party_direction & 3)) & 3;
        object_rel = ((object_direction & 3) - (party_direction & 3)) & 3;
        frame = 3 + motion_rel;
        frame += s_skproject_missile_frame_adjust[
            ((frame - 3) << 2) + object_rel];
        return dm2_v1_viewport_map_chip_frame_index(frame, frame_count);
    case DM2_V1_PROJECTILE_FRAME_CLASS_BASE_FRONT:
        return dm2_v1_viewport_map_chip_frame_index(3, frame_count);
    case DM2_V1_PROJECTILE_FRAME_CLASS_MISSING:
    case DM2_V1_PROJECTILE_FRAME_CLASS_FRONT_ONLY:
    case DM2_V1_PROJECTILE_FRAME_CLASS_FLAT:
    default:
        return 0;
    }
}

int dm2_v1_viewport_projectile_flip_for_direction(int projectile_direction,
                                                  int party_direction)
{
    /* skproject SKWIN/SkGlobal.cpp `_4976_3fa4 = {0,1,3,2}`; DRAW_MAP_CHIP
     * lines 10720-10725 passes it to DRAW_CHIP_OF_MAGIC_MAP for dbMissile. */
    return dm2_v1_viewport_map_chip_flip_for_object_direction(
        projectile_direction, party_direction);
}

int dm2_v1_viewport_map_chip_flip_for_object_direction(int object_direction,
                                                       int party_direction)
{
    static const uint8_t s_skproject_object_flip[4] = { 0, 1, 3, 2 };
    int rel = ((object_direction & 3) - (party_direction & 3)) & 3;
    /* skproject SKWIN/SkGlobal.cpp `_4976_3fa4 = {0,1,3,2}` is also used
     * for creature possession overlays in SkWinCore.cpp DRAW_MAP_CHIP
     * lines 10798-10815, where `(si.Dir() - viewDir) & 3` selects the
     * mirror passed to DRAW_CHIP_OF_MAGIC_MAP. */
    return s_skproject_object_flip[rel];
}

int dm2_v1_viewport_cloud_frame_for_tick(int tick_count,
                                         int frame_count)
{
    if (frame_count <= 0) return 0;
    /* skproject SKWIN/SkWinCore.cpp DRAW_MAP_CHIP lines 10672-10743:
     * dbCloud objects use `(glbGameTick & 1) + 1` before
     * DRAW_CHIP_OF_MAGIC_MAP instead of the missile directional frame path. */
    return dm2_v1_viewport_map_chip_frame_index((tick_count & 1) + 1,
                                                frame_count);
}

int dm2_v1_viewport_cloud_flip_for_seed(uint32_t *seed)
{
    uint32_t next_seed;

    if (!seed) return 0;
    next_seed = (*seed * 0xbb40e62du) + 11u;
    *seed = next_seed;
    /* skproject SKWIN/SkWinCore.cpp DRAW_MAP_CHIP lines 10743-10749
     * passes RAND02() to DRAW_CHIP_OF_MAGIC_MAP for dbCloud. RAND02
     * lines 33533-33541 advances glbRandomSeed with the same LCG and
     * returns `(glbRandomSeed >> 8) & 3`. */
    return (int)((next_seed >> 8) & 3u);
}

int dm2_v1_viewport_creature_frame_for_direction(int requested_frame,
                                                 int creature_direction,
                                                 int party_direction,
                                                 int frame_count)
{
    int rel;
    int base;

    if (frame_count <= 0) return 0;
    if (frame_count <= 3) {
        return dm2_v1_viewport_map_chip_frame_index(requested_frame,
                                                   frame_count);
    }

    /* skproject SKWIN/SkWinCore.cpp DRAW_MAP_CHIP lines 10588-10618:
     * creatures are fetched as one IMG_MAP_CHIP atlas and the drawn frame is
     * `(viewDir - creatureDir) & 1` added to an even animation base before
     * DRAW_CHIP_OF_MAGIC_MAP slices the 7px chip. */
    base = requested_frame & ~1;
    if (base + 1 >= frame_count) base = 0;
    rel = ((party_direction & 3) - (creature_direction & 3)) & 3;
    return dm2_v1_viewport_map_chip_frame_index(base + (rel & 1),
                                                frame_count);
}

static void dm2_v1_viewport_clear_rect(DM2_V1_ViewportRect *out_rect)
{
    if (!out_rect) return;
    out_rect->x = 0;
    out_rect->y = 0;
    out_rect->w = 0;
    out_rect->h = 0;
}

int dm2_v1_viewport_door_panel_rect_for_square(int view_square,
                                               DM2_V1_ViewportRect *out_rect)
{
    if (!out_rect) return 0;
    dm2_v1_viewport_clear_rect(out_rect);

    /* skproject SKWIN/SkWinCore.cpp DRAW_DOOR routes D0C/D1C/D2C through
     * viewport-cell door graphics. These are the current bounded startup
     * rectangles; exact tlbRectnoDoorButton/panel-table replacement stays
     * isolated behind this API. */
    switch (view_square) {
    case DM2_SQ_D0C:
        out_rect->x = 80;
        out_rect->y = 0;
        out_rect->w = 160;
        out_rect->h = 135;
        return 1;
    case DM2_SQ_D1C:
        out_rect->x = 60;
        out_rect->y = 9;
        out_rect->w = 104;
        out_rect->h = 110;
        return 1;
    case DM2_SQ_D2C:
        out_rect->x = 60;
        out_rect->y = 20;
        out_rect->w = 103;
        out_rect->h = 71;
        return 1;
    case DM2_SQ_D3C:
        /* SKWIN c_gui_vp.cpp G0163: D3C is the source table's
         * [74..149] x [25..75] panel. It has no DRAW_DOOR_FRAMES route. */
        out_rect->x = 74;
        out_rect->y = 25;
        out_rect->w = 76;
        out_rect->h = 51;
        return 1;
    default:
        return 0;
    }
}

int dm2_v1_viewport_door_button_rect_for_square(int view_square,
                                                DM2_V1_ViewportRect *out_rect)
{
    DM2_V1_ViewportRect panel;
    int rectno;

    if (!out_rect) return 0;
    dm2_v1_viewport_clear_rect(out_rect);
    if (!dm2_v1_viewport_door_panel_rect_for_square(view_square, &panel)) {
        return 0;
    }

    rectno = dm2_v1_viewport_door_button_rectno_for_square(view_square);
    switch (rectno) {
    case 4:
        out_rect->w = 16;
        out_rect->h = 18;
        out_rect->x = panel.x + panel.w - 28;
        out_rect->y = panel.y + (panel.h / 2) - 9;
        return 1;
    case 3:
        out_rect->w = 12;
        out_rect->h = 14;
        out_rect->x = panel.x + panel.w - 22;
        out_rect->y = panel.y + (panel.h / 2) - 7;
        return 1;
    case 2:
        out_rect->w = 8;
        out_rect->h = 9;
        out_rect->x = panel.x + panel.w - 16;
        out_rect->y = panel.y + (panel.h / 2) - 4;
        return 1;
    default:
        return 0;
    }
}

/* Resolve a panel_gdat_index back to the DOORS category/index/field it
 * represents. This mirrors the M11 command builder's material address resolver
 * so the renderer can query the source image size for RAW4 placement. */
static int dm2_v1_viewport_door_panel_material_address(
    int panel_gdat_index,
    int *out_category,
    int *out_index,
    int *out_field)
{
    int packed;
    if (!out_category || !out_index || !out_field) return 0;
    *out_category = DM2_GDAT_CATEGORY_DOORS;
    if (panel_gdat_index <= DM2_V1_VIEWPORT_GFX_DOOR_RECORD_PANEL_FIELD_BASE &&
        panel_gdat_index > DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE) {
        packed = DM2_V1_VIEWPORT_GFX_DOOR_RECORD_PANEL_FIELD_BASE -
                 panel_gdat_index;
        *out_index = (packed >> DM2_V1_VIEWPORT_GFX_DOOR_PANEL_INDEX_SHIFT) & 0xff;
        *out_field = packed & DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_MASK;
    } else {
        *out_index = 0;
        *out_field = DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_BASE - panel_gdat_index;
    }
    return *out_field >= 0 && *out_field <= 0xff;
}

/* Source-locked closed-panel rectangle from INTERFACE_GENERAL/0/RAW4/0
 * tlbRectnoDoorPosition. Falls back to the hard-coded compatibility rectangle
 * when the source route is unavailable. */
static int dm2_v1_viewport_door_panel_rect_for_square_from_source(
    const DM2_V1_ViewportState *s,
    int view_square,
    int panel_gdat_index,
    DM2_V1_ViewportRect *out_rect)
{
    uint16_t rect_number;
    int category, index, field;
    int width = 0, height = 0;
    uint8_t *pixels;
    int result;

    if (!s || !out_rect) return 0;
    if (!s->source_materials_required || !s->asset_loader) return 0;
    if (!dm2_v1_gdat_door_overlay_panel_rect_number(view_square, &rect_number)) {
        return 0;
    }
    if (!dm2_v1_viewport_door_panel_material_address(
            panel_gdat_index, &category, &index, &field)) {
        return 0;
    }
    pixels = dm2_v1_asset_load_image_field(
        s->asset_loader, category, index, field, &width, &height, NULL);
    if (!pixels || width <= 0 || height <= 0) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    result = dm2_v1_gdat_door_overlay_query_raw4_destination_rect(
        s->asset_loader, rect_number, width, height, out_rect);
    dm2_v1_asset_free_pixels(pixels);
    return result;
}

/* Source-locked default door-button rectangle from INTERFACE_GENERAL/0/RAW4/0
 * tlbRectnoDoorButton. Falls back to the hard-coded compatibility rectangle
 * when the source route is unavailable. */
static int dm2_v1_viewport_door_button_rect_for_square_from_source(
    const DM2_V1_ViewportState *s,
    int view_square,
    DM2_V1_ViewportRect *out_rect)
{
    uint16_t rect_number;
    int width = 0, height = 0;
    uint8_t *pixels;
    int stretch;
    int result;

    if (!s || !out_rect) return 0;
    if (!s->source_materials_required || !s->asset_loader) return 0;
    if (!dm2_v1_gdat_door_overlay_button_rect_number(view_square, &rect_number)) {
        return 0;
    }
    /* Button placement is the same for released (field 0) and pushed
     * (field 5); use the released image to resolve the source size. */
    pixels = dm2_v1_asset_load_image_field(
        s->asset_loader, DM2_GDAT_CATEGORY_DOOR_BUTTONS, 0, 0,
        &width, &height, NULL);
    if (!pixels || width <= 0 || height <= 0) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    stretch = view_square == DM2_SQ_D0C ? 0x60 :
        view_square == DM2_SQ_D1C ? 0x40 :
        view_square == DM2_SQ_D2C ? 0x2b : 0x1c;             /* table1d6b71 */
    width = (width * stretch + (stretch >> 1)) >> 6;
    height = (height * stretch + (stretch >> 1)) >> 6;
    result = dm2_v1_gdat_door_overlay_query_raw4_destination_rect(
        s->asset_loader, rect_number, width, height, out_rect);
    dm2_v1_asset_free_pixels(pixels);
    return result;
}

static DM2_V1_ViewportRect dm2_v1_viewport_wall_frame_rect(int view_square)
{
    const DM2_WallFrame *frame = dm2_v1_get_wall_frame(view_square);
    DM2_V1_ViewportRect rect = { 0, 0, 0, 0 };
    if (!frame) {
        return rect;
    }
    rect.x = frame->left_x;
    rect.y = frame->top_y;
    rect.w = frame->right_x - frame->left_x + 1;
    rect.h = frame->bottom_y - frame->top_y + 1;
    return rect;
}

int dm2_v1_viewport_wall_frame_rect_for_square(
    int view_square, DM2_V1_ViewportRect *out_rect)
{
    DM2_V1_ViewportRect rect;

    if (!out_rect) return 0;
    rect = dm2_v1_viewport_wall_frame_rect(view_square);
    *out_rect = rect;
    return rect.w > 0 && rect.h > 0;
}

static DM2_V1_ViewportRect dm2_v1_viewport_door_visible_panel_rect(
    const DM2_V1_ViewportRect *panel_rect,
    int door_open_pct)
{
    DM2_V1_ViewportRect rect = { 0, 0, 0, 0 };
    int visible_pct;
    int visible_h;

    if (!panel_rect || panel_rect->w <= 0 || panel_rect->h <= 0) {
        return rect;
    }
    if (door_open_pct < 0) {
        door_open_pct = 0;
    } else if (door_open_pct > 100) {
        door_open_pct = 100;
    }
    visible_pct = 100 - door_open_pct;
    if (visible_pct <= 0) {
        return rect;
    }
    visible_h = (panel_rect->h * visible_pct + 99) / 100;
    if (visible_h <= 0) {
        visible_h = 1;
    } else if (visible_h > panel_rect->h) {
        visible_h = panel_rect->h;
    }
    rect = *panel_rect;
    rect.y = panel_rect->y + (panel_rect->h - visible_h);
    rect.h = visible_h;
    return rect;
}

/* skproject DRAW_DOOR_FRAMES consults the DOORS no-frames word before
 * requesting either side frame. The M11 panel receipt is the sole source for
 * that per-door-type gate; an absent receipt cannot make a frame disappear. */
static int dm2_v1_viewport_door_m11_has_no_frames(
    const DM2_V1_GdatDoorOverlayM11CommandPlan *plan,
    const DM2_V1_DoorRender *door)
{
    if (!plan || !plan->valid || !door) return 0;
    for (int i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatDoorOverlayM11Command *command =
            &plan->commands[i];
        if (command->kind == DM2_V1_GDAT_DOOR_PANEL &&
            command->gdat_index == door->panel_gdat_index &&
            command->view_square == door->view_square &&
            command->door_opening_dir == door->door_opening_dir &&
            command->door_state == door->door_state &&
            command->door_open_pct == door->door_open_pct) {
            return command->no_frames != 0u;
        }
    }
    return 0;
}

int dm2_v1_viewport_build_door_render_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_DoorRenderPlan *out_plan)
{
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!s) {
        return 1;
    }

    /* DRAW_PLAYER_TILE calls DRAW_DOOR_TILE(0) after the table1d7029
     * cells. Its direct DRAW_DOOR call passes frame flags 6. */
    const int source_scheduler =
        s->source_materials_required && s->gdat_scene_control_ready;
    const int iteration_count = source_scheduler
        ? 1 + (int)(sizeof(s_dm2_draw_dungeon_tiles_cells) /
                    sizeof(s_dm2_draw_dungeon_tiles_cells[0]))
        : DM2_SQ_COUNT;
    for (int iteration = 0; iteration < iteration_count; ++iteration) {
        int square = source_scheduler ? -1 : iteration;
        int source_pass = source_scheduler ? iteration : -1;
        const DM2_ViewSquare *vs = NULL;
        DM2_V1_DoorRender *row;
        DM2_V1_ViewportRect panel_rect;

        if (source_scheduler && iteration == 20) {
            square = DM2_SQ_D0C;
            vs = &s->squares[square];
        } else if (source_scheduler) {
            const int cell = s_dm2_draw_dungeon_tiles_cells[iteration];
            for (int candidate = 0; candidate < DM2_SQ_COUNT; ++candidate) {
                if (dm2_v1_viewport_skproject_cell_for_square(candidate) == cell) {
                    square = candidate;
                    break;
                }
            }
            /* SKULLWIN c_gui_vp.cpp DM2_DRAW_DOOR_TILE draws cells 14 and 15
             * too, without frames or button (flags 0). */
            if (cell == 14) square = DM2_SQ_D3L2;
            else if (cell == 15) square = DM2_SQ_D3R2;
            if (square < 0) continue;
            vs = square < DM2_SQ_COUNT ? &s->squares[square]
                : &s->outer_wall_ornament_squares[square - DM2_SQ_COUNT];
        } else {
            vs = &s->squares[square];
        }

        if (!(vs->flags & DM2_SQF_HAS_DOOR) ||
            out_plan->door_count >= DM2_V1_DOOR_RENDER_MAX) {
            continue;
        }
        /* LOAD_LOCALLEVEL_DYN only admits the two map DoorType slots when
         * Map_definitions::UseDoor0/UseDoor1 says that type is live. A DB0
         * payload alone must not select a same-numbered DOORS image. */
        if (s->source_materials_required && !vs->door_gfx_admitted &&
            !vs->door_wall_button) {
            continue;
        }
        row = &out_plan->doors[out_plan->door_count++];
        row->view_square = square;
        row->skproject_cell = square == DM2_SQ_D3L2 ? 14
            : square == DM2_SQ_D3R2 ? 15
            : dm2_v1_viewport_skproject_cell_for_square(square);
        row->source_pass = source_pass;
        row->door_record_type = vs->door_record_type;
        row->door_gfx_index = vs->door_gfx_index;
        row->door_gfx_admitted = vs->door_gfx_admitted;
        row->door_opening_dir = vs->door_opening_dir;
        row->ornament_index = vs->ornament_index;
        row->door_ornate_gfx_index = vs->door_ornate_gfx_index;
        row->door_button = vs->door_button;
        row->door_button_state = vs->door_button_state;
        /* skproject DRAW_DOOR/DRAW_DOOR_FRAMES select the map-local DOORS
         * image for every state; a destroyed door (state 5) is the closed
         * door with its mask cut out of it.  States 0..5 use the recorded
         * DoorType/OpeningDir-specific panel only when the map door graphic
         * is admitted from a DB0 record. DoorType 0 is a valid source value;
         * do not use door_record_type itself as the record-presence flag.
         * An unrecorded door falls back to the square panel, regardless of its
         * opening direction. DOS maps do not set the direct G1 root flag.
         * Source: SKWIN/SkWinCore.cpp DM2_DRAW_DOOR uses glbMapDoorType[DoorType()]
         * only after a valid DB0 door record is present; the record's DoorType
         * is read from DME.h::Door::w2 and may be zero. */
        if (vs->door_state <= 5u &&
            vs->door_gfx_admitted) {
            row->panel_gdat_index =
                dm2_v1_viewport_door_panel_graphic_index_for_record(
                    square,
                    vs->door_gfx_index,
                    vs->door_opening_dir);
        } else {
            row->panel_gdat_index =
                dm2_v1_viewport_door_panel_graphic_index_for_square(square);
        }
        if (source_scheduler) {
            int field, rect_number;
            row->frame_gdat_index =
                dm2_v1_viewport_door_top_frame_source(square, &field, &rect_number)
                    ? DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - field : 0;
        } else {
            row->frame_gdat_index =
                dm2_v1_viewport_door_frame_graphic_index_for_square(square);
        }
        /* SKULLWIN c_gui_vp.cpp:7456 sets v1e12d0 from the party position
         * (DM2_SET_GRAPHICS_FLIP_FROM_POSITION), so DRAW_DOOR_FRAMES
         * (2390-2445) swaps the jambs together with the mirrored walls. */
        const int frame_flip = s->gdat_scene_movement_active ||
            (s->gdat_wall_material_plan && s->gdat_wall_material_plan->valid &&
             s->gdat_wall_material_plan->graphics_flip_parity != 0);
        for (int side = 0; side < 2; ++side) {
            int field, rect_number, mirror_flip, offset_x, offset_y;
            if (dm2_v1_viewport_door_side_frame_source_for_movement(
                    square, side, frame_flip, &field,
                    &rect_number, &mirror_flip, &offset_x, &offset_y)) {
                row->side_frame_graphicsset_field[side] = field;
                row->side_frame_gdat_index[side] =
                    DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - field;
                row->side_frame_rect_number[side] = rect_number;
                row->side_frame_mirror_flip[side] = mirror_flip;
                row->side_frame_offset_x[side] = offset_x;
                row->side_frame_offset_y[side] = offset_y;
            }
        }
        /* DRAW_DOOR_FRAMES reads the live MAP graphics set.  A source frame
         * cannot borrow the renderer's historical set-one convenience. */
        row->graphicsset_index = s->gdat_scene_control_ready
            ? s->gdat_scene_material_index : -1;
        row->door_open_pct = vs->door_open_pct;
        row->door_state = vs->door_state;
        row->ornate_gdat_index =
            dm2_v1_viewport_door_ornate_graphic_index(vs->door_ornate_gfx_index,
                                                      square);
        if (vs->door_state == 5) {
            row->destroyed_mask_gdat_index =
                dm2_v1_viewport_door_destroyed_mask_graphic_index(
                    vs->door_gfx_index,
                    square);
        }
        /* skproject SKWINSPX/src/v4/c_gui_vp.cpp::DM2_DRAW_DOOR_FRAMES
         * resolves the panel from its GDAT owner.  It has no generated-colour
         * substitute, so an unresolved panel is removed from the plan below. */
        if (!dm2_v1_viewport_door_panel_rect_for_square_from_source(
                s, square, row->panel_gdat_index, &panel_rect)) {
            /* A live source scene has the original RAW4 table and selected
             * DOORS image.  Do not replace either with the old guessed box
             * when that source query fails: SKWIN's DRAW_DOOR has no host
             * geometry fallback.  The compact table is retained only for
             * diagnostic/non-source consumers. */
            if (source_scheduler ||
                !dm2_v1_viewport_door_panel_rect_for_square(square,
                                                             &panel_rect)) {
                memset(row, 0, sizeof(*row));
                --out_plan->door_count;
                continue;
            }
        }
        row->panel_rect = panel_rect;
        row->panel_visible_rect =
            dm2_v1_viewport_door_visible_panel_rect(&panel_rect,
                                                    vs->door_state == 5u
                                                        ? 0 : row->door_open_pct);
        row->frame_rect = dm2_v1_viewport_wall_frame_rect(square);
        if (source_scheduler && row->frame_gdat_index && !row->frame_rect.w)
            row->frame_rect = panel_rect;
        if (vs->door_button || vs->door_wall_button) {
            if (!dm2_v1_viewport_door_button_rect_for_square_from_source(
                    s, square, &row->button_rect)) {
                /* Most doors beside the middle lane have no place for a
                 * button (SKULLWIN/dm2data.cpp table1d6ed3). The door itself
                 * is drawn all the same. */
                if (source_scheduler ||
                    !dm2_v1_viewport_door_button_rect_for_square(
                        square, &row->button_rect)) continue;
            }
            if (vs->door_button) {
                row->button_gdat_index =
                    dm2_v1_viewport_door_button_graphic_index_for_state(
                        vs->door_button_state != 0);
                row->button_source_kind = 1;
            } else {
                /* skproject DRAW_DEFAULT_DOOR_BUTTON advances the WALL_GFX field
                 * by one for the pushed variant when the actuator/text record
                 * owns that field.  Without a source receipt for the pushed
                 * field the renderer stays fail-closed instead of inventing a
                 * second button image. */
                int wall_button_field = (int)vs->door_wall_button_field +
                    (int)vs->door_wall_button_state;
                if (wall_button_field > 0xff) wall_button_field = 0xff;
                row->button_gdat_index =
                    dm2_v1_viewport_wall_button_graphic_index(
                        vs->door_wall_button_index,
                        wall_button_field);
                row->button_source_kind = 2;
                row->wall_button_index = vs->door_wall_button_index;
                row->wall_button_field = wall_button_field;
                row->wall_button_x = vs->door_wall_button_x;
                row->wall_button_y = vs->door_wall_button_y;
                row->wall_button_object_id = vs->door_wall_button_object_id;
            }
        }
    }
    return 1;
}

static int dm2_v1_viewport_full_rect_asset_blit(
    int gdat_index,
    const DM2_V1_ViewportRect *dst_rect,
    int src_w,
    int src_h,
    int src_stride,
    DM2_V1_DoorAssetBlit *out_blit)
{
    DM2_V1_DoorAssetBlit blit;

    if (!out_blit) {
        return 0;
    }
    memset(&blit, 0, sizeof(blit));
    blit.gdat_index = -1;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    if (gdat_index == 0 || !dst_rect || dst_rect->w <= 0 ||
        dst_rect->h <= 0 || src_w <= 0 || src_h <= 0) {
        *out_blit = blit;
        return 0;
    }
    blit.gdat_index = gdat_index;
    blit.src_rect = (DM2_V1_ViewportRect){ 0, 0, src_w, src_h };
    blit.dst_rect = *dst_rect;
    blit.src_stride = src_stride > 0 ? src_stride : src_w;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    *out_blit = blit;
    return 1;
}

int dm2_v1_viewport_door_panel_asset_blit(
    const DM2_V1_DoorRender *render,
    int src_w,
    int src_h,
    int src_stride,
    DM2_V1_DoorAssetBlit *out_blit)
{
    DM2_V1_DoorAssetBlit blit;
    int source_y;
    int source_h;

    if (!out_blit) {
        return 0;
    }
    memset(&blit, 0, sizeof(blit));
    blit.gdat_index = -1;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    if (!render || render->panel_gdat_index == 0 ||
        render->panel_rect.w <= 0 || render->panel_rect.h <= 0 ||
        render->panel_visible_rect.w <= 0 ||
        render->panel_visible_rect.h <= 0 ||
        src_w <= 0 || src_h <= 0) {
        *out_blit = blit;
        return 0;
    }

    source_y =
        ((render->panel_visible_rect.y - render->panel_rect.y) * src_h) /
        render->panel_rect.h;
    source_h =
        (render->panel_visible_rect.h * src_h + render->panel_rect.h - 1) /
        render->panel_rect.h;
    if (source_y < 0) source_y = 0;
    if (source_y > src_h) source_y = src_h;
    if (source_h < 1) source_h = 1;
    if (source_y + source_h > src_h) {
        source_h = src_h - source_y;
    }

    blit.gdat_index = render->panel_gdat_index;
    blit.src_rect = (DM2_V1_ViewportRect){ 0, source_y, src_w, source_h };
    blit.dst_rect = render->panel_visible_rect;
    blit.src_stride = src_stride > 0 ? src_stride : src_w;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    *out_blit = blit;
    return source_h > 0;
}

int dm2_v1_viewport_door_frame_asset_blit(
    const DM2_V1_DoorRender *render,
    int src_w,
    int src_h,
    int src_stride,
    DM2_V1_DoorAssetBlit *out_blit)
{
    if (!render) {
        if (out_blit) {
            memset(out_blit, 0, sizeof(*out_blit));
            out_blit->gdat_index = -1;
            out_blit->transparent_color = DM2_COLOR_TRANSPARENT;
        }
        return 0;
    }
    return dm2_v1_viewport_full_rect_asset_blit(render->frame_gdat_index,
                                                &render->frame_rect,
                                                src_w,
                                                src_h,
                                                src_stride,
                                                out_blit);
}

int dm2_v1_viewport_door_button_asset_blit(
    const DM2_V1_DoorRender *render,
    int src_w,
    int src_h,
    int src_stride,
    DM2_V1_DoorAssetBlit *out_blit)
{
    if (!render) {
        if (out_blit) {
            memset(out_blit, 0, sizeof(*out_blit));
            out_blit->gdat_index = -1;
            out_blit->transparent_color = DM2_COLOR_TRANSPARENT;
        }
        return 0;
    }
    return dm2_v1_viewport_full_rect_asset_blit(render->button_gdat_index,
                                                &render->button_rect,
                                                src_w,
                                                src_h,
                                                src_stride,
                                                out_blit);
}

static int dm2_v1_fetch_viewport_asset(DM2_V1_ViewportState *s,
                                       int gdat_index,
                                       const uint8_t **out_pixels,
                                       int *out_w,
                                       int *out_h,
                                       int *out_stride)
{
    if (out_pixels) *out_pixels = NULL;
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (out_stride) *out_stride = 0;
    if (s) {
        s->active_asset_palette_ready = 0;
        s->active_asset_palette_hash = 0u;
        memset(s->active_asset_palette16, 0,
               sizeof(s->active_asset_palette16));
    }
    if (s && s->asset_fetch &&
        s->asset_fetch(s->asset_user, gdat_index, out_pixels, out_w, out_h,
                       out_stride) == 0) {
        if (s->asset_palette_fetch) {
            if (s->asset_palette_fetch(s->asset_palette_user, gdat_index,
                                       s->active_asset_palette16,
                                       &s->active_asset_palette_hash) != 0 ||
                s->active_asset_palette_hash == 0u) {
                memset(s->active_asset_palette16, 0,
                       sizeof(s->active_asset_palette16));
                s->active_asset_palette_hash = 0u;
                if (s->source_materials_required) return -1;
            } else {
                s->active_asset_palette_ready = 1;
            }
        }
        return 0;
    }
    return dm2_v1_gfx_fetch(gdat_index, out_pixels, out_w, out_h, out_stride);
}

/* skproject SKWIN/SkWinCore.cpp QUERY_DUNGEON_MAP_CHIP_PICT resolves the
 * decoded map-chip image together with QUERY_GDAT_IMAGE_LOCALPAL before
 * DRAW_CHIP_OF_MAGIC_MAP. It is part of material lookup, not an optional
 * presentation transform: source-owned walls, doors, creatures, floor objects,
 * possession and carried items, projectiles, and CHAMPIONS portraits must not
 * borrow INTERFACE_GENERAL when their per-IMG3 receipt is unavailable. */
static int dm2_v1_fetch_viewport_local_material(
    DM2_V1_ViewportState *s,
    int gdat_index,
    const uint8_t **out_pixels,
    int *out_w,
    int *out_h,
    int *out_stride)
{
    if (dm2_v1_fetch_viewport_asset(s, gdat_index, out_pixels, out_w, out_h,
                                    out_stride) != 0) {
        return -1;
    }
    if (s && s->source_materials_required &&
        !s->active_asset_palette_ready) {
        if (out_pixels) *out_pixels = NULL;
        if (out_w) *out_w = 0;
        if (out_h) *out_h = 0;
        if (out_stride) *out_stride = 0;
        return -1;
    }
    return 0;
}

static uint32_t dm2_v1_weather_pixels_hash(const uint8_t *pixels, int width,
                                           int height, int stride)
{
    uint32_t hash = 2166136261u;
    int y;

    if (!pixels || width <= 0 || height <= 0 || stride < width) return 0u;
    for (y = 0; y < height; ++y) {
        int x;
        for (x = 0; x < width; ++x) {
            hash ^= pixels[y * stride + x];
            hash *= 16777619u;
        }
    }
    return hash;
}

/* skproject QUERY_GDAT_IMAGE_LOCALPAL supplies the per-IMG3 16-byte palette
 * to every dungeon map-chip blit.  The global interface table is only the
 * compatibility fallback used by non-source test providers. */
static uint8_t dm2_v1_material_palette_color(DM2_V1_ViewportState *s,
                                             uint8_t logical_color,
                                             int *consumed_count)
{
    if (!s) {
        return logical_color;
    }
    if (consumed_count) ++*consumed_count;
    if (logical_color >= 16u) {
        return logical_color;
    }
    if (s->gdat_scene_control_ready &&
        (s->gdat_ambient_light != 0u ||
         s->gdat_highest_light_level != 0u ||
         s->gdat_ambient_darkness != 0u)) {
        ++s->gdat_scene_light_consumed_count;
    }
    if (s->active_asset_palette_ready) {
        int is_identity = 1;
        int i;
        for (i = 0; i < 16; ++i) {
            if (s->active_asset_palette16[i] != (uint8_t)i) {
                is_identity = 0;
                break;
            }
        }
        /* 8bpp IMG9 has no 16-color local palette; SUMMARY_IMAGE installs the
         * 256-entry identity translation, so pixel bytes index the global
         * palette directly.  Do not count this as a local-palette consumption. */
        if (is_identity) {
            return logical_color;
        }
        ++s->gdat_local_palette_consumed_count;
        return s->active_asset_palette16[logical_color];
    }
    if (!s->gdat_interface_palette_ready) {
        return logical_color;
    }
    return s->gdat_interface_palette16[logical_color];
}

static uint32_t dm2_v1_viewport_indexed_pixel_hash(const uint8_t *pixels,
                                                    int width,
                                                    int height,
                                                    int stride)
{
    uint32_t hash = 2166136261u;
    int y;

    if (!pixels || width <= 0 || height <= 0 || stride < width) return 0u;
    for (y = 0; y < height; ++y) {
        int x;
        for (x = 0; x < width; ++x) {
            hash ^= pixels[y * stride + x];
            hash *= 16777619u;
        }
    }
    return hash ? hash : 1u;
}

/* c_gui_vp::DM2_DISPLAY_VIEWPORT renders its dungeon pass into gfxsys's
 * 0xe0x88 bitmap.  The Firestaff viewport also owns the separate 320x200
 * interface surface, so selects this bound per pass rather than changing the
 * public screen constants. */
static int dm2_v1_viewport_draw_width(const DM2_V1_ViewportState *s)
{
    return s && s->render_dungeon_backbuffer_only
        ? DM2_GFX_BACKBUFFER_W : DM2_VP_WIDTH;
}

static int dm2_v1_viewport_draw_height(const DM2_V1_ViewportState *s)
{
    return s && s->render_dungeon_backbuffer_only
        ? DM2_GFX_BACKBUFFER_H : DM2_VP_HEIGHT;
}

static void dm2_v1_block_source_material(DM2_V1_ViewportState *s,
                                         uint32_t material_bit);

static void dm2_v1_blit_scaled_material_bitmap(DM2_V1_ViewportState *s,
                                                uint8_t *dst,
                                                int dst_stride,
                                                int dst_x,
                                                int dst_y,
                                                int dst_w,
                                                int dst_h,
                                                const uint8_t *src,
                                                int src_w,
                                                int src_h,
                                                int src_stride,
                                                int transparent_color,
                                                int *consumed_count)
{
    int y;
    if (!s || !dst || !src || dst_stride <= 0 || dst_w <= 0 || dst_h <= 0 ||
        src_w <= 0 || src_h <= 0 || src_stride < src_w) return;
    for (y = 0; y < dst_h; ++y) {
        int fy = dst_y + y;
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
        for (int x = 0; x < dst_w; ++x) {
            int fx = dst_x + x;
            uint8_t pixel;
            if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s)) continue;
            pixel = src[(dm2_v1_stretch_source(y, src_h, dst_h)) * src_stride +
                        (dm2_v1_stretch_source(x, src_w, dst_w))];
            if (transparent_color >= 0 && pixel == (uint8_t)transparent_color) {
                continue;
            }
            dst[fy * dst_stride + fx] =
                dm2_v1_material_palette_color(s, pixel, consumed_count);
        }
    }
}

int dm2_v1_viewport_teleporter_source_for_square(
    int square, DM2_V1_TeleporterSource *out)
{
    int cell = dm2_v1_viewport_skproject_cell_for_square(square);
    const uint8_t *row;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (cell < 0 || cell > 15) return 0;
    /* SKWINSPX DRAW_TELEPORTER_TILE uses the cell's RAW4 rectangle,
     * four-byte table and the TELEPORTERS/0/14 haze image. */
    row = &dm2_v1_table_1d6ce0[cell * 4];
    out->rect_id = dm2_v1_table_1d6cc0[cell];
    out->haze_offset = row[0];
    out->mask_field = row[1] == 0xffu ? -1 : (int)(row[1] & 0x7fu);
    out->flip_mask = row[1] != 0xffu && (row[1] & 0x80u) != 0u;
    out->width = row[2];
    out->height = row[3];
    return 1;
}

/* The haze is a wrapping linear texture. Mask pixels are binary and are
 * copied at their native size, with the source's optional horizontal flip.
 * The texture advances even where the mask is transparent. */
int dm2_v1_viewport_blit_teleporter_haze(
    DM2_V1_ViewportState *s, const DM2_V1_InterfaceRect *rect,
    const uint8_t *haze, int haze_width, int haze_height,
    const uint8_t *mask, int mask_width, int mask_height,
    int flip_mask, uint32_t offset)
{
    size_t texture_count, pos;
    int drawn = 0;
    if (!s || !s->framebuffer || !rect || !haze || haze_width <= 0 ||
        haze_height <= 0 || rect->w <= 0 || rect->h <= 0 ||
        (size_t)haze_width > SIZE_MAX / (size_t)haze_height ||
        (mask && (mask_width < rect->w || mask_height < rect->h))) return 0;
    texture_count = (size_t)haze_width * (size_t)haze_height;
    pos = offset % texture_count;
    for (int y = 0; y < rect->h; ++y) {
        for (int x = 0; x < rect->w; ++x) {
            int dx = rect->x + x, dy = rect->y + y;
            int visible = !mask || mask[(size_t)y * (size_t)mask_width +
                (size_t)(flip_mask ? mask_width - 1 - x : x)] != 0u;
            if (visible && (unsigned)dx < (unsigned)dm2_v1_viewport_draw_width(s) &&
                (unsigned)dy < (unsigned)dm2_v1_viewport_draw_height(s)) {
                s->framebuffer[dy * s->fb_stride + dx] =
                    dm2_v1_material_palette_color(s, haze[pos],
                        &s->gdat_sprite_palette_consumed_count);
                ++drawn;
            }
            if (++pos == texture_count) pos = 0;
        }
    }
    return drawn;
}

static int dm2_v1_draw_source_teleporter_effect(
    DM2_V1_ViewportState *s,
    const DM2_V1_ViewportTeleporterTilePlan *plan);

static void dm2_v1_render_source_teleporter_square(
    DM2_V1_ViewportState *s, int square)
{
    DM2_V1_TeleporterSource source;
    DM2_V1_InterfaceRect rect;
    DM2_ImageFormat format;
    uint8_t palette[16], saved_palette[16];
    uint8_t *haze = NULL, *mask = NULL;
    uint32_t palette_hash, saved_hash, offset;
    int saved_ready, hw = 0, hh = 0, mw = 0, mh = 0;
    if (!dm2_v1_viewport_teleporter_source_for_square(square, &source)) return;
    dm2_modern_tap_cell(DM2_MODERN_TELEPORTER,
                        dm2_v1_viewport_skproject_cell_for_square(square));
    dm2_modern_tap_mark();
    if (!s->asset_loader ||
        !dm2_v1_boot_query_blit_rect_from_loader(
            s->asset_loader, source.rect_id,
            source.width, source.height, &rect, NULL, NULL)) {
        dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_TELEPORTER);
        return;
    }
    /* Native PICST masks use the source row pitch and BLITMODE1 mirror. */
    if (s->source_rand24 && s->source_randbit &&
        s->render_dungeon_backbuffer_only) {
        DM2_V1_ViewportTeleporterTilePlan plan;
        int source_cell = dm2_v1_viewport_skproject_cell_for_square(square);
        if (dm2_v1_viewport_plan_teleporter_tile(s, source_cell,
                DM2_GDAT_CATEGORY_TELEPORTERS, 0u, &plan) &&
            dm2_v1_draw_source_teleporter_effect(s, &plan)) {
            s->last_source_teleporter_tile_plan = plan;
            ++s->source_teleporter_effect_drawn_count;
            ++s->asset_teleporter_drawn_count;
            return;
        }
        dm2_v1_block_source_material(s,
            DM2_V1_VIEWPORT_BLOCKED_MATERIAL_TELEPORTER);
        return;
    }
    haze = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_TELEPORTERS, 0, 0x14, &hw, &hh, &format);
    if (!haze || hw <= 0 || hh <= 0 ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_TELEPORTERS, 0, 0x14, palette, &palette_hash))
        goto missing;
    if (source.mask_field >= 0) {
        mask = dm2_v1_asset_load_image_field(s->asset_loader,
            DM2_GDAT_CATEGORY_TELEPORTERS, 0, source.mask_field, &mw, &mh, &format);
        if (!mask || mw < rect.w || mh < rect.h) goto missing;
    }
    /* RAND01 and RAND are separate draws in the source. */
    offset = 16u * (source.haze_offset +
        (unsigned)dm2_v1_viewport_cloud_flip_for_seed(&s->random_seed) % 2u);
    (void)dm2_v1_viewport_cloud_flip_for_seed(&s->random_seed);
    offset += (s->random_seed >> 8) & 255u;
    memcpy(saved_palette, s->active_asset_palette16, sizeof(saved_palette));
    saved_hash = s->active_asset_palette_hash;
    saved_ready = s->active_asset_palette_ready;
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    (void)dm2_v1_viewport_blit_teleporter_haze(s, &rect, haze, hw, hh,
        mask, mw, mh, source.flip_mask, offset);
    memcpy(s->active_asset_palette16, saved_palette, sizeof(saved_palette));
    s->active_asset_palette_hash = saved_hash;
    s->active_asset_palette_ready = saved_ready;
    ++s->asset_teleporter_drawn_count;
    goto done;
missing:
    dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_TELEPORTER);
done:
    dm2_v1_asset_free_pixels(mask);
    dm2_v1_asset_free_pixels(haze);
}

static int dm2_v1_render_source_teleporters_at_pass(
    DM2_V1_ViewportState *s, int pass)
{
    int before;
    if (!s || !s->source_materials_required || !s->gdat_scene_control_ready)
        return 0;
    before = s->asset_teleporter_drawn_count;
    for (int square = 0; square < DM2_SQ_COUNT; ++square) {
        int cell = dm2_v1_viewport_skproject_cell_for_square(square);
        int square_pass = cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
        if (square_pass == pass &&
            s->squares[square].square_type == DM2_SQUARE_TELEPORTER)
            dm2_v1_render_source_teleporter_square(s, square);
    }
    return s->asset_teleporter_drawn_count != before;
}

static const uint8_t *dm2_v1_lit_active_palette(
    DM2_V1_ViewportState *s, int distance, int colorkey, uint8_t map[256]);
static int dm2_v1_wall_light_distance(const DM2_V1_ViewportState *s, int cell);
static void dm2_v1_blit_scaled_material_bitmap_region_mapped(
    DM2_V1_ViewportState *s, uint8_t *dst, int dst_stride, int dst_x,
    int dst_y, int dst_w, int dst_h, const uint8_t *src, int src_x,
    int src_y, int src_w, int src_h, int src_stride, int transparent_color,
    int flip_mirror, int *consumed_count, const uint8_t *map);
static void dm2_v1_blit_scaled_material_bitmap_region_ex(
    DM2_V1_ViewportState *s, uint8_t *dst, int dst_stride, int dst_x,
    int dst_y, int dst_w, int dst_h, const uint8_t *src, int src_x,
    int src_y, int src_w, int src_h, int src_stride, int transparent_color,
    int flip_mirror, int *consumed_count);

/* Temporary ownership of the opaque pixels produced by the door pass.
 * Pass zero means no door wrote the pixel. */
typedef struct {
    uint8_t *passes;
    uint8_t *pixels;
    int stride;
    int height;
} DM2_V1_StairDoorReplay;

static const DM2_ViewSquare *dm2_v1_towns_stair_square(
    const DM2_V1_ViewportState *s, int source_cell)
{
    static const int outer_cells[DM2_V1_OUTER_WALL_ORNAMENT_COUNT] = {
        9, 10, 14, 14, 15, 15
    };
    if (!s || source_cell <= 0 || source_cell > 15) return NULL;
    for (int i = 0; i < DM2_SQ_COUNT; ++i)
        if (dm2_v1_viewport_skproject_cell_for_square(i) == source_cell)
            return &s->squares[i];
    for (int i = 0; i < DM2_V1_OUTER_WALL_ORNAMENT_COUNT; ++i)
        if (outer_cells[i] == source_cell)
            return &s->outer_wall_ornament_squares[i];
    return NULL;
}

/* SKULLWIN/c_image.cpp:450-476 DRAW_DUNGEON_GRAPHIC: place a GRAPHICSSET
 * picture with its own offset (DM2_QUERY_GDAT_SUMMARY_IMAGE). The blit rect is
 * taken before the picture is mirrored. */
static DM2_V1_WallOrnamentBlitStatus dm2_v1_dungeon_graphic_rect(
    const DM2_V1_ViewportState *s, uint8_t field, uint16_t rect_id,
    int width, int height, int mirror, DM2_V1_InterfaceRect *rect,
    int16_t *source_x, int16_t *source_y)
{
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_V1_WallOrnamentBlitRect blit;
    DM2_V1_WallOrnamentBlitStatus status;
    size_t table_size = 0u;
    const uint8_t *table = dm2_v1_asset_load_typed_sized(
        s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &table_size);
    if (!table || !table_size ||
        !dm2_v1_query_gdat_summary_image_receipt(
            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
            (uint8_t)s->gdat_scene_material_index, field, &summary) ||
        !summary.accepted || summary.metadata.width != width ||
        summary.metadata.height != height) return DM2_V1_WALL_BLIT_INVALID;
    status = dm2_v1_wall_ornament_query_blit_rect_with_offset_status(
        table, table_size, rect_id, s->asset_loader->big_endian, -1,
        width, height,
        /* DM2_QUERY_PICST_IT (c_image.cpp:115-116) turns the offset round. */
        mirror ? -summary.metadata.query_offset_x
               : summary.metadata.query_offset_x,
        summary.metadata.query_offset_y, &blit);
    if (status != DM2_V1_WALL_BLIT_VISIBLE) return status;
    if (blit.source_x < 0 || blit.source_y < 0 ||
        blit.destination_width <= 0 || blit.destination_height <= 0 ||
        blit.source_x + blit.destination_width > width ||
        blit.source_y + blit.destination_height > height)
        return DM2_V1_WALL_BLIT_INVALID;
    rect->x = blit.destination_x;
    rect->y = blit.destination_y;
    rect->w = blit.destination_width;
    rect->h = blit.destination_height;
    *source_x = mirror
        ? (int16_t)(width - blit.source_x - blit.destination_width)
        : blit.source_x;
    *source_y = blit.source_y;
    return DM2_V1_WALL_BLIT_VISIBLE;
}

/* SKWINSPX skguivwp.cpp:5354-5400, DRAW_PLAYER_TILE. A stair
 * under the party is drawn only when the source summary is 0x13.
 * The two pieces use different rectangles and graphics fields, in order. */
static int dm2_v1_render_towns_player_stair(DM2_V1_ViewportState *s)
{
    const DM2_ViewSquare *square;
    DM2_V1_InterfaceRect rects[2];
    uint8_t palettes[2][16], *pixels[2] = { NULL, NULL };
    uint32_t hashes[2] = { 0u, 0u }, saved_hash;
    uint8_t saved_palette[16];
    int widths[2] = { 0, 0 }, heights[2] = { 0, 0 }, saved_ready;
    int16_t sx[2], sy[2];
    uint16_t ids[2];
    uint8_t fields[2], lit[256];
    if (!s || !s->framebuffer || !s->source_materials_required) return 0;
    square = &s->squares[DM2_SQ_D0C];
    if ((square->square_type != DM2_SQUARE_STAIRS_UP &&
         square->square_type != DM2_SQUARE_STAIRS_DOWN) ||
        !square->towns_stair_source_bound) return 0;
    /* SUMMARIZE_STONE_ROOM:2659-2668 gives 0x12 for the
     * aligned axis, which DRAW_PLAYER_TILE does not paint. */
    if (((square->g1_terrain_source_tile >> 3) & 1u) ==
        (unsigned)(s->party_dir & 1)) return 0;
    if (square->g1_terrain_source_tile & 4u) {
        ids[0] = 0x32b; ids[1] = 0x32c;
        fields[0] = 0x39; fields[1] = 0x3a;
    } else {
        ids[0] = 0x338; ids[1] = 0x339;
        fields[0] = 0x4d; fields[1] = 0x4e;
    }
    if (!s->gdat_scene_control_ready || !s->asset_loader) goto blocked;
    /* Resolve both pieces before drawing either, so an incomplete source
     * cannot leave a half-painted stair on the viewport. */
    for (int i = 0; i < 2; ++i) {
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        if (!dm2_v1_asset_load_image_local_palette(s->asset_loader,
                DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
                fields[i], palettes[i], &hashes[i]) || !hashes[i]) goto blocked;
        pixels[i] = dm2_v1_asset_load_image_field(s->asset_loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
            fields[i], &widths[i], &heights[i], &format);
        if (!pixels[i] ||
            (format != DM2_IMG_FMT_U4 && format != DM2_IMG_FMT_IMG3 &&
             format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
            dm2_v1_dungeon_graphic_rect(s, fields[i], ids[i], widths[i],
                heights[i], 0, &rects[i], &sx[i], &sy[i]) !=
                DM2_V1_WALL_BLIT_VISIBLE) goto blocked;
    }
    memcpy(saved_palette, s->active_asset_palette16, sizeof(saved_palette));
    saved_hash = s->active_asset_palette_hash;
    saved_ready = s->active_asset_palette_ready;
    for (int i = 0; i < 2; ++i) {
        memcpy(s->active_asset_palette16, palettes[i], sizeof(palettes[i]));
        s->active_asset_palette_hash = hashes[i];
        s->active_asset_palette_ready = 1;
        dm2_v1_blit_scaled_material_bitmap_region_mapped(s, s->framebuffer,
            s->fb_stride,
            rects[i].x, rects[i].y, rects[i].w, rects[i].h, pixels[i],
            sx[i], sy[i], rects[i].w, rects[i].h, widths[i],
            (int)s->gdat_scene_colorkey, 0,
            &s->gdat_material_palette_wall_consumed_count,
            dm2_v1_lit_active_palette(s, 0, (int)s->gdat_scene_colorkey, lit));
        dm2_v1_asset_free_pixels(pixels[i]);
    }
    memcpy(s->active_asset_palette16, saved_palette, sizeof(saved_palette));
    s->active_asset_palette_hash = saved_hash;
    s->active_asset_palette_ready = saved_ready;
    return 1;
blocked:
    for (int i = 0; i < 2; ++i)
        if (pixels[i]) dm2_v1_asset_free_pixels(pixels[i]);
    dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_STAIRS);
    return -1;
}

static int dm2_v1_render_towns_stair_with_doors(
    DM2_V1_ViewportState *s, int source_cell,
    const DM2_V1_StairDoorReplay *door_replay)
{
    const DM2_ViewSquare *square;
    DM2_V1_InterfaceRect rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16], saved_palette[16];
    uint8_t *pixels;
    uint32_t palette_hash = 0u, saved_hash;
    uint16_t rect_id;
    uint8_t field;
    int width = 0, height = 0, saved_ready, side, flip = 0;
    int16_t source_x = 0, source_y = 0;
    if (!s || !s->framebuffer || !s->source_materials_required) return 0;
    square = dm2_v1_towns_stair_square(s, source_cell);
    if (!square || !square->towns_stair_source_bound) return 0;
    /* SKWINSPX skguivwp.cpp:2660-2679,468-573. The tile's
     * axis selects side versus front and bit 2 selects the detail row. */
    side = ((square->g1_terrain_source_tile >> 3) & 1u) ==
           (unsigned)(s->party_dir & 1);
    if (side) {
        unsigned index = 2u * (unsigned)source_cell +
                         ((square->g1_terrain_source_tile & 4u) != 0u);
        /* DRAW_STAIRS_SIDE admits only source cells 0..8. */
        if (source_cell > 8) return 0;
        rect_id = dm2_v1_table_1d6fee[index];
        field = dm2_v1_table_1d6fdc[index];
    } else {
        unsigned index = 2u * (unsigned)source_cell +
                         ((square->g1_terrain_source_tile & 4u) != 0u);
        rect_id = dm2_v1_table_1d6f9c[index];
        field = dm2_v1_table_1d6f5c[index];
    }
    /* DRAW_STAIRS_SIDE and DRAW_STAIRS_FRONT both skip absent table rows. */
    if (rect_id == 0xffffu || field == 0xffu) return 0;
    if (!side && s->gdat_scene_control_ready && s->asset_loader) {
        DM2_V1_GdatEntryQueryReceipt receipt;
        /* DRAW_STAIRS_FRONT tests QUERY_GDAT_ENTRY_IF_LOADABLE before
         * selecting f7c. QUERY_TEMP_PICST then draws it with blitmode 1.
         * A malformed direct bitmap still fails closed below. */
        if (!dm2_v1_query_gdat_entry_if_loadable(s->asset_loader,
                DM2_GDAT_CATEGORY_GRAPHICSSET,
                (uint8_t)s->gdat_scene_material_index,
                DM2_GDAT_ENTRY_TYPE_IMAGE, field, &receipt)) {
            unsigned index = 2u * (unsigned)source_cell +
                             ((square->g1_terrain_source_tile & 4u) != 0u);
            field = dm2_v1_table_1d6f7c[index];
            if (field == 0xffu) goto blocked;
            flip = 1;
        }
    }
    /* A nearer door must have a captured source pass before the stair can
     * safely be drawn. The public standalone entry has no such capture. */
    for (int i = 0; i < DM2_SQ_COUNT; ++i) {
        int cell = dm2_v1_viewport_skproject_cell_for_square(i);
        int door_pass = cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
        if ((!door_replay || !door_replay->passes) &&
            (s->squares[i].flags & DM2_SQF_HAS_DOOR) &&
            door_pass > dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(source_cell))
            goto blocked;
    }
    if (!s->gdat_scene_control_ready || !s->asset_loader ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
            field, palette, &palette_hash) || !palette_hash) goto blocked;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
        field, &width, &height, &format);
    if (!pixels) goto blocked;
    if ((format != DM2_IMG_FMT_U4 && format != DM2_IMG_FMT_IMG3 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        dm2_v1_dungeon_graphic_rect(s, field, rect_id, width, height, flip,
            &rect, &source_x, &source_y) != DM2_V1_WALL_BLIT_VISIBLE) {
        dm2_v1_asset_free_pixels(pixels);
        goto blocked;
    }
    memcpy(saved_palette, s->active_asset_palette16, sizeof(saved_palette));
    saved_hash = s->active_asset_palette_hash;
    saved_ready = s->active_asset_palette_ready;
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    dm2_modern_tap_cell(DM2_MODERN_STAIRS, source_cell);
    {
    /* DRAW_DUNGEON_GRAPHIC darkens every such picture to the scene light. */
    uint8_t lit[256];
    dm2_v1_blit_scaled_material_bitmap_region_mapped(s, s->framebuffer, s->fb_stride,
        rect.x, rect.y, rect.w, rect.h, pixels, source_x, source_y,
        rect.w, rect.h, width, (int)s->gdat_scene_colorkey, flip,
        &s->gdat_material_palette_wall_consumed_count,
        dm2_v1_lit_active_palette(s, 0, (int)s->gdat_scene_colorkey, lit));
    }
    memcpy(s->active_asset_palette16, saved_palette, sizeof(saved_palette));
    s->active_asset_palette_hash = saved_hash;
    s->active_asset_palette_ready = saved_ready;
    dm2_v1_asset_free_pixels(pixels);
    return 1;
blocked:
    dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_STAIRS);
    return -1;
}

/* skguivwp.cpp:234-291, 2647-2656, 3122-3130: DRAW_PIT_TILE
 * reads ptr1e1044 + 8, which is SUMMARIZE_STONE_ROOM's +6 word.
 * For a pit it contains raw tile bit 2. A nonzero word selects ca0
 * and suppresses cells >= 11; zero selects cb0. The c90 value is
 * BLITMODE (horizontal mirror). The source alpha is GRAPHICSSET/0x64. */
static int dm2_v1_render_source_pit(DM2_V1_ViewportState *s, int cell,
    const DM2_V1_StairDoorReplay *door_replay)
{
    const DM2_ViewSquare *square;
    DM2_V1_InterfaceRect rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16], saved_palette[16], *pixels;
    uint32_t palette_hash = 0u, saved_hash;
    int16_t source_x = 0, source_y = 0;
    int width = 0, height = 0, saved_ready;
    uint8_t field;
    int mirror;
    DM2_V1_WallOrnamentBlitStatus status;
    if (!s || !s->framebuffer || !s->source_materials_required ||
        cell < 0 || cell >= 16 || dm2_v1_table_1d6c70[cell] == 0xffffu)
        return 0;
    square = cell == 0 ? &s->squares[DM2_SQ_D0C] :
                         dm2_v1_towns_stair_square(s, cell);
    if (!square || square->square_type != DM2_SQUARE_PIT) return 0;
    if ((square->g1_terrain_source_tile & 4u) && cell >= 11) return 0;
    /* Without a captured door pass, drawing over a nearer door would leak
     * the pit through its panel. Match the stair path's fail-closed guard. */
    if (!door_replay || !door_replay->passes) {
        int pass = cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
        for (int i = 0; i < DM2_SQ_COUNT; ++i) {
            int other = dm2_v1_viewport_skproject_cell_for_square(i);
            int other_pass = other == 0 ? 20 :
                dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(other);
            if ((s->squares[i].flags & DM2_SQF_HAS_DOOR) && other_pass > pass)
                goto blocked;
        }
    }
    field = (square->g1_terrain_source_tile & 4u)
        ? dm2_v1_table_1d6ca0[cell] : dm2_v1_table_1d6cb0[cell];
    if (field == 0xffu) return 0;
    if (!s->gdat_scene_control_ready || !s->asset_loader ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
            field, palette, &palette_hash) || !palette_hash) goto blocked;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
        field, &width, &height, &format);
    if (!pixels) goto blocked;
    mirror = cell == 0 ? dm2_v1_scene_plane_flip_from_position(s, 1u) :
                         dm2_v1_table_1d6c90[cell];
    status = dm2_v1_dungeon_graphic_rect(s, field, dm2_v1_table_1d6c70[cell],
        width, height, mirror, &rect, &source_x, &source_y);
    if (status == DM2_V1_WALL_BLIT_CLIPPED) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    if ((format != DM2_IMG_FMT_U4 && format != DM2_IMG_FMT_IMG3 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        status != DM2_V1_WALL_BLIT_VISIBLE) {
        dm2_v1_asset_free_pixels(pixels);
        goto blocked;
    }
    memcpy(saved_palette, s->active_asset_palette16, sizeof(saved_palette));
    saved_hash = s->active_asset_palette_hash;
    saved_ready = s->active_asset_palette_ready;
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    dm2_modern_tap_cell(DM2_MODERN_PIT, cell);
    {
    uint8_t lit[256];
    dm2_v1_blit_scaled_material_bitmap_region_mapped(s, s->framebuffer, s->fb_stride,
        rect.x, rect.y, rect.w, rect.h, pixels, source_x, source_y,
        rect.w, rect.h, width, (int)s->gdat_scene_colorkey,
        mirror,
        &s->gdat_material_palette_wall_consumed_count,
                        dm2_v1_lit_active_palette(s, 0, (int)s->gdat_scene_colorkey, lit));
    }
    memcpy(s->active_asset_palette16, saved_palette, sizeof(saved_palette));
    s->active_asset_palette_hash = saved_hash;
    s->active_asset_palette_ready = saved_ready;
    dm2_v1_asset_free_pixels(pixels);
    return 1;
blocked:
    dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT);
    return -1;
}

int dm2_v1_render_towns_stair(DM2_V1_ViewportState *s, int source_cell)
{
    return dm2_v1_render_towns_stair_with_doors(s, source_cell, NULL);
}

/* SKWINSPX skguivwp.cpp:158-230 and dm2data.cpp:829-831.
 * The remote open-pit test is owned by the runtime. These are the source
 * DRAW_PIT_ROOF rectangles, GRAPHICSSET fields and BLITMODE values. */
static int dm2_v1_render_source_pit_roof(DM2_V1_ViewportState *s, int cell,
    const DM2_V1_StairDoorReplay *door_replay)
{
    static const uint16_t rects[9] = {
        0x367, 0x366, 0x368, 0x364, 0x363, 0x365, 0x361, 0x360, 0x362
    };
    static const uint8_t fields[9] = {
        0x99, 0x9a, 0x9a, 0x9c, 0x9d, 0x9d, 0x9f, 0xa0, 0xa0
    };
    static const uint8_t modes[9] = { 0, 0, 1, 0, 0, 1, 0, 0, 1 };
    DM2_V1_InterfaceRect rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16], saved_palette[16], *pixels;
    uint32_t palette_hash = 0u, saved_hash;
    int16_t source_x = 0, source_y = 0;
    int width = 0, height = 0, saved_ready, mode;
    DM2_V1_WallOrnamentBlitStatus status;
    if (!s || !s->framebuffer || !s->source_materials_required ||
        cell < 0 || cell >= 9 || !(s->g1_pit_roof_mask & (1u << cell)))
        return 0;
    if (!door_replay || !door_replay->passes) {
        int pass = cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
        for (int i = 0; i < DM2_SQ_COUNT; ++i) {
            int other = dm2_v1_viewport_skproject_cell_for_square(i);
            int other_pass = other == 0 ? 20 :
                dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(other);
            if ((s->squares[i].flags & DM2_SQF_HAS_DOOR) && other_pass > pass)
                goto blocked;
        }
    }
    if (!s->gdat_scene_control_ready || !(s->gdat_scene_flags & 1u) ||
        !s->asset_loader ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
            fields[cell], palette, &palette_hash) || !palette_hash) goto blocked;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)s->gdat_scene_material_index,
        fields[cell], &width, &height, &format);
    if (!pixels) goto blocked;
    mode = modes[cell];
    if (cell == 0) {
        /* SET_GRAPHICS_FLIP_FROM_POSITION(0x20, direction, y, x). */
        if (!(s->gdat_scene_flags & 2u))
            mode = (s->gdat_scene_flags & 0x20u) ? (s->party_dir & 1) : 0;
        else if (!(s->gdat_scene_flags & 4u))
            mode = !dm2_v1_viewport_graphics_flip_parity(s);
        else
            mode = (s->tick_count & 7) <= 3;
    }
    status = dm2_v1_dungeon_graphic_rect(s, fields[cell], rects[cell],
        width, height, mode, &rect, &source_x, &source_y);
    if (status == DM2_V1_WALL_BLIT_CLIPPED) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    if ((format != DM2_IMG_FMT_U4 && format != DM2_IMG_FMT_IMG3 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        status != DM2_V1_WALL_BLIT_VISIBLE) {
        dm2_v1_asset_free_pixels(pixels);
        goto blocked;
    }
    memcpy(saved_palette, s->active_asset_palette16, sizeof(saved_palette));
    saved_hash = s->active_asset_palette_hash;
    saved_ready = s->active_asset_palette_ready;
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    dm2_modern_tap_cell(DM2_MODERN_PIT_ROOF, cell);
    {
    uint8_t lit[256];
    dm2_v1_blit_scaled_material_bitmap_region_mapped(s, s->framebuffer, s->fb_stride,
        rect.x, rect.y, rect.w, rect.h, pixels, source_x, source_y,
        rect.w, rect.h, width, (int)s->gdat_scene_colorkey, mode,
        &s->gdat_material_palette_wall_consumed_count,
                        dm2_v1_lit_active_palette(s, 0, (int)s->gdat_scene_colorkey, lit));
    }
    memcpy(s->active_asset_palette16, saved_palette, sizeof(saved_palette));
    s->active_asset_palette_hash = saved_hash;
    s->active_asset_palette_ready = saved_ready;
    dm2_v1_asset_free_pixels(pixels);
    s->g1_pit_roof_drawn_mask |= (uint16_t)(1u << cell);
    return 1;
blocked:
    dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT);
    return -1;
}


int dm2_v1_viewport_plan_teleporter_tile(
    const DM2_V1_ViewportState *s, int source_cell,
    uint8_t category, uint8_t index,
    DM2_V1_ViewportTeleporterTilePlan *out_plan)
{
    DM2_V1_GdatGfxRawMaterialReceipt effect, mask;
    DM2_V1_InterfaceRect destination;
    const DM2_V1_VpTeleporterCell *cell;
    const uint8_t *raw4;
    size_t raw4_size = 0u;
    int16_t source_x = 0, source_y = 0;
    uint8_t mask_selector;
    uint16_t rect_id;

    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!s || !out_plan || !s->asset_profile || !s->asset_loader ||
        source_cell < 0 || source_cell >= 16) return 0;
    cell = &dm2_v1_vp_teleporter_cell[source_cell];
    rect_id = (uint16_t)dm2_v1_vp_door_rect[source_cell];
    mask_selector = cell->mask_field_and_mirror;
    raw4 = dm2_v1_asset_load_typed_sized(s->asset_loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw4_size);
    if (rect_id < 0x02beu || rect_id > 0x02cdu ||
        !cell->input_width || !cell->input_height || !raw4 ||
        raw4_size < 4u ||
        !dm2_v1_boot_query_blit_rect_details(
            (const DM2_V1_BootProfile *)s->asset_profile, rect_id,
            cell->input_width, cell->input_height, &destination,
            &source_x, &source_y) ||
        !dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, category, index, 20, &effect)) return 0;
    memset(&mask, 0, sizeof(mask));
    if (mask_selector != 0xffu &&
        !dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, category, index,
            mask_selector & 0x7fu, &mask)) return 0;
    if (destination.w <= 0 || destination.h <= 0 ||
        destination.x < 0 || destination.y < 0 ||
        destination.x + destination.w > DM2_GFX_BACKBUFFER_W ||
        destination.y + destination.h > DM2_GFX_BACKBUFFER_H ||
        source_x < 0 || source_y < 0) return 0;

    out_plan->source_cell = (uint8_t)source_cell;
    out_plan->category = category;
    out_plan->index = index;
    out_plan->effect_base = cell->effect_base;
    out_plan->effect_field = 20u;
    out_plan->mask_present = mask_selector != 0xffu;
    out_plan->mask_field = mask_selector & 0x7fu;
    out_plan->mask_mirror = mask_selector != 0xffu &&
        (mask_selector & 0x80u) != 0u;
    out_plan->input_width = cell->input_width;
    out_plan->input_height = cell->input_height;
    out_plan->rect_id = rect_id;
    out_plan->source_x = source_x;
    out_plan->source_y = source_y;
    out_plan->destination = (DM2_V1_ViewportRect){
        destination.x, destination.y, destination.w, destination.h};
    out_plan->raw4_hash = dm2_v1_wall_hash_bytes(
        2166136261u, raw4, raw4_size);
    out_plan->effect_material_hash = effect.receipt_hash;
    out_plan->mask_material_hash = mask.receipt_hash;
    out_plan->valid = 1;
    return 1;
}

static void dm2_v1_source_effect_palette_update(
    void *user, const uint8_t *palette)
{
    if (user && palette) memcpy(user, palette, 16u);
}

static const uint8_t *dm2_v1_source_effect_palette_get(void *user)
{
    return (const uint8_t *)user;
}

static int dm2_v1_draw_source_teleporter_effect(
    DM2_V1_ViewportState *s,
    const DM2_V1_ViewportTeleporterTilePlan *plan)
{
    DM2_V1_GdatGfxRawMaterialReceipt source_material;
    DM2_V1_BlitterState blitter;
    DM2_V1_BlitCallbacks callbacks = {0};
    DM2_V1_BlitRect rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16];
    uint8_t *image = NULL, *packed = NULL;
    uint8_t *mask_image = NULL, *mask_packed = NULL;
    DM2_V1_GdatGfxRawMaterialReceipt mask_material;
    uint32_t palette_hash = 0u;
    int width = 0, height = 0, mask_width = 0, mask_height = 0, drawn = 0;
    int mask_pitch = 0;
    int sequence_length, random_offset;
    size_t pixel_count;

    if (!s || !plan || !plan->valid || !s->framebuffer ||
        !s->source_rand24 || !s->source_randbit ||
        !((plan->category == DM2_GDAT_CATEGORY_TELEPORTERS &&
           plan->index == 0u) ||
          plan->category == DM2_GDAT_CATEGORY_SPELL_MISSILES) ||
        plan->source_x != 0 || plan->source_y != 0 ||
        s->fb_stride != DM2_GFX_BACKBUFFER_W ||
        !s->render_dungeon_backbuffer_only ||
        !dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, plan->category, plan->index,
            plan->effect_field, &source_material) ||
        source_material.receipt_hash != plan->effect_material_hash)
        return 0;
    image = dm2_v1_asset_load_image_field(s->asset_loader,
        plan->category, plan->index, plan->effect_field,
        &width, &height, &format);
    if (!image || width != 32 || height != 32 ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            plan->category, plan->index, plan->effect_field,
            palette, &palette_hash) || !palette_hash) goto done;
    /* SKWINDOS/dm2bya.cpp:3476-3491,3720-3724 passes the image-local
     * PAL16 through R_B073 before the teleporter texture blit. */
    if (s->gdat_c_light_receipt_ready && s->gdat_c_light_level != 0u) {
        DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)s->asset_profile;
        DM2_V1_InterfaceActionTable action_table;
        if (!profile || s->gdat_c_light_level > 5u) goto done;
        if (dm2_v1_boot_interface_action_table(profile, &action_table)) {
            if (!dm2_v1_interface_action_table_remap_palette(
                    &action_table, palette, 16u,
                    (uint8_t)(s->gdat_c_light_level * 10u), 0, -1))
                goto done;
        } else if (profile->platform == DM2_PLATFORM_PC_EN ||
                   profile->platform == DM2_PLATFORM_PC_FR ||
                   profile->platform == DM2_PLATFORM_PC_JEWEL) {
            goto done;
        }
    }
    pixel_count = (size_t)width * (size_t)height;
    packed = malloc(pixel_count / 2u);
    if (!packed) goto done;
    for (size_t i = 0u; i < pixel_count; i += 2u) {
        if (image[i] > 15u || image[i + 1u] > 15u) goto done;
        packed[i / 2u] = (uint8_t)((image[i] << 4) | image[i + 1u]);
    }
    if (plan->mask_present) {
        if (!dm2_v1_gdat_image_raw_material_receipt(
                s->asset_loader, plan->category, plan->index,
                plan->mask_field, &mask_material) ||
            mask_material.receipt_hash != plan->mask_material_hash)
            goto done;
        mask_image = dm2_v1_asset_load_image_field(s->asset_loader,
            plan->category, plan->index, plan->mask_field,
            &mask_width, &mask_height, &format);
        if (!mask_image || mask_width != plan->destination.w ||
            mask_height != plan->destination.h)
            goto done;
        /* DM2_sub_blit_specialeffects rounds width+1 to an even pixel
         * pitch, retaining the padded nibble or byte at each row end. */
        mask_pitch = (mask_width + 2) & ~1;
        mask_packed = calloc((size_t)mask_pitch * (size_t)mask_height / 2u, 1u);
        if (!mask_packed) goto done;
        for (int y = 0; y < mask_height; ++y) {
            for (int x = 0; x < mask_width; x += 2) {
                /* SKULLWIN/c_gfx_blit.cpp:167 BLITMODE1 copies w-1
                 * pixels for odd mirrored source rows, leaving the final
                 * destination nibble clear. */
                int visible_width = plan->mask_mirror && (mask_width & 1)
                    ? mask_width - 1 : mask_width;
                int left = plan->mask_mirror ? visible_width - 1 - x : x;
                int right = plan->mask_mirror ? visible_width - 2 - x : x + 1;
                uint8_t a = x < visible_width
                    ? mask_image[(size_t)y * mask_width + left] : 0u;
                uint8_t b = x + 1 < visible_width
                    ? mask_image[(size_t)y * mask_width + right] : 0u;
                if (a > 15u || b > 15u) goto done;
                mask_packed[((size_t)y * mask_pitch + x) / 2u] =
                    (uint8_t)((a << 4) | b);
            }
        }
    }
    callbacks.ctx = palette;
    callbacks.update_blit_palette = dm2_v1_source_effect_palette_update;
    callbacks.get_pal16to256 = dm2_v1_source_effect_palette_get;
    dm2_v1_blit_init(&blitter, NULL, callbacks);
    rect = (DM2_V1_BlitRect){(int16_t)plan->destination.x,
        (int16_t)plan->destination.y, (int16_t)plan->destination.w,
        (int16_t)plan->destination.h};
    random_offset = (int)(s->source_rand24(s->source_rand_user) & 0xffu);
    sequence_length = 16 * ((int)plan->effect_base +
        (s->source_randbit(s->source_rand_user) ? 1 : 0));
    if (sequence_length <= random_offset ||
        sequence_length > (int)pixel_count) goto done;
    dm2_v1_blit_specialeffects(&blitter, packed, s->framebuffer, mask_packed,
        &rect, (int16_t)sequence_length, (int16_t)random_offset,
        (int16_t)s->fb_stride, 0, palette);
    drawn = 1;
done:
    free(packed);
    free(mask_packed);
    dm2_v1_asset_free_pixels(mask_image);
    dm2_v1_asset_free_pixels(image);
    return drawn;
}

void dm2_v1_render_teleporter_fields(DM2_V1_ViewportState *s)
{
    static const struct { int x, y, w, h; } placements[DM2_SQ_COUNT] = {
        { 102, 63, 16, 10 }, {  68, 65, 20, 12 }, { 136, 65, 20, 12 },
        {  88, 70, 48, 24 }, {  45, 72, 30, 18 }, { 179, 72, 30, 18 },
        {  74, 78, 76, 38 }, {  34, 82, 42, 25 }, { 192, 82, 42, 25 },
        {  53, 90,118, 58 }, {  13, 96, 54, 34 }, { 203, 96, 54, 34 }
    };
    const uint8_t *pixels = NULL;
    int width = 0, height = 0, stride = 0;
    int frame_width, frame_count, frame_index;
    int found = 0;
    const int gdat_index = dm2_v1_viewport_teleporter_map_chip_graphic_index();

    if (!s || !s->framebuffer || s->is_outdoor) return;
    for (int i = 0; i < DM2_SQ_COUNT; ++i) {
        if (s->squares[i].square_type == DM2_SQUARE_TELEPORTER) {
            found = 1;
            break;
        }
    }
    if (!found) return;

    if (s->source_materials_required && s->gdat_scene_control_ready) {
        for (int pass = 0; pass <= 20; ++pass)
            dm2_v1_render_source_teleporters_at_pass(s, pass);
        return;
    }

    /* SKProject DRAW_MAP_CHIP selects TELEPORTERS/0/F9 and advances its
     * horizontal map-chip frame with the live game tick. */
    if (dm2_v1_fetch_viewport_local_material(
            s, gdat_index, &pixels, &width, &height, &stride) != 0 ||
        !pixels || width <= 0 || height <= 0 || stride < width ||
        (frame_count = dm2_v1_viewport_map_chip_frame_count(width, height)) <= 0 ||
        (frame_width = dm2_v1_viewport_map_chip_frame_width(width, height)) <= 0) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_TELEPORTER);
        return;
    }
    frame_index = dm2_v1_viewport_map_chip_frame_index(
        s->tick_count, frame_count);
    for (int i = 0; i < DM2_SQ_COUNT; ++i) {
        if (s->squares[i].square_type != DM2_SQUARE_TELEPORTER) continue;
        dm2_v1_blit_scaled_material_bitmap(
            s, s->framebuffer, s->fb_stride,
            placements[i].x, placements[i].y, placements[i].w, placements[i].h,
            pixels + frame_index * frame_width, frame_width, height, stride,
            DM2_COLOR_TRANSPARENT, &s->gdat_sprite_palette_consumed_count);
        ++s->asset_teleporter_drawn_count;
    }
}

static void dm2_v1_blit_door_capture_mapped(
    DM2_V1_ViewportState *s, uint8_t *dst, int dst_stride, int dst_x,
    int dst_y, int dst_w, int dst_h, const uint8_t *src, int src_x,
    int src_y, int src_w, int src_h, int src_stride, int transparent_color,
    int flip_mirror, int *consumed_count, DM2_V1_StairDoorReplay *replay,
    int source_pass, const uint8_t *map)
{
    dm2_v1_blit_scaled_material_bitmap_region_mapped(s, dst, dst_stride, dst_x,
        dst_y, dst_w, dst_h, src, src_x, src_y, src_w, src_h, src_stride,
        transparent_color, flip_mirror, consumed_count, map);
    if (!replay || !replay->passes || !replay->pixels || !s ||
        dst != s->framebuffer || dst_stride != replay->stride ||
        !src || dst_w <= 0 || dst_h <= 0 || src_w <= 0 || src_h <= 0 ||
        src_stride <= 0 || source_pass < 0 || source_pass > 20) return;
    for (int y = 0; y < dst_h; ++y) {
        int fy = dst_y + y;
        int sy = src_y + ((flip_mirror & 2)
            ? dm2_v1_stretch_source(dst_h - 1 - y, src_h, dst_h) : dm2_v1_stretch_source(y, src_h, dst_h));
        if ((unsigned)fy >= (unsigned)replay->height || sy < 0) continue;
        for (int x = 0; x < dst_w; ++x) {
            int fx = dst_x + x;
            int rx = dm2_v1_stretch_source(x, src_w, dst_w);
            int sx = src_x + ((flip_mirror & 1) ? dm2_v1_stretch_source(dst_w - 1 - x, src_w, dst_w) : rx);
            size_t pos;
            if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s) ||
                sx < 0 || sx >= src_stride ||
                (transparent_color >= 0 &&
                 src[sy * src_stride + sx] == (uint8_t)transparent_color)) continue;
            pos = (size_t)fy * (size_t)replay->stride + (size_t)fx;
            if (replay->passes[pos] <= (uint8_t)(source_pass + 1)) {
                replay->passes[pos] = (uint8_t)(source_pass + 1);
                replay->pixels[pos] = dst[pos];
            }
        }
    }
}

static void dm2_v1_blit_door_capture(
    DM2_V1_ViewportState *s, uint8_t *dst, int dst_stride, int dst_x,
    int dst_y, int dst_w, int dst_h, const uint8_t *src, int src_x,
    int src_y, int src_w, int src_h, int src_stride, int transparent_color,
    int flip_mirror, int *consumed_count, DM2_V1_StairDoorReplay *replay,
    int source_pass)
{
    dm2_v1_blit_door_capture_mapped(s, dst, dst_stride, dst_x, dst_y, dst_w,
        dst_h, src, src_x, src_y, src_w, src_h, src_stride, transparent_color,
        flip_mirror, consumed_count, replay, source_pass, NULL);
}

static void dm2_v1_replay_stair_doors(DM2_V1_ViewportState *s,
    const DM2_V1_StairDoorReplay *replay, int source_pass)
{
    if (!s || !s->framebuffer || !replay || !replay->passes ||
        !replay->pixels || source_pass < 0 || source_pass >= 20) return;
    for (int y = 0; y < replay->height; ++y) {
        for (int x = 0; x < dm2_v1_viewport_draw_width(s); ++x) {
            size_t pos = (size_t)y * (size_t)replay->stride + (size_t)x;
            if (replay->passes[pos] > (uint8_t)(source_pass + 1))
                s->framebuffer[pos] = replay->pixels[pos];
        }
    }
}

static void dm2_v1_replay_same_pass_door_before_static(
    DM2_V1_ViewportState *s, const DM2_V1_StairDoorReplay *replay,
    int source_pass, int display_index)
{
    uint8_t order[25];
    int cell, square = -1, count;

    /* SKULLWIN c_gui_vp.cpp DM2_DRAW_DOOR_TILE draws static positions
     * 0..9 (mask 0x3ff), then the door, then positions 10..24
     * (mask 0x1fffc00). DRAW_STATIC_OBJECT tests the 5x5 position,
     * which differs from the display index for center/right cells. */
    if (!s || !s->framebuffer || !replay || !replay->passes ||
        !replay->pixels || source_pass < 0 || source_pass > 20)
        return;
    cell = source_pass == 20 ? 0 : s_dm2_draw_dungeon_tiles_cells[source_pass];
    count = dm2_v1_viewport_static_object_display_order(cell, order);
    if (display_index < 0 || display_index >= count)
        return;
    for (int i = 0; i < DM2_SQ_COUNT; ++i) {
        if (dm2_v1_viewport_skproject_cell_for_square(i) == cell) {
            square = i;
            break;
        }
    }
    if (square < 0 || !(s->squares[square].flags & DM2_SQF_HAS_DOOR))
        return;
    if (source_pass == 20) {
        /* DRAW_DOOR_TILE(0) returns immediately after DRAW_DOOR:
         * positions 0..9 and the optional 12 all precede the door. */
        if (order[display_index] >= 10 &&
            (order[display_index] != 12 ||
             !s->squares[square].door_tile_head_valid ||
             s->squares[square].door_tile_head == 5u))
            return;
    } else if (order[display_index] >= 10) return;
    for (int y = 0; y < replay->height; ++y) {
        for (int x = 0; x < dm2_v1_viewport_draw_width(s); ++x) {
            size_t pos = (size_t)y * (size_t)replay->stride + (size_t)x;
            if (replay->passes[pos] == (uint8_t)(source_pass + 1))
                s->framebuffer[pos] = replay->pixels[pos];
        }
    }
}

static int dm2_v1_static_slot_admitted(
    const DM2_V1_ViewportState *s, int source_pass, int display_index)
{
    uint8_t order[25];
    int count;
    if (!s) return 1;
    if (source_pass >= 0 && source_pass < 20) {
        /* c_gui_vp.cpp:7063-7079: with a gate in the square only the places
         * 10..24 are drawn after it, and DRAW_EXTERNAL_TILE (:4712) draws
         * 0..9 itself in the middle column alone. */
        const int cell = s_dm2_draw_dungeon_tiles_cells[source_pass];
        if (cell > 15 || !s->floor_pictures[cell].gate ||
            s_dm2_source_lateral_by_cell[cell] == 0) return 1;
        count = dm2_v1_viewport_static_object_display_order(cell, order);
        return display_index < 0 || display_index >= count ||
            order[display_index] >= 10;
    }
    if (source_pass != 20 ||
        !(s->squares[DM2_SQ_D0C].flags & DM2_SQF_HAS_DOOR))
        return 1;
    count = dm2_v1_viewport_static_object_display_order(0, order);
    if (display_index < 0 || display_index >= count) return 0;
    return order[display_index] < 10 ||
        (order[display_index] == 12 &&
         s->squares[DM2_SQ_D0C].door_tile_head_valid &&
         s->squares[DM2_SQ_D0C].door_tile_head != 5u);
}

static void dm2_v1_blit_tiled_material_bitmap(DM2_V1_ViewportState *s,
                                               uint8_t *dst,
                                               int dst_stride,
                                               int dst_x,
                                               int dst_y,
                                               int dst_w,
                                               int dst_h,
                                               const uint8_t *src,
                                               int src_w,
                                               int src_h,
                                               int src_stride,
                                               int transparent_color,
                                               int mirror_flip,
                                               int *consumed_count)
{
    int y;
    if (!s || !dst || !src || dst_stride <= 0 || dst_w <= 0 || dst_h <= 0 ||
        src_w <= 0 || src_h <= 0 || src_stride < src_w) return;
    for (y = 0; y < dst_h; ++y) {
        int fy = dst_y + y;
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
        for (int x = 0; x < dst_w; ++x) {
            int fx = dst_x + x;
            uint8_t pixel;
            if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s)) continue;
            {
                int sx = x % src_w;
                if (mirror_flip) sx = src_w - 1 - sx;
                pixel = src[(y % src_h) * src_stride + sx];
            }
            if (transparent_color >= 0 && pixel == (uint8_t)transparent_color) {
                continue;
            }
            dst[fy * dst_stride + fx] =
                dm2_v1_material_palette_color(s, pixel, consumed_count);
        }
    }
}

static int dm2_v1_scene_plane_flip_from_position(
    const DM2_V1_ViewportState *s, uint8_t kind)
{
    int parity;

    if (!s) return 0;
    /* SKProject SkWinCore.cpp SET_GRAPHICS_FLIP_FROM_POSITION (32CB:59CA).
     * DISPLAY_VIEWPORT uses kind 0x20 for ceiling rect 700 and 1 for floor
     * rect 701; no other caller is admitted by this plane route. */
    parity = dm2_v1_viewport_graphics_flip_parity(s);
    if (kind == 1u) {
        if ((s->gdat_scene_flags & 8u) != 0u) {
            if ((s->gdat_scene_flags & 0x10u) != 0u)
                return (s->tick_count & 7) > 3;
            return (int)parity;
        }
        if ((s->gdat_scene_flags & 0x40u) != 0u)
            return (s->party_dir & 1) != 0;
        return 0;
    }
    if (kind == 0x20u) {
        if ((s->gdat_scene_flags & 2u) != 0u) {
            if ((s->gdat_scene_flags & 4u) != 0u)
                return (s->tick_count & 7) <= 3;
            return !parity;
        }
        if ((s->gdat_scene_flags & 0x20u) != 0u)
            return (s->party_dir & 1) != 0;
        return 0;
    }
    return (int)parity;
}

static void dm2_v1_blit_scaled_material_bitmap_region(
    DM2_V1_ViewportState *s, uint8_t *dst, int dst_stride, int dst_x,
    int dst_y, int dst_w, int dst_h, const uint8_t *src, int src_x,
    int src_y, int src_w, int src_h, int src_stride, int transparent_color,
    int *consumed_count)
{
    int y;
    if (!s || !dst || !src || dst_stride <= 0 || dst_w <= 0 || dst_h <= 0 ||
        src_w <= 0 || src_h <= 0 || src_stride <= 0) return;
    for (y = 0; y < dst_h; ++y) {
        int fy = dst_y + y;
        int sy = src_y + dm2_v1_stretch_source(y, src_h, dst_h);
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
        for (int x = 0; x < dst_w; ++x) {
            int fx = dst_x + x;
            int sx = src_x + dm2_v1_stretch_source(x, src_w, dst_w);
            uint8_t pixel;
            if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s) || sx < 0 || sy < 0 ||
                sx >= src_stride) continue;
            pixel = src[sy * src_stride + sx];
            if (transparent_color >= 0 && pixel == (uint8_t)transparent_color) {
                continue;
            }
            dst[fy * dst_stride + fx] =
                dm2_v1_material_palette_color(s, pixel, consumed_count);
        }
    }
}

/* skproject/SKWIN/SkWinCore.cpp routes map-chip and HUD sprites through the
 * same dtPalIRGB/dtPalette16 binding as dungeon materials. Keep this as a
 * distinct primitive so ordinary fallback pixels cannot be counted as GDAT
 * palette consumption. */
static void dm2_v1_blit_scaled_material_bitmap_region_mapped(
    DM2_V1_ViewportState *s, uint8_t *dst, int dst_stride, int dst_x,
    int dst_y, int dst_w, int dst_h, const uint8_t *src, int src_x,
    int src_y, int src_w, int src_h, int src_stride, int transparent_color,
    int flip_mirror, int *consumed_count, const uint8_t *map)
{
    DM2_V1_ViewportRect whole = {0};
    int whole_w = 0, whole_h = 0;
    if (s) {
        whole = s->blit_stretch;
        whole_w = s->blit_stretch_source_w;
        whole_h = s->blit_stretch_source_h;
        s->blit_stretch.w = 0;
    }
    if (!s || !dst || !src || dst_stride <= 0 || dst_w <= 0 || dst_h <= 0 ||
        src_w <= 0 || src_h <= 0 || src_stride <= 0) return;
    if (whole.w > 0) /* Modern has room for what the view cuts off. */
        dm2_modern_tap_picture(s, dst, dst_x - whole.x, dst_y - whole.y, whole.w,
            whole.h, src, 0, 0, whole_w, whole_h, src_stride, transparent_color,
            flip_mirror, map);
    else
        dm2_modern_tap_picture(s, dst, dst_x, dst_y, dst_w, dst_h, src, src_x,
            src_y, src_w, src_h, src_stride, transparent_color, flip_mirror, map);
    for (int y = 0; y < dst_h; ++y) {
        int fy = dst_y + y;
        int sy = whole.w > 0
            ? dm2_v1_stretch_clipped(y, whole.y, whole_h, whole.h,
                                     (flip_mirror & 2) != 0)
            : src_y + dm2_v1_stretch_clipped(y, 0, src_h, dst_h,
                                             (flip_mirror & 2) != 0);
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
        for (int x = 0; x < dst_w; ++x) {
            int sx = whole.w > 0
                ? dm2_v1_stretch_clipped(x, whole.x, whole_w, whole.w,
                                         (flip_mirror & 1) != 0)
                : src_x + dm2_v1_stretch_clipped(x, 0, src_w, dst_w,
                                                 (flip_mirror & 1) != 0);
            int fx = dst_x + x;
            uint8_t pixel;
            if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s) || sx < 0 || sy < 0 ||
                sx >= src_stride) continue;
            pixel = src[sy * src_stride + sx];
            if (transparent_color >= 0 && pixel == (uint8_t)transparent_color) {
                continue;
            }
            if (s->blit_marks && dst == s->framebuffer)
                s->blit_marks[fy * dst_stride + fx] = s->blit_mark;
            if (map) {
                /* The lit 256-entry map replaces the local palette. */
                dst[fy * dst_stride + fx] = map[pixel];
                if (consumed_count) ++*consumed_count;
            } else {
                dst[fy * dst_stride + fx] =
                    dm2_v1_material_palette_color(s, pixel, consumed_count);
            }
        }
    }
}

static void dm2_v1_blit_scaled_material_bitmap_region_ex(
    DM2_V1_ViewportState *s, uint8_t *dst, int dst_stride, int dst_x,
    int dst_y, int dst_w, int dst_h, const uint8_t *src, int src_x,
    int src_y, int src_w, int src_h, int src_stride, int transparent_color,
    int flip_mirror, int *consumed_count)
{
    dm2_v1_blit_scaled_material_bitmap_region_mapped(s, dst, dst_stride,
        dst_x, dst_y, dst_w, dst_h, src, src_x, src_y, src_w, src_h,
        src_stride, transparent_color, flip_mirror, consumed_count, NULL);
}

int dm2_v1_viewport_clip_scene_plane(const DM2_V1_ViewportRect *plane,
    int clip_top, int clip_bottom, DM2_V1_ViewportRect *out_rect,
    int *out_source_y)
{
    int top, bottom;
    if (out_rect) memset(out_rect, 0, sizeof(*out_rect));
    if (out_source_y) *out_source_y = 0;
    if (!plane || !out_rect || !out_source_y || plane->w <= 0 ||
        plane->h <= 0 || clip_top >= clip_bottom) return 0;
    top = plane->y > clip_top ? plane->y : clip_top;
    bottom = plane->y + plane->h < clip_bottom
        ? plane->y + plane->h : clip_bottom;
    if (top >= bottom) return 0;
    *out_rect = *plane;
    out_rect->y = top;
    out_rect->h = bottom - top;
    *out_source_y = top - plane->y;
    return 1;
}

static void dm2_v1_blit_scene_plane_clipped(
    DM2_V1_ViewportState *s, uint8_t *dst, int stride,
    int x, int y, int width, int height, const uint8_t *pixels,
    int source_stride, int clip_top, int clip_bottom, int mirror,
    const uint8_t *map)
{
    DM2_V1_ViewportRect plane = {x, y, width, height}, clipped;
    int source_y = 0;
    if (!dm2_v1_viewport_clip_scene_plane(&plane, clip_top, clip_bottom,
                                          &clipped, &source_y)) return;
    /* SKULLWIN c_gui_vp.cpp TRIM_BLIT_RECT (7439-7452) changes the
     * clip window. c_xrect.cpp QUERY_BLIT_RECT (439 onward) adjusts
     * the source origin to match, leaving the source scale unchanged. */
    dm2_v1_blit_scaled_material_bitmap_region_mapped(s, dst, stride,
        clipped.x, clipped.y, clipped.w, clipped.h, pixels, 0, source_y,
        clipped.w, clipped.h, source_stride, -1, mirror,
        &s->gdat_material_palette_floor_ceiling_consumed_count, map);
}

static int dm2_v1_prepare_map_chip_frame(int src_w,
                                         int src_h,
                                         int requested_frame,
                                         int *out_frame_x,
                                         int *out_frame_w)
{
    int frame_w = dm2_v1_viewport_map_chip_frame_width(src_w, src_h);
    int frame_count = dm2_v1_viewport_map_chip_frame_count(src_w, src_h);
    int frame_index = dm2_v1_viewport_map_chip_frame_index(requested_frame,
                                                          frame_count);
    if (frame_w <= 0 || frame_count <= 0) return 0;
    if (out_frame_x) *out_frame_x = frame_index * frame_w;
    if (out_frame_w) *out_frame_w = frame_w;
    return 1;
}

static int dm2_v1_prepare_projectile_map_chip_frame(int src_w,
                                                    int src_h,
                                                    int requested_frame,
                                                    int projectile_direction,
                                                    int object_direction,
                                                    int party_direction,
                                                    int frame_class,
                                                    int *out_frame_x,
                                                    int *out_frame_w)
{
    int frame_w = dm2_v1_viewport_map_chip_frame_width(src_w, src_h);
    int frame_count = dm2_v1_viewport_map_chip_frame_count(src_w, src_h);
    int frame_index = dm2_v1_viewport_projectile_frame_for_map_chip(
        requested_frame,
        projectile_direction,
        object_direction,
        party_direction,
        frame_count,
        frame_class);
    if (frame_w <= 0 || frame_count <= 0) return 0;
    if (out_frame_x) *out_frame_x = frame_index * frame_w;
    if (out_frame_w) *out_frame_w = frame_w;
    return 1;
}

static int dm2_v1_viewport_scaled_sprite_extent(int src_extent,
                                                int depth,
                                                int min_extent,
                                                int max_extent)
{
    int scale_pct;
    int extent = src_extent;
    if (extent <= 0) return 0;
    if (depth <= 0) {
        scale_pct = 100;
    } else if (depth == 1) {
        scale_pct = 80;
    } else if (depth == 2) {
        scale_pct = 62;
    } else if (depth == 3) {
        scale_pct = 48;
    } else {
        scale_pct = 36;
    }
    extent = (extent * scale_pct + 50) / 100;
    if (extent < min_extent) extent = min_extent;
    if (extent > max_extent) extent = max_extent;
    return extent;
}

int dm2_v1_viewport_build_creature_render_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_CreatureRenderPlan *out_plan)
{
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!s) {
        return 1;
    }

    /* skproject SKWIN/SkWinCore.cpp DRAW_TEMP_PICST/QUERY_DUNGEON_MAP_CHIP_PICT
     * selects a creature map-chip image before DRAW_CHIP_OF_MAGIC_MAP scales it
     * at the visible-cell center. Keep only source-owned image identity and
     * Rect14 geometry in the renderer-owned plan. */
    for (int i = 0; i < s->creature_count &&
                    i < DM2_MAX_CREATURES_PER_SQ; ++i) {
        const DM2_CreatureSprite *src = &s->creatures[i];
        DM2_V1_CreatureRender *row;

        if ((!src->picture.valid &&
             (src->screen_x < 0 ||
              src->screen_x >= dm2_v1_viewport_draw_width(s) ||
              src->screen_y < 0 ||
              src->screen_y >= dm2_v1_viewport_draw_height(s))) ||
            out_plan->creature_count >= DM2_MAX_CREATURES_PER_SQ) {
            continue;
        }

        row = &out_plan->creatures[out_plan->creature_count++];
        row->creature_index = i;
        row->creature_type = src->creature_type;
        row->source_kind = src->source_kind;
        row->object_id = src->object_id;
        row->frame_index = src->frame_index;
        row->source_info_slot = src->source_info_slot;
        row->source_animation_sequence = src->source_animation_sequence;
        row->source_animation_info = src->source_animation_info;
        row->source_animation_0958_valid =
            src->source_animation_0958_valid;
        row->source_animation_0958_frame_bit14 =
            src->source_animation_0958_frame_bit14;
        row->source_animation_0958_blocked_caii =
            src->source_animation_0958_blocked_caii;
        row->source_animation_0958_query_index =
            src->source_animation_0958_query_index;
        row->source_animation_0958_blended_value =
            src->source_animation_0958_blended_value;
        row->material_frame_index = src->frame_index;
        row->direction = src->direction;
        row->depth = src->depth;
        row->map_x = src->map_x;
        row->map_y = src->map_y;
        row->center_x = src->screen_x;
        row->center_y = src->screen_y;
        if (src->source_kind == 1) {
            /* QUERY_CREATURE_PICST consumes the FD-selected dtImage field
             * directly. A live creature without that original selection
             * gets no drawable key, so the source-material gate blocks it. */
            if (src->source_material_proven) {
                row->gdat_index = dm2_v1_viewport_creature_field_graphic_index(
                    src->creature_type, src->gdat_image_field);
                row->material_frame_index = 0;
            }
        } else if (src->source_kind == 2) {
            if (src->picture.valid) {
                row->gdat_index = dm2_v1_viewport_creature_field_graphic_index(
                    src->creature_type, src->picture.field);
                row->material_frame_index = 0;
            } else if (src->source_v5_field && src->source_material_proven) {
                /* The real FB/FC/FD V5 chain selected this record's dtImage
                 * field: draw CREATURES/type/field, never the F9 map chip. */
                row->gdat_index = dm2_v1_viewport_creature_field_graphic_index(
                    src->creature_type, src->gdat_image_field);
                row->material_frame_index = 0;
                row->source_v5_field = 1;
            } else {
                row->gdat_index = dm2_v1_viewport_creature_graphic_index(
                    src->creature_type, src->frame_index);
            }
        }
        /* _4976_5aa4 occupancy evidence: when a Rect14 row governs this
         * creature, its [0] anchor rotated by (party_dir - dir) gives the
         * occupancy 5x5 position; the display-order index follows the source
         * DRAW_STATIC_OBJECT walk.  The runtime pass reorders by that index
         * only when every row is proven. */
        row->occupancy_5x5 = -1;
        row->draw_cell = -1;
        row->occupancy_display_index = -1;
        row->source_pass = -1;
        if (src->source_kind == 2 && src->source_occupancy_5x5_valid &&
            src->source_occupancy_5x5 <= 24u) {
            int occ_cell;
            int occ_pass;
            row->occupancy_5x5 = src->source_occupancy_5x5;
            if (dm2_v1_viewport_static_object_cell_for_map(
                    src->map_x, src->map_y, s->party_dir, s->party_x,
                    s->party_y, &occ_cell, &occ_pass)) {
                row->occupancy_display_index =
                    dm2_v1_viewport_static_object_display_index(
                        occ_cell, row->occupancy_5x5);
                row->source_pass = occ_pass;
            }
            if (src->source_draw_cell_valid) {
                row->draw_cell = src->source_draw_cell;
                row->occupancy_5x5 = src->source_draw_place;
                row->occupancy_display_index =
                    dm2_v1_viewport_static_object_display_index(
                        row->draw_cell, row->occupancy_5x5);
                row->source_pass = row->draw_cell == 0 ? 20 :
                    dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                        row->draw_cell);
            }
        }
        if (src->source_kind != 0 &&
            (src->source_kind != 1 || src->source_material_proven) &&
            /* DB4 map creatures own CREATURES/type/F9.  Rect14's
             * QUERY_CREATURE_PICST field belongs to the separately admitted
             * V5/live-CCM path; applying it to a DB4 root changes the GDAT
             * identity without changing the material owner and blocks the
             * otherwise valid F9 draw. */
            (src->source_kind != 2 || src->source_v5_field) &&
            s->gdat_interface_rect14_rows &&
            src->frame_index < s->gdat_interface_rect14_row_count) {
            const uint8_t *rect14 = s->gdat_interface_rect14_rows +
                ((size_t)src->frame_index * 14u);
            int relative_direction = (s->party_dir - src->direction) & 3;
            uint8_t image_field = rect14[2 + relative_direction];

            /* skproject SkWinCore.cpp QUERY_CREATURE_PICST (32CB:28C7)
             * selects the creature dtImage field from this row. */
            if (rect14[0] <= 24u && image_field != 0xffu) {
                int occ_cell;
                int occ_pass;

                row->gdat_index = dm2_v1_viewport_creature_field_graphic_index(
                    src->creature_type, image_field);
                row->rect14_applied = 1;
                row->rect14_scale64 = rect14[6 + relative_direction];
                row->rect14_lateral_offset = (int8_t)rect14[1];
                row->rect14_flip_mirror = rect14[10 + relative_direction] & 1u;
                /* QUERY_CREATURE_5x5_POS: the row anchor rotated into view
                 * space is the creature's occupancy position. */
                row->occupancy_5x5 =
                    dm2_v1_viewport_creature_occupancy_5x5(
                        rect14[0], src->direction, s->party_dir);
                if (row->occupancy_5x5 >= 0 &&
                    dm2_v1_viewport_static_object_cell_for_map(
                        src->map_x, src->map_y, s->party_dir, s->party_x,
                        s->party_y, &occ_cell, &occ_pass)) {
                    row->occupancy_display_index =
                        dm2_v1_viewport_static_object_display_index(
                            occ_cell, row->occupancy_5x5);
                    row->source_pass = occ_pass;
                }
            }
        }
    }
    /* DRAW_STATIC_OBJECT interleaves creatures into its tlbDisplayOrder*
     * walk at their _4976_5aa4 occupancy slot.  Reorder the pass by
     * (source pass, occupancy display index) only when every creature row
     * carries proven occupancy evidence; otherwise keep the existing order
     * fail-closed. */
    if (out_plan->creature_count > 1) {
        int all_proven = 1;
        for (int i = 0; i < out_plan->creature_count; ++i) {
            if (out_plan->creatures[i].occupancy_5x5 < 0 ||
                out_plan->creatures[i].occupancy_display_index < 0 ||
                out_plan->creatures[i].source_pass < 0) {
                all_proven = 0;
                break;
            }
        }
        if (all_proven) {
            for (int i = 0; i < out_plan->creature_count; ++i) {
                for (int j = i + 1; j < out_plan->creature_count; ++j) {
                    DM2_V1_CreatureRender *a = &out_plan->creatures[i];
                    DM2_V1_CreatureRender *b = &out_plan->creatures[j];
                    if (b->source_pass < a->source_pass ||
                        (b->source_pass == a->source_pass &&
                         b->occupancy_display_index <
                             a->occupancy_display_index)) {
                        DM2_V1_CreatureRender swap = *a;
                        *a = *b;
                        *b = swap;
                    }
                }
            }
        }
    }
    return 1;
}

int dm2_v1_viewport_creature_asset_blit(
    const DM2_V1_CreatureRender *render,
    int src_w,
    int src_h,
    int src_stride,
    int party_direction,
    DM2_V1_CreatureAssetBlit *out_blit)
{
    DM2_V1_CreatureAssetBlit blit;
    int frame_x = 0;
    int frame_w = src_w;
    int frame_count;
    int render_frame = 0;
    int dst_w;
    int dst_h;

    if (!out_blit) {
        return 0;
    }
    memset(&blit, 0, sizeof(blit));
    blit.gdat_index = -1;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    if (!render || render->gdat_index == 0 || src_w <= 0 || src_h <= 0) {
        *out_blit = blit;
        return 0;
    }

    frame_count = dm2_v1_viewport_map_chip_frame_count(src_w, src_h);
    if (render->rect14_applied) {
        int scale64 = render->rect14_scale64;
        if (scale64 <= 0) scale64 = 64;
        frame_count = 1;
        dst_w = dm2_v1_viewport_calc_stretched_size(src_w, scale64);
        dst_h = dm2_v1_viewport_calc_stretched_size(src_h, scale64);
    } else {
        render_frame = dm2_v1_viewport_creature_frame_for_direction(
            render->material_frame_index,
            render->direction,
            party_direction,
            frame_count);
        if (!dm2_v1_prepare_map_chip_frame(src_w, src_h,
                                           render_frame,
                                           &frame_x,
                                           &frame_w)) {
            frame_x = 0;
            frame_w = src_w;
            render_frame = 0;
        }
        dst_w = dm2_v1_viewport_scaled_sprite_extent(frame_w,
                                                      render->depth,
                                                      8,
                                                      64);
        dst_h = dm2_v1_viewport_scaled_sprite_extent(src_h,
                                                      render->depth,
                                                      8,
                                                      64);
    }

    blit.gdat_index = render->gdat_index;
    blit.frame_x = frame_x;
    blit.frame_y = 0;
    blit.frame_w = frame_w;
    blit.frame_h = src_h;
    blit.dst_rect.x = render->center_x - (dst_w / 2);
    blit.dst_rect.y = render->center_y - (dst_h / 2);
    if (render->rect14_applied && render->rect14_lateral_offset != 0) {
        int offset = render->rect14_lateral_offset;
        int relative_direction = (party_direction - render->direction) & 3;
        if (relative_direction == 0) {
            blit.dst_rect.x += dm2_v1_viewport_calc_stretched_size(-7, offset);
        } else if (relative_direction == 2) {
            blit.dst_rect.x += dm2_v1_viewport_calc_stretched_size(7, offset);
        } else {
            blit.dst_rect.y += dm2_v1_viewport_calc_stretched_size(-64, offset);
        }
    }
    blit.dst_rect.w = dst_w;
    blit.dst_rect.h = dst_h;
    blit.src_stride = src_stride > 0 ? src_stride : src_w;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    blit.flip_mirror = render->rect14_applied ? render->rect14_flip_mirror : 0;
    blit.render_frame = render_frame;
    blit.draw_order = render->creature_index;
    blit.source_pass = -1;
    *out_blit = blit;
    return frame_w > 0 && dst_w > 0 && dst_h > 0;
}

int dm2_v1_viewport_build_item_render_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_ItemRenderPlan *out_plan)
{
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!s) {
        return 1;
    }

    /* skproject SKWIN/SkWinCore.cpp DRAW_MAP_CHIP/DRAW_TEMP_PICST routes
     * floor possessions through QUERY_DUNGEON_MAP_CHIP_PICT before the
     * scaled draw call. The record-owned category is mandatory; source-frame
     * clipping still depends on the fetched bitmap dimensions and is resolved
     * in the blit pass. */
    for (int i = 0; i < s->item_count && i < DM2_MAX_ITEMS_PER_SQ; ++i) {
        const DM2_ItemSprite *src = &s->items[i];
        DM2_V1_ItemRender *row;
        int category;

        if (src->screen_x < 0 || src->screen_x >= dm2_v1_viewport_draw_width(s) ||
            src->screen_y < 0 || src->screen_y >= dm2_v1_viewport_draw_height(s) ||
            out_plan->item_count >= DM2_MAX_ITEMS_PER_SQ) {
            continue;
        }

        category = src->item_category;
        row = &out_plan->items[out_plan->item_count++];
        row->item_index = i;
        row->item_category = category;
        row->item_type = src->item_type;
        row->frame_index = src->frame_index;
        row->direction = src->direction;
        row->depth = src->depth;
        row->center_x = src->screen_x;
        row->center_y = src->screen_y;
        row->gdat_index = dm2_v1_viewport_item_graphic_index(
            category,
            src->item_type,
            src->source_gdat_field ? src->source_gdat_field : src->frame_index);
        row->object_id = src->object_id;
        row->map_x = src->map_x;
        row->map_y = src->map_y;
        row->source_picture_state = src->source_picture_state;
        row->source_picture = src->source_picture;
        row->source_gdat_field = src->source_gdat_field;
        row->source_g1_weapon = src->source_g1_weapon;
        row->source_g1_container = src->source_g1_container;
        row->source_g1_misc = src->source_g1_misc;
        row->source_static_object_admitted =
            src->source_static_object_admitted;
        row->source_static_object_cell = src->source_static_object_cell;
        row->source_static_object_pass = src->source_static_object_pass;
        row->source_static_object_draw_slot = src->source_static_object_draw_slot;
        row->source_static_object_record_ordinal =
            src->source_static_object_record_ordinal;
        row->source_static_object_clip_rect_id = src->source_static_object_clip_rect_id;
        row->source_static_object_raw_gfx256_hash = src->source_static_object_raw_gfx256_hash;
        row->source_static_object_raw_gfx256_receipt_hash = src->source_static_object_raw_gfx256_receipt_hash;
        row->source_static_object_raw4_hash = src->source_static_object_raw4_hash;
        row->source_static_object_raw4_receipt_hash = src->source_static_object_raw4_receipt_hash;
        if (src->source_static_object_rect14_applied &&
            src->source_static_object_rect14_scale64 > 0 &&
            src->source_static_object_rect14_row_hash != 0u &&
            src->source_static_object_rect14_placement_hash != 0u) {
            /* The runtime has already joined this root's cell/pass/clip plan
             * to the matching original Rect14 row. Static-object placement
             * must consume that result, rather than treating frame_index as
             * a host-selected Rect14 row. */
            row->rect14_applied = 1;
            row->rect14_scale64 = src->source_static_object_rect14_scale64;
            row->rect14_lateral_offset =
                src->source_static_object_rect14_lateral_offset;
            row->rect14_flip_mirror =
                src->source_static_object_rect14_flip_mirror;
            row->rect14_row_hash = src->source_static_object_rect14_row_hash;
            row->rect14_placement_hash =
                src->source_static_object_rect14_placement_hash;
        }
        /* skproject SKWINSPX/src/v4/skcore.cpp::DRAW_ITEM draws only the
         * resolved GDAT map-chip.  This plan deliberately carries no
         * generated colour or radius substitute. */

        /* skproject SKWIN/SkWinCore.cpp DRAW_ITEM/QUERY_CREATURE_PICST consumes
         * INTERFACE_GENERAL dt07/0x0A Rect14 rows for source placement.  Static
         * objects already carry Rect14 through their own delivery plan; do not
         * duplicate that route here. */
        if (!src->source_static_object_admitted && !row->rect14_applied &&
            s->gdat_interface_rect14_rows &&
            src->frame_index < s->gdat_interface_rect14_row_count) {
            const uint8_t *rect14 = s->gdat_interface_rect14_rows +
                ((size_t)src->frame_index * 14u);
            int relative_direction = (s->party_dir - src->direction) & 3;
            uint8_t image_field = rect14[2 + relative_direction];

            if (rect14[0] <= 24u && image_field != 0xffu) {
                uint32_t placement_hash;

                row->gdat_index = dm2_v1_viewport_item_graphic_index(
                    category, src->item_type, image_field);
                row->rect14_applied = 1;
                row->rect14_scale64 = (int)rect14[6 + relative_direction];
                row->rect14_lateral_offset = (int8_t)rect14[1];
                row->rect14_flip_mirror = (int)(rect14[10 + relative_direction] & 1u);
                row->rect14_row_hash = dm2_v1_wall_hash_bytes(
                    2166136261u, rect14, 14u);
                placement_hash = row->rect14_row_hash;
                placement_hash = dm2_v1_wall_hash_bytes(
                    placement_hash,
                    (const uint8_t *)&row->rect14_scale64,
                    sizeof(row->rect14_scale64));
                placement_hash = dm2_v1_wall_hash_bytes(
                    placement_hash,
                    (const uint8_t *)&row->rect14_flip_mirror,
                    sizeof(row->rect14_flip_mirror));
                placement_hash = dm2_v1_wall_hash_bytes(
                    placement_hash,
                    (const uint8_t *)&row->rect14_lateral_offset,
                    sizeof(row->rect14_lateral_offset));
                row->rect14_placement_hash = placement_hash ? placement_hash : 1u;
            }
        }

        /* Source-owned DRAW_ITEM placement for admitted DB5/DB9 static
         * objects when no INTERFACE_GENERAL Rect14 row governs the row.  The
         * placement is re-derived from the admitted cell/pass/clip route with
         * the same source tables the runtime delivery plan used; a clip-rect
         * mismatch keeps the row fail-closed.  The bound image field owns the
         * chest open state (F4 = open). DRAW_PUT_DOWN_ITEM advances its slot
         * for each preceding DB5..DB10 record in the same direction group. */
        if (src->source_static_object_admitted && !row->rect14_applied &&
            row->source_static_object_pass >= 0 &&
            row->source_static_object_clip_rect_id != 0) {
            DM2_V1_StaticObjectSourcePlan source_plan;

            if (dm2_v1_viewport_static_object_source_plan(
                    row->source_static_object_cell,
                    row->source_static_object_pass,
                    dm2_v1_viewport_static_object_kind(
                        row->item_category, row->item_type),
                    row->direction,
                    row->source_gdat_field == 4,
                    row->source_static_object_draw_slot,
                    s->party_dir,
                    (uint16_t)row->source_static_object_record_ordinal,
                    dm2_v1_viewport_static_object_visibility_bit(
                        row->direction, s->party_dir),
                    &source_plan) &&
                (int)(source_plan.clip_rect_id & 0x7fffu) ==
                    row->source_static_object_clip_rect_id) {
                row->source_static_object_placement_valid = 1;
                row->source_static_object_stretch_factor64 =
                    source_plan.stretch_factor64;
                row->source_static_object_slot_x_offset =
                    source_plan.slot_x_offset;
                row->source_static_object_slot_y_offset =
                    source_plan.slot_y_offset;
                row->source_static_object_position_5x5 =
                    source_plan.position_5x5;
                row->source_static_object_image_field =
                    source_plan.image_field;
                row->source_static_object_flip_mirror =
                    source_plan.flip_mirror;
                row->source_static_object_image_offset =
                    src->source_static_object_image_offset;
            }
        }
    }

    /* DM2_DRAW_DUNGEON_TILES runs static objects inside table1d7029's
     * source pass.  Preserve that ordering for the exact centre-line cells
     * that the runtime can prove; unrelated item kinds retain their own
     * source call order. */
    for (int i = 0; i < out_plan->item_count; ++i) {
        for (int j = i + 1; j < out_plan->item_count; ++j) {
            DM2_V1_ItemRender *a = &out_plan->items[i];
            DM2_V1_ItemRender *b = &out_plan->items[j];
            if (a->source_static_object_admitted &&
                b->source_static_object_admitted &&
                b->source_static_object_pass < a->source_static_object_pass) {
                DM2_V1_ItemRender swap = *a;
                *a = *b;
                *b = swap;
            }
        }
    }
    return 1;
}

static int dm2_v1_indoor_draw_order_before(
    const DM2_V1_IndoorDrawOrderEvent *a,
    const DM2_V1_IndoorDrawOrderEvent *b)
{
    if (a->source_pass != b->source_pass) {
        return a->source_pass < b->source_pass;
    }
    if (a->display_index != b->display_index) {
        return a->display_index < b->display_index;
    }
    /* DM2_DRAW_STATIC_OBJECT calls DRAW_PUT_DOWN_ITEM before drawing the
     * creature occupying the same source display slot. */
    if (a->kind != b->kind) {
        return a->kind == DM2_V1_INDOOR_DRAW_ORDER_ITEM;
    }
    if (a->kind == DM2_V1_INDOOR_DRAW_ORDER_ITEM) {
        /* DRAW_PUT_DOWN_ITEM walks the record list; its slot number only
         * moves the picture and starts again at 0 after the sixteenth. */
        if (a->source_record_ordinal != b->source_record_ordinal) {
            return a->source_record_ordinal < b->source_record_ordinal;
        }
        if (a->source_draw_slot != b->source_draw_slot) {
            return a->source_draw_slot < b->source_draw_slot;
        }
    }
    return a->plan_index < b->plan_index;
}

static int dm2_v1_indoor_item_draw_key(
    const DM2_V1_ViewportState *s,
    const DM2_V1_ItemRender *item,
    int *out_pass,
    int *out_display_index)
{
    DM2_V1_StaticObjectSourcePlan source_plan;
    int expected_pass;
    int display_index;

    if (!s || !item || !item->source_static_object_admitted ||
        item->source_static_object_record_ordinal == 0u ||
        item->source_static_object_pass < 0 ||
        item->source_static_object_pass !=
            (item->source_static_object_cell == 0 ? 20 :
                dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                    item->source_static_object_cell))) {
        return 0;
    }
    expected_pass = item->source_static_object_pass;
    if (!dm2_v1_viewport_static_object_source_plan(
            item->source_static_object_cell,
            expected_pass,
            dm2_v1_viewport_static_object_kind(
                item->item_category, item->item_type),
            item->direction,
            item->source_gdat_field == 4,
            item->source_static_object_draw_slot,
            s->party_dir,
            (uint16_t)item->source_static_object_record_ordinal,
            dm2_v1_viewport_static_object_visibility_bit(
                item->direction, s->party_dir),
            &source_plan) ||
        (int)(source_plan.clip_rect_id & 0x7fffu) !=
            item->source_static_object_clip_rect_id) {
        return 0;
    }
    display_index = dm2_v1_viewport_static_object_display_index(
        item->source_static_object_cell, source_plan.position_5x5);
    if (display_index < 0) return 0;
    if (out_pass) *out_pass = expected_pass;
    if (out_display_index) *out_display_index = display_index;
    return 1;
}

static int dm2_v1_indoor_creature_draw_key(
    const DM2_V1_ViewportState *s,
    const DM2_V1_CreatureRender *creature,
    int *out_pass,
    int *out_display_index)
{
    int cell;
    int pass;
    int display_index;

    if (!s || !creature || creature->source_pass < 0 ||
        !dm2_v1_viewport_static_object_cell_for_map(
            creature->map_x, creature->map_y, s->party_dir,
            s->party_x, s->party_y, &cell, &pass)) {
        return 0;
    }
    if (creature->draw_cell >= 0) {
        cell = creature->draw_cell;
        pass = cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
    }
    if (pass != creature->source_pass) return 0;
    if (cell > 15) {
        /* SKULLWIN c_gui_vp.cpp:7101-7156: four squares ahead the creature is
         * all that is drawn on the square, so it has no display slot. */
        if (out_pass) *out_pass = pass;
        if (out_display_index) *out_display_index = 0;
        return 1;
    }
    if (creature->occupancy_5x5 < 0 ||
        creature->occupancy_display_index < 0) return 0;
    display_index = dm2_v1_viewport_static_object_display_index(
        cell, creature->occupancy_5x5);
    if (display_index < 0 ||
        display_index != creature->occupancy_display_index) {
        return 0;
    }
    if (out_pass) *out_pass = pass;
    if (out_display_index) *out_display_index = display_index;
    return 1;
}

int dm2_v1_viewport_build_indoor_draw_order(
    const DM2_V1_ViewportState *s,
    const DM2_V1_ItemRenderPlan *item_plan,
    const DM2_V1_CreatureRenderPlan *creature_plan,
    DM2_V1_IndoorDrawOrderReceipt *out_receipt)
{
    DM2_V1_IndoorDrawOrderEvent ordered[
        DM2_V1_MAX_INDOOR_DRAW_ORDER_EVENTS];
    DM2_V1_IndoorDrawOrderEvent fallback_items[DM2_MAX_ITEMS_PER_SQ];
    DM2_V1_IndoorDrawOrderEvent fallback_creatures[
        DM2_MAX_CREATURES_PER_SQ];
    int ordered_count = 0;
    int fallback_item_count = 0;
    int fallback_creature_count = 0;
    int item_count;
    int creature_count;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!s || !item_plan || !creature_plan) return 0;

    item_count = item_plan->item_count;
    if (item_count < 0) item_count = 0;
    if (item_count > DM2_MAX_ITEMS_PER_SQ) item_count = DM2_MAX_ITEMS_PER_SQ;
    creature_count = creature_plan->creature_count;
    if (creature_count < 0) creature_count = 0;
    if (creature_count > DM2_MAX_CREATURES_PER_SQ) {
        creature_count = DM2_MAX_CREATURES_PER_SQ;
    }

    for (int i = 0; i < item_count; ++i) {
        const DM2_V1_ItemRender *item = &item_plan->items[i];
        DM2_V1_IndoorDrawOrderEvent event;
        int source_pass;
        int display_index;
        memset(&event, 0, sizeof(event));
        event.kind = DM2_V1_INDOOR_DRAW_ORDER_ITEM;
        event.plan_index = (uint16_t)i;
        event.source_pass = -1;
        event.display_index = -1;
        event.source_draw_slot = (uint16_t)item->source_static_object_draw_slot;
        event.source_record_ordinal =
            (uint16_t)item->source_static_object_record_ordinal;
        if (dm2_v1_indoor_item_draw_key(s, item, &source_pass,
                                        &display_index)) {
            event.source_key_proven = 1;
            event.source_pass = (int16_t)source_pass;
            event.display_index = (int16_t)display_index;
            ordered[ordered_count++] = event;
        } else {
            fallback_items[fallback_item_count++] = event;
        }
    }
    for (int i = 0; i < creature_count; ++i) {
        const DM2_V1_CreatureRender *creature =
            &creature_plan->creatures[i];
        DM2_V1_IndoorDrawOrderEvent event;
        int source_pass;
        int display_index;
        memset(&event, 0, sizeof(event));
        event.kind = DM2_V1_INDOOR_DRAW_ORDER_CREATURE;
        event.plan_index = (uint16_t)i;
        event.source_pass = -1;
        event.display_index = -1;
        if (dm2_v1_indoor_creature_draw_key(s, creature, &source_pass,
                                            &display_index)) {
            event.source_key_proven = 1;
            event.source_pass = (int16_t)source_pass;
            event.display_index = (int16_t)display_index;
            ordered[ordered_count++] = event;
        } else {
            fallback_creatures[fallback_creature_count++] = event;
        }
    }

    /* Stable insertion sort preserves source-plan order for equal keys. */
    for (int i = 1; i < ordered_count; ++i) {
        DM2_V1_IndoorDrawOrderEvent event = ordered[i];
        int j = i;
        while (j > 0 &&
               dm2_v1_indoor_draw_order_before(&event, &ordered[j - 1])) {
            ordered[j] = ordered[j - 1];
            --j;
        }
        ordered[j] = event;
    }

    out_receipt->valid = 1;
    out_receipt->source_ordered_count = ordered_count;
    out_receipt->fallback_item_count = fallback_item_count;
    out_receipt->fallback_creature_count = fallback_creature_count;
    out_receipt->partial = fallback_item_count != 0 ||
                           fallback_creature_count != 0;
    out_receipt->event_count = ordered_count + fallback_item_count +
                               fallback_creature_count;
    memcpy(out_receipt->events, ordered,
           (size_t)ordered_count * sizeof(ordered[0]));
    memcpy(out_receipt->events + ordered_count, fallback_items,
           (size_t)fallback_item_count * sizeof(fallback_items[0]));
    memcpy(out_receipt->events + ordered_count + fallback_item_count,
           fallback_creatures,
           (size_t)fallback_creature_count * sizeof(fallback_creatures[0]));
    return 1;
}

int dm2_v1_viewport_build_carried_item_render_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_CarriedItemRenderPlan *out_plan)
{
    const DM2_ItemSprite *src;
    DM2_V1_ItemRender *row;
    int category;

    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!s || !s->carried_item_present) {
        return 1;
    }
    src = &s->carried_item;
    if (src->screen_x < 0 || src->screen_x >= DM2_VP_WIDTH ||
        src->screen_y < 0 || src->screen_y >= DM2_VP_HEIGHT) {
        return 1;
    }

    /* skproject SKWIN/SkWinCore.cpp DRAW_ITEM_IN_HAND selects the carried
     * object's GDAT identity before drawing the cursor buffer. A missing
     * original category cannot be normalized to a miscellaneous icon. */
    category = src->item_category;
    row = &out_plan->item;
    out_plan->item_present = 1;
    row->item_index = 0;
    row->item_category = category;
    row->item_type = src->item_type;
    row->frame_index = src->frame_index;
    row->direction = src->direction;
    row->depth = src->depth;
    row->center_x = src->screen_x;
    row->center_y = src->screen_y;
    row->gdat_index = dm2_v1_viewport_item_graphic_index(
        category,
        src->item_type,
        src->frame_index);
    return 1;
}

int dm2_v1_viewport_build_creature_possession_item_render_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_CreaturePossessionItemRenderPlan *out_plan)
{
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!s) {
        return 1;
    }

    /* skproject SKWIN/SkWinCore.cpp DRAW_MAP_CHIP lines 10782-10817 draws
     * source-visible creature possessions after the creature with frame 0
     * and the _4976_3fa4 object-direction flip table. */
    for (int i = 0;
         i < s->creature_possession_item_count &&
             i < DM2_MAX_CREATURE_POSSESSION_ITEMS;
         ++i) {
        const DM2_ItemSprite *src = &s->creature_possession_items[i];
        DM2_V1_ItemRender *row;
        int category;

        if (src->screen_x < 0 || src->screen_x >= dm2_v1_viewport_draw_width(s) ||
            src->screen_y < 0 || src->screen_y >= dm2_v1_viewport_draw_height(s) ||
            out_plan->item_count >= DM2_MAX_CREATURE_POSSESSION_ITEMS) {
            continue;
        }

        category = src->item_category;
        row = &out_plan->items[out_plan->item_count++];
        row->item_index = i;
        row->item_category = category;
        row->item_type = src->item_type;
        row->frame_index = 0;
        row->direction = src->direction;
        row->depth = src->depth;
        row->center_x = src->screen_x;
        row->center_y = src->screen_y;
        row->gdat_index = dm2_v1_viewport_item_graphic_index(
            category,
            src->item_type,
            src->source_gdat_field ? src->source_gdat_field : 0);
        row->object_id = src->object_id;
        row->map_x = src->map_x;
        row->map_y = src->map_y;
        row->source_g1_weapon = src->source_g1_weapon;
        row->source_g1_container = src->source_g1_container;
        row->source_g1_misc = src->source_g1_misc;
        row->flip_mirror =
            dm2_v1_viewport_map_chip_flip_for_object_direction(
                src->direction,
                s->party_dir);
    }
    return 1;
}

int dm2_v1_viewport_item_asset_blit(
    const DM2_V1_ItemRender *render,
    int src_w,
    int src_h,
    int src_stride,
    int party_direction,
    int scale_base,
    int scale_max,
    DM2_V1_ItemAssetBlit *out_blit)
{
    DM2_V1_ItemAssetBlit blit;
    int frame_x = 0;
    int frame_w = src_w;
    int frame_count;
    int render_frame = 0;
    int dst_w;
    int dst_h;

    if (!out_blit) {
        return 0;
    }
    memset(&blit, 0, sizeof(blit));
    blit.gdat_index = -1;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    if (!render || render->gdat_index == 0 ||
        src_w <= 0 || src_h <= 0 ||
        scale_base <= 0 || scale_max <= 0) {
        *out_blit = blit;
        return 0;
    }

    frame_count = dm2_v1_viewport_map_chip_frame_count(src_w, src_h);
    if (render->rect14_applied) {
        int scale64 = render->rect14_scale64;
        if (scale64 <= 0) scale64 = 64;
        frame_count = 1;
        dst_w = dm2_v1_viewport_calc_stretched_size(src_w, scale64);
        dst_h = dm2_v1_viewport_calc_stretched_size(src_h, scale64);
    } else if (render->source_static_object_placement_valid) {
        /* skproject SKWIN/SkWinCore.cpp DRAW_ITEM scales the selected image
         * by _4976_418e[y_distance][1 + vertical_row] via QUERY_TEMP_PICST;
         * CALC_STRETCHED_SIZE gives the destination extent. */
        int scale64 = render->source_static_object_stretch_factor64;
        if (scale64 <= 0) scale64 = 64;
        frame_count = 1;
        dst_w = dm2_v1_viewport_calc_stretched_size(frame_w, scale64);
        dst_h = dm2_v1_viewport_calc_stretched_size(src_h, scale64);
    } else {
        render_frame = dm2_v1_viewport_map_chip_frame_index(render->frame_index,
                                                            frame_count);
        if (!dm2_v1_prepare_map_chip_frame(src_w, src_h,
                                           render_frame,
                                           &frame_x,
                                           &frame_w)) {
            frame_x = 0;
            frame_w = src_w;
            render_frame = 0;
        }

        dst_w = dm2_v1_viewport_scaled_sprite_extent(frame_w,
                                                      render->depth,
                                                      scale_base,
                                                      scale_max);
        dst_h = dm2_v1_viewport_scaled_sprite_extent(src_h,
                                                      render->depth,
                                                      scale_base,
                                                      scale_max);
    }

    blit.gdat_index = render->gdat_index;
    blit.frame_x = frame_x;
    blit.frame_y = 0;
    blit.frame_w = frame_w;
    blit.frame_h = src_h;
    blit.dst_rect.x = render->center_x - (dst_w / 2);
    blit.dst_rect.y = render->center_y - (dst_h / 2);
    if (render->source_picture_state == 1u) {
        const DM2_V1_SourceImageRender *picture = &render->source_picture;
        if (picture->width != src_w || picture->height != src_h) return 0;
        blit.frame_x = picture->src_rect.x;
        blit.frame_y = picture->src_rect.y;
        blit.frame_w = picture->src_rect.w;
        blit.frame_h = picture->src_rect.h;
        blit.dst_rect = picture->dst_rect;
        blit.src_stride = src_stride > 0 ? src_stride : src_w;
        blit.transparent_color = DM2_COLOR_TRANSPARENT;
        blit.flip_mirror = picture->mirror_flip;
        blit.draw_order = render->item_index;
        *out_blit = blit;
        return 1;
    }
    if (render->rect14_applied && render->rect14_lateral_offset != 0) {
        int offset = render->rect14_lateral_offset;
        int relative_direction = (party_direction - render->direction) & 3;
        /* skproject QUERY_CREATURE_PICST/DRAW_ITEM apply a signed lateral
         * offset to the destination before blitting. */
        if (relative_direction == 0) {
            blit.dst_rect.x += dm2_v1_viewport_calc_stretched_size(-7, offset);
        } else if (relative_direction == 2) {
            blit.dst_rect.x += dm2_v1_viewport_calc_stretched_size(7, offset);
        } else {
            blit.dst_rect.y += dm2_v1_viewport_calc_stretched_size(-64, offset);
        }
    } else if (render->source_static_object_placement_valid) {
        /* skproject SKWIN/SkWinCore.cpp DRAW_ITEM lines 23961-23977: the draw
         * slot adds _4976_41de[_4976_41b0[slot][0]] to the x anchor (offx ->
         * ExtendedPicture.w28) and _4976_41de[_4976_41b0[slot][1]] to the y
         * anchor (offy -> w30); the record's dtImageOffset then adds its
         * signed high byte to x and its signed low byte to y.  These are
         * direct pixel deltas, not stretched values. */
        blit.dst_rect.x += render->source_static_object_slot_x_offset +
            (int)(int8_t)(render->source_static_object_image_offset >> 8);
        blit.dst_rect.y += render->source_static_object_slot_y_offset +
            (int)(int8_t)(render->source_static_object_image_offset & 0xff);
    }
    blit.dst_rect.w = dst_w;
    blit.dst_rect.h = dst_h;
    blit.src_stride = src_stride > 0 ? src_stride : src_w;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    blit.flip_mirror = render->rect14_applied
        ? render->rect14_flip_mirror
        : render->source_static_object_placement_valid
            ? render->source_static_object_flip_mirror
            : render->flip_mirror;
    blit.render_frame = render_frame;
    blit.draw_order = render->item_index;
    *out_blit = blit;
    return frame_w > 0 && dst_w > 0 && dst_h > 0;
}

int dm2_v1_viewport_build_projectile_render_plan(
    const DM2_V1_ViewportState *s,
    DM2_V1_ProjectileRenderPlan *out_plan)
{
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!s) {
        return 1;
    }

    /* skproject SKWIN/SkWinCore.cpp DRAW_TEMP_PICST and DRAW_MAP_CHIP first
     * resolve missile/cloud map-chip identity, direction class, and mirror
     * before DRAW_CHIP_OF_MAGIC_MAP handles bitmap dimensions. Clouds still
     * draw their random mirror in the blit pass so the runtime seed advances
     * exactly when an asset-backed cloud is actually rendered. */
    for (int i = 0; i < s->projectile_count &&
                    i < DM2_MAX_PROJECTILES; ++i) {
        const DM2_Projectile *src = &s->projectiles[i];
        DM2_V1_ProjectileRender *row;
        int category;

        /* A projectile on a different source map cannot be visible in this
         * dungeon frame even when its local x/y happen to overlap. */
        if (src->source_position_valid &&
            src->source_map_index != s->dungeon_level) {
            continue;
        }
        if (src->screen_x < 0 || src->screen_x >= dm2_v1_viewport_draw_width(s) ||
            src->screen_y < 0 || src->screen_y >= dm2_v1_viewport_draw_height(s) ||
            out_plan->projectile_count >= DM2_MAX_PROJECTILES) {
            continue;
        }

        category = src->projectile_category;
        row = &out_plan->projectiles[out_plan->projectile_count++];
        row->projectile_index = i;
        row->projectile_category = category;
        row->projectile_type = src->projectile_type;
        row->frame_index = src->frame_index;
        row->render_frame = src->frame_index;
        row->direction = src->direction;
        row->object_direction = src->object_direction;
        row->frame_class = src->frame_class;
        row->render_kind = src->render_kind;
        row->depth = src->depth;
        row->center_x = src->screen_x;
        row->center_y = src->screen_y;
        row->source_position_valid = src->source_position_valid;
        if (src->source_position_valid) {
            int source_cell;
            int source_pass;
            row->source_map_x = src->source_map_x;
            row->source_map_y = src->source_map_y;
            row->source_map_index = src->source_map_index;
            row->source_cell = src->source_cell;
            row->source_static_object_cell = -1;
            row->source_static_object_pass = -1;
            row->source_static_object_position_5x5 = -1;
            row->source_static_object_display_index = -1;
            /* SKProject DM2_QUERY_OBJECT_5x5_POS uses table1d268e for
             * DB_CATEGORY_MISSILE (DB14), then rotates the anchor into view
             * direction. Keep this draw-slot key separate from F0810's
             * 0..3 movement cell carried above. */
            if (src->source_cell >= 0 && src->source_cell <= 3 &&
                dm2_v1_viewport_static_object_cell_for_map(
                    src->source_map_x, src->source_map_y, s->party_dir,
                    s->party_x, s->party_y, &source_cell, &source_pass)) {
                /* QUERY_OBJECT_5x5_POS reads the ObjectID direction bits.
                 * Movement direction is a separate field. Keep this key
                 * provisional until the carried ObjectID is available. */
                int position_5x5 = dm2_v1_viewport_object_5x5_pos(
                    src->object_direction, s->party_dir);
                int display_index =
                    dm2_v1_viewport_static_object_display_index(
                        source_cell, position_5x5);
                if (display_index >= 0) {
                    /* The live projectile currently supplies a provisional
                     * object direction. Preserve the candidate without
                     * claiming source-order evidence. */
                    row->source_static_object_order_candidate_valid = 1;
                    row->source_static_object_cell = source_cell;
                    row->source_static_object_pass = source_pass;
                    row->source_static_object_position_5x5 = position_5x5;
                    row->source_static_object_display_index = display_index;
                }
            }
        }
        row->gdat_index = dm2_v1_viewport_projectile_graphic_index(
            category,
            src->projectile_type,
            src->frame_index);
        /* SKWIN DRAW_MAP_CHIP uses timer direction for the frame class,
         * but the missile ObjectID direction for the mirror table. */
        row->flip_mirror = dm2_v1_viewport_projectile_flip_for_direction(
            src->object_direction,
            s->party_dir);
        row->cloud_flip_from_seed =
            (src->render_kind == DM2_V1_PROJECTILE_RENDER_CLOUD);
        /* skproject SKWINSPX/src/v4/skcore.cpp::DRAW_TEMP_PICST resolves a
         * source map-chip and placement; missing material is no-draw. */

        /* skproject SKWIN/SkWinCore.cpp DRAW_TEMP_PICST may consume
         * INTERFACE_GENERAL dt07/0x0A Rect14 rows for source placement when the
         * runtime has bound the table.  Clouds keep their random mirror path. */
        if (s->gdat_interface_rect14_rows &&
            src->frame_index < s->gdat_interface_rect14_row_count) {
            const uint8_t *rect14 = s->gdat_interface_rect14_rows +
                ((size_t)src->frame_index * 14u);
            int relative_direction = (s->party_dir - src->direction) & 3;
            uint8_t image_field = rect14[2 + relative_direction];

            if (rect14[0] <= 24u && image_field != 0xffu) {
                uint32_t placement_hash;

                row->gdat_index = dm2_v1_viewport_projectile_graphic_index(
                    category, src->projectile_type, image_field);
                row->rect14_applied = 1;
                row->rect14_scale64 = (int)rect14[6 + relative_direction];
                row->rect14_lateral_offset = (int8_t)rect14[1];
                row->rect14_flip_mirror = (int)(rect14[10 + relative_direction] & 1u);
                row->rect14_row_hash = dm2_v1_wall_hash_bytes(
                    2166136261u, rect14, 14u);
                placement_hash = row->rect14_row_hash;
                placement_hash = dm2_v1_wall_hash_bytes(
                    placement_hash,
                    (const uint8_t *)&row->rect14_scale64,
                    sizeof(row->rect14_scale64));
                placement_hash = dm2_v1_wall_hash_bytes(
                    placement_hash,
                    (const uint8_t *)&row->rect14_flip_mirror,
                    sizeof(row->rect14_flip_mirror));
                placement_hash = dm2_v1_wall_hash_bytes(
                    placement_hash,
                    (const uint8_t *)&row->rect14_lateral_offset,
                    sizeof(row->rect14_lateral_offset));
                row->rect14_placement_hash = placement_hash ? placement_hash : 1u;
            }
        }

    }
    return 1;
}

int dm2_v1_viewport_projectile_asset_blit(
    const DM2_V1_ProjectileRender *render,
    int src_w,
    int src_h,
    int src_stride,
    int party_direction,
    int tick_count,
    uint32_t *random_seed,
    DM2_V1_ProjectileAssetBlit *out_blit)
{
    DM2_V1_ProjectileAssetBlit blit;
    int frame_x = 0;
    int frame_w = src_w;
    int render_frame;
    int flip_mirror;
    int dst_w;
    int dst_h;

    if (!out_blit) {
        return 0;
    }
    memset(&blit, 0, sizeof(blit));
    blit.gdat_index = -1;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    if (!render || render->gdat_index == 0 ||
        src_w <= 0 || src_h <= 0) {
        *out_blit = blit;
        return 0;
    }

    render_frame = render->frame_index;
    flip_mirror = render->flip_mirror;
    if (random_seed) {
        blit.random_seed_before = *random_seed;
        blit.random_seed_after = *random_seed;
    }
    if (!dm2_v1_prepare_projectile_map_chip_frame(src_w,
                                                  src_h,
                                                  render->frame_index,
                                                  render->direction,
                                                  render->object_direction,
                                                  party_direction,
                                                  render->frame_class,
                                                  &frame_x,
                                                  &frame_w)) {
        frame_x = 0;
        frame_w = src_w;
    }

    if (render->render_kind == DM2_V1_PROJECTILE_RENDER_CLOUD) {
        int frame_count = dm2_v1_viewport_map_chip_frame_count(src_w, src_h);
        if (render->cloud_flip_from_seed && !render->rect14_applied) {
            flip_mirror = dm2_v1_viewport_cloud_flip_for_seed(random_seed);
            if (random_seed) {
                blit.random_seed_after = *random_seed;
            }
        }
        render_frame = dm2_v1_viewport_cloud_frame_for_tick(tick_count,
                                                            frame_count);
        if (!dm2_v1_prepare_map_chip_frame(src_w, src_h, render_frame,
                                           &frame_x, &frame_w)) {
            frame_x = 0;
            frame_w = src_w;
        }
    }

    if (render->rect14_applied) {
        int scale64 = render->rect14_scale64;
        if (scale64 <= 0) scale64 = 64;
        dst_w = dm2_v1_viewport_calc_stretched_size(frame_w, scale64);
        dst_h = dm2_v1_viewport_calc_stretched_size(src_h, scale64);
    } else {
        dst_w = dm2_v1_viewport_scaled_sprite_extent(frame_w,
                                                      render->depth,
                                                      3,
                                                      32);
        dst_h = dm2_v1_viewport_scaled_sprite_extent(src_h,
                                                      render->depth,
                                                      3,
                                                      32);
    }

    blit.gdat_index = render->gdat_index;
    blit.frame_x = frame_x;
    blit.frame_y = 0;
    blit.frame_w = frame_w;
    blit.frame_h = src_h;
    blit.dst_rect.x = render->center_x - (dst_w / 2);
    blit.dst_rect.y = render->center_y - (dst_h / 2);
    if (render->rect14_applied && render->rect14_lateral_offset != 0) {
        int offset = render->rect14_lateral_offset;
        int relative_direction = (party_direction - render->direction) & 3;
        /* skproject QUERY_CREATURE_PICST/DRAW_TEMP_PICST apply a signed lateral
         * offset to the destination before blitting. */
        if (relative_direction == 0) {
            blit.dst_rect.x += dm2_v1_viewport_calc_stretched_size(-7, offset);
        } else if (relative_direction == 2) {
            blit.dst_rect.x += dm2_v1_viewport_calc_stretched_size(7, offset);
        } else {
            blit.dst_rect.y += dm2_v1_viewport_calc_stretched_size(-64, offset);
        }
    }
    blit.dst_rect.w = dst_w;
    blit.dst_rect.h = dst_h;
    blit.src_stride = src_stride > 0 ? src_stride : src_w;
    blit.transparent_color = DM2_COLOR_TRANSPARENT;
    blit.flip_mirror = render->rect14_applied
        ? render->rect14_flip_mirror
        : flip_mirror;
    blit.render_frame = render_frame;
    blit.draw_order = render->projectile_index;
    *out_blit = blit;
    return frame_w > 0 && dst_w > 0 && dst_h > 0;
}

/* ── Background ─────────────────────────────────────────────────── */

void dm2_v1_render_background(DM2_V1_ViewportState *s)
{
    if (!s || !s->framebuffer) return;
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;

    /* DM2 black area: top 37 lines, all black.
     * Source: DUNVIEW.C F0098 (line 2968), DM1 black area same height. */
    for (int y = DM2_BLACK_AREA_TOP; y < DM2_BLACK_AREA_TOP + DM2_BLACK_AREA_H; y++) {
        memset(vp + y * stride, DM2_COL_BLACK,
               (size_t)dm2_v1_viewport_draw_width(s));
    }
}

/* ── Floor and ceiling ───────────────────────────────────────────── */

static void dm2_v1_block_source_material(DM2_V1_ViewportState *s,
                                         uint32_t material_mask);

void dm2_v1_render_floor_ceiling(DM2_V1_ViewportState *s)
{
    typedef struct {
        const uint8_t *pixels;
        int width;
        int height;
        int stride;
        uint8_t palette16[16];
        uint32_t palette_hash;
        int ready;
    } DM2_V1_ScenePlaneMaterial;
    enum {
        DM2_SCENE_PLANE_FLOOR = 1u << 0,
        DM2_SCENE_PLANE_CEILING = 1u << 1
    };
    if (!s || !s->framebuffer) return;
    dm2_modern_tap_at(DM2_MODERN_PLANE, 0, 0);
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;
    const uint8_t *ceiling_pixels = NULL;
    const uint8_t *floor_pixels = NULL;
    int ceiling_w = 0;
    int ceiling_h_src = 0;
    int ceiling_stride = 0;
    int floor_w = 0;
    int floor_h_src = 0;
    int floor_stride = 0;
    int ceiling_gdat_index = dm2_v1_viewport_scene_material_graphic_index(
        s->gdat_scene_material_index,
        DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_CEILING);
    int floor_gdat_index = dm2_v1_viewport_scene_material_graphic_index(
        s->gdat_scene_material_index,
        DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_FLOOR);
    DM2_V1_ScenePlaneMaterial ceiling_material = { 0 };
    DM2_V1_ScenePlaneMaterial floor_material = { 0 };
    int ceiling_asset;
    int floor_asset;
    const int native_planes =
        s->source_materials_required && s->gdat_scene_material_plan != NULL;
    /* SKULLWIN c_image.cpp:465-471 changes srcy during movement. For the
     * native positive 700/701 queries, zero w_1c/w_1e select image dimensions
     * and QUERY_BLIT_RECT replaces srcy with its crop result (229-260).
     * The legacy callback path retains its displacement convention. */
    const int movement_ceiling_y = !native_planes && s->gdat_scene_movement_active ? -2 : 0;
    const int movement_floor_y = !native_planes && s->gdat_scene_movement_active ? 3 : 0;
    const int ceiling_mirror = dm2_v1_scene_plane_flip_from_position(s, 0x20u);
    const int floor_mirror = dm2_v1_scene_plane_flip_from_position(s, 1u);
    uint8_t ceiling_trim = 0u;
    uint8_t floor_trim = 0u;

    s->last_floor_ceiling_material_required_mask = 0u;
    s->last_floor_ceiling_material_consumed_mask = 0u;
    s->gdat_scene_draw_order_consumed_count = 0;
    if (s->source_materials_required) {
        const DM2_V1_GdatSceneM11CommandPlan *plan =
            s->gdat_scene_material_plan;
        int graphicsset_index = 0;
        int material_field = 0;

        s->last_floor_ceiling_material_required_mask =
            DM2_SCENE_PLANE_FLOOR | DM2_SCENE_PLANE_CEILING;
        if (!s->gdat_scene_control_ready ||
            s->gdat_scene_material_plan_rejected ||
            (!plan && (!s->asset_fetch || !s->asset_palette_fetch))) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
            return;
        }
        /* skproject c_gui_vp consumes the decoded UPDATE_GFXSET result. When
         * M11 has that exact boot-owned plan, do not re-query GDAT or permit a
         * callback to substitute another graphics set. */
        if (plan) {
            const DM2_V1_GdatSceneM11Command *floor = &plan->commands[0];
            const DM2_V1_GdatSceneM11Command *ceiling = &plan->commands[1];
            const DM2_V1_GdatSceneBlitRect *floor_rect = &plan->rects[0];
            const DM2_V1_GdatSceneBlitRect *ceiling_rect = &plan->rects[1];
            if (!s->gdat_scene_control_ready ||
                plan->graphicsset != (uint8_t)s->gdat_scene_material_index ||
                plan->command_hash != s->gdat_scene_control_hash ||
                plan->highest_light_level != s->gdat_highest_light_level ||
                plan->ambient_darkness != s->gdat_ambient_darkness ||
                floor->field != DM2_GDAT_GFXSET_FLOOR ||
                ceiling->field != DM2_GDAT_GFXSET_CEIL ||
                !floor->pixels || !ceiling->pixels ||
                floor->width == 0u || floor->height == 0u ||
                ceiling->width == 0u || ceiling->height == 0u ||
                floor->decoded_hash == 0u || ceiling->decoded_hash == 0u ||
                floor->palette_hash == 0u || ceiling->palette_hash == 0u) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            if (((floor->palette_light_receipt_hash != 0u ||
                  ceiling->palette_light_receipt_hash != 0u) &&
                 !s->gdat_c_light_receipt_ready) ||
                ((floor->format == DM2_IMG_FMT_IMG3 ||
                  floor->format == DM2_IMG_FMT_U4) &&
                 !floor->physical_palette_indices &&
                 s->gdat_c_light_receipt_ready &&
                 (floor->palette_light_receipt_hash !=
                      s->gdat_c_light_receipt_hash ||
                  floor->palette_transform_hash == 0u)) ||
                ((ceiling->format == DM2_IMG_FMT_IMG3 ||
                  ceiling->format == DM2_IMG_FMT_U4) &&
                 !ceiling->physical_palette_indices &&
                 s->gdat_c_light_receipt_ready &&
                 (ceiling->palette_light_receipt_hash !=
                      s->gdat_c_light_receipt_hash ||
                  ceiling->palette_transform_hash == 0u)) ||
                (floor->palette_light_receipt_hash != 0u &&
                 floor->palette_light_receipt_hash !=
                     s->gdat_c_light_receipt_hash) ||
                (ceiling->palette_light_receipt_hash != 0u &&
                 ceiling->palette_light_receipt_hash !=
                     s->gdat_c_light_receipt_hash)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            if ((floor->lit_palette256_hash &&
                 floor->lit_palette256_hash != dm2_v1_weather_pixels_hash(
                     floor->lit_palette256, 256, 1, 256)) ||
                (ceiling->lit_palette256_hash &&
                 ceiling->lit_palette256_hash != dm2_v1_weather_pixels_hash(
                     ceiling->lit_palette256, 256, 1, 256))) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            if (floor->decoded_hash !=
                    dm2_v1_gdat_scene_m11_command_pixel_hash(floor) ||
                ceiling->decoded_hash !=
                    dm2_v1_gdat_scene_m11_command_pixel_hash(ceiling) ||
                floor->palette_hash !=
                    dm2_v1_weather_pixels_hash(floor->palette16, 16, 1, 16) ||
                ceiling->palette_hash !=
                    dm2_v1_weather_pixels_hash(ceiling->palette16, 16, 1, 16) ||
                floor->geometry_hash == 0u || ceiling->geometry_hash == 0u ||
                floor->geometry_hash !=
                    dm2_v1_gdat_scene_m11_command_geometry_hash(floor, floor_rect) ||
                ceiling->geometry_hash !=
                    dm2_v1_gdat_scene_m11_command_geometry_hash(
                        ceiling, ceiling_rect)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            /* SKProject c_gui_vp.cpp DRAW_DUNGEON_GRAPHIC submits rect 700
             * for ceiling then 701 for floor through QUERY_BLIT_RECT. The
             * decoded planes are usable only while the source table and both
             * program rows remain bound to this plan. */
            if (!plan->query_blit_rect.valid ||
                plan->query_blit_rect.floor_rect_number !=
                    DM2_V1_GDAT_SCENE_FLOOR_RECT_NUMBER ||
                plan->query_blit_rect.ceiling_rect_number !=
                    DM2_V1_GDAT_SCENE_CEILING_RECT_NUMBER ||
                plan->query_blit_rect.table_hash == 0u ||
                plan->query_blit_rect.floor_row_hash == 0u ||
                plan->query_blit_rect.ceiling_row_hash == 0u ||
                plan->query_blit_rect_hash == 0u ||
                plan->query_blit_rect_hash !=
                    dm2_v1_gdat_scene_query_blit_rect_hash(
                        &plan->query_blit_rect)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            if (!dm2_v1_gdat_scene_m11_command_plan_draw_order_valid(plan)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            /* c_gui_vp.cpp::DM2_DISPLAY_VIEWPORT: a fully blocked D1
             * cluster overrides D2 and submits GRAPHICSSET 0x70; otherwise a
             * blocked D2 cluster submits 0x71. TRIM_BLIT_RECT consumes the
             * low byte before ceiling and high byte before floor. */
            if ((s->squares[DM2_SQ_D1L].flags & DM2_SQF_HAS_WALL) &&
                (s->squares[DM2_SQ_D1C].flags & DM2_SQF_HAS_WALL) &&
                (s->squares[DM2_SQ_D1R].flags & DM2_SQF_HAS_WALL)) {
                /* QUERY_GDAT_ENTRY_DATA_INDEX yields source zero when the
                 * optional trim word is absent; DISPLAY_VIEWPORT passes that
                 * zero straight to TRIM_BLIT_RECT. */
                ceiling_trim = (uint8_t)plan->trim_wall_d1;
                floor_trim = (uint8_t)(plan->trim_wall_d1 >> 8);
            } else if ((s->squares[DM2_SQ_D2L].flags & DM2_SQF_HAS_WALL) &&
                       (s->squares[DM2_SQ_D2C].flags & DM2_SQF_HAS_WALL) &&
                       (s->squares[DM2_SQ_D2R].flags & DM2_SQF_HAS_WALL)) {
                ceiling_trim = (uint8_t)plan->trim_wall_d2;
                floor_trim = (uint8_t)(plan->trim_wall_d2 >> 8);
            }
            if (floor_rect->rect_number != DM2_V1_GDAT_SCENE_FLOOR_RECT_NUMBER ||
                ceiling_rect->rect_number != DM2_V1_GDAT_SCENE_CEILING_RECT_NUMBER ||
                floor_rect->width != floor->width || floor_rect->height != floor->height ||
                ceiling_rect->width != ceiling->width ||
                ceiling_rect->height != ceiling->height ||
                floor_rect->x < 0 || floor_rect->y < 0 ||
                ceiling_rect->x < 0 || ceiling_rect->y < 0 ||
                (unsigned)floor_rect->x + floor_rect->width >
                    (unsigned)dm2_v1_viewport_draw_width(s) ||
                (unsigned)floor_rect->y + floor_rect->height >
                    (unsigned)dm2_v1_viewport_draw_height(s) ||
                (unsigned)ceiling_rect->x + ceiling_rect->width >
                    (unsigned)dm2_v1_viewport_draw_width(s) ||
                (unsigned)ceiling_rect->y + ceiling_rect->height >
                    (unsigned)dm2_v1_viewport_draw_height(s)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            floor_material.pixels = floor->pixels;
            floor_material.width = floor->width;
            floor_material.height = floor->height;
            floor_material.stride = floor->width;
            memcpy(floor_material.palette16, floor->palette16,
                   sizeof(floor_material.palette16));
            floor_material.palette_hash = floor->palette_hash;
            floor_material.ready = 1;
            ceiling_material.pixels = ceiling->pixels;
            ceiling_material.width = ceiling->width;
            ceiling_material.height = ceiling->height;
            ceiling_material.stride = ceiling->width;
            memcpy(ceiling_material.palette16, ceiling->palette16,
                   sizeof(ceiling_material.palette16));
            ceiling_material.palette_hash = ceiling->palette_hash;
            ceiling_material.ready = 1;
            ceiling_pixels = ceiling_material.pixels;
            ceiling_w = ceiling_material.width;
            ceiling_h_src = ceiling_material.height;
            ceiling_stride = ceiling_material.stride;
            memcpy(s->active_asset_palette16, ceiling_material.palette16,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = ceiling_material.palette_hash;
            s->active_asset_palette_ready = 1;
            ceiling_asset = 1;
        } else {
            /* Legacy callback route for focused renderer tests. The live M11
             * runtime supplies the validated UPDATE_GFXSET plan above. */
        if (!dm2_v1_viewport_scene_material_graphic_address(
                ceiling_gdat_index, &graphicsset_index, &material_field) ||
            graphicsset_index != s->gdat_scene_material_index ||
            material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_CEILING ||
            dm2_v1_fetch_viewport_local_material(
                s, ceiling_gdat_index, &ceiling_material.pixels,
                &ceiling_material.width, &ceiling_material.height,
                &ceiling_material.stride) != 0 ||
            !ceiling_material.pixels || ceiling_material.width <= 0 ||
            ceiling_material.height <= 0 || !s->active_asset_palette_ready ||
            s->active_asset_palette_hash == 0u) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
            return;
        }
        memcpy(ceiling_material.palette16, s->active_asset_palette16,
               sizeof(ceiling_material.palette16));
        ceiling_material.palette_hash = s->active_asset_palette_hash;
        ceiling_material.ready = 1;

        if (!dm2_v1_viewport_scene_material_graphic_address(
                floor_gdat_index, &graphicsset_index, &material_field) ||
            graphicsset_index != s->gdat_scene_material_index ||
            material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_FLOOR ||
            dm2_v1_fetch_viewport_local_material(
                s, floor_gdat_index, &floor_material.pixels,
                &floor_material.width, &floor_material.height,
                &floor_material.stride) != 0 ||
            !floor_material.pixels || floor_material.width <= 0 ||
            floor_material.height <= 0 || !s->active_asset_palette_ready ||
            s->active_asset_palette_hash == 0u) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
            return;
        }
        memcpy(floor_material.palette16, s->active_asset_palette16,
               sizeof(floor_material.palette16));
        floor_material.palette_hash = s->active_asset_palette_hash;
        floor_material.ready = 1;
        ceiling_pixels = ceiling_material.pixels;
        ceiling_w = ceiling_material.width;
        ceiling_h_src = ceiling_material.height;
        ceiling_stride = ceiling_material.stride;
        memcpy(s->active_asset_palette16, ceiling_material.palette16,
               sizeof(s->active_asset_palette16));
        s->active_asset_palette_hash = ceiling_material.palette_hash;
        s->active_asset_palette_ready = ceiling_material.ready;
        ceiling_asset = 1;
        }
    } else {
        ceiling_asset = dm2_v1_fetch_viewport_asset(
                            s, ceiling_gdat_index, &ceiling_pixels,
                            &ceiling_w, &ceiling_h_src, &ceiling_stride) == 0 &&
            ceiling_pixels && ceiling_w > 0 && ceiling_h_src > 0;
    }

    /* DM2 uses the same floor (G2108=-1) and ceiling (G2109=-2) indices as
     * DM1. Source: ReDMCSB DUNVIEW.C:126-127. */

    int ceiling_x = 0;
    int ceiling_y = movement_ceiling_y;
    int ceiling_h = DM2_CEILING_H;
    int ceiling_w_dst = dm2_v1_viewport_draw_width(s);
    if (s->source_materials_required && s->gdat_scene_material_plan) {
        const DM2_V1_GdatSceneBlitRect *rect =
            &s->gdat_scene_material_plan->rects[1];
        ceiling_x = rect->x;
        ceiling_y = rect->y + movement_ceiling_y;
        ceiling_w_dst = rect->width;
        ceiling_h = rect->height;
    }
    if (!native_planes && ceiling_trim >= ceiling_h) {
        dm2_v1_block_source_material(s,
            DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
        return;
    }
    if (!native_planes) ceiling_h -= ceiling_trim;
    if (ceiling_asset) {
        /* DM2_DRAW_DUNGEON_GRAPHIC builds one c_image and sends it through
         * DM2_DRAW_PICST for RECT_700.  The source pixels are not a host
         * texture tile: repeating a short decoded IMG3 vertically was the
         * cause of the striped native dungeon frames.  Keep the authenticated
         * QUERY_BLIT_RECT destination and scale that one source image once. */
        if (s->source_materials_required && s->gdat_scene_material_plan) {
            dm2_v1_blit_scene_plane_clipped(s, vp, stride,
                ceiling_x, ceiling_y, ceiling_w_dst, ceiling_h, ceiling_pixels,
                ceiling_stride > 0 ? ceiling_stride : ceiling_w,
                0, DM2_GFX_BACKBUFFER_H - ceiling_trim, ceiling_mirror,
                s->gdat_scene_material_plan->commands[1].lit_palette256_hash
                    ? s->gdat_scene_material_plan->commands[1].lit_palette256 : NULL);
        } else {
            /* Focused legacy tests intentionally provide a repeatable
             * texture callback rather than a source RECT_700 transaction. */
            dm2_v1_blit_tiled_material_bitmap(s,
                                     vp, stride, ceiling_x, ceiling_y,
                                     ceiling_w_dst, ceiling_h, ceiling_pixels,
                                     ceiling_w, ceiling_h_src,
                                     ceiling_stride > 0 ? ceiling_stride : ceiling_w,
                                     -1, ceiling_mirror,
                                     &s->gdat_material_palette_floor_ceiling_consumed_count);
        }
        ++s->asset_floor_ceiling_drawn_count;
        ++s->gdat_scene_material_consumed_count;
        if (s->source_materials_required) {
            ++s->gdat_scene_draw_order_consumed_count;
        }
        if (s->source_materials_required) {
            s->last_floor_ceiling_material_consumed_mask |=
                DM2_SCENE_PLANE_CEILING;
        }
    } else {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
    }

    int floor_x = 0;
    int floor_y = DM2_FLOOR_Y + movement_floor_y;
    int floor_h = DM2_FLOOR_H;
    int floor_w_dst = dm2_v1_viewport_draw_width(s);
    if (s->source_materials_required && s->gdat_scene_material_plan) {
        const DM2_V1_GdatSceneBlitRect *rect =
            &s->gdat_scene_material_plan->rects[0];
        floor_x = rect->x;
        floor_y = rect->y + movement_floor_y;
        floor_w_dst = rect->width;
        floor_h = rect->height;
    }
    if (!native_planes && floor_trim >= floor_h) {
        dm2_v1_block_source_material(s,
            DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
        return;
    }
    if (!native_planes) {
        floor_y += floor_trim;
        floor_h -= floor_trim;
    }
    /* QUERY_GDAT_IMAGE_LOCALPAL belongs to the decoded IMG3 being drawn.
     * Fetch the floor only after the ceiling blit: the viewport intentionally
     * keeps one active palette binding, so prefetching both would present the
     * ceiling through the floor's palette.  skproject DRAW_DUNGEON executes
     * the image/local-palette query immediately before each material blit. */
    if (s->source_materials_required) {
        floor_pixels = floor_material.pixels;
        floor_w = floor_material.width;
        floor_h_src = floor_material.height;
        floor_stride = floor_material.stride;
        memcpy(s->active_asset_palette16, floor_material.palette16,
               sizeof(s->active_asset_palette16));
        s->active_asset_palette_hash = floor_material.palette_hash;
        s->active_asset_palette_ready = floor_material.ready;
        floor_asset = 1;
    } else {
        floor_asset = dm2_v1_fetch_viewport_asset(
                          s, floor_gdat_index, &floor_pixels, &floor_w,
                          &floor_h_src, &floor_stride) == 0 &&
            floor_pixels && floor_w > 0 && floor_h_src > 0;
    }
    if (floor_asset) {
        /* RECT_701 is the matching one-shot floor DRAW_PICST operation.
         * Preserve its source-backed destination instead of tiling raw rows. */
        if (s->source_materials_required && s->gdat_scene_material_plan) {
            dm2_v1_blit_scene_plane_clipped(s, vp, stride,
                floor_x, floor_y, floor_w_dst, floor_h, floor_pixels,
                floor_stride > 0 ? floor_stride : floor_w,
                floor_trim, DM2_GFX_BACKBUFFER_H, floor_mirror,
                s->gdat_scene_material_plan->commands[0].lit_palette256_hash
                    ? s->gdat_scene_material_plan->commands[0].lit_palette256 : NULL);
        } else {
            dm2_v1_blit_tiled_material_bitmap(s,
                                     vp, stride, floor_x, floor_y,
                                     floor_w_dst, floor_h, floor_pixels,
                                     floor_w, floor_h_src,
                                     floor_stride > 0 ? floor_stride : floor_w,
                                     -1, floor_mirror,
                                     &s->gdat_material_palette_floor_ceiling_consumed_count);
        }
        ++s->asset_floor_ceiling_drawn_count;
        ++s->gdat_scene_material_consumed_count;
        if (s->source_materials_required) {
            ++s->gdat_scene_draw_order_consumed_count;
        }
        if (s->source_materials_required) {
            s->last_floor_ceiling_material_consumed_mask |=
                DM2_SCENE_PLANE_FLOOR;
        }
    } else {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
    }

    if (s->source_materials_required &&
        s->last_floor_ceiling_material_required_mask !=
            s->last_floor_ceiling_material_consumed_mask) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
    }

    /* DM2 distinctive: vertical wall frame area between ceiling and floor.
     * Source: DUNVIEW.C:2962-2967 (black area fill with 37 lines).
     * DM2 rooms: walls are drawn in the middle zone (lines ~25-135). */
}

/* ── Walls ───────────────────────────────────────────────────────── */

static void dm2_v1_block_source_material(DM2_V1_ViewportState *s,
                                         uint32_t material_mask)
{
    if (!s || !s->source_materials_required) {
        return;
    }
    ++s->blocked_material_draw_count;
    s->blocked_material_mask |= material_mask;
}

static int dm2_v1_wall_button_receipt_matches(
    const DM2_V1_ViewportState *s,
    const DM2_V1_DoorRender *door,
    int image_width,
    int image_height)
{
    int i;

    if (!s || !door || door->button_source_kind != 2 ||
        door->wall_button_field != 1 || image_width <= 0 ||
        image_height <= 0) {
        return 0;
    }
    if (s->g1_text_wall_gfx_materials &&
        s->g1_text_wall_gfx_materials->map == s->dungeon_level) {
        const DM2_V1_G1TextWallGfxRuntimeReceipt *receipt =
            s->g1_text_wall_gfx_materials;
        for (i = 0; i < receipt->material_count; ++i) {
            const DM2_V1_G1TextWallGfxMaterial *material =
                &receipt->materials[i];
            if (material->x == door->wall_button_x &&
                material->y == door->wall_button_y &&
                material->object_id == door->wall_button_object_id &&
                material->wall_gfx_index == (uint8_t)door->wall_button_index &&
                (!s->source_materials_required ||
                 (material->front_image_ready &&
                 material->front_image_width == (uint16_t)image_width &&
                 material->front_image_height == (uint16_t)image_height &&
                 material->local_palette_hash != 0u &&
                 material->raw_material_bytes &&
                 material->raw_material_byte_count != 0u &&
                 material->raw_material_hash != 0u &&
                 material->raw_material_receipt_hash != 0u &&
                 material->local_palette_hash ==
                      s->active_asset_palette_hash))) {
                return 1;
            }
        }
    }
    if (s->g1_actuator_wall_gfx_materials &&
        s->g1_actuator_wall_gfx_materials->map == s->dungeon_level) {
        const DM2_V1_G1ActuatorWallGfxRuntimeReceipt *receipt =
            s->g1_actuator_wall_gfx_materials;
        for (i = 0; i < receipt->material_count; ++i) {
            const DM2_V1_G1ActuatorWallGfxMaterial *material =
                &receipt->materials[i];
            if (material->x == door->wall_button_x &&
                material->y == door->wall_button_y &&
                material->object_id == door->wall_button_object_id &&
                material->wall_gfx_index == (uint8_t)door->wall_button_index &&
                (!s->source_materials_required ||
                 (material->front_image_ready &&
                 material->front_image_width == (uint16_t)image_width &&
                 material->front_image_height == (uint16_t)image_height &&
                 material->local_palette_hash != 0u &&
                 material->raw_material_bytes &&
                 material->raw_material_byte_count != 0u &&
                 material->raw_material_hash != 0u &&
                 material->raw_material_receipt_hash != 0u &&
                 material->local_palette_hash ==
                      s->active_asset_palette_hash))) {
                return 1;
            }
        }
    }
    return 0;
}

typedef struct {
        const uint8_t *pixels;
        int width;
        int height;
        int stride;
        uint8_t palette16[16];
        uint32_t palette_hash;
        DM2_V1_ViewportRect destination_rect;
        DM2_V1_ViewportRect source_rect;
        int mirror_flip;
        int ready;
} DM2_V1_WallMaterial;

typedef struct {
    DM2_V1_WallPanelRenderPlan plan;
    DM2_V1_WallMaterial materials[DM2_V1_WALL_PANEL_RENDER_MAX];
    int valid[DM2_V1_WALL_PANEL_RENDER_MAX];
    /* Pass + 1 of the wall ornament seen in each pixel, or NULL. */
    uint8_t *ornament_passes;
} DM2_V1_WallReplayPlan;

static void dm2_v1_render_walls_with_replay(DM2_V1_ViewportState *s,
                                             DM2_V1_WallReplayPlan *replay)
{
    if (!s || !s->framebuffer) return;
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;
    int wall_asset_count = 0;
    DM2_V1_WallPanelRenderPlan plan;
    DM2_V1_WallMaterial materials[DM2_V1_WALL_PANEL_RENDER_MAX];

    memset(materials, 0, sizeof(materials));
    if (replay) memset(replay, 0, sizeof(*replay));
    s->last_dungeon_wall_material_required_mask = 0u;
    s->last_dungeon_wall_material_consumed_mask = 0u;
    s->last_dungeon_wall_source_cell_required_mask = 0u;
    s->last_dungeon_wall_source_cell_consumed_mask = 0u;

    /* DM2 wall rendering: draw back-to-front (D3→D2→D1→D0).
     * For each depth level, draw side walls first (L,R), then center (C).
     * Source: DUNVIEW.C:8466-8542 (draw order), DUNGEON.C:1371-1421.
     *
     * Wall set selection: for odd parity (wall_parity=1), use flipped set.
     * DM2 uses G3060 variant wall set (different from DM1's G2107).
     * Source: DUNVIEW.C:170-175, G3060_i_WallSet_Wall_D3C etc.
     *
     * Each visible wall cell is a source GDAT material; missing material must
     * stay absent rather than become a deterministic placeholder.
     */
    if (!s->source_materials_required && !s->asset_fetch) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
        return;
    }

    /* skproject DRAW_WALL queries GRAPHICSSET with the live MapGraphicsStyle.
     * The default set is only a data-free renderer convenience; it must not
     * substitute for a missing source-owned scene-control receipt.  Source
     * material may arrive either as a pre-built GDAT wall plan or, for bounded
     * unit tests and direct M11 consumers, through the registered asset/palette
     * providers. */
    if (s->source_materials_required &&
        (!s->gdat_scene_control_ready ||
         (!s->gdat_wall_material_plan && !s->asset_fetch) ||
         (s->gdat_static_scene_wall_material_owned &&
          !s->gdat_wall_material_plan) ||
         (s->gdat_wall_material_plan &&
          s->gdat_wall_material_plan_scene_control_hash !=
              s->gdat_scene_control_hash))) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
        return;
    }

    if (!dm2_v1_viewport_build_wall_panel_render_plan(s, &plan)) {
        if (s->source_materials_required) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
        }
        return;
    }
    /* In M11 source mode a scene-control receipt without a pre-built wall plan
     * is incomplete unless the caller has explicitly flagged visible wall
     * squares (the bounded G1 asset-fallback path).  An empty plan here means
     * no wall material was required, so the frame must fail closed rather than
     * pretend a missing canonical plan is acceptable. */
    if (s->source_materials_required &&
        s->gdat_scene_control_ready &&
        !s->gdat_wall_material_plan && plan.panel_count == 0 &&
        s->skproject_wall_cell_mask != 0u) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
        return;
    }
    if (s->source_materials_required &&
        (plan.party_direction != (s->party_dir & 3) ||
         (s->gdat_wall_material_plan &&
          s->gdat_wall_material_plan->graphics_flip_parity !=
              dm2_v1_viewport_graphics_flip_parity(s)))) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
        return;
    }

    /* skproject/SKULLWIN/c_gui_vp.cpp DM2_DRAW_WALL resolves
     * GRAPHICSSET[viewportCell + 0x22] for every visible panel before its
     * blits.  Cache the complete source set before drawing the first pixel:
     * a missing later cell must block the frame, never leave an invented or
     * partially materialized dungeon wall behind. */
    if (s->source_materials_required) {
        for (int i = 0; i < plan.panel_count; ++i) {
            const DM2_V1_WallPanelRender *panel = &plan.panels[i];
            DM2_V1_WallMaterial *material = &materials[i];
            const DM2_V1_GdatWallM11Command *command = NULL;

            s->last_dungeon_wall_source_cell_required_mask |=
                UINT32_C(1) << (unsigned)panel->skproject_cell;
            if (panel->view_square >= 0 && panel->view_square < DM2_SQ_COUNT)
                s->last_dungeon_wall_material_required_mask |=
                    (uint16_t)(1u << (unsigned)panel->view_square);
            if (s->gdat_wall_material_plan) {
                const DM2_V1_GdatWallM11CommandPlan *wall_plan =
                    s->gdat_wall_material_plan;
                if (!wall_plan->valid || !wall_plan->command_hash ||
                    wall_plan->graphicsset != (uint8_t)s->gdat_scene_material_index ||
                    wall_plan->graphics_flip_parity !=
                        dm2_v1_viewport_graphics_flip_parity(s)) {
                    dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
                    return;
                }
                {
                    int cell = panel->skproject_cell;
                    int parity = wall_plan->graphics_flip_parity;
                    int normal_field = 0x22 + (cell < 16 ? cell : 0x10);
                    static const uint8_t mirror_cells[16] = {
                        0x00u, 0x02u, 0x01u, 0x03u, 0x05u, 0x04u, 0x06u, 0x08u,
                        0x07u, 0x0au, 0x09u, 0x0bu, 0x0du, 0x0cu, 0x0fu, 0x0eu
                    };
                    int preferred_field = parity && cell < 16
                        ? 0xb0 + mirror_cells[cell] : normal_field;
                    /* SKULLWIN/c_gui_vp.cpp:672-684. */
                    const int fallback_field = parity && cell < 16
                        ? 0x22 + mirror_cells[cell] : normal_field;
                    for (int j = 0; j < wall_plan->command_count; ++j) {
                        const DM2_V1_GdatWallM11Command *candidate =
                            &wall_plan->commands[j];
                        if (candidate->skproject_cell == cell &&
                            candidate->field == preferred_field) {
                            command = candidate;
                            break;
                        }
                    }
                    if (!command && preferred_field != fallback_field) {
                        for (int j = 0; j < wall_plan->command_count; ++j) {
                            const DM2_V1_GdatWallM11Command *candidate =
                                &wall_plan->commands[j];
                            if (candidate->skproject_cell == cell &&
                                candidate->field == fallback_field) {
                                command = candidate;
                                break;
                            }
                        }
                    }
                }
                if (!command ||
                    !command->pixels || !command->width || !command->height ||
                    !command->decoded_hash || !command->palette_hash ||
                    !command->material_source_bytes ||
                    command->material_source_byte_count == 0u ||
                    !command->material_receipt_hash ||
                    !command->rect_table_hash || !command->rect_row_hash ||
                    !command->metadata_hash || !command->geometry_hash ||
                    command->movement_active !=
                        (uint8_t)(s->gdat_scene_movement_active ? 1u : 0u) ||
                    dm2_v1_wall_command_geometry_hash(command) !=
                        command->geometry_hash) {
                    dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
                    return;
                }
                material->pixels = command->pixels;
                material->width = command->width;
                material->height = command->height;
                material->stride = command->width;
                memcpy(material->palette16, command->palette16, sizeof(material->palette16));
                material->palette_hash = command->palette_hash;
                material->destination_rect = (DM2_V1_ViewportRect){
                    command->destination_x, command->destination_y,
                    command->destination_width, command->destination_height
                };
                material->source_rect = (DM2_V1_ViewportRect){
                    command->source_x, command->source_y,
                    command->source_width, command->source_height
                };
                material->mirror_flip = command->mirror_flip;
                material->ready = 1;
                continue;
            }
            /* Bounded source path for direct M11 consumers and unit tests:
             * when no pre-built GDAT wall plan is present, fetch each panel's
             * material through the registered asset/palette providers.  The
             * panel geometry still comes from the source-ordered wall frame
             * table (DUNVIEW.C:8466-8542). */
            {
                const uint8_t *pixels = NULL;
                int w = 0, h = 0, stride = 0;
                if (dm2_v1_fetch_viewport_local_material(
                        s, panel->gdat_index,
                        &pixels, &w, &h, &stride) != 0 ||
                    !pixels || w <= 0 || h <= 0 ||
                    !s->active_asset_palette_ready) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
                    return;
                }
                material->pixels = pixels;
                material->width = w;
                material->height = h;
                material->stride = stride;
                memcpy(material->palette16, s->active_asset_palette16,
                       sizeof(material->palette16));
                material->palette_hash = s->active_asset_palette_hash;
                material->destination_rect = panel->dst_rect;
                /* The registered asset provider owns the decoded pixel buffer;
                 * consume its full extent as the source rectangle.  This keeps
                 * bounded unit-test stand-ins (e.g. 2x2) source-backed without
                 * guessing real GDAT dimensions. */
                material->source_rect = (DM2_V1_ViewportRect){0, 0, w, h};
                material->mirror_flip = 0;
                material->ready = 1;
                continue;
            }
        }
    }

    for (int i = 0; i < plan.panel_count; ++i) {
        const DM2_V1_WallPanelRender *panel = &plan.panels[i];
        dm2_modern_tap_cell(DM2_MODERN_WALL, panel->skproject_cell);
        const uint8_t *wall_pixels = NULL;
        int wall_w = 0;
        int wall_h = 0;
        int wall_stride = 0;
        const DM2_V1_ViewportRect *destination_rect = &panel->dst_rect;
        DM2_V1_ViewportRect source_rect = panel->src_rect;
        int mirror_flip = 0;

        if (s->source_materials_required) {
            const DM2_V1_WallMaterial *material = &materials[i];
            wall_pixels = material->pixels;
            wall_w = material->width;
            wall_h = material->height;
            wall_stride = material->stride;
            destination_rect = &material->destination_rect;
            source_rect = material->source_rect;
            mirror_flip = material->mirror_flip;
            memcpy(s->active_asset_palette16, material->palette16,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = material->palette_hash;
            s->active_asset_palette_ready = material->ready;
        }
        if ((!s->source_materials_required &&
             dm2_v1_fetch_viewport_local_material(s,
                                                   panel->gdat_index,
                                                   &wall_pixels,
                                                   &wall_w,
                                                   &wall_h,
                                                   &wall_stride) != 0) ||
            !wall_pixels || wall_w <= 0 || wall_h <= 0) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
            continue;
        }

        if (source_rect.x < 0 || source_rect.y < 0 || source_rect.w <= 0 ||
            source_rect.h <= 0 || source_rect.x + source_rect.w > wall_w ||
            source_rect.y + source_rect.h > wall_h) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
            continue;
        }
        {
        uint8_t lit[256];
        dm2_v1_blit_scaled_material_bitmap_region_mapped(
            s, vp, stride, destination_rect->x, destination_rect->y,
            destination_rect->w, destination_rect->h, wall_pixels,
            source_rect.x, source_rect.y, source_rect.w, source_rect.h,
            wall_stride > 0 ? wall_stride : wall_w,
            s->gdat_scene_control_ready ? (int)s->gdat_scene_colorkey
                                        : DM2_COLOR_TRANSPARENT,
            mirror_flip, &s->gdat_material_palette_wall_consumed_count,
                        dm2_v1_lit_active_palette(s, dm2_v1_wall_light_distance(
                            s, panel->skproject_cell),
                            s->gdat_scene_control_ready ? (int)s->gdat_scene_colorkey
                                        : DM2_COLOR_TRANSPARENT, lit));
        }
        /* The runtime command plan retains these decoded pixels through the
         * frame. An asset-fetch-only test provider may recycle its buffer. */
        if (replay && s->source_materials_required &&
            s->gdat_wall_material_plan) {
            replay->plan.panels[i] = *panel;
            replay->materials[i] = materials[i];
            replay->valid[i] = 1;
        }
        if (s->gdat_scene_control_ready) {
            ++s->gdat_scene_control_consumed_count;
        }
        if (s->source_materials_required) {
            s->last_dungeon_wall_source_cell_consumed_mask |=
                UINT32_C(1) << (unsigned)panel->skproject_cell;
            if (panel->view_square >= 0 && panel->view_square < DM2_SQ_COUNT)
                s->last_dungeon_wall_material_consumed_mask |=
                    (uint16_t)(1u << (unsigned)panel->view_square);
            if (s->gdat_wall_material_plan) {
                ++s->gdat_wall_material_plan_consumed_count;
            }
        }
        ++wall_asset_count;
    }

    if (s->source_materials_required &&
        (s->last_dungeon_wall_source_cell_required_mask !=
             s->last_dungeon_wall_source_cell_consumed_mask ||
         s->last_dungeon_wall_source_cell_required_mask !=
             plan.selected_cell_mask)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);
        return;
    }

    if (wall_asset_count > 0) {
        s->asset_wall_drawn_count += wall_asset_count;
    }
    if (replay) replay->plan.panel_count = plan.panel_count;
}

void dm2_v1_render_walls(DM2_V1_ViewportState *s)
{
    dm2_v1_render_walls_with_replay(s, NULL);
}

static void dm2_v1_replay_nearer_walls_with_doors(
    DM2_V1_ViewportState *s, const DM2_V1_WallReplayPlan *replay,
    const uint8_t *pre_objects, int object_pass, int include_same_pass,
    const DM2_V1_StairDoorReplay *doors)
{
    if (!s || !replay || !pre_objects || !s->framebuffer || object_pass < 0)
        return;
    for (int i = 0; i < replay->plan.panel_count; ++i) {
        const DM2_V1_WallPanelRender *panel = &replay->plan.panels[i];
        const DM2_V1_WallMaterial *material = &replay->materials[i];
        const DM2_V1_ViewportRect *dst = &material->destination_rect;
        const DM2_V1_ViewportRect *src = &material->source_rect;
        if (!replay->valid[i] || panel->render_step < object_pass ||
            (!include_same_pass && panel->render_step == object_pass))
            continue;
        if (dst->w <= 0 || dst->h <= 0 || src->w <= 0 || src->h <= 0 ||
            material->stride <= 0) continue;
        for (int y = 0; y < dst->h; ++y) {
            int fy = dst->y + y;
            int sy = src->y + ((material->mirror_flip & 2)
                ? dm2_v1_stretch_source(dst->h - 1 - y, src->h, dst->h)
                : dm2_v1_stretch_source(y, src->h, dst->h));
            if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s) ||
                sy < 0 || sy >= material->height) continue;
            for (int x = 0; x < dst->w; ++x) {
                int fx = dst->x + x;
                int rx = dm2_v1_stretch_source(x, src->w, dst->w);
                int sx = src->x + ((material->mirror_flip & 1)
                    ? dm2_v1_stretch_source(dst->w - 1 - x, src->w, dst->w) : rx);
                if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s) ||
                    sx < 0 || sx >= material->width ||
                    sx >= material->stride) continue;
                /* A nearer door already restored over the object must
                 * survive a wall that is behind that door. */
                if (doors && doors->passes && doors->stride == s->fb_stride &&
                    fy < doors->height &&
                    doors->passes[fy * doors->stride + fx] >
                        (uint8_t)(panel->render_step + 1) &&
                    doors->passes[fy * doors->stride + fx] >
                        (uint8_t)(object_pass + 1))
                    continue;
                if (material->pixels[sy * material->stride + sx] !=
                    (uint8_t)s->gdat_scene_colorkey)
                    s->framebuffer[fy * s->fb_stride + fx] =
                        pre_objects[fy * s->fb_stride + fx];
            }
        }
    }
    /* A door button or other ornament on a side wall reaches out past the
     * edge of its wall and hides what stands behind it too. */
    if (!replay->ornament_passes) return;
    for (int y = 0; y < dm2_v1_viewport_draw_height(s); ++y)
        for (int x = 0; x < dm2_v1_viewport_draw_width(s); ++x) {
            const size_t pos = (size_t)y * (size_t)s->fb_stride + (size_t)x;
            const int mark = replay->ornament_passes[pos];
            if (mark <= object_pass ||
                (!include_same_pass && mark == object_pass + 1)) continue;
            if (doors && doors->passes && doors->stride == s->fb_stride &&
                y < doors->height && doors->passes[pos] > mark &&
                doors->passes[pos] > (uint8_t)(object_pass + 1)) continue;
            s->framebuffer[pos] = pre_objects[pos];
        }
}

/* DRAW_DUNGEON_TILES paints from far to near, so a wall hides every door
 * behind it.  The doors go on after all walls here; give their pixels back to
 * the nearer walls and forget them, so that no later replay restores them. */
static void dm2_v1_hide_doors_behind_walls(
    DM2_V1_ViewportState *s, const DM2_V1_WallReplayPlan *replay,
    const uint8_t *pre_doors, DM2_V1_StairDoorReplay *doors)
{
    if (!s || !s->framebuffer || !replay || !pre_doors || !doors ||
        !doors->passes || doors->stride != s->fb_stride) return;
    for (int i = 0; i < replay->plan.panel_count; ++i) {
        const DM2_V1_WallMaterial *material = &replay->materials[i];
        const DM2_V1_ViewportRect *dst = &material->destination_rect;
        const DM2_V1_ViewportRect *src = &material->source_rect;
        const int step = replay->plan.panels[i].render_step;
        if (!replay->valid[i] || dst->w <= 0 || dst->h <= 0 || src->w <= 0 ||
            src->h <= 0 || material->stride <= 0) continue;
        for (int y = 0; y < dst->h; ++y) {
            const int fy = dst->y + y;
            const int ry = dm2_v1_stretch_source(y, src->h, dst->h);
            const int sy = src->y +
                ((material->mirror_flip & 2) ? dm2_v1_stretch_source(dst->h - 1 - y, src->h, dst->h) : ry);
            if (fy < 0 || fy >= doors->height || sy < 0 ||
                sy >= material->height) continue;
            for (int x = 0; x < dst->w; ++x) {
                const int fx = dst->x + x;
                const int rx = dm2_v1_stretch_source(x, src->w, dst->w);
                const int sx = src->x +
                    ((material->mirror_flip & 1) ? dm2_v1_stretch_source(dst->w - 1 - x, src->w, dst->w) : rx);
                size_t pos;
                if (fx < 0 || fx >= dm2_v1_viewport_draw_width(s) || sx < 0 ||
                    sx >= material->width || sx >= material->stride) continue;
                pos = (size_t)fy * (size_t)doors->stride + (size_t)fx;
                if (doors->passes[pos] == 0u ||
                    doors->passes[pos] > (uint8_t)step ||
                    material->pixels[sy * material->stride + sx] ==
                        (uint8_t)s->gdat_scene_colorkey) continue;
                s->framebuffer[pos] = pre_doors[pos];
                doors->passes[pos] = 0u;
            }
        }
    }
    if (!replay->ornament_passes) return;
    for (int y = 0; y < doors->height; ++y)
        for (int x = 0; x < dm2_v1_viewport_draw_width(s); ++x) {
            const size_t pos = (size_t)y * (size_t)doors->stride + (size_t)x;
            if (doors->passes[pos] == 0u ||
                doors->passes[pos] >= replay->ornament_passes[pos]) continue;
            s->framebuffer[pos] = pre_doors[pos];
            doors->passes[pos] = 0u;
        }
}

static void dm2_v1_replay_nearer_walls(DM2_V1_ViewportState *s,
                                       const DM2_V1_WallReplayPlan *replay,
                                       const uint8_t *pre_objects,
                                       int object_pass, int include_same_pass)
{
    dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
                                          object_pass, include_same_pass, NULL);
}

/* SKWINDOS/dm2bya.cpp:3494-3520 SKW_32cb_0804 for a DOS wall picture: the
 * GRAPHICSSET light table of this distance, or distance darkness, then the
 * darkness of the scene. */
/* GRAPHICSSET light table of a picture; distances behind zero are the wall
 * pictures of a half step, which all use field 1. */
static int dm2_v1_light_field(const DM2_V1_ViewportState *s, int distance)
{
    if (distance < 0) return 1;
    return s->half_step_light ? distance + 9 : distance;
}

static int dm2_v1_distance_light(const DM2_V1_ViewportState *s, int distance)
{
    /* SKULLWIN/c_querydb.cpp:2447-2467 table1d6c10, table1d6c0b and
     * table1d6c06, the last one never brighter than a lit scene. */
    static const int8_t still[5] = { 0, 0, 12, 28, 46 };
    static const int8_t half_step[5] = { 0, 0, 5, 19, 36 };
    static const int8_t half_step_wall[4] = { 0, -7, -9, -10 };
    if (distance < 0) {
        const int scene = (int)s->gdat_c_light_level * 10;
        const int light = half_step_wall[-distance - 1];
        return light < -scene ? -scene : light;
    }
    return (s->half_step_light ? half_step : still)[distance];
}

/* The wall picture of a view cell: DRAW_WALL_TILE (SKULLWIN/c_gui_vp.cpp:
 * 700-709) passes distance 0, or -table1d6b15[cell] while a step waits. */
static int dm2_v1_wall_light_distance(const DM2_V1_ViewportState *s, int cell)
{
    if (!s->half_step_light || cell < 3) return 0;
    return cell < 6 ? -1 : cell < 11 ? -2 : cell < 16 ? -3 : -4;
}

static int dm2_v1_apply_wall_picture_light(
    DM2_V1_ViewportState *s, uint8_t *palette, unsigned count,
    int distance, int colorkey)
{
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)s->asset_profile;
    DM2_V1_GdatEntryQueryReceipt custom;
    DM2_V1_InterfaceActionTable table;
    const unsigned scene = (unsigned)s->gdat_c_light_level * 10u;
    unsigned darkness;
    const int own = distance == (int)DM2_V1_LIGHT_OF_THE_PARTY - 1;
    if (!s->gdat_c_light_receipt_ready || !profile ||
        (!own && (distance > 4 || distance < -4)) ||
        (!dm2_v1_boot_lights_like_pc(profile))) return 1;
    if (scene > 64u || !dm2_v1_boot_interface_action_table(profile, &table))
        return 0;
    if (own) {
        darkness = scene;
    } else if (dm2_v1_query_gdat_entry_if_loadable(
            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
            s->gdat_scene_material_index, DM2_GDAT_ENTRY_TYPE_RAW7,
            dm2_v1_light_field(s, distance), &custom)) {
        size_t size = 0u;
        const uint8_t *map = dm2_v1_asset_load_typed_sized(
            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
            s->gdat_scene_material_index, DM2_GDAT_ENTRY_TYPE_RAW7,
            dm2_v1_light_field(s, distance), &size);
        if (!map || size != 256u) return 0;
        for (unsigned i = 0; i < count; ++i) palette[i] = map[palette[i]];
        darkness = scene;
        /* c_querydb.cpp:2477 DM2_query_0b36_037e keeps the 256 colours of a
         * distance without noting the transparent colour they were made for.
         * In practice that is one that leaves the other keys lit. */
        if (count == 256u) colorkey = -1;
    } else {
        darkness = 64u -
            ((unsigned)((64 - dm2_v1_distance_light(s, distance)) *
                        (64 - (int)scene)) >> 6);
    }
    return dm2_v1_interface_action_table_remap_palette(
        &table, palette, count, (uint8_t)darkness, (int16_t)colorkey, -1);
}

/* DRAW_ITEM and its kin pass table1d6b15[cell], the number of squares ahead,
 * as the light distance: the party's own row is distance 0. */
static int dm2_v1_object_light_distance(const DM2_V1_ViewportState *s,
                                        int map_x, int map_y, int depth)
{
    int cell, pass;
    if (dm2_v1_viewport_static_object_cell_for_map(
            map_x, map_y, s->party_dir, s->party_x, s->party_y,
            &cell, &pass) && cell < 3)
        return 0;
    return depth + 1;
}

/* The same light for a picture drawn through the active local palette.
 * QUERY_TEMP_PICST (skbltgfx.cpp:182) lights every wall, pit, item, missile
 * and cloud this way.  Returns the 256-entry map to draw with, or NULL to
 * keep the plain palette. */
static const uint8_t *dm2_v1_lit_active_palette(
    DM2_V1_ViewportState *s, int distance, int colorkey, uint8_t map[256])
{
    int identity = 1;
    if (!s || !s->gdat_c_light_receipt_ready || !s->asset_loader) return NULL;
    if (distance < 0 && !s->half_step_light) distance = 0;
    if (distance > 4) distance = 4;
    for (int i = 0; i < 16; ++i)
        if (s->active_asset_palette16[i] != (uint8_t)i) identity = 0;
    for (int i = 0; i < 256; ++i)
        map[i] = i < 16 && s->active_asset_palette_ready
            ? s->active_asset_palette16[i] : (uint8_t)i;
    if (!s->active_asset_palette_ready && !s->gdat_interface_palette_ready)
        return NULL;
    if (!s->active_asset_palette_ready)
        memcpy(map, s->gdat_interface_palette16, 16u);
    return dm2_v1_apply_wall_picture_light(
        s, map, identity ? 256u : 16u, distance, colorkey)
            ? map : NULL;
}

static void dm2_v1_set_blit_stretch(DM2_V1_ViewportState *s,
                                    const DM2_V1_ViewportRect *stretch,
                                    int source_w, int source_h)
{
    s->blit_stretch = *stretch;
    s->blit_stretch_source_w = source_w;
    s->blit_stretch_source_h = source_h;
}

static int dm2_v1_draw_source_image(
    DM2_V1_ViewportState *s, const DM2_V1_SourceImageRender *image,
    int colorkey_override)
{
    const uint8_t *pixels = NULL;
    uint8_t palette[16];
    uint32_t palette_hash = 0u;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int width = 0, height = 0;
    const DM2_V1_ViewportRect *dst;
    const DM2_V1_ViewportRect *src;

    if (!s || !image || !image->valid || !s->asset_loader) return 0;
    dst = &image->dst_rect;
    src = &image->src_rect;
    pixels = dm2_v1_asset_load_image_field(
        s->asset_loader, image->category, image->index, image->field,
        &width, &height, &format);
    if (!pixels || width != image->width || height != image->height ||
        !dm2_v1_asset_load_image_local_palette(
            s->asset_loader, image->category, image->index, image->field,
            palette, &palette_hash) ||
        palette_hash == 0u || palette_hash != image->palette_hash ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        dst->w <= 0 || dst->h <= 0 || dst->x < 0 || dst->y < 0 ||
        (unsigned)dst->x + (unsigned)dst->w >
            (unsigned)dm2_v1_viewport_draw_width(s) ||
        (unsigned)dst->y + (unsigned)dst->h >
            (unsigned)dm2_v1_viewport_draw_height(s) ||
        src->x < 0 || src->y < 0 || src->w <= 0 || src->h <= 0 ||
        src->x + src->w > width || src->y + src->h > height) {
        dm2_v1_asset_free_pixels((uint8_t *)pixels);
        return 0;
    }
    dm2_v1_set_blit_stretch(s, &image->stretch, width, height);
    if (image->colorkey2 != 0u) {
        uint8_t *own = (uint8_t *)pixels;
        for (int i = 0; i < width * height; ++i)
            if (own[i] == image->colorkey2) own[i] = (uint8_t)image->colorkey;
    }
    memcpy(s->active_asset_palette16, palette,
           sizeof(s->active_asset_palette16));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    dm2_modern_tap_image(image->category, image->index, image->field);
    if (image->light_distance != 0u) {
        /* 256-colour pictures carry interface colours themselves. */
        uint8_t full[256];
        const int wide = format == DM2_IMG_FMT_U8 ||
                         format == DM2_IMG_FMT_IMG9;
        const int key = image->colorkey == 0xffffu ? -1
            : image->colorkey ? (int)image->colorkey
            : s->gdat_scene_control_ready ? (int)s->gdat_scene_colorkey
                                          : DM2_COLOR_TRANSPARENT;
        for (int i = 0; i < 256; ++i)
            full[i] = wide ? (uint8_t)i : palette[i & 15];
        if (!dm2_v1_apply_wall_picture_light(s, full, wide ? 256u : 16u,
                (int)image->light_distance - 1, key)) {
            dm2_v1_asset_free_pixels((uint8_t *)pixels);
            return 0;
        }
        if (image->key_after_light && key >= 0 && key < (wide ? 256 : 16)) {
            uint8_t *own = (uint8_t *)pixels;
            for (int i = 0; i < width * height; ++i)
                if (full[own[i]] == full[key] &&
                    (own[i] != image->key_after_light_except || own[i] == 0u))
                    own[i] = (uint8_t)key;
        }
        dm2_v1_blit_scaled_material_bitmap_region_mapped(
            s, s->framebuffer, s->fb_stride, dst->x, dst->y, dst->w, dst->h,
            pixels, src->x, src->y, src->w, src->h, width,
            colorkey_override >= 0 ? colorkey_override : key,
            image->mirror_flip,
            &s->gdat_material_palette_wall_consumed_count, full);
        dm2_modern_tap_image(0, 0, 0);
        dm2_v1_asset_free_pixels((uint8_t *)pixels);
        return 1;
    }
    dm2_v1_blit_scaled_material_bitmap_region_ex(
        s, s->framebuffer, s->fb_stride,
        dst->x, dst->y, dst->w, dst->h,
        pixels, src->x, src->y, src->w, src->h, width,
        colorkey_override >= 0 ? colorkey_override :
            image->colorkey ? (int)image->colorkey :
            (s->gdat_scene_control_ready
                ? (int)s->gdat_scene_colorkey : DM2_COLOR_TRANSPARENT),
        image->mirror_flip,
        &s->gdat_material_palette_wall_consumed_count);
    dm2_modern_tap_image(0, 0, 0);
    dm2_v1_asset_free_pixels((uint8_t *)pixels);
    return 1;
}

/* Draw a picture that belongs to a door and keep its pixels in the door
 * capture, so a later replay of the frame does not paint it over. */
static int dm2_v1_draw_source_image_captured(
    DM2_V1_ViewportState *s, const DM2_V1_SourceImageRender *image,
    DM2_V1_StairDoorReplay *replay, int source_pass)
{
    const DM2_V1_ViewportRect *dst = &image->dst_rect;
    uint8_t *before = NULL;
    int drawn;
    const int capture = replay && replay->passes && replay->pixels &&
        s->framebuffer && s->fb_stride == replay->stride &&
        source_pass >= 0 && source_pass <= 20 && dst->x >= 0 && dst->y >= 0 &&
        dst->w > 0 && dst->h > 0 && dst->x + dst->w <= replay->stride &&
        dst->y + dst->h <= replay->height;
    if (capture && (before = malloc((size_t)dst->w * (size_t)dst->h)))
        for (int y = 0; y < dst->h; ++y)
            memcpy(before + (size_t)y * (size_t)dst->w,
                   s->framebuffer + (dst->y + y) * s->fb_stride + dst->x,
                   (size_t)dst->w);
    drawn = dm2_v1_draw_source_image(s, image, -1);
    for (int y = 0; drawn && before && y < dst->h; ++y) {
        for (int x = 0; x < dst->w; ++x) {
            const size_t pos = (size_t)(dst->y + y) * (size_t)replay->stride +
                               (size_t)(dst->x + x);
            if (s->framebuffer[pos] == before[y * dst->w + x] ||
                replay->passes[pos] > (uint8_t)(source_pass + 1)) continue;
            replay->passes[pos] = (uint8_t)(source_pass + 1);
            replay->pixels[pos] = s->framebuffer[pos];
        }
    }
    free(before);
    return drawn;
}

int dm2_v1_viewport_plan_indoor_live_missile_picst(
    const DM2_V1_ViewportState *s,
    const DM2_V1_IndoorLiveMissileEvent *event,
    DM2_V1_IndoorLiveMissilePicstPlan *out_plan)
{
    DM2_V1_G1FlyingItemGeometryReceipt geometry;
    DM2_V1_GdatGfxRawMaterialReceipt image8, imagec, imagea, image9;
    DM2_V1_GdatGfxRawMaterialReceipt selected;
    DM2_V1_InterfaceRect placement;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16];
    uint8_t *pixels = NULL;
    uint32_t palette_hash = 0u;
    uint16_t flip_mask = 0u;
    uint16_t rect_id = 0u;
    int16_t source_x = 0, source_y = 0;
    int width = 0, height = 0;
    int dir5, frame_class, field, flip, base_scale, scale;
    int scaled_width, scaled_height;

    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!s || !event || !out_plan || !s->asset_loader || !s->asset_profile ||
        !event->selector.valid || !event->selector.identity_hash ||
        !event->selector.branch_temp_picst ||
        event->selector.class1 != 0x0du || !event->live.timer_valid ||
        event->live.source.object_id != event->selector.missile_object_id ||
        event->source_cell < 0 || event->source_cell > 15 ||
        event->source_pass != (event->source_cell == 0 ? 20 :
            dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                event->source_cell)) ||
        !dm2_v1_g1_flying_item_geometry_receipt(
            &event->selector, event->source_cell, &geometry) ||
        !geometry.temp_picst_eligible ||
        !dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, event->selector.class1,
            event->selector.class2, 8, &image8)) return 0;

    dir5 = dm2_v1_viewport_dir_from_5x5_pos(
        event->live.source.view_position_5x5);
    if (dir5 < 0 || (geometry.depth_band == 0 && dir5 >= 2)) return 0;
    memset(&imagec, 0, sizeof(imagec));
    memset(&imagea, 0, sizeof(imagea));
    memset(&image9, 0, sizeof(image9));
    if (!dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, event->selector.class1,
            event->selector.class2, 12, &imagec))
        frame_class = 3;
    else if (dm2_v1_gdat_image_raw_material_receipt(
                 s->asset_loader, event->selector.class1,
                 event->selector.class2, 10, &imagea))
        frame_class = 1;
    else
        frame_class = dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, event->selector.class1,
            event->selector.class2, 9, &image9) ? 0 : 2;

    field = dm2_v1_viewport_flying_item_image_field(
        frame_class, event->live.timer.direction, s->party_dir,
        event->live.source.x, event->live.source.y, geometry.placement_x,
        dir5, 1, &flip);
    if (field < 0 ||
        !dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, event->selector.class1,
            event->selector.class2, field, &selected)) return 0;
    (void)dm2_v1_asset_load_word_value(
        s->asset_loader, event->selector.class1,
        event->selector.class2, 1, &flip_mask);
    flip &= flip_mask;

    base_scale = dm2_v1_viewport_flying_item_scale64(
        geometry.depth_band, dir5);
    if (base_scale <= 0) return 0;
    if (geometry.depth_band == 0 &&
        event->live.source.energy_remaining == 0xffu) {
        base_scale = 0x40;
        scale = 0x40;
    } else {
        /* c_gui_vp.cpp:3571: a lightning bolt (0xff82) never looks weaker
         * than half. */
        const int energy = event->selector.missile_object == 0xff82u
            ? event->live.source.energy_remaining / 2 + 0x80
            : event->live.source.energy_remaining;
        int energy_scale = (((energy << 7) / 255) + 1) >> 1;
        scale = dm2_v1_viewport_calc_stretched_size(
            energy_scale, base_scale);
        if (scale < 8) scale = 8;
    }
    pixels = dm2_v1_asset_load_image_field(
        s->asset_loader, event->selector.class1, event->selector.class2,
        field, &width, &height, &format);
    if (!pixels || width <= 0 || height <= 0 ||
        width > UINT16_MAX || height > UINT16_MAX ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        !dm2_v1_asset_load_image_local_palette(
            s->asset_loader, event->selector.class1,
            event->selector.class2, field, palette, &palette_hash) ||
        !palette_hash ||
        !dm2_v1_g1_query_creature_blit_recti(
            event->source_cell, event->live.source.view_position_5x5,
            0, &rect_id)) goto done;
    scaled_width = dm2_v1_viewport_calc_stretched_size(width, scale);
    scaled_height = dm2_v1_viewport_calc_stretched_size(height, scale);
    if (scaled_width <= 0 || scaled_height <= 0 ||
        !dm2_v1_boot_query_temp_picst_rect(
            (const DM2_V1_BootProfile *)s->asset_profile,
            (uint16_t)(rect_id | 0x8000u), scaled_width, scaled_height,
            0, dm2_v1_viewport_calc_stretched_size(-92, base_scale),
            &placement, &source_x, &source_y)) goto done;

    out_plan->missile_object_id = event->live.source.object_id;
    out_plan->category = event->selector.class1;
    out_plan->index = event->selector.class2;
    out_plan->field = (uint8_t)field;
    out_plan->frame_class = (uint8_t)frame_class;
    out_plan->flip_flags = (uint8_t)flip;
    out_plan->color_key = 10u;
    out_plan->scale64 = (uint8_t)scale;
    out_plan->base_scale64 = (uint8_t)base_scale;
    out_plan->y_distance = (uint8_t)geometry.depth_band;
    out_plan->rect_id = rect_id;
    out_plan->source_width = (uint16_t)width;
    out_plan->source_height = (uint16_t)height;
    out_plan->source_offset_x = source_x;
    out_plan->source_offset_y = source_y;
    out_plan->destination = (DM2_V1_ViewportRect){
        placement.x, placement.y, placement.w, placement.h};
    out_plan->selector_identity_hash = event->selector.identity_hash;
    out_plan->raw_material_hash = selected.receipt_hash;
    out_plan->decoded_pixel_hash = dm2_v1_viewport_indexed_pixel_hash(
        pixels, width, height, width);
    out_plan->palette_hash = palette_hash;
    out_plan->valid = out_plan->decoded_pixel_hash != 0u;
done:
    dm2_v1_asset_free_pixels(pixels);
    return out_plan->valid;
}

static int dm2_v1_draw_indoor_live_missile_picst(
    DM2_V1_ViewportState *s,
    const DM2_V1_IndoorLiveMissilePicstPlan *plan)
{
    DM2_V1_GdatGfxRawMaterialReceipt raw;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16];
    uint8_t *pixels = NULL;
    uint32_t palette_hash = 0u;
    int width = 0, height = 0;
    int drawn = 0;

    if (!s || !plan || !plan->valid || !s->framebuffer || !s->asset_loader ||
        plan->source_offset_x != 0 || plan->source_offset_y != 0 ||
        plan->destination.w != dm2_v1_viewport_calc_stretched_size(
            plan->source_width, plan->scale64) ||
        plan->destination.h != dm2_v1_viewport_calc_stretched_size(
            plan->source_height, plan->scale64) ||
        plan->destination.x < 0 || plan->destination.y < 0 ||
        plan->destination.x + plan->destination.w >
            dm2_v1_viewport_draw_width(s) ||
        plan->destination.y + plan->destination.h >
            dm2_v1_viewport_draw_height(s) ||
        !dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, plan->category, plan->index, plan->field,
            &raw) || raw.receipt_hash != plan->raw_material_hash) return 0;

    pixels = dm2_v1_asset_load_image_field(s->asset_loader, plan->category,
        plan->index, plan->field, &width, &height, &format);
    if (!pixels || width != plan->source_width ||
        height != plan->source_height ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        dm2_v1_viewport_indexed_pixel_hash(pixels, width, height, width) !=
            plan->decoded_pixel_hash ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            plan->category, plan->index, plan->field, palette,
            &palette_hash) || palette_hash != plan->palette_hash)
        goto done;

    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    {
    uint8_t lit[256];
    dm2_modern_tap_at(DM2_MODERN_MISSILE, plan->y_distance, 0);
    dm2_modern_tap_image(plan->category, plan->index, plan->field);
    dm2_v1_blit_scaled_material_bitmap_region_mapped(s, s->framebuffer,
        s->fb_stride, plan->destination.x, plan->destination.y,
        plan->destination.w, plan->destination.h, pixels, 0, 0,
        width, height, width, plan->color_key, plan->flip_flags,
        &s->gdat_sprite_palette_consumed_count,
                        dm2_v1_lit_active_palette(s, plan->y_distance, plan->color_key, lit));
    }
    drawn = 1;
done:
    dm2_v1_asset_free_pixels(pixels);
    return drawn;
}

static int dm2_v1_draw_shop_coin_row(
    DM2_V1_ViewportState *s, const DM2_V1_ShopCoinRow *row)
{
    uint8_t row_pixels[DM2_V1_SHOP_COIN_ROW_MAX * 8u * 7u];
    uint8_t palette[16];
    uint32_t palette_hash = 0u;
    const uint8_t *atlas;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int width = 0, height = 0;
    int row_width;

    if (!row || !row->valid) return 1;
    if (!s || !s->asset_loader || row->coin_count == 0u ||
        row->coin_count > DM2_V1_SHOP_COIN_ROW_MAX)
        return 0;
    row_width = (int)row->coin_count * 8;
    atlas = dm2_v1_asset_load_image_field(
        s->asset_loader, row->category, row->index, row->field,
        &width, &height, &format);
    if (!atlas || width != row->image_width || height != row->image_height ||
        height < 7 ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9) ||
        !dm2_v1_asset_load_image_local_palette(
            s->asset_loader, row->category, row->index, row->field,
            palette, &palette_hash) || palette_hash == 0u ||
        palette_hash != row->palette_hash ||
        row->src_rect.x < 0 || row->src_rect.y < 0 ||
        row->src_rect.w <= 0 || row->src_rect.h <= 0 ||
        row->src_rect.x + row->src_rect.w > row_width ||
        row->src_rect.y + row->src_rect.h > 7 ||
        row->dst_rect.w != row->src_rect.w ||
        row->dst_rect.h != row->src_rect.h || row->dst_rect.x < 0 ||
        row->dst_rect.y < 0 ||
        (unsigned)row->dst_rect.x + (unsigned)row->dst_rect.w >
            (unsigned)dm2_v1_viewport_draw_width(s) ||
        (unsigned)row->dst_rect.y + (unsigned)row->dst_rect.h >
            (unsigned)dm2_v1_viewport_draw_height(s)) {
        dm2_v1_asset_free_pixels((uint8_t *)atlas);
        return 0;
    }

    for (uint8_t coin = 0u; coin < row->coin_count; ++coin) {
        int source_x = (int)row->coin_index[coin] * 8;
        if (source_x < 0 || source_x + 8 > width) {
            dm2_v1_asset_free_pixels((uint8_t *)atlas);
            return 0;
        }
        for (int y = 0; y < 7; ++y) {
            memcpy(row_pixels + (size_t)y * (size_t)row_width +
                       (size_t)coin * 8u,
                   atlas + (size_t)y * (size_t)width + (size_t)source_x,
                   8u);
        }
    }
    memcpy(s->active_asset_palette16, palette,
           sizeof(s->active_asset_palette16));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    {
        /* The coins keep the palette that QUERY_TEMP_PICST has darkened for
         * their picture one square away (dm2_image2.palette). */
        const int key = row->colorkey ? (int)row->colorkey :
            (s->gdat_scene_control_ready
                ? (int)s->gdat_scene_colorkey : DM2_COLOR_TRANSPARENT);
        uint8_t lit[256];
        dm2_v1_blit_scaled_material_bitmap_region_mapped(
            s, s->framebuffer, s->fb_stride,
            row->dst_rect.x, row->dst_rect.y,
            row->dst_rect.w, row->dst_rect.h,
            row_pixels, row->src_rect.x, row->src_rect.y,
            row->src_rect.w, row->src_rect.h, row_width, key,
            0, &s->gdat_material_palette_wall_consumed_count,
            dm2_v1_lit_active_palette(s, 1, key, lit));
    }
    dm2_v1_asset_free_pixels((uint8_t *)atlas);
    return 1;
}

/* ── Wall ornaments ─────────────────────────────────────────────────
 * skproject/SKWIN/SkWinCore.cpp DRAW_WALL_ORNATE (^32CB:15B8) selects a
 * WALL_GFX image from tblCellTilesRoom and materializes it through
 * QUERY_TEMP_PICST / DRAW_TEMP_PICST.  Firestaff treats every visible
 * wall-ornament square as a distinct dungeon material class: a missing
 * source image blocks the frame rather than leaving a blank wall or a
 * procedural substitute.  Exact placement mirrors the source rect table
 * and is applied only when a source-owned material plan is bound.
 */

static int dm2_v1_wall_ornament_cell(int view_square)
{
    static const int outer_cells[DM2_V1_OUTER_WALL_ORNAMENT_COUNT] = {
        9, 10, 14, 14, 15, 15, 8, 4, 5, 7, 12, 13, 16, 17, 18, 19, 20
    };
    int cell = view_square < DM2_SQ_COUNT
        ? dm2_v1_viewport_skproject_cell_for_square(view_square)
        : (view_square < DM2_V1_WALL_ORNAMENT_RENDER_MAX
            ? outer_cells[view_square - DM2_SQ_COUNT] : -1);
    return cell;
}

static int dm2_v1_wall_ornament_source_pass(int view_square)
{
    const int cell = dm2_v1_wall_ornament_cell(view_square);
    return cell == 0 ? 20 :
        dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell);
}

static void dm2_v1_restore_nearer_walls_after_ornament(
    DM2_V1_ViewportState *s, const DM2_V1_WallReplayPlan *replay,
    const uint8_t *pre_ornaments, int view_square)
{
    int pass = dm2_v1_wall_ornament_source_pass(view_square);
    if (pass >= 0)
        dm2_v1_replay_nearer_walls(s, replay, pre_ornaments, pass, 0);
}

/* DM2_guivp_32cb_0f82 SHOP_GLASS: the goods, the sold-out sign, the board
 * with the arrows and, one square away, the prices and the name. */
static int dm2_v1_draw_shop_glass(
    DM2_V1_ViewportState *s, const DM2_V1_WallOrnamentRender *shop_item,
    int view_square)
{
    if ((shop_item->shop_item.valid &&
         !dm2_v1_draw_source_image(s, &shop_item->shop_item, -1)) ||
        (shop_item->shop_soldout_icon_required &&
         shop_item->shop_soldout.valid &&
         !dm2_v1_draw_source_image(s, &shop_item->shop_soldout, -1)) ||
        (shop_item->shop_navigation.valid &&
         !dm2_v1_draw_source_image(s, &shop_item->shop_navigation, -1)) ||
        (view_square == DM2_SQ_D1C &&
         ((!s->asset_loader ||
           (s->asset_loader->gdat_version != 4u &&
            s->asset_loader->gdat_version != 5u)) ||
          !dm2_v1_draw_shop_coin_row(
              s, s->asset_loader->gdat_version == 4u
                  ? &shop_item->shop_buy_coins_v4
                  : &shop_item->shop_buy_coins_v5) ||
          !dm2_v1_draw_shop_coin_row(
              s, s->asset_loader->gdat_version == 4u
                  ? &shop_item->shop_sell_coins_v4
                  : &shop_item->shop_sell_coins_v5))))
        return 0;
    /* c_gui_vp.cpp (0x3f1b5): the name goes on top of the panel board, so
     * it is written after it. */
    if (view_square == DM2_SQ_D1C && shop_item->shop_name_valid)
        dm2_v1_render_shop_name(s, shop_item);
    dm2_v1_viewport_append_source_shop_target(s, shop_item);
    return 1;
}

typedef struct {
    uint8_t *board;
    int width, height, x, y;
    uint8_t color;
} DM2_V1_SignPen;

static void dm2_v1_sign_pen_dot(void *context, int x, int y)
{
    const DM2_V1_SignPen *pen = context;
    x += pen->x;
    y += pen->y;
    if (x >= 0 && x < pen->width && y >= 0 && y < pen->height)
        pen->board[y * pen->width + x] = pen->color;
}

/* skguidrw.cpp:3736-3764: a Japanese message in rows of 16 pixels, brown on a
 * black shadow. colors gets the two colours the board uses. */
static void dm2_v1_compose_kana_sign(DM2_V1_ViewportState *s,
    const DM2_V1_WallSignRender *sign, uint8_t *board, uint8_t colors[256])
{
    enum { LINE = 16 };                 /* _4976_0130 + 2 */
    const int width = sign->panel.width, height = sign->panel.height;
    const char *line = sign->text;
    int lines = 1, y;

    for (const char *c = line; *c; c += dm2_v1_text_letter_bytes(c))
        lines += *c == '\n';
    colors[1] = dm2_v1_hud_text_palette_color(s, DM2_COL_BLACK);
    colors[2] = dm2_v1_hud_text_palette_color(s, 5u);
    for (y = height / 2 - LINE * lines / 2; *line && y < height - 15;
         y += LINE) {
        char row[sizeof(sign->text) + 2u];
        const int bytes = dm2_v1_kana_row(line, width - 1, row, sizeof(row));
        int row_width;
        if (bytes == 0 && *line != '\n') break;
        dm2_v1_text_size(row, &row_width, NULL);
        for (int pass = 0; y >= 0 && pass < 3; ++pass) {
            DM2_V1_SignPen pen = { board, width, height,
                width / 2 - row_width / 2 + (pass == 1), y + (pass < 2),
                (uint8_t)(pass < 2 ? 1 : 2) };
            (void)dm2_v1_kana_draw(row, dm2_v1_sign_pen_dot, &pen);
        }
        line += bytes;
        if (*line == '\n') ++line;
    }
}

/* The text board of a wall and its message. The letters are composed in a
 * buffer of the board's size and scaled with it
 * (SKULLWIN/c_gui_vp.cpp:6327-6486). */
static void dm2_v1_draw_wall_sign(DM2_V1_ViewportState *s,
                                  const DM2_V1_WallSignRender *sign)
{
    enum { ADVANCE = 8, LINE = 10 };             /* v1d273e, v1d2740 + 2 */
    const DM2_V1_SourceImageRender *panel = &sign->panel;
    const int key = panel->colorkey ? (int)panel->colorkey
                                    : DM2_COLOR_TRANSPARENT;
    const char *line = sign->text;
    int width = 0, height = 0, lines = 1, y;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16], full[256];
    uint32_t palette_hash = 0u;
    const uint8_t *letters = NULL;
    uint8_t *board;
    const int kana = dm2_v1_text_is_kana(sign->text);

    if (!dm2_v1_draw_source_image(s, panel, -1) || !sign->text[0]) return;
    if (kana) {
        board = (uint8_t *)calloc((size_t)panel->width * panel->height, 1u);
        if (!board) return;
        memset(full, 0, sizeof(full));
        dm2_v1_compose_kana_sign(s, sign, board, full);
        goto draw;
    }
    letters = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, sign->graphicsset, 3, &width, &height,
        &format);
    board = (uint8_t *)malloc((size_t)panel->width * panel->height);
    if (!letters || !board || width < 28 * ADVANCE || height <= 0 ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, sign->graphicsset, 3, palette,
            &palette_hash)) {
        dm2_v1_asset_free_pixels((uint8_t *)letters);
        free(board);
        return;
    }
    memset(board, key, (size_t)panel->width * panel->height);
    for (const char *c = line; *c; ++c) lines += *c == '\n';
    for (y = panel->height / 2 - lines * LINE / 2; *line; y += LINE) {
        const int count = (int)strcspn(line, "\n");
        int x = panel->width / 2 - count * ADVANCE / 2;
        for (int i = 0; i < count && x >= 0; ++i, x += ADVANCE) {
            /* DM2_SKCHR_TO_SCRIPTCHR */
            const char c = line[i];
            const int glyph = c >= 'A' && c <= 'Z' ? c - 'A'
                                                   : c == '.' ? 27 : 26;
            for (int gy = 0; gy < height; ++gy)
                for (int gx = 0; gx < ADVANCE; ++gx) {
                    const uint8_t p = letters[gy * width + glyph * ADVANCE + gx];
                    if (p != (uint8_t)key && y + gy >= 0 &&
                        y + gy < panel->height && x + gx < panel->width)
                        board[(y + gy) * panel->width + x + gx] = p;
                }
        }
        line += count;
        if (*line) ++line;
    }
    for (int i = 0; i < 256; ++i) full[i] = palette[i & 15];
draw:
    if (dm2_v1_apply_wall_picture_light(s, full, 16u,
            (int)panel->light_distance - 1, kana ? 0 : key)) {
        dm2_v1_set_blit_stretch(s, &panel->stretch, panel->width,
                                panel->height);
        dm2_v1_blit_scaled_material_bitmap_region_mapped(
            s, s->framebuffer, s->fb_stride, panel->dst_rect.x,
            panel->dst_rect.y, panel->dst_rect.w, panel->dst_rect.h, board,
            panel->src_rect.x, panel->src_rect.y, panel->src_rect.w,
            panel->src_rect.h, panel->width, kana ? 0 : key, 0,
            &s->gdat_material_palette_wall_consumed_count, full);
    }
    if (letters) dm2_v1_asset_free_pixels((uint8_t *)letters);
    free(board);
}

static void dm2_v1_render_wall_ornaments_with_replay(
    DM2_V1_ViewportState *s, const DM2_V1_WallReplayPlan *replay,
    const uint8_t *pre_ornaments)
{
    const DM2_V1_WallOrnamentRenderPlan *plan = NULL;
    int ordered_squares[DM2_V1_WALL_ORNAMENT_RENDER_MAX];

    if (!s || !s->framebuffer || s->is_outdoor) return;

    s->last_wall_ornament_material_required_mask = 0u;
    s->last_wall_ornament_material_consumed_mask = 0u;

    /* skproject/SKWIN/SkWinCore.cpp DRAW_WALL_ORNATE (^32CB:15B8) fetches the
     * WALL_GFX image from tblCellTilesRoom and draws it through
     * QUERY_TEMP_PICST / DRAW_TEMP_PICST.  Firestaff consumes a runtime-bound
     * source plan so the destination rectangle is owned by the loader, not
     * invented by the renderer. */
    if (s->source_materials_required) {
        plan = s->gdat_wall_ornament_material_plan;
    }

    for (int i = 0; i < DM2_V1_WALL_ORNAMENT_RENDER_MAX; ++i)
        ordered_squares[i] = i;
    /* table1d7029 has one pass per source cell. The duplicate outer entries
     * for cells 14/15 stay in insertion order. SKWIN/SkWinCore.cpp:47489-47502
     * draws each type-3 front face before its ordinary side face. */
    for (int i = 1; replay && pre_ornaments &&
         i < DM2_V1_WALL_ORNAMENT_RENDER_MAX; ++i) {
        int square = ordered_squares[i];
        int pass = dm2_v1_wall_ornament_source_pass(square);
        int j = i;
        while (j > 0 &&
               (pass < dm2_v1_wall_ornament_source_pass(ordered_squares[j - 1]) ||
                (pass == dm2_v1_wall_ornament_source_pass(ordered_squares[j - 1]) &&
                 square >= DM2_SQ_COUNT + 6 &&
                 ordered_squares[j - 1] < DM2_SQ_COUNT))) {
            ordered_squares[j] = ordered_squares[j - 1];
            --j;
        }
        ordered_squares[j] = square;
    }

    for (int row = 0; row < DM2_V1_WALL_ORNAMENT_RENDER_MAX; ++row) {
        int i = ordered_squares[row];
        const DM2_ViewSquare *sq = i < DM2_SQ_COUNT
            ? &s->squares[i]
            : &s->outer_wall_ornament_squares[i - DM2_SQ_COUNT];
        const uint8_t *pixels = NULL;
        int width = 0, height = 0, stride = 0;
        int gdat_index;
        int owned_pixels = 0;
        uint8_t ornament_palette256[256];
        int ornament_palette256_ready = 0;
        const DM2_V1_WallOrnamentRender *ornament = NULL;

        s->blit_marks = replay ? replay->ornament_passes : NULL;
        s->blit_mark = (uint8_t)(dm2_v1_wall_ornament_source_pass(i) + 1);
        if (sq->square_type == DM2_SQUARE_WALL && s->wall_signs[i].panel.valid) {
            dm2_modern_tap_cell(DM2_MODERN_ORNAMENT,
                                dm2_v1_wall_ornament_cell(i));
            dm2_v1_draw_wall_sign(s, &s->wall_signs[i]);
            dm2_v1_restore_nearer_walls_after_ornament(
                s, replay, pre_ornaments, i);
            continue;
        }
        if (sq->square_type != DM2_SQUARE_WALL ||
            sq->wall_ornate_gfx_index == 0u) {
            continue;
        }
        dm2_modern_tap_cell(DM2_MODERN_ORNAMENT,
                            dm2_v1_wall_ornament_cell(i));

        /* SKULLWIN c_gui_vp.cpp DM2_DRAW_WALL_ORNATE (m_3FF0A, then the
         * alcove type 2 test) draws the ornament's own picture, the wooden
         * board of a shop window, and puts SHOP_GLASS (DM2_guivp_32cb_0f82)
         * on top of it. A side view returns before the glass. */
        const DM2_V1_WallOrnamentRender *shop_item = NULL;
        if (s->source_materials_required && s->gdat_wall_ornament_material_plan &&
            s->gdat_wall_ornament_material_plan->valid) {
            for (int j = 0;
                 j < s->gdat_wall_ornament_material_plan->ornament_count; ++j) {
                const DM2_V1_WallOrnamentRender *candidate =
                    &s->gdat_wall_ornament_material_plan->ornaments[j];
                if (candidate->view_square == i &&
                    candidate->shop_glass_pair_valid &&
                    candidate->shop_glass_render_pending) {
                    shop_item = candidate;
                    break;
                }
            }
        }

        if (sq->wall_ornate_source_image_absent) {
            if (!shop_item) continue;
            s->last_wall_ornament_material_required_mask |=
                (uint32_t)(1u << (unsigned)i);
            if (!dm2_v1_draw_shop_glass(s, shop_item, i)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                continue;
            }
            ++s->asset_wall_ornament_drawn_count;
            s->last_wall_ornament_material_consumed_mask |=
                (uint32_t)(1u << (unsigned)i);
            dm2_v1_restore_nearer_walls_after_ornament(
                s, replay, pre_ornaments, i);
            continue;
        }

        s->last_wall_ornament_material_required_mask |=
            (uint32_t)(1u << (unsigned)i);

        if (s->source_materials_required) {
            if (!plan || !plan->valid) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                continue;
            }
            for (int j = 0; j < plan->ornament_count; ++j) {
                if (plan->ornaments[j].view_square == i &&
                    plan->ornaments[j].gdat_index != 0) {
                    ornament = &plan->ornaments[j];
                    break;
                }
            }
            if (!ornament) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                continue;
            }
        }

        if (ornament && ornament->alcove_items_required)
            dm2_modern_tap_alcove(dm2_v1_wall_ornament_cell(i),
                                  sq->wall_ornate_gfx_index);
        gdat_index = dm2_v1_viewport_wall_gfx_map_chip_graphic_index(
            sq->wall_ornate_gfx_index);
        /* The runtime plan identifies both the source WALL_GFX material and
         * its source-owned placement. Do not let a plan for a different GDAT
         * image borrow this square's derived map-chip pixels. */
        if (ornament && ornament->gdat_index != gdat_index) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
            continue;
        }
        if (gdat_index == 0) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
            continue;
        }
        if (ornament && ornament->window_view.valid)
            (void)dm2_v1_draw_source_image(s, &ornament->window_view, -1);
        if (ornament && ornament->cell_champion.valid)
            (void)dm2_v1_draw_source_image(s, &ornament->cell_champion, -1);
        dm2_modern_tap_image(DM2_GDAT_CATEGORY_WALL_GFX, sq->wall_ornate_gfx_index,
                             ornament ? ornament->image_field : 0);
        if (ornament && s->asset_loader) {
            uint32_t palette_hash = 0u;
            DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
            pixels = dm2_v1_asset_load_image_field(
                s->asset_loader, DM2_GDAT_CATEGORY_WALL_GFX,
                sq->wall_ornate_gfx_index, ornament->image_field,
                &width, &height, &format);
            if (!pixels || width <= 0 || height <= 0 ||
                !dm2_v1_asset_load_image_local_palette(
                    s->asset_loader, DM2_GDAT_CATEGORY_WALL_GFX,
                    sq->wall_ornate_gfx_index, ornament->image_field,
                    s->active_asset_palette16, &palette_hash) ||
                palette_hash == 0u ||
                (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
                 format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9)) {
                dm2_v1_asset_free_pixels((uint8_t *)pixels);
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                continue;
            }
            stride = width;
            owned_pixels = 1;
            s->active_asset_palette_hash = palette_hash;
            s->active_asset_palette_ready = 1;
            if (s->gdat_c_light_receipt_ready && s->asset_profile) {
                DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)s->asset_profile;
                DM2_V1_GdatEntryQueryReceipt custom_light;
                DM2_V1_InterfaceActionTable action_table;
                unsigned distance = ornament->light_distance;
                unsigned scene_darkness = (unsigned)s->gdat_c_light_level * 10u;
                unsigned darkness;
                /* SKWINDOS/dm2bya.cpp:3494-3520 SKW_32cb_0804 uses
                 * table1d6c10[distance] and R_B073 when the graphics-set
                 * category-8/type-7 light table is not loadable. */
                if (distance > 4u || scene_darkness > 64u) {
                    dm2_v1_asset_free_pixels((uint8_t *)pixels);
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                    continue;
                }
                if (dm2_v1_boot_lights_like_pc(profile)) {
                    const uint8_t *custom_palette = NULL;
                    size_t custom_palette_size = 0u;
                    int has_custom_light = dm2_v1_query_gdat_entry_if_loadable(
                            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                            s->gdat_scene_material_index,
                            DM2_GDAT_ENTRY_TYPE_RAW7,
                            dm2_v1_light_field(s, (int)distance),
                            &custom_light);
                    /* SKWINDOS/dm2byc.cpp:590-624 R_B012 applies a
                     * 256-byte GRAPHICSSET raw7 translation first; then
                     * _0b36_037e calls R_B073 with scene darkness. */
                    if (has_custom_light)
                        custom_palette = dm2_v1_asset_load_typed_sized(
                            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                            s->gdat_scene_material_index,
                            DM2_GDAT_ENTRY_TYPE_RAW7,
                            dm2_v1_light_field(s, (int)distance),
                            &custom_palette_size);
                    if ((has_custom_light &&
                         (!custom_palette || custom_palette_size != 256u)) ||
                        !dm2_v1_boot_interface_action_table(
                            profile, &action_table)) {
                        dm2_v1_asset_free_pixels((uint8_t *)pixels);
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                        continue;
                    }
                    darkness = has_custom_light ? scene_darkness :
                        64u - (((64u - (unsigned)dm2_v1_distance_light(s, (int)distance)) *
                                (64u - scene_darkness)) >> 6);
                    if (format == DM2_IMG_FMT_IMG9 ||
                        format == DM2_IMG_FMT_U8) {
                        for (unsigned color = 0; color < 256u; ++color)
                            ornament_palette256[color] = (uint8_t)color;
                        ornament_palette256_ready = 1;
                    }
                    if (has_custom_light) {
                        uint8_t *palette = ornament_palette256_ready ?
                            ornament_palette256 : s->active_asset_palette16;
                        unsigned count = ornament_palette256_ready ? 256u : 16u;
                        for (unsigned color = 0; color < count; ++color)
                            palette[color] = custom_palette[palette[color]];
                    }
                    if (!dm2_v1_interface_action_table_remap_palette(
                            &action_table,
                            ornament_palette256_ready ? ornament_palette256 :
                                s->active_asset_palette16,
                            ornament_palette256_ready ? 256u : 16u,
                            (uint8_t)darkness, (int16_t)ornament->colorkey,
                            -1)) {
                        dm2_v1_asset_free_pixels((uint8_t *)pixels);
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                        continue;
                    }
                }
            }
        } else if (dm2_v1_fetch_viewport_local_material(
                       s, gdat_index, &pixels, &width, &height, &stride) != 0 ||
                   !pixels || width <= 0 || height <= 0 || stride < width) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
            continue;
        }

        if (ornament) {
            const DM2_V1_ViewportRect *dst = &ornament->dst_rect;
            const DM2_V1_ViewportRect *src = &ornament->src_rect;
            if (dst->w <= 0 || dst->h <= 0 ||
                dst->x < 0 || dst->y < 0 ||
                (unsigned)dst->x + (unsigned)dst->w >
                    (unsigned)dm2_v1_viewport_draw_width(s) ||
                (unsigned)dst->y + (unsigned)dst->h >
                    (unsigned)dm2_v1_viewport_draw_height(s) ||
                src->x < 0 || src->y < 0 || src->w <= 0 || src->h <= 0 ||
                src->x + src->w > width || src->y + src->h > height) {
                if (owned_pixels) dm2_v1_asset_free_pixels((uint8_t *)pixels);
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                continue;
            }
            if (ornament->window_view.valid && ornament->window_colorkey &&
                owned_pixels && ornament->colorkey) {
                uint8_t *own = (uint8_t *)pixels;
                for (int p = 0; p < width * height; ++p)
                    if (own[p] == ornament->window_colorkey)
                        own[p] = (uint8_t)ornament->colorkey;
            }
            dm2_v1_set_blit_stretch(s, &ornament->stretch, width, height);
            dm2_v1_blit_scaled_material_bitmap_region_mapped(
                s, s->framebuffer, s->fb_stride,
                dst->x, dst->y, dst->w, dst->h,
                pixels, src->x, src->y, src->w, src->h, stride,
                ornament->colorkey ? (int)ornament->colorkey :
                    (s->gdat_scene_control_ready
                        ? (int)s->gdat_scene_colorkey
                        : DM2_COLOR_TRANSPARENT),
                ornament->mirror_flip,
                &s->gdat_material_palette_wall_consumed_count,
                ornament_palette256_ready ? ornament_palette256 : NULL);
            if (ornament_palette256_ready)
                ++s->gdat_material_palette_wall_consumed_count;
        }
        if (ornament && ornament->overlay_valid) {
            const DM2_V1_ViewportRect *dst = &ornament->overlay_dst_rect;
            const DM2_V1_ViewportRect *src = &ornament->overlay_src_rect;
            const uint8_t *overlay_pixels = NULL;
            uint8_t overlay_palette[16];
            uint32_t overlay_palette_hash = 0u;
            DM2_ImageFormat overlay_format = DM2_IMG_FMT_UNKNOWN;
            int overlay_width = 0, overlay_height = 0;
            if (!s->asset_loader ||
                !(overlay_pixels = dm2_v1_asset_load_image_field(
                    s->asset_loader, DM2_GDAT_CATEGORY_WALL_GFX,
                    sq->wall_ornate_gfx_index,
                    ornament->overlay_image_field,
                    &overlay_width, &overlay_height, &overlay_format)) ||
                overlay_width <= 0 || overlay_height <= 0 ||
                !dm2_v1_asset_load_image_local_palette(
                    s->asset_loader, DM2_GDAT_CATEGORY_WALL_GFX,
                    sq->wall_ornate_gfx_index,
                    ornament->overlay_image_field,
                    overlay_palette, &overlay_palette_hash) ||
                overlay_palette_hash == 0u ||
                (overlay_format != DM2_IMG_FMT_IMG3 &&
                 overlay_format != DM2_IMG_FMT_U4 &&
                 overlay_format != DM2_IMG_FMT_U8 &&
                 overlay_format != DM2_IMG_FMT_IMG9) ||
                dst->w <= 0 || dst->h <= 0 || dst->x < 0 || dst->y < 0 ||
                (unsigned)dst->x + (unsigned)dst->w >
                    (unsigned)dm2_v1_viewport_draw_width(s) ||
                (unsigned)dst->y + (unsigned)dst->h >
                    (unsigned)dm2_v1_viewport_draw_height(s) ||
                src->x < 0 || src->y < 0 || src->w <= 0 || src->h <= 0 ||
                src->x + src->w > overlay_width ||
                src->y + src->h > overlay_height) {
                dm2_v1_asset_free_pixels((uint8_t *)overlay_pixels);
                if (owned_pixels) dm2_v1_asset_free_pixels((uint8_t *)pixels);
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                continue;
            }
            memcpy(s->active_asset_palette16, overlay_palette,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = overlay_palette_hash;
            s->active_asset_palette_ready = 1;
            {
            const int key = ornament->overlay_colorkey ?
                (int)ornament->overlay_colorkey :
                (s->gdat_scene_control_ready
                    ? (int)s->gdat_scene_colorkey
                    : DM2_COLOR_TRANSPARENT);
            uint8_t lit[256];
            dm2_v1_set_blit_stretch(s, &ornament->overlay_stretch,
                                    overlay_width, overlay_height);
            dm2_v1_blit_scaled_material_bitmap_region_mapped(
                s, s->framebuffer, s->fb_stride,
                dst->x, dst->y, dst->w, dst->h,
                overlay_pixels, src->x, src->y, src->w, src->h, overlay_width,
                key, ornament->overlay_mirror_flip,
                &s->gdat_material_palette_wall_consumed_count,
                dm2_v1_lit_active_palette(s, ornament->light_distance, key,
                                          lit));
            }
            dm2_v1_asset_free_pixels((uint8_t *)overlay_pixels);
        }
        if (ornament && !ornament->overlay_valid) {
            if (ornament->alcove_items_required &&
                !ornament->alcove_items_complete)
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
            dm2_modern_tap_cell(DM2_MODERN_ITEM, dm2_v1_wall_ornament_cell(i));
            for (uint32_t j = 0; j < ornament->alcove_item_count; ++j) {
                /* DM2_DRAW_ITEM passes color key 10 to QUERY_TEMP_PICST. */
                if (!dm2_v1_draw_source_image(s, &ornament->alcove_items[j],
                                              DM2_COLOR_TRANSPARENT)) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
                } else {
                    ++s->asset_wall_ornament_alcove_item_drawn_count;
                }
            }
        }
        if (owned_pixels) dm2_v1_asset_free_pixels((uint8_t *)pixels);
        if (shop_item && !dm2_v1_draw_shop_glass(s, shop_item, i)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
            continue;
        }
        ++s->asset_wall_ornament_drawn_count;
        s->last_wall_ornament_material_consumed_mask |=
            (uint32_t)(1u << (unsigned)i);
        dm2_v1_restore_nearer_walls_after_ornament(
            s, replay, pre_ornaments, i);
    }
    s->blit_marks = NULL;

    if (s->source_materials_required &&
        s->last_wall_ornament_material_required_mask !=
            s->last_wall_ornament_material_consumed_mask) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL_ORNAMENT);
    }
}

void dm2_v1_render_wall_ornaments(DM2_V1_ViewportState *s)
{
    dm2_v1_render_wall_ornaments_with_replay(s, NULL, NULL);
}

/* ── Doors ────────────────────────────────────────────────────────── */

/* skguidrw.cpp:4920-5000 DRAW_DOOR: a door with an ornament, or a destroyed
 * one, is put together in its own picture first. The ornament and the mask
 * have their own place there (rectangles 2000 + 4 * position + size), and mask
 * pixels in the colour key of the door become holes. Returns final colours. */
static uint8_t *dm2_v1_compose_door_picture(
    DM2_V1_ViewportState *s, const DM2_V1_GdatDoorOverlayM11Command *panel,
    const DM2_V1_GdatDoorOverlayM11Command *ornate,
    const DM2_V1_GdatDoorOverlayM11Command *mask,
    int *out_width, int *out_height, int *out_key)
{
    const DM2_V1_GdatDoorOverlayM11Command *layers[2] = { ornate, mask };
    uint8_t used[256] = {0};
    uint8_t *colours, *solid;
    int width, height, stretch_x, stretch_y, key = -1;
    size_t count;
    if (!s || !s->asset_loader || !panel || !panel->pixels ||
        !panel->width || !panel->height || panel->draw_distance > 3u) return NULL;
    width = panel->width;
    height = panel->height;
    if (panel->stretch_dual && panel->stretch_dual != 64u) {
        stretch_x = stretch_y = panel->stretch_dual;
        width = dm2_v1_viewport_calc_stretched_size(width, stretch_x);
        height = dm2_v1_viewport_calc_stretched_size(height, stretch_y);
    } else {
        DM2_V1_GdatImageMetadata full;
        int *stretch[2] = { &stretch_x, &stretch_y };
        if (!dm2_v1_asset_load_image_metadata(s->asset_loader,
                DM2_GDAT_CATEGORY_DOORS, panel->entry_index, 0, &full) ||
            !full.width || !full.height) return NULL;
        /* _32cb_48d5_STRETCH */
        for (int axis = 0; axis < 2; ++axis) {
            const int size = axis ? height : width;
            const int size0 = axis ? full.height : full.width;
            int value = (((size << 7) + 64) / size0) >> 1;
            if (dm2_v1_viewport_calc_stretched_size(value, size0) < size)
                ++value;
            *stretch[axis] = value;
        }
    }
    if (width <= 0 || height <= 0) return NULL;
    count = (size_t)width * (size_t)height;
    colours = (uint8_t *)malloc(count);
    solid = (uint8_t *)malloc(count);
    if (!colours || !solid) goto fail;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const uint8_t pixel = panel->pixels[
                (size_t)(y * panel->height / height) * panel->width +
                (size_t)(x * panel->width / width)];
            colours[y * width + x] = panel->lit_palette256_hash
                ? panel->lit_palette256[pixel] : panel->palette16[pixel & 15u];
            solid[y * width + x] = pixel != (uint8_t)panel->color_key;
        }
    for (int layer = 0; layer < 2; ++layer) {
        const DM2_V1_GdatDoorOverlayM11Command *c = layers[layer];
        const int is_mask = layer == 1;
        DM2_V1_QueryGdatSummaryImageReceipt image;
        DM2_V1_WallOrnamentBlitRect blit;
        uint16_t position = 0u, colorkey = 0u;
        int w, h, x, y;
        if (!c || !c->pixels || !c->width || !c->height) continue;
        (void)dm2_v1_asset_load_word_value(s->asset_loader, c->category,
            c->entry_index, is_mask ? 0x0a : 0x08, &position);
        (void)dm2_v1_asset_load_word_value(s->asset_loader, c->category,
            c->entry_index, is_mask ? 0x12 : 0x04, &colorkey);
        if (!colorkey) colorkey = 9u;
        if (!dm2_v1_query_gdat_summary_image_receipt(s->asset_loader,
                c->category, c->entry_index, c->field, &image)) continue;
        w = dm2_v1_viewport_calc_stretched_size(c->width, stretch_x);
        h = dm2_v1_viewport_calc_stretched_size(c->height, stretch_y);
        x = dm2_v1_viewport_calc_stretched_size(
            image.metadata.query_offset_x, stretch_x);
        y = dm2_v1_viewport_calc_stretched_size(
            image.metadata.query_offset_y, stretch_y);
        if (w <= 0 || h <= 0 ||
            dm2_v1_wall_ornament_query_loaded_blit_rect_with_offset_status(
                s->asset_loader, (uint16_t)(2000u + position * 4u +
                    (3u - panel->draw_distance)), -1, w, h, x, y, &blit) !=
                DM2_V1_WALL_BLIT_VISIBLE) continue;
        for (int row = 0; row < blit.destination_height; ++row)
            for (int column = 0; column < blit.destination_width; ++column) {
                const int dx = blit.destination_x + column;
                const int dy = blit.destination_y + row;
                uint8_t pixel;
                if (dx < 0 || dy < 0 || dx >= width || dy >= height) continue;
                pixel = c->pixels[
                    (size_t)((blit.source_y + row) * c->height / h) * c->width +
                    (size_t)((blit.source_x + column) * c->width / w)];
                if (pixel == (uint8_t)colorkey) continue;
                if (is_mask && pixel == (uint8_t)panel->color_key) {
                    solid[dy * width + dx] = 0u;
                    continue;
                }
                colours[dy * width + dx] = c->lit_palette256_hash
                    ? c->lit_palette256[pixel] : c->palette16[pixel & 15u];
                solid[dy * width + dx] = 1u;
            }
    }
    for (size_t i = 0u; i < count; ++i)
        if (solid[i]) used[colours[i]] = 1u;
    for (int i = 0; i < 256 && key < 0; ++i)
        if (!used[i]) key = i;
    if (key < 0) goto fail;
    for (size_t i = 0u; i < count; ++i)
        if (!solid[i]) colours[i] = (uint8_t)key;
    free(solid);
    *out_width = width;
    *out_height = height;
    *out_key = key;
    return colours;
fail:
    free(colours);
    free(solid);
    return NULL;
}

static void dm2_v1_render_doors_with_stair_capture(
    DM2_V1_ViewportState *s, DM2_V1_StairDoorReplay *replay)
{
    typedef struct {
        const uint8_t *pixels;
        int width;
        int height;
        int stride;
        uint8_t palette16[16];
        uint32_t palette_hash;
        uint32_t decoded_hash;
        uint8_t palette_darkness;
        uint32_t palette_light_receipt_hash;
        uint32_t palette_transform_hash;
        int transparent_color;
        uint8_t light_palette;
        uint16_t rect_number;
        DM2_V1_ViewportRect source_rect;
        uint32_t geometry_hash;
        const DM2_V1_GdatDoorOverlayM11Command *panel_commands[2];
        int panel_command_count;
        int required;
        int consumed;
    } DM2_V1_DoorMaterial;
    enum {
        DM2_DOOR_MATERIAL_PANEL = 0,
        DM2_DOOR_MATERIAL_ORNATE,
        DM2_DOOR_MATERIAL_DESTROYED_MASK,
        DM2_DOOR_MATERIAL_FRAME,
        DM2_DOOR_MATERIAL_BUTTON,
        DM2_DOOR_MATERIAL_COUNT
    };
    if (!s || !s->framebuffer) return;
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;
    int door_panel_asset_count = 0;
    int door_overlay_asset_count = 0;
    int door_asset_count = 0;
    int door_button_asset_count = 0;
    DM2_V1_DoorRenderPlan plan;
    DM2_V1_DoorMaterial materials[DM2_V1_DOOR_RENDER_MAX]
                                   [DM2_DOOR_MATERIAL_COUNT];

    /* DM2 door rendering: overlays on wall squares.
     * Source: DUNVIEW.C:3082-3095 F0102_DrawDoorBitmap,
     *         DUNVIEW.C:3096-3112 F0103_DrawDoorFrameBitmapFlippedHorizontally,
     *         DUNVIEW.C:4119-4270 F0110_DrawDoorButton, F0111_DrawDoor.
     * DM2 door frames: larger/more ornate than DM1 (G2116-G2119 + G2196).
     * Source: DUNVIEW.C:148-157 (door frame indices).
     *
     * Door panels are admitted from the source GRAPHICS.DAT plan. */

    if (!dm2_v1_viewport_build_door_render_plan(s, &plan)) {
        return;
    }
    /* skproject DRAW_DOOR_FRAMES captures glbMapGraphicsSet before resolving
     * GRAPHICSSET side frames.  Without the G1 scene receipt, a same-shaped
     * default door would be a wrong material route rather than a valid draw. */
    if (s->source_materials_required && !s->gdat_scene_control_ready) {
        int source_custom_button_only = 1;
        for (int square = 0; square < DM2_SQ_COUNT; ++square) {
            const DM2_ViewSquare *vs = &s->squares[square];
            if ((vs->flags & DM2_SQF_HAS_DOOR) && !vs->door_wall_button) {
                source_custom_button_only = 0;
                break;
            }
        }
        if (!source_custom_button_only) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
            return;
        }
    }
    if (s->source_materials_required &&
        s->gdat_door_overlay_material_plan &&
        !dm2_v1_gdat_door_overlay_m11_command_plan_draw_controls_valid(
            s->gdat_door_overlay_material_plan)) {
        /* DRAW_DOOR chooses its image, stretch and light tuple before any
         * panel/frame draw. A mismatched M11 receipt is not source material. */
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
        return;
    }
    if (s->source_materials_required &&
        s->gdat_door_overlay_material_plan) {
        const DM2_V1_GdatDoorOverlayM11CommandPlan *overlay_plan =
            s->gdat_door_overlay_material_plan;
        for (int i = 0; i < overlay_plan->command_count; ++i) {
            const DM2_V1_GdatDoorOverlayM11Command *command =
                &overlay_plan->commands[i];
            if ((command->lit_palette256_hash &&
                 (command->lit_palette256_hash != dm2_v1_weather_pixels_hash(
                      command->lit_palette256, 256, 1, 256) ||
                  (s->gdat_c_light_receipt_ready &&
                   command->palette_light_receipt_hash !=
                       s->gdat_c_light_receipt_hash))) ||
                command->movement_active !=
                (uint8_t)(s->gdat_scene_movement_active ? 1u : 0u)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                return;
            }
        }
    }
    if (s->source_materials_required) {
        for (int square = 0; square < DM2_SQ_COUNT; ++square) {
            const DM2_ViewSquare *vs = &s->squares[square];
            if ((vs->flags & DM2_SQF_HAS_DOOR) && !vs->door_gfx_admitted &&
                !vs->door_wall_button) {
                /* A map can contain a DB0-shaped tile while LOAD_LOCALLEVEL_DYN
                 * did not admit its DoorType. Keep the whole source frame
                 * blocked instead of replacing it with a generic panel. */
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                return;
            }
        }
    }
    memset(materials, 0, sizeof(materials));
    s->last_door_material_required_mask = 0u;
    s->last_door_material_consumed_mask = 0u;

    /* skproject/SKWIN/SkWinCore.cpp DM2_DRAW_DOOR resolves the selected
     * panel, overlays, frame, and button IMG3s before submitting its door
     * blits. Keep the complete transaction renderer-owned: a later missing
     * local palette must not leave a partly invented door on the scene. */
    if (s->source_materials_required) {
        for (int i = 0; i < plan.door_count; ++i) {
            const DM2_V1_DoorRender *door = &plan.doors[i];
            const int custom_wall_button_only =
                door->button_source_kind == 2 && !door->door_gfx_admitted;
            const int source_no_frames =
                dm2_v1_viewport_door_m11_has_no_frames(
                    s->gdat_door_overlay_material_plan, door);
            const int gdat_indices[DM2_DOOR_MATERIAL_COUNT] = {
                door->panel_gdat_index,
                door->ornate_gdat_index,
                door->destroyed_mask_gdat_index,
                door->frame_gdat_index,
                door->button_gdat_index
            };
            const int required[DM2_DOOR_MATERIAL_COUNT] = {
                !custom_wall_button_only && door->panel_visible_rect.w > 0 &&
                    door->panel_visible_rect.h > 0,
                !custom_wall_button_only && door->ornate_gdat_index != 0 &&
                    door->panel_rect.w > 0 && door->panel_rect.h > 0,
                !custom_wall_button_only && door->destroyed_mask_gdat_index != 0 &&
                    door->panel_rect.w > 0 && door->panel_rect.h > 0,
                !custom_wall_button_only && !source_no_frames &&
                    door->frame_gdat_index != 0 &&
                    door->frame_rect.w > 0 &&
                    door->frame_rect.h > 0,
                door->button_gdat_index != 0 &&
                    door->button_rect.w > 0 && door->button_rect.h > 0
            };

            for (int kind = 0; kind < DM2_DOOR_MATERIAL_COUNT; ++kind) {
                DM2_V1_DoorMaterial *material = &materials[i][kind];

                if (!required[kind]) {
                    /* An open door keeps its panel command with an empty
                     * rectangle (DRAW_DOOR returns early for state 0).
                     * There is nothing to draw, so it counts as handled. */
                    const DM2_V1_GdatDoorOverlayM11CommandPlan *panel_plan =
                        s->gdat_door_overlay_material_plan;
                    for (int j = 0; kind == DM2_DOOR_MATERIAL_PANEL &&
                             panel_plan && j < panel_plan->command_count; ++j) {
                        const DM2_V1_GdatDoorOverlayM11Command *c =
                            &panel_plan->commands[j];
                        if (c->kind == DM2_V1_GDAT_DOOR_PANEL &&
                            c->view_square == door->view_square &&
                            c->rect_width == 0u && c->rect_height == 0u)
                            ++s->gdat_door_overlay_material_plan_consumed_count;
                    }
                    continue;
                }
                material->required = 1;
                s->last_door_material_required_mask |=
                    (uint8_t)(1u << (unsigned)kind);
                if (s->gdat_door_overlay_material_plan) {
                    const DM2_V1_GdatDoorOverlayM11CommandPlan *overlay_plan =
                        s->gdat_door_overlay_material_plan;
                    const int wanted_kind = kind == DM2_DOOR_MATERIAL_PANEL
                        ? DM2_V1_GDAT_DOOR_PANEL
                        : kind == DM2_DOOR_MATERIAL_ORNATE
                            ? DM2_V1_GDAT_DOOR_OVERLAY_ORNATE
                            : kind == DM2_DOOR_MATERIAL_DESTROYED_MASK
                                ? DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK
                                : kind == DM2_DOOR_MATERIAL_FRAME
                                    ? DM2_V1_GDAT_DOOR_FRAME
                                    : DM2_V1_GDAT_DOOR_BUTTON;
                    const DM2_V1_GdatDoorOverlayM11Command *command = NULL;
                    for (int j = 0; overlay_plan->valid &&
                         j < overlay_plan->command_count; ++j) {
                        const DM2_V1_GdatDoorOverlayM11Command *candidate =
                            &overlay_plan->commands[j];
                        if (candidate->gdat_index == gdat_indices[kind] &&
                            candidate->view_square == door->view_square &&
                            candidate->kind == wanted_kind &&
                            candidate->door_opening_dir ==
                                door->door_opening_dir &&
                            candidate->door_state == door->door_state &&
                            candidate->door_open_pct == door->door_open_pct) {
                            if (!command ||
                                (kind == DM2_DOOR_MATERIAL_PANEL &&
                                 !command->rect_width && candidate->rect_width))
                                command = candidate;
                            if (kind == DM2_DOOR_MATERIAL_PANEL &&
                                material->panel_command_count < 2) {
                                material->panel_commands[
                                    material->panel_command_count++] = candidate;
                            }
                        }
                    }
                    if (command) {
                        material->pixels = command->pixels;
                        material->width = command->width;
                        material->height = command->height;
                        material->stride = command->width;
                        memcpy(material->palette16, command->palette16,
                               sizeof(material->palette16));
                        material->palette_hash = command->palette_hash;
                        material->decoded_hash = command->decoded_hash;
                        material->palette_darkness = command->palette_darkness;
                        material->palette_light_receipt_hash =
                            command->palette_light_receipt_hash;
                        material->palette_transform_hash =
                            command->palette_transform_hash;
                        material->light_palette = command->light_palette;
                        material->rect_number = command->rect_number;
                        material->source_rect = (DM2_V1_ViewportRect){
                            command->rect_x, command->rect_y,
                            command->rect_width, command->rect_height };
                        material->geometry_hash = command->geometry_hash;
                        /* SKProject DRAW_DOOR obtains DOORS/entry/
                         * GDAT_IMG_COLORKEY_1 before its panel blit. Only
                         * the selected panel owns that datum. */
                        material->transparent_color =
                            kind == DM2_DOOR_MATERIAL_PANEL
                                ? (int)command->color_key
                                : DM2_COLOR_TRANSPARENT;
                        s->gdat_door_overlay_material_plan_consumed_count +=
                            kind == DM2_DOOR_MATERIAL_PANEL
                                ? material->panel_command_count : 1;
                    }
                    if (kind == DM2_DOOR_MATERIAL_PANEL) {
                        const int horizontal_split = door->door_state > 0u &&
                            door->door_state < 4u &&
                            door->door_opening_dir == 0u;
                        if ((horizontal_split && material->panel_command_count != 2) ||
                            (!horizontal_split && material->panel_command_count != 1)) {
                            dm2_v1_block_source_material(
                                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                            return;
                        }
                    }
                }
                if (kind == DM2_DOOR_MATERIAL_BUTTON &&
                    door->button_source_kind == 2 &&
                    (!material->pixels || material->width <= 0 ||
                     material->height <= 0)) {
                    (void)dm2_v1_fetch_viewport_local_material(
                        s, gdat_indices[kind], &material->pixels,
                        &material->width, &material->height,
                        &material->stride);
                }
                if (kind == DM2_DOOR_MATERIAL_BUTTON &&
                    door->button_source_kind == 2 && material->pixels &&
                    material->width > 0 && material->height > 0 &&
                    material->stride >= material->width) {
                    material->decoded_hash = dm2_v1_weather_pixels_hash(
                        material->pixels, material->width, material->height,
                        material->stride);
                }
                if (gdat_indices[kind] == 0 ||
                    ((!material->pixels || material->width <= 0 ||
                      material->height <= 0) &&
                     dm2_v1_fetch_viewport_local_material(
                        s, gdat_indices[kind], &material->pixels,
                        &material->width, &material->height,
                        &material->stride) != 0) ||
                    !material->pixels || material->width <= 0 ||
                    material->height <= 0 ||
                    !material->decoded_hash ||
                    dm2_v1_weather_pixels_hash(material->pixels,
                                               material->width,
                                               material->height,
                                               material->stride) !=
                        material->decoded_hash ||
                    (!material->palette_hash &&
                     (!s->active_asset_palette_ready ||
                      s->active_asset_palette_hash == 0u)) ||
                    (material->palette_hash &&
                     dm2_v1_weather_pixels_hash(material->palette16, 16, 1,
                                                16) != material->palette_hash) ||
                    (kind == DM2_DOOR_MATERIAL_BUTTON &&
                     door->button_source_kind == 2 &&
                     !dm2_v1_wall_button_receipt_matches(
                         s, door, material->width, material->height))) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                    return;
                }
                /* c_gui_vp.cpp::DM2_DRAW_DOOR may retry field zero with a
                 * nonzero source light palette. It is legal only after the
                 * plan's dt07/2 remap is bound to this exact c_light result. */
                if (kind == DM2_DOOR_MATERIAL_PANEL &&
                    material->light_palette != 0u &&
                    (!s->gdat_c_light_receipt_ready ||
                     material->palette_darkness > 64u ||
                     material->palette_light_receipt_hash !=
                         s->gdat_c_light_receipt_hash ||
                     material->palette_transform_hash == 0u)) {
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                        return;
                }
                if (kind == DM2_DOOR_MATERIAL_PANEL &&
                    door->panel_visible_rect.w > 0 &&
                    s->gdat_door_overlay_material_plan &&
                    (!material->geometry_hash || !material->rect_number ||
                     material->source_rect.w <= 0 ||
                     material->source_rect.h <= 0)) {
                    /* DRAW_DOOR's panel destination is a RAW4
                     * QUERY_BLIT_RECT result.  Do not retain the old
                     * bounded viewport rectangle when source M11 is active. */
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                    return;
                }
                if (!material->palette_hash) {
                    memcpy(material->palette16, s->active_asset_palette16,
                           sizeof(material->palette16));
                    material->palette_hash = s->active_asset_palette_hash;
                }
            }
        }
    }
    s->last_door_panel_asset_blit_valid = 0;
    s->last_door_ornate_asset_blit_valid = 0;
    s->last_door_destroyed_mask_asset_blit_valid = 0;
    s->last_door_frame_asset_blit_valid = 0;
    s->last_door_button_asset_blit_valid = 0;
    s->last_door_panel_asset_src_w = 0;
    s->last_door_panel_asset_src_h = 0;
    s->last_door_panel_asset_src_stride = 0;
    s->last_door_ornate_asset_src_w = 0;
    s->last_door_ornate_asset_src_h = 0;
    s->last_door_ornate_asset_src_stride = 0;
    s->last_door_destroyed_mask_asset_src_w = 0;
    s->last_door_destroyed_mask_asset_src_h = 0;
    s->last_door_destroyed_mask_asset_src_stride = 0;
    s->last_door_frame_asset_src_w = 0;
    s->last_door_frame_asset_src_h = 0;
    s->last_door_frame_asset_src_stride = 0;
    s->last_door_button_asset_src_w = 0;
    s->last_door_button_asset_src_h = 0;
    s->last_door_button_asset_src_stride = 0;
    memset(&s->last_door_panel_asset_blit, 0,
           sizeof(s->last_door_panel_asset_blit));
    memset(&s->last_door_ornate_asset_blit, 0,
           sizeof(s->last_door_ornate_asset_blit));
    memset(&s->last_door_destroyed_mask_asset_blit, 0,
           sizeof(s->last_door_destroyed_mask_asset_blit));
    memset(&s->last_door_frame_asset_blit, 0,
           sizeof(s->last_door_frame_asset_blit));
    memset(&s->last_door_button_asset_blit, 0,
           sizeof(s->last_door_button_asset_blit));

    /* Validate jamb receipts before painting any panel. DRAW_DOOR paints
     * the panel first, but an incomplete M11 transaction must remain atomic. */
    if (s->source_materials_required) {
        for (int i = 0; i < plan.door_count; ++i) {
            const DM2_V1_DoorRender *door = &plan.doors[i];
            if (door->button_source_kind == 2 && !door->door_gfx_admitted)
                continue;
            if (dm2_v1_viewport_door_m11_has_no_frames(
                    s->gdat_door_overlay_material_plan, door)) continue;
            for (int side = 0; side < 2; ++side) {
                const DM2_V1_GdatDoorOverlayM11Command *found = NULL;
                const int kind = side == 0 ? DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT
                                           : DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT;
                if (!door->side_frame_gdat_index[side]) continue;
                for (int j = 0; s->gdat_door_overlay_material_plan &&
                     j < s->gdat_door_overlay_material_plan->command_count; ++j) {
                    const DM2_V1_GdatDoorOverlayM11Command *c =
                        &s->gdat_door_overlay_material_plan->commands[j];
                    if (c->kind == kind && c->view_square == door->view_square &&
                        c->gdat_index == door->side_frame_gdat_index[side] &&
                        c->door_opening_dir == door->door_opening_dir &&
                        c->door_state == door->door_state &&
                        c->door_open_pct == door->door_open_pct) {
                        found = c;
                        break;
                    }
                }
                if (!found || !found->pixels || !found->width || !found->height ||
                    !found->source_width || !found->source_height ||
                    !found->rect_width || !found->rect_height ||
                    !found->geometry_hash || !found->decoded_hash ||
                    !found->palette_hash ||
                    found->source_x + found->source_width > found->width ||
                    found->source_y + found->source_height > found->height ||
                    dm2_v1_weather_pixels_hash(found->pixels, found->width,
                        found->height, found->width) != found->decoded_hash ||
                    dm2_v1_weather_pixels_hash(found->palette16, 16, 1, 16) !=
                        found->palette_hash || s->gdat_scene_colorkey > 0xffu) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                    return;
                }
            }
        }
    }
    for (int i = 0; i < plan.door_count; i++) {
        const DM2_V1_DoorRender *door = &plan.doors[i];
        const int custom_wall_button_only =
            s->source_materials_required &&
            door->button_source_kind == 2 && !door->door_gfx_admitted;
        DM2_V1_DoorRender source_door;
        const DM2_V1_DoorRender *render_door = door;
        int door_composed = 0;
        const int source_no_frames = s->source_materials_required &&
            dm2_v1_viewport_door_m11_has_no_frames(
                s->gdat_door_overlay_material_plan, door);
        int ornate_drawn_asset = 0;
        int destroyed_mask_drawn_asset = 0;
        int frame_drawn_asset = 0;
        int button_drawn_asset = 0;
        dm2_modern_tap_door(door, !custom_wall_button_only && !source_no_frames);
        const int player_tile_frames_first = door->source_pass == 20;
        const int center_frames_first = door->source_pass >= 0 &&
            (door->view_square == DM2_SQ_D0C || door->view_square == DM2_SQ_D1C ||
             door->view_square == DM2_SQ_D2C || door->view_square == DM2_SQ_D3C);
        const int split_side_frames = door->source_pass >= 0 &&
            (door->view_square == DM2_SQ_D3L || door->view_square == DM2_SQ_D3R);
        int top_field = -1, top_rect = 0;
        const int source_top = s->source_materials_required && door->source_pass >= 0 &&
            dm2_v1_viewport_door_top_frame_source(door->view_square, &top_field, &top_rect) &&
            door->frame_gdat_index == DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - top_field;

        /* DRAW_DOOR_TILE passes the initial frame flags in RG4.
         * DRAW_DOOR paints the top frame before the panel. */
        for (int phase = 0; phase <= 1; ++phase) {
        if (phase == 0 && source_top && !custom_wall_button_only && !source_no_frames) {
            const DM2_V1_GdatDoorOverlayM11Command *c = NULL;
            const DM2_V1_GdatDoorOverlayM11CommandPlan *p =
                s->gdat_door_overlay_material_plan;
            for (int j = 0; p && j < p->command_count; ++j) {
                if (p->commands[j].kind == DM2_V1_GDAT_DOOR_FRAME &&
                    p->commands[j].view_square == door->view_square &&
                    p->commands[j].gdat_index == door->frame_gdat_index) {
                    c = &p->commands[j];
                    break;
                }
            }
            if (!c || c->rect_number != top_rect || !c->geometry_hash ||
                !c->rect_width || !c->rect_height ||
                c->source_width != c->rect_width || c->source_height != c->rect_height ||
                c->source_x + c->source_width > c->width ||
                c->source_y + c->source_height > c->height) {
                dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                return;
            }
            if (c->direct_scene_palette && s->gdat_c_light_receipt_ready &&
                (!c->lit_palette256_hash ||
                 c->palette_light_receipt_hash != s->gdat_c_light_receipt_hash ||
                 c->lit_palette256_hash != dm2_v1_weather_pixels_hash(
                     c->lit_palette256, 256, 1, 256))) {
                dm2_v1_block_source_material(s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                return;
            }
            memcpy(s->active_asset_palette16, c->palette16, sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = c->palette_hash;
            s->active_asset_palette_ready = 1;
            dm2_modern_tap_cell(DM2_MODERN_DOOR_FRAME, door->skproject_cell);
            dm2_v1_blit_door_capture_mapped(s, vp, stride, c->rect_x, c->rect_y,
                c->rect_width, c->rect_height, c->pixels, c->source_x, c->source_y,
                c->source_width, c->source_height, c->width, (int)s->gdat_scene_colorkey,
                0, &s->gdat_material_palette_door_frame_consumed_count, replay,
                door->source_pass < 0 ? 20 : door->source_pass,
                c->direct_scene_palette && c->lit_palette256_hash
                    ? c->lit_palette256 : NULL);
            dm2_modern_tap_cell(DM2_MODERN_DOOR, door->skproject_cell);
            ++door_asset_count;
            frame_drawn_asset = 1;
            materials[i][DM2_DOOR_MATERIAL_FRAME].consumed = 1;
            s->last_door_frame_asset_blit_valid = 1;
            s->last_door_frame_asset_blit = (DM2_V1_DoorAssetBlit){
                c->gdat_index, {c->source_x, c->source_y, c->source_width, c->source_height},
                {c->rect_x, c->rect_y, c->rect_width, c->rect_height}, c->width,
                (int)s->gdat_scene_colorkey};
            s->last_door_frame_asset_src_w = c->width;
            s->last_door_frame_asset_src_h = c->height;
            s->last_door_frame_asset_src_stride = c->width;
        }
        if (phase == 1) {
        if (!custom_wall_button_only && s->source_materials_required &&
            door->panel_visible_rect.w > 0 &&
            door->panel_visible_rect.h > 0) {
            const DM2_V1_DoorMaterial *panel =
                &materials[i][DM2_DOOR_MATERIAL_PANEL];
            source_door = *door;
            source_door.panel_rect = panel->source_rect;
            /* The only admitted current geometry route is the closed panel;
             * partial opening/split-panel placement remains fail-closed. */
            source_door.panel_visible_rect = panel->source_rect;
            render_door = &source_door;
        }

        if (!custom_wall_button_only &&
            render_door->panel_visible_rect.w > 0 &&
            render_door->panel_visible_rect.h > 0) {
            const uint8_t *panel_pixels = NULL;
            int panel_w = 0;
            int panel_h = 0;
            int panel_stride = 0;
            int panel_drawn_asset = 0;
            const DM2_V1_DoorMaterial *source_panel =
                &materials[i][DM2_DOOR_MATERIAL_PANEL];
            uint8_t *composed = NULL;
            uint8_t direct_colours[256];
            int composed_w = 0, composed_h = 0, composed_key = -1;
            if (s->source_materials_required &&
                s->gdat_door_overlay_material_plan &&
                source_panel->panel_command_count > 0 &&
                (materials[i][DM2_DOOR_MATERIAL_ORNATE].required ||
                 materials[i][DM2_DOOR_MATERIAL_DESTROYED_MASK].required)) {
                const DM2_V1_GdatDoorOverlayM11Command *ornate = NULL;
                const DM2_V1_GdatDoorOverlayM11Command *mask = NULL;
                for (int j = 0;
                     j < s->gdat_door_overlay_material_plan->command_count;
                     ++j) {
                    const DM2_V1_GdatDoorOverlayM11Command *c =
                        &s->gdat_door_overlay_material_plan->commands[j];
                    if (c->view_square != door->view_square) continue;
                    if (c->kind == DM2_V1_GDAT_DOOR_OVERLAY_ORNATE) ornate = c;
                    if (c->kind == DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK)
                        mask = c;
                }
                composed = dm2_v1_compose_door_picture(
                    s, source_panel->panel_commands[0], ornate, mask,
                    &composed_w, &composed_h, &composed_key);
                for (int c = 0; c < 256; ++c) direct_colours[c] = (uint8_t)c;
            }
            door_composed = composed != NULL;
            const int horizontal_split = s->source_materials_required &&
                source_panel->panel_command_count == 2;
            if (horizontal_split) {
                int split_drawn = 0;
                for (int part = 0; part < source_panel->panel_command_count;
                     ++part) {
                    const DM2_V1_GdatDoorOverlayM11Command *command =
                        source_panel->panel_commands[part];
                    /* A linked RAW4 clip may completely hide one half.
                     * Its authenticated empty geometry consumes no pixels. */
                    if (command && command->geometry_hash && command->rect_number &&
                        command->rect_width == 0u && command->rect_height == 0u &&
                        command->source_width == 0u && command->source_height == 0u) {
                        ++split_drawn;
                        continue;
                    }
                    if (!command || !command->pixels || !command->decoded_hash ||
                        !command->palette_hash ||
                        (command->light_palette != 0u &&
                         (!s->gdat_c_light_receipt_ready ||
                          command->palette_darkness > 64u ||
                          command->palette_light_receipt_hash !=
                              s->gdat_c_light_receipt_hash ||
                          command->palette_transform_hash == 0u)) ||
                        command->source_width == 0u || command->source_height == 0u ||
                        command->source_x + command->source_width > command->width ||
                        command->source_y + command->source_height > command->height ||
                        command->rect_width == 0u || command->rect_height == 0u ||
                        dm2_v1_weather_pixels_hash(command->pixels,
                                                   command->width,
                                                   command->height,
                                                   command->width) !=
                            command->decoded_hash ||
                        dm2_v1_weather_pixels_hash(command->palette16, 16, 1,
                                                   16) != command->palette_hash) {
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                        free(composed);
                        return;
                    }
                    memcpy(s->active_asset_palette16, command->palette16,
                           sizeof(s->active_asset_palette16));
                    s->active_asset_palette_hash = command->palette_hash;
                    s->active_asset_palette_ready = 1;
                    dm2_v1_blit_door_capture_mapped(
                        s, vp, stride, command->rect_x, command->rect_y,
                        command->rect_width, command->rect_height,
                        composed ? composed : command->pixels,
                        composed ? command->source_x * composed_w /
                            command->width : command->source_x,
                        composed ? command->source_y * composed_h /
                            command->height : command->source_y,
                        composed ? command->source_width * composed_w /
                            command->width : command->source_width,
                        composed ? command->source_height * composed_h /
                            command->height : command->source_height,
                        composed ? composed_w : command->width,
                        composed ? composed_key : command->color_key, 0,
                        &s->gdat_sprite_palette_consumed_count, replay,
                        door->source_pass < 0 ? 20 : door->source_pass,
                        composed ? direct_colours :
                        command->direct_temp_palette && command->lit_palette256_hash
                            ? command->lit_palette256 : NULL);
                    ++split_drawn;
                    ++door_panel_asset_count;
                    s->last_door_panel_asset_blit_valid = 1;
                    s->last_door_panel_asset_blit = (DM2_V1_DoorAssetBlit){
                        command->gdat_index,
                        { (int)command->source_x, (int)command->source_y,
                          (int)command->source_width, (int)command->source_height },
                        { command->rect_x, command->rect_y,
                          command->rect_width, command->rect_height },
                        command->width, command->color_key };
                    s->last_door_panel_asset_src_w = command->width;
                    s->last_door_panel_asset_src_h = command->height;
                    s->last_door_panel_asset_src_stride = command->width;
                }
                if (split_drawn != 2) {
                    free(composed);
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                    return;
                }
                materials[i][DM2_DOOR_MATERIAL_PANEL].consumed = 1;
                panel_drawn_asset = 1;
            }
            if (!horizontal_split && s->source_materials_required) {
                const DM2_V1_DoorMaterial *material =
                    &materials[i][DM2_DOOR_MATERIAL_PANEL];
                panel_pixels = material->pixels;
                panel_w = material->width;
                panel_h = material->height;
                panel_stride = material->stride;
                memcpy(s->active_asset_palette16, material->palette16,
                       sizeof(s->active_asset_palette16));
                s->active_asset_palette_hash = material->palette_hash;
                s->active_asset_palette_ready = material->palette_hash != 0u;
            }
            if (!horizontal_split && ((s->source_materials_required && panel_pixels &&
                  panel_w > 0 && panel_h > 0) ||
                 (!s->source_materials_required && render_door->panel_gdat_index != 0 &&
                dm2_v1_fetch_viewport_local_material(s,
                                                      render_door->panel_gdat_index,
                                                      &panel_pixels,
                                                      &panel_w,
                                                      &panel_h,
                                                      &panel_stride) == 0 &&
                  panel_pixels && panel_w > 0 && panel_h > 0))) {
                DM2_V1_DoorAssetBlit blit;
                /* SKProject SKWINSPX/src/v5/skguivwp.cpp::DM2_DRAW_DOOR
                 * (4861-4878) selects the map-local DOORS image from the
                 * door record's DoorType. The render plan carries the image
                 * selected from an authenticated DB0 root in
                 * panel_gdat_index; unrecorded compatibility panels use the
                 * square-specific source field. */
                if (dm2_v1_viewport_door_panel_asset_blit(render_door,
                                                          panel_w,
                                                          panel_h,
                                                          panel_stride,
                                                          &blit)) {
                    if (s->source_materials_required) {
                        blit.transparent_color =
                            materials[i][DM2_DOOR_MATERIAL_PANEL]
                                .transparent_color;
                    }
                    const DM2_V1_GdatDoorOverlayM11Command *panel_command =
                        s->source_materials_required
                            ? materials[i][DM2_DOOR_MATERIAL_PANEL].panel_commands[0]
                            : NULL;
                    if (panel_command && panel_command->source_width != 0u &&
                        panel_command->source_height != 0u &&
                        panel_command->width == panel_w &&
                        panel_command->height == panel_h) {
                        /* QUERY_BLIT_RECT clips the picture (SKULLWIN
                         * c_image.cpp:229-260); it does not squeeze it. */
                        blit.src_rect = (DM2_V1_ViewportRect){
                            panel_command->source_x, panel_command->source_y,
                            panel_command->source_width,
                            panel_command->source_height };
                    }
                    dm2_v1_blit_door_capture_mapped(
                        s, vp,
                        stride,
                        blit.dst_rect.x,
                        blit.dst_rect.y,
                        blit.dst_rect.w,
                        blit.dst_rect.h,
                        composed ? composed : panel_pixels,
                        composed ? blit.src_rect.x * composed_w / panel_w
                                 : blit.src_rect.x,
                        composed ? blit.src_rect.y * composed_h / panel_h
                                 : blit.src_rect.y,
                        composed ? blit.src_rect.w * composed_w / panel_w
                                 : blit.src_rect.w,
                        composed ? blit.src_rect.h * composed_h / panel_h
                                 : blit.src_rect.h,
                        composed ? composed_w : blit.src_stride,
                        composed ? composed_key : blit.transparent_color,
                        0,
                        &s->gdat_sprite_palette_consumed_count, replay,
                        door->source_pass < 0 ? 20 : door->source_pass,
                        composed ? direct_colours :
                        panel_command && panel_command->direct_temp_palette &&
                            panel_command->lit_palette256_hash
                            ? panel_command->lit_palette256 : NULL);
                    ++door_panel_asset_count;
                    s->last_door_panel_asset_blit_valid = 1;
                    s->last_door_panel_asset_blit = blit;
                    s->last_door_panel_asset_src_w = panel_w;
                    s->last_door_panel_asset_src_h = panel_h;
                    s->last_door_panel_asset_src_stride =
                        panel_stride > 0 ? panel_stride : panel_w;
                    panel_drawn_asset = 1;
                    if (s->source_materials_required) {
                        materials[i][DM2_DOOR_MATERIAL_PANEL].consumed = 1;
                    }
                }
            }
            free(composed);
            if (!panel_drawn_asset) {
                /* DRAW_DOOR resolves the selected DOORS image before it
                 * paints a panel.  Never replace a missing GDAT panel with
                 * a generated rectangle. */
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
            }
        }
        if (!custom_wall_button_only) {
            const int overlay_indices[2] = {
                door->ornate_gdat_index,
                door->destroyed_mask_gdat_index
            };
            for (int overlay_i = 0; overlay_i < 2; ++overlay_i) {
                const uint8_t *overlay_pixels = NULL;
                int overlay_w = 0;
                int overlay_h = 0;
                int overlay_stride = 0;
                const int material_kind = overlay_i == 0
                    ? DM2_DOOR_MATERIAL_ORNATE
                    : DM2_DOOR_MATERIAL_DESTROYED_MASK;
                if (door->door_state == 0u) {
                    /* DRAW_DOOR (SKWINSPX/src/v4/skguidrw.cpp:5057) draws
                     * neither the panel nor what is painted on it while the
                     * door is open. */
                    materials[i][material_kind].consumed = 1;
                    continue;
                }
                if (s->source_materials_required &&
                    materials[i][material_kind].required) {
                    const DM2_V1_DoorMaterial *material =
                        &materials[i][material_kind];
                    overlay_pixels = material->pixels;
                    overlay_w = material->width;
                    overlay_h = material->height;
                    overlay_stride = material->stride;
                    memcpy(s->active_asset_palette16, material->palette16,
                           sizeof(s->active_asset_palette16));
                    s->active_asset_palette_hash = material->palette_hash;
                    s->active_asset_palette_ready = material->palette_hash != 0u;
                }
                if (((s->source_materials_required && overlay_pixels &&
                      overlay_w > 0 && overlay_h > 0) ||
                     (!s->source_materials_required && overlay_indices[overlay_i] != 0 &&
                    render_door->panel_rect.w > 0 && render_door->panel_rect.h > 0 &&
                    dm2_v1_fetch_viewport_local_material(
                        s, overlay_indices[overlay_i], &overlay_pixels,
                        &overlay_w, &overlay_h, &overlay_stride) == 0 &&
                      overlay_pixels && overlay_w > 0 && overlay_h > 0))) {
                    DM2_V1_DoorAssetBlit blit;
                    if (dm2_v1_viewport_full_rect_asset_blit(
                            overlay_indices[overlay_i],
                            &render_door->panel_rect,
                            overlay_w,
                            overlay_h,
                            overlay_stride,
                            &blit)) {
                        /* skproject/SKULLWIN/c_gui_vp.cpp DM2_DRAW_DOOR
                         * draws ornate and destroyed-door overlays through
                         * the active GDAT palette just like the base door
                         * panel.  Keeping these pixels on the raw blitter
                         * made real logical indices bypass dtPalette16. */
                        const DM2_V1_GdatDoorOverlayM11Command *overlay_command = NULL;
                        const DM2_V1_GdatDoorOverlayM11CommandPlan *overlay =
                            s->gdat_door_overlay_material_plan;
                        for (int j = 0; overlay && j < overlay->command_count; ++j) {
                            const DM2_V1_GdatDoorOverlayM11Command *c = &overlay->commands[j];
                            if (c->kind == (overlay_i == 0 ? DM2_V1_GDAT_DOOR_OVERLAY_ORNATE
                                    : DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK) &&
                                c->view_square == door->view_square &&
                                c->gdat_index == overlay_indices[overlay_i]) {
                                overlay_command = c;
                                break;
                            }
                        }
                        if (!door_composed)
                            dm2_v1_blit_door_capture_mapped(
                            s, vp,
                            stride,
                            blit.dst_rect.x,
                            blit.dst_rect.y,
                            blit.dst_rect.w,
                            blit.dst_rect.h,
                            overlay_pixels,
                            blit.src_rect.x,
                            blit.src_rect.y,
                            blit.src_rect.w,
                            blit.src_rect.h,
                            blit.src_stride,
                            blit.transparent_color, 0,
                            &s->gdat_sprite_palette_consumed_count, replay,
                            door->source_pass < 0 ? 20 : door->source_pass,
                            overlay_command && overlay_command->direct_temp_palette &&
                                overlay_command->lit_palette256_hash
                                ? overlay_command->lit_palette256 : NULL);
                        ++door_overlay_asset_count;
                        if (s->source_materials_required) {
                            materials[i][material_kind].consumed = 1;
                        }
                        if (overlay_i == 0) {
                            ornate_drawn_asset = 1;
                            s->last_door_ornate_asset_blit_valid = 1;
                            s->last_door_ornate_asset_blit = blit;
                            s->last_door_ornate_asset_src_w = overlay_w;
                            s->last_door_ornate_asset_src_h = overlay_h;
                            s->last_door_ornate_asset_src_stride =
                                overlay_stride > 0 ? overlay_stride :
                                                     overlay_w;
                        } else {
                            destroyed_mask_drawn_asset = 1;
                            s->last_door_destroyed_mask_asset_blit_valid = 1;
                            s->last_door_destroyed_mask_asset_blit = blit;
                            s->last_door_destroyed_mask_asset_src_w =
                                overlay_w;
                            s->last_door_destroyed_mask_asset_src_h =
                                overlay_h;
                            s->last_door_destroyed_mask_asset_src_stride =
                                overlay_stride > 0 ? overlay_stride :
                                                     overlay_w;
                        }
                    }
                }
                if (overlay_indices[overlay_i] != 0 &&
                    s->source_materials_required &&
                    ((overlay_i == 0 &&
                      !ornate_drawn_asset) ||
                     (overlay_i == 1 &&
                      !destroyed_mask_drawn_asset))) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                }
            }
        }
        }
        /* SKULLWIN/c_gui_vp.cpp::DM2_DRAW_DOOR also calls
         * DM2_DRAW_DOOR_FRAMES after the panel when its rear-frame flags
         * are set. The player-tile call uses the pre-panel pass. */
        if (split_side_frames ||
            phase == (player_tile_frames_first || center_frames_first ? 0 : 1)) {
        if (!custom_wall_button_only && !source_no_frames &&
            !source_top &&
            door->frame_gdat_index != 0 &&
            door->frame_rect.w > 0 &&
            door->frame_rect.h > 0) {
            const uint8_t *door_pixels = NULL;
            int door_w = 0;
            int door_h = 0;
            int door_stride = 0;

            if (s->source_materials_required) {
                const DM2_V1_DoorMaterial *material =
                    &materials[i][DM2_DOOR_MATERIAL_FRAME];
                door_pixels = material->pixels;
                door_w = material->width;
                door_h = material->height;
                door_stride = material->stride;
                memcpy(s->active_asset_palette16, material->palette16,
                       sizeof(s->active_asset_palette16));
                s->active_asset_palette_hash = material->palette_hash;
                s->active_asset_palette_ready = material->palette_hash != 0u;
            }
            if (((s->source_materials_required && door_pixels && door_w > 0 &&
                  door_h > 0) ||
                 (!s->source_materials_required && door->frame_gdat_index != 0 &&
                dm2_v1_fetch_viewport_local_material(s,
                                                      door->frame_gdat_index,
                                                      &door_pixels,
                                                      &door_w,
                                                      &door_h,
                                                      &door_stride) == 0 &&
                  door_pixels && door_w > 0 && door_h > 0))) {
                DM2_V1_DoorAssetBlit blit;
                /* skproject GRAPHICSSET fields 0x06/0x07/0x09 are the
                 * first boot-bound door-frame images for front, D1C and D2C.
                 * This pass scales them into the current bounded DM2 frame
                 * rectangles; exact DRAW_DUNGEON_GRAPHIC offsets remain open. */
                if (dm2_v1_viewport_door_frame_asset_blit(door,
                                                          door_w,
                                                          door_h,
                                                          door_stride,
                                                          &blit)) {
                    dm2_modern_tap_cell(DM2_MODERN_DOOR_FRAME, door->skproject_cell);
                    dm2_v1_blit_door_capture(
                        s, vp,
                        stride,
                        blit.dst_rect.x,
                        blit.dst_rect.y,
                        blit.dst_rect.w,
                        blit.dst_rect.h,
                        door_pixels,
                        blit.src_rect.x,
                        blit.src_rect.y,
                        blit.src_rect.w,
                        blit.src_rect.h,
                        blit.src_stride,
                        blit.transparent_color, 0,
                        &s->gdat_material_palette_door_frame_consumed_count, replay, door->source_pass < 0 ? 20 : door->source_pass);
                    dm2_modern_tap_cell(DM2_MODERN_DOOR, door->skproject_cell);
                    ++door_asset_count;
                    s->last_door_frame_asset_blit_valid = 1;
                    s->last_door_frame_asset_blit = blit;
                    s->last_door_frame_asset_src_w = door_w;
                    s->last_door_frame_asset_src_h = door_h;
                    s->last_door_frame_asset_src_stride =
                        door_stride > 0 ? door_stride : door_w;
                    frame_drawn_asset = 1;
                    if (s->source_materials_required) {
                        materials[i][DM2_DOOR_MATERIAL_FRAME].consumed = 1;
                    }
                }
            }
            if (s->source_materials_required &&
                !frame_drawn_asset) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
            }
        }
        /* SKProject DRAW_DOOR_FRAMES draws its left and right GRAPHICSSET
         * jambs through distinct QUERY_TEMP_PICST calls.  Their RAW4
         * destinations, image offsets, mirror state and local palettes are
         * carried by the M11 door command; never reuse the bounded wall-frame
         * rectangle for this route. */
        if (!custom_wall_button_only && s->source_materials_required &&
            !source_no_frames) {
            for (int side = 0; side < 2; ++side) {
                const int kind = side == 0
                    ? DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT
                    : DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT;
                const DM2_V1_GdatDoorOverlayM11Command *command = NULL;
                const int wanted_gdat = door->side_frame_gdat_index[side];

                /* DRAW_DOOR_TILE passes flags 2/4 in opposite passes for
                 * cells 12 and 13. DRAW_DOOR_FRAMES draws left on bit 2. */
                if (split_side_frames &&
                    phase != (side == (door->view_square == DM2_SQ_D3L ? 0 : 1) ? 0 : 1))
                    continue;
                if (wanted_gdat == 0) continue;
                if (!s->gdat_door_overlay_material_plan ||
                    s->gdat_scene_colorkey > 0xffu) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                    return;
                }
                for (int j = 0;
                     j < s->gdat_door_overlay_material_plan->command_count;
                     ++j) {
                    const DM2_V1_GdatDoorOverlayM11Command *candidate =
                        &s->gdat_door_overlay_material_plan->commands[j];
                    if (candidate->kind == kind &&
                        candidate->view_square == door->view_square &&
                        candidate->gdat_index == wanted_gdat &&
                        candidate->door_opening_dir == door->door_opening_dir &&
                        candidate->door_state == door->door_state &&
                        candidate->door_open_pct == door->door_open_pct) {
                        command = candidate;
                        break;
                    }
                }
                if (!command || !command->pixels || command->width == 0u ||
                    command->height == 0u || command->source_width == 0u ||
                    command->source_height == 0u || command->rect_width == 0u ||
                    command->rect_height == 0u || !command->geometry_hash ||
                    !command->decoded_hash || !command->palette_hash ||
                    command->source_x + command->source_width > command->width ||
                    command->source_y + command->source_height > command->height ||
                    dm2_v1_weather_pixels_hash(command->pixels,
                                               command->width, command->height,
                                               command->width) !=
                        command->decoded_hash ||
                    dm2_v1_weather_pixels_hash(command->palette16, 16, 1, 16) !=
                        command->palette_hash) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
                    return;
                }
                memcpy(s->active_asset_palette16, command->palette16,
                       sizeof(s->active_asset_palette16));
                s->active_asset_palette_hash = command->palette_hash;
                s->active_asset_palette_ready = 1;
                dm2_modern_tap_cell(DM2_MODERN_DOOR_FRAME, door->skproject_cell);
                dm2_v1_blit_door_capture_mapped(
                    s, vp, stride, command->rect_x, command->rect_y,
                    command->rect_width, command->rect_height,
                    command->pixels, command->source_x, command->source_y,
                    command->source_width, command->source_height,
                    command->width, (int)s->gdat_scene_colorkey,
                    command->mirror_flip,
                    &s->gdat_material_palette_door_frame_consumed_count, replay,
                    door->source_pass < 0 ? 20 : door->source_pass,
                    command->direct_temp_palette && command->lit_palette256_hash
                        ? command->lit_palette256 : NULL);
                dm2_modern_tap_cell(DM2_MODERN_DOOR, door->skproject_cell);
                ++s->gdat_door_overlay_material_plan_consumed_count;
                ++door_asset_count;
            }
        }
        if (!split_side_frames || phase == 1) {
            /* The outermost doors live in the second table of squares. */
            const DM2_V1_SourceImageRender *button =
                &(door->view_square < DM2_SQ_COUNT
                      ? &s->squares[door->view_square]
                      : &s->outer_wall_ornament_squares[
                            door->view_square - DM2_SQ_COUNT])
                     ->door_side_button;
            if (button->valid &&
                dm2_v1_draw_source_image_captured(s, button, replay,
                                                  door->source_pass) &&
                s->source_materials_required)
                dm2_v1_viewport_append_source_door_button_target(
                    s, door, &button->dst_rect);
        }
        if ((!split_side_frames || phase == 1) && door->button_gdat_index != 0 &&
            door->button_rect.w > 0 && door->button_rect.h > 0) {
            const uint8_t *button_pixels = NULL;
            int button_w = 0;
            int button_h = 0;
            int button_stride = 0;
            int wall_button_material_bound =
                door->button_source_kind != 2;
            const int direct_g1_wall_button_material =
                door->button_source_kind == 2 &&
                s->g1_scene_wall_button_material_ready &&
                s->g1_scene_wall_button_material_pixels &&
                s->g1_scene_wall_button_material_pixel_hash != 0u &&
                s->g1_scene_wall_button_material_raw_bytes &&
                s->g1_scene_wall_button_material_raw_byte_count != 0u &&
                s->g1_scene_wall_button_material_raw_hash != 0u &&
                s->g1_scene_wall_button_material_receipt_hash != 0u &&
                door->button_gdat_index ==
                    s->g1_scene_wall_button_material_gdat_index &&
                door->wall_button_index ==
                    s->g1_scene_wall_button_material_wall_gfx_index &&
                door->wall_button_field ==
                    s->g1_scene_wall_button_material_field &&
                door->wall_button_x ==
                    s->g1_scene_wall_button_material_map_x &&
                door->wall_button_y ==
                    s->g1_scene_wall_button_material_map_y &&
                door->wall_button_object_id ==
                    s->g1_scene_wall_button_material_object_id;

            /* skproject DRAW_DEFAULT_DOOR_BUTTON reaches the custom button
             * through the current WALL_GFX owner. Do not let the generic
             * view-square helper pick a same-numbered GDAT image unless the
             * direct DB2/DB3 receipt proves that ownership. */
            if (direct_g1_wall_button_material) {
                button_pixels = s->g1_scene_wall_button_material_pixels;
                button_w = s->g1_scene_wall_button_material_width;
                button_h = s->g1_scene_wall_button_material_height;
                button_stride = s->g1_scene_wall_button_material_stride;
                memcpy(s->active_asset_palette16,
                       s->g1_scene_wall_button_material_palette16,
                       sizeof(s->active_asset_palette16));
                s->active_asset_palette_hash =
                    s->g1_scene_wall_button_material_palette_hash;
                s->active_asset_palette_ready = 1;
            } else if (s->source_materials_required) {
                /* Custom buttons are preloaded above from their exact packed
                 * WALL_GFX field-1 key. They share this source-owned local
                 * material slot with normal buttons so M11 never queries it
                 * a second time. */
                const DM2_V1_DoorMaterial *material =
                    &materials[i][DM2_DOOR_MATERIAL_BUTTON];
                button_pixels = material->pixels;
                button_w = material->width;
                button_h = material->height;
                button_stride = material->stride;
                memcpy(s->active_asset_palette16, material->palette16,
                       sizeof(s->active_asset_palette16));
                s->active_asset_palette_hash = material->palette_hash;
                s->active_asset_palette_ready = material->palette_hash != 0u;
            }
            if (direct_g1_wall_button_material ||
                (s->source_materials_required && button_pixels &&
                 button_w > 0 && button_h > 0) ||
                (!s->source_materials_required &&
                 dm2_v1_fetch_viewport_local_material(
                     s, door->button_gdat_index, &button_pixels, &button_w,
                     &button_h, &button_stride) == 0 &&
                 button_pixels && button_w > 0 && button_h > 0)) {
                DM2_V1_DoorAssetBlit blit;
                if (door->button_source_kind == 2) {
                    /* The palette query belongs to this exact image fetch,
                     * so match only after it has populated the active IMG3
                     * palette receipt. */
                    wall_button_material_bound =
                        dm2_v1_wall_button_receipt_matches(
                            s, door, button_w, button_h);
                }
                /* skproject SKWIN/SkWinCore.cpp DRAW_DEFAULT_DOOR_BUTTON
                 * lines ~46243-46264 renders both default door buttons and
                 * custom wall-gfx buttons through the same rectno path. Exact
                 * viewport-cell placement is isolated in
                 * dm2_v1_viewport_door_button_rect_for_square(). */
                if ((!s->source_materials_required ||
                     wall_button_material_bound) &&
                    dm2_v1_viewport_door_button_asset_blit(door,
                                                           button_w,
                                                           button_h,
                                                           button_stride,
                                                           &blit)) {
                    const DM2_V1_GdatDoorOverlayM11Command *button_command = NULL;
                    const DM2_V1_GdatDoorOverlayM11CommandPlan *overlay =
                        s->gdat_door_overlay_material_plan;
                    for (int j = 0; door->button_source_kind == 1 && overlay &&
                         j < overlay->command_count; ++j) {
                        const DM2_V1_GdatDoorOverlayM11Command *c = &overlay->commands[j];
                        if (c->kind == DM2_V1_GDAT_DOOR_BUTTON &&
                            c->view_square == door->view_square &&
                            c->gdat_index == door->button_gdat_index) {
                            button_command = c;
                            break;
                        }
                    }
                    if (door->button_source_kind == 1 &&
                        s->source_materials_required) {
                        const DM2_V1_ViewportRect whole = {
                            0, 0, blit.dst_rect.w, blit.dst_rect.h };
                        dm2_v1_set_blit_stretch(s, &whole, button_w, button_h);
                    }
                    dm2_v1_blit_door_capture_mapped(
                        s, vp,
                        stride,
                        blit.dst_rect.x,
                        blit.dst_rect.y,
                        blit.dst_rect.w,
                        blit.dst_rect.h,
                        button_pixels,
                        blit.src_rect.x,
                        blit.src_rect.y,
                        blit.src_rect.w,
                        blit.src_rect.h,
                        blit.src_stride,
                        blit.transparent_color,
                        0,
                        &s->gdat_sprite_palette_consumed_count, replay,
                        door->source_pass < 0 ? 20 : door->source_pass,
                        button_command && button_command->direct_temp_palette &&
                            button_command->lit_palette256_hash
                            ? button_command->lit_palette256 : NULL);
                    ++door_button_asset_count;
                    s->last_door_button_asset_blit_valid = 1;
                    s->last_door_button_asset_blit = blit;
                    s->last_door_button_asset_src_w = button_w;
                    s->last_door_button_asset_src_h = button_h;
                    s->last_door_button_asset_src_stride =
                        button_stride > 0 ? button_stride : button_w;
                    button_drawn_asset = 1;
                    if (s->source_materials_required) {
                        dm2_v1_viewport_append_source_door_button_target(
                            s, door, &blit.dst_rect);
                    }
                    if (s->source_materials_required) {
                        materials[i][DM2_DOOR_MATERIAL_BUTTON].consumed = 1;
                    }
                    if (direct_g1_wall_button_material) {
                        ++s->g1_scene_wall_button_material_consumed_count;
                    }
                }
            }
            if (s->source_materials_required &&
                (!wall_button_material_bound || !button_drawn_asset)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
            }
        }
        }
        }
    }
    if (s->source_materials_required) {
        for (int kind = 0; kind < DM2_DOOR_MATERIAL_COUNT; ++kind) {
            int complete = 1;
            for (int i = 0; i < plan.door_count; ++i) {
                const DM2_V1_DoorMaterial *material = &materials[i][kind];
                if (material->required && !material->consumed) {
                    complete = 0;
                    break;
                }
            }
            if ((s->last_door_material_required_mask &
                 (uint8_t)(1u << (unsigned)kind)) != 0u && complete) {
                s->last_door_material_consumed_mask |=
                    (uint8_t)(1u << (unsigned)kind);
            }
        }
        if (s->last_door_material_required_mask !=
            s->last_door_material_consumed_mask) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
            return;
        }
    }
    s->asset_door_panel_drawn_count += door_panel_asset_count;
    s->asset_door_overlay_drawn_count += door_overlay_asset_count;
    s->asset_door_frame_drawn_count += door_asset_count;
    s->asset_door_button_drawn_count += door_button_asset_count;
}

void dm2_v1_render_doors(DM2_V1_ViewportState *s)
{
    dm2_v1_render_doors_with_stair_capture(s, NULL);
}

/* ── Creatures ───────────────────────────────────────────────────── */

/* SKULLWIN/c_gui_vp.cpp:4204-4230: DM2_QUERY_CREATURE_PICST has chosen the
 * picture and its place. Draw it, then what lies on a table. */
static int dm2_v1_render_creature_picture(DM2_V1_ViewportState *s,
                                          const DM2_V1_CreatureRender *c,
                                          int draw_order,
                                          int fallback_after_walls)
{
    const DM2_CreatureSprite *sprite = &s->creatures[c->creature_index];
    const DM2_V1_SourceImageRender *image = &sprite->picture;
    DM2_V1_CreatureAssetBlit blit;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *pixels;
    int source_pass, width = 0, height = 0;

    if (!dm2_v1_draw_source_image(s, image, -1)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_CREATURE);
        return 0;
    }
    memset(&blit, 0, sizeof(blit));
    blit.gdat_index = c->gdat_index;
    blit.frame_x = image->src_rect.x;
    blit.frame_y = image->src_rect.y;
    blit.frame_w = image->src_rect.w;
    blit.frame_h = image->src_rect.h;
    blit.dst_rect = image->dst_rect;
    blit.src_stride = image->width;
    blit.transparent_color = (int)image->colorkey;
    blit.flip_mirror = image->mirror_flip;
    blit.draw_order = draw_order;
    blit.source_pass = -1;
    if (dm2_v1_indoor_creature_draw_key(s, c, &source_pass, NULL))
        blit.source_pass = source_pass;
    else if (fallback_after_walls)
        blit.source_pass = 21;
    /* skevents.cpp:1345-1387: the creature right in front can be hit. */
    if (c->map_x == s->party_x +
            (s->party_dir == 1 ? 1 : s->party_dir == 3 ? -1 : 0) &&
        c->map_y == s->party_y +
            (s->party_dir == 2 ? 1 : s->party_dir == 0 ? -1 : 0)) {
        pixels = dm2_v1_asset_load_image_field(
            s->asset_loader, image->category, image->index, image->field,
            &width, &height, &format);
        if (pixels && width == image->width && height == image->height)
            dm2_v1_viewport_append_source_creature_target(
                s, sprite, &blit, pixels, width);
        dm2_v1_asset_free_pixels(pixels);
    }
    ++s->asset_creature_drawn_count;
    s->last_creature_asset_blit_valid = 1;
    s->last_creature_asset_render = *c;
    s->last_creature_asset_blit = blit;
    s->last_creature_asset_src_w = image->width;
    s->last_creature_asset_src_h = image->height;
    s->last_creature_asset_src_stride = image->width;
    if (s->creature_material_drawn_count < DM2_MAX_CREATURES_PER_SQ) {
        s->creature_material_blits[s->creature_material_drawn_count] = blit;
        s->creature_material_gdat_indices[
            s->creature_material_drawn_count++] = c->gdat_index;
    } else {
        s->creature_material_blit_overflow = 1;
    }
    /* skguidrw.cpp:4838-4841: DRAW_ITEMS_WITHIN_OBJECT. */
    for (int t = 0; t < s->table_item_count; ++t)
        if (s->table_items[t].map_x == c->map_x &&
            s->table_items[t].map_y == c->map_y &&
            !s->table_items[t].hidden)
            (void)dm2_v1_draw_source_image(
                s, &s->table_items[t].image, DM2_COLOR_TRANSPARENT);
    return 1;
}

static int dm2_v1_render_creature_row(DM2_V1_ViewportState *s,
                                     const DM2_V1_CreatureRender *c,
                                     int i, int fallback_after_walls)
{
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;
    int drawn_asset = 0;

        dm2_modern_tap_map(s, DM2_MODERN_CREATURE, c->map_x, c->map_y);
        if (c->creature_index >= 0 && c->creature_index < s->creature_count)
            dm2_modern_tap_creature(s, &s->creatures[c->creature_index]);
        s->last_creature_render_valid = 1;
        s->last_creature_render = *c;
        s->last_creature_draw_order = i;

        if (c->creature_index >= 0 && c->creature_index < s->creature_count &&
            s->creatures[c->creature_index].picture.valid)
            return dm2_v1_render_creature_picture(s, c, i, fallback_after_walls);
        {
            const uint8_t *pixels = NULL;
            int src_w = 0;
            int src_h = 0;
            int src_stride = 0;
            const int direct_g1_scene_material =
                c->source_kind == 2 &&
                s->g1_scene_creature_material_ready &&
                s->g1_scene_creature_material_pixels &&
                s->g1_scene_creature_material_pixel_hash != 0u &&
                c->map_x == s->g1_scene_creature_material_map_x &&
                c->map_y == s->g1_scene_creature_material_map_y &&
                c->creature_type == s->g1_scene_creature_material_type &&
                c->gdat_index == s->g1_scene_creature_material_gdat_index;
            if (direct_g1_scene_material) {
                /* c_map owns QUERY_DUNGEON_MAP_CHIP_PICT before c_gui_vp
                 * draws it.  M10 consumes that bounded handoff directly;
                 * querying the provider again could swap GDAT bytes mid-frame. */
                pixels = s->g1_scene_creature_material_pixels;
                src_w = s->g1_scene_creature_material_width;
                src_h = s->g1_scene_creature_material_height;
                src_stride = s->g1_scene_creature_material_stride;
                memcpy(s->active_asset_palette16,
                       s->g1_scene_creature_material_palette16,
                       sizeof(s->active_asset_palette16));
                s->active_asset_palette_hash =
                    s->g1_scene_creature_material_palette_hash;
                s->active_asset_palette_ready = 1;
            }
            if ((direct_g1_scene_material ||
                 (c->gdat_index != 0 &&
                  dm2_v1_fetch_viewport_local_material(
                      s, c->gdat_index, &pixels, &src_w, &src_h,
                      &src_stride) == 0)) &&
                pixels && src_w > 0 && src_h > 0) {
                DM2_V1_CreatureAssetBlit blit;
                if (c->source_v5_field) {
                    /* The FB/FC/FD V5 field has its own decoded-image and
                     * palette evidence; the F9 map-chip instance receipt
                     * does not apply to it. */
                    if (!s->g1_creature_v5_materials ||
                        !dm2_v1_g1_creature_v5_material_matches(
                            s->g1_creature_v5_materials,
                            c->object_id, c->map_x, c->map_y,
                            c->creature_type,
                            (int)(DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE -
                                  c->gdat_index) &
                                DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_MASK,
                            src_w, src_h,
                            s->active_asset_palette_hash,
                            dm2_v1_viewport_indexed_pixel_hash(
                                pixels, src_w, src_h, src_stride))) {
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_CREATURE);
                        return 0;
                    }
                } else if (c->source_kind == 2 &&
                    (!s->g1_creature_map_chip_materials ||
                     !dm2_v1_g1_creature_map_chip_matches_decoded_instance(
                        s->g1_creature_map_chip_materials,
                        c->object_id, c->map_x, c->map_y,
                        c->direction,
                        c->creature_type, src_w, src_h,
                        s->active_asset_palette_hash))) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_CREATURE);
                    return 0;
                }
                if (c->source_kind == 2 &&
                    s->g1_scene_creature_material_ready &&
                    c->map_x == s->g1_scene_creature_material_map_x &&
                    c->map_y == s->g1_scene_creature_material_map_y &&
                    (c->creature_type != s->g1_scene_creature_material_type ||
                     c->gdat_index != s->g1_scene_creature_material_gdat_index ||
                     src_w != s->g1_scene_creature_material_width ||
                     src_h != s->g1_scene_creature_material_height ||
                     src_stride != s->g1_scene_creature_material_stride ||
                     (s->g1_scene_creature_material_pixels &&
                      dm2_v1_viewport_indexed_pixel_hash(
                          pixels, src_w, src_h, src_stride) !=
                          s->g1_scene_creature_material_pixel_hash) ||
                     s->active_asset_palette_hash !=
                         s->g1_scene_creature_material_palette_hash)) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_CREATURE);
                    return 0;
                }
                if (dm2_v1_viewport_creature_asset_blit(c,
                                                        src_w,
                                                        src_h,
                                                        src_stride,
                                                        s->party_dir,
                                                        &blit)) {
                    int source_pass;
                    if (dm2_v1_indoor_creature_draw_key(
                            s, c, &source_pass, NULL))
                        blit.source_pass = source_pass;
                    else if (fallback_after_walls)
                        /* The combined V1 scheduler draws unproven rows
                         * after all 21 wall traversal passes. */
                        blit.source_pass = 21;
                    {
                    uint8_t lit[256];
                    dm2_v1_blit_scaled_material_bitmap_region_mapped(
                        s, vp,
                        stride,
                        blit.dst_rect.x,
                        blit.dst_rect.y,
                        blit.dst_rect.w,
                        blit.dst_rect.h,
                        pixels,
                        blit.frame_x,
                        blit.frame_y,
                        blit.frame_w,
                        blit.frame_h,
                        blit.src_stride,
                        blit.transparent_color,
                        blit.flip_mirror,
                        &s->gdat_sprite_palette_consumed_count,
                        dm2_v1_lit_active_palette(s,
                            dm2_v1_object_light_distance(
                                s, c->map_x, c->map_y, c->depth),
                            blit.transparent_color, lit));
                    }
                    /* skevents.cpp:1345-1387 identifies the target as front
                     * view slot 3. Firestaff's projection depth is forward-1,
                     * so that same front tile is depth 0 here. */
                    if (c->source_kind == 2 && c->depth == 0 &&
                        c->map_x == s->party_x +
                            (s->party_dir == 1 ? 1 : s->party_dir == 3 ? -1 : 0) &&
                        c->map_y == s->party_y +
                            (s->party_dir == 2 ? 1 : s->party_dir == 0 ? -1 : 0)) {
                        dm2_v1_viewport_append_source_creature_target(
                            s, &s->creatures[c->creature_index], &blit,
                            pixels, src_w);
                    }
                    ++s->asset_creature_drawn_count;
                    if (c->source_kind == 2 &&
                        s->g1_scene_creature_material_ready &&
                        c->map_x == s->g1_scene_creature_material_map_x &&
                        c->map_y == s->g1_scene_creature_material_map_y) {
                        ++s->g1_scene_creature_material_consumed_count;
                    }
                    s->last_creature_asset_blit_valid = 1;
                    s->last_creature_asset_render = *c;
                    s->last_creature_asset_blit = blit;
                    s->last_creature_asset_blit.draw_order = i;
                    s->last_creature_asset_src_w = src_w;
                    s->last_creature_asset_src_h = src_h;
                    s->last_creature_asset_src_stride =
                        src_stride > 0 ? src_stride : src_w;
                    if (s->creature_material_drawn_count <
                        DM2_MAX_CREATURES_PER_SQ) {
                        blit.draw_order = i;
                        s->creature_material_blits[
                            s->creature_material_drawn_count] = blit;
                        s->creature_material_gdat_indices[
                            s->creature_material_drawn_count++] =
                            c->gdat_index;
                    } else {
                        s->creature_material_blit_overflow = 1;
                    }
                    drawn_asset = 1;
                    /* skguidrw.cpp:4838-4841: DRAW_ITEMS_WITHIN_OBJECT. */
                    for (int t = 0; t < s->table_item_count; ++t) {
                        if (s->table_items[t].map_x == c->map_x &&
                            s->table_items[t].map_y == c->map_y &&
                            !s->table_items[t].hidden)
                            (void)dm2_v1_draw_source_image(
                                s, &s->table_items[t].image,
                                DM2_COLOR_TRANSPARENT);
                    }
                    if (c->rect14_applied) {
                        /* Count only a rendered source-selected row, not a
                         * parsed table or a speculative creature plan. */
                        ++s->gdat_interface_rect14_consumed_count;
                    }
                }
            }
        }
        if (!drawn_asset) {
            /* skproject DRAW_MAP_CHIP selects a GDAT bitmap.  A coloured
             * substitute would hide a missing source material and produce
             * graphics that the original cannot render. */
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_CREATURE);
            return 0;
        }

    return drawn_asset;
}

static void dm2_v1_reset_creature_render_receipts(DM2_V1_ViewportState *s)
{
    s->last_creature_asset_blit_valid = 0;
    s->last_creature_render_valid = 0;
    s->last_creature_draw_order = -1;
    memset(&s->last_creature_asset_render, 0,
           sizeof(s->last_creature_asset_render));
    memset(&s->last_creature_asset_blit, 0,
           sizeof(s->last_creature_asset_blit));
    memset(&s->last_creature_render, 0,
           sizeof(s->last_creature_render));
    s->last_creature_asset_src_w = 0;
    s->last_creature_asset_src_h = 0;
    s->last_creature_asset_src_stride = 0;
    s->creature_material_drawn_count = 0;
    s->creature_material_blit_overflow = 0;
    memset(s->creature_material_blits, 0,
           sizeof(s->creature_material_blits));
    memset(s->creature_material_gdat_indices, 0,
           sizeof(s->creature_material_gdat_indices));
}

void dm2_v1_render_creatures(DM2_V1_ViewportState *s)
{
    if (!s || !s->framebuffer) return;
    DM2_V1_CreatureRenderPlan plan;

    /* DM2 creature rendering:
     * skproject SKWIN/SkWinCore.cpp lines 10557-10619 routes creature
     * records through QUERY_DUNGEON_MAP_CHIP_PICT(cls1, cls2) before
     * DRAW_CHIP_OF_MAGIC_MAP. This pass asks the boot-owned asset provider
     * for that map-chip bitmap; missing GDAT material remains no-draw. */

    if (!dm2_v1_viewport_build_creature_render_plan(s, &plan)) {
        return;
    }
    dm2_v1_reset_creature_render_receipts(s);

    for (int i = 0; i < plan.creature_count; i++) {
        (void)dm2_v1_render_creature_row(s, &plan.creatures[i], i, 0);
    }
}

/* ── Items ─────────────────────────────────────────────────────────── */

static void dm2_v1_viewport_note_item_material(DM2_V1_ViewportState *s,
                                                int source_kind,
                                                int gdat_index)
{
    int i;

    if (!s || gdat_index == 0 || source_kind < 1 || source_kind > 3) return;
    i = s->item_material_drawn_count;
    if (i < 0 || i >= DM2_MAX_PRESENTED_ITEM_MATERIALS) return;
    s->item_material_gdat_indices[i] = gdat_index;
    s->item_material_source_kinds[i] = (uint8_t)source_kind;
    s->item_material_traces[i].source_kind = source_kind;
    s->item_material_traces[i].gdat_index = gdat_index;
    if (s->last_item_render_valid &&
        s->last_item_render.gdat_index == gdat_index) {
        s->item_material_traces[i].item_index =
            s->last_item_render.item_index;
        s->item_material_traces[i].object_id =
            s->last_item_render.object_id;
        s->item_material_traces[i].item_category =
            s->last_item_render.item_category;
        s->item_material_traces[i].item_type =
            s->last_item_render.item_type;
        s->item_material_traces[i].frame_index =
            s->last_item_render.frame_index;
        s->item_material_traces[i].depth = s->last_item_render.depth;
    }
    if (s->last_item_asset_blit_valid &&
        s->last_item_asset_blit.gdat_index == gdat_index) {
        s->item_material_traces[i].source_width =
            s->last_item_asset_src_w;
        s->item_material_traces[i].source_height =
            s->last_item_asset_src_h;
        s->item_material_traces[i].destination =
            s->last_item_asset_blit.dst_rect;
    }
    s->item_material_drawn_count = i + 1;
    s->item_material_trace_count = i + 1;
}

static void dm2_v1_render_item_row(DM2_V1_ViewportState *s,
                                      const DM2_V1_ItemRender *it,
                                      int i)
{
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;
    int drawn_asset = 0;
    const DM2_V1_G1SceneStaticItemMaterial *direct_static_material =
        dm2_v1_viewport_find_g1_scene_static_item_material(s, it);
    const int direct_g1_scene_material =
        direct_static_material != NULL ||
        (s->g1_scene_item_material_ready &&
         s->g1_scene_item_material_pixels &&
         s->g1_scene_item_material_pixel_hash != 0u &&
         it->item_category == s->g1_scene_item_material_category &&
         it->item_type == s->g1_scene_item_material_type &&
         it->gdat_index == s->g1_scene_item_material_gdat_index &&
         it->object_id == s->g1_scene_item_material_object_id &&
         it->map_x == s->g1_scene_item_material_map_x &&
         it->map_y == s->g1_scene_item_material_map_y);

        dm2_modern_tap_map(s, DM2_MODERN_ITEM, it->map_x, it->map_y);
        dm2_modern_tap_image(it->item_category, it->item_type,
                             it->source_gdat_field);
        if (it->source_picture_state == 2u) return;
        s->last_item_render_valid = 1;
        s->last_item_asset_blit_valid = 0;
        s->last_item_source_kind = 1;
        s->last_item_draw_order = i;
        s->last_item_render = *it;
        memset(&s->last_item_asset_blit, 0, sizeof(s->last_item_asset_blit));
        s->last_item_asset_src_w = 0;
        s->last_item_asset_src_h = 0;
        s->last_item_asset_src_stride = 0;

        if ((it->source_g1_weapon || it->source_g1_container ||
             it->source_g1_misc) &&
            (!it->source_static_object_admitted ||
             it->source_static_object_pass < 0 ||
             (it->source_static_object_cell == 0 ? 20 :
                 dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                     it->source_static_object_cell)) !=
                 it->source_static_object_pass ||
             /* F9 is DRAW_MAP_CHIP material. DRAW_ITEM selects F0 for DB5
              * and F0/F4 for DB9, and additionally needs the source 5x5
              * visibility mask, slot ordinal, expanded clip rectangle and
              * dtImageOffset. None is owned by this F9 receipt. */
             it->source_gdat_field == 0xf9)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_ITEM);
            return;
        }
        if ((it->source_g1_weapon || it->source_g1_container ||
             it->source_g1_misc) &&
            it->source_gdat_field != 0xf9 &&
            (!direct_g1_scene_material ||
             it->source_static_object_clip_rect_id == 0 ||
             it->source_static_object_raw_gfx256_hash == 0u ||
             it->source_static_object_raw_gfx256_receipt_hash == 0u ||
             it->source_static_object_raw4_hash == 0u ||
             it->source_static_object_raw4_receipt_hash == 0u ||
             (!direct_static_material &&
              (it->source_static_object_raw_gfx256_hash !=
                   s->g1_scene_item_material_raw_gfx256_hash ||
               it->source_static_object_raw_gfx256_receipt_hash !=
                   s->g1_scene_item_material_raw_gfx256_receipt_hash ||
               it->source_static_object_raw4_hash !=
                   s->g1_scene_item_material_raw4_hash ||
               it->source_static_object_raw4_receipt_hash !=
                   s->g1_scene_item_material_raw4_receipt_hash)))) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_ITEM);
            return;
        }

        {
            const uint8_t *pixels = NULL;
            int src_w = 0;
            int src_h = 0;
            int src_stride = 0;
            if (direct_g1_scene_material) {
                if (direct_static_material) {
                    pixels = direct_static_material->pixels;
                    src_w = direct_static_material->width;
                    src_h = direct_static_material->height;
                    src_stride = direct_static_material->stride;
                    memcpy(s->active_asset_palette16,
                           direct_static_material->palette16,
                           sizeof(s->active_asset_palette16));
                    s->active_asset_palette_hash =
                        direct_static_material->palette_hash;
                } else {
                    pixels = s->g1_scene_item_material_pixels;
                    src_w = s->g1_scene_item_material_width;
                    src_h = s->g1_scene_item_material_height;
                    src_stride = s->g1_scene_item_material_stride;
                    memcpy(s->active_asset_palette16,
                           s->g1_scene_item_material_palette16,
                           sizeof(s->active_asset_palette16));
                    s->active_asset_palette_hash =
                        s->g1_scene_item_material_palette_hash;
                }
                s->active_asset_palette_ready = 1;
            }
            if ((direct_g1_scene_material ||
                 (it->gdat_index != 0 &&
                  dm2_v1_fetch_viewport_local_material(
                      s, it->gdat_index, &pixels, &src_w, &src_h,
                      &src_stride) == 0)) &&
                pixels && src_w > 0 && src_h > 0) {
                DM2_V1_ItemAssetBlit blit;
                if (it->source_g1_weapon && it->source_gdat_field == 0xf9 &&
                    (!s->g1_weapon_map_chip_materials ||
                     !dm2_v1_g1_weapon_map_chip_matches_decoded_instance(
                         s->g1_weapon_map_chip_materials,
                         it->object_id, it->map_x, it->map_y,
                         it->item_type, src_w, src_h,
                         s->active_asset_palette_hash,
                         dm2_v1_viewport_indexed_pixel_hash(
                             pixels, src_w, src_h, src_stride)))) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_ITEM);
                    return;
                }
                if (it->source_g1_container && it->source_gdat_field == 0xf9 &&
                    (!s->g1_container_map_chip_materials ||
                     !dm2_v1_g1_container_map_chip_matches_decoded_instance(
                         s->g1_container_map_chip_materials,
                         it->object_id, it->map_x, it->map_y,
                         it->item_type, src_w, src_h,
                         s->active_asset_palette_hash,
                         dm2_v1_viewport_indexed_pixel_hash(
                             pixels, src_w, src_h, src_stride)))) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_ITEM);
                    return;
                }
                if (dm2_v1_viewport_item_asset_blit(it,
                                                    src_w,
                                                    src_h,
                                                    src_stride,
                                                    s->party_dir,
                                                    4,
                                                    32,
                                                    &blit)) {
                    {
                    uint8_t lit[256];
                    /* The whole picture is stretched first and cut after. */
                    if (it->source_picture_state == 1u)
                        dm2_v1_set_blit_stretch(
                            s, &it->source_picture.stretch, src_w, src_h);
                    dm2_v1_blit_scaled_material_bitmap_region_mapped(
                        s, vp,
                        stride,
                        blit.dst_rect.x,
                        blit.dst_rect.y,
                        blit.dst_rect.w,
                        blit.dst_rect.h,
                        pixels,
                        blit.frame_x,
                        blit.frame_y,
                        blit.frame_w,
                        blit.frame_h,
                        blit.src_stride,
                        blit.transparent_color,
                        blit.flip_mirror,
                        &s->gdat_sprite_palette_consumed_count,
                        dm2_v1_lit_active_palette(s,
                            dm2_v1_object_light_distance(
                                s, it->map_x, it->map_y, it->depth),
                            blit.transparent_color, lit));
                    }
                    dm2_v1_viewport_append_source_floor_item_target(
                        s, it, &blit, pixels);
                    ++s->asset_item_drawn_count;
                    s->last_item_asset_blit_valid = 1;
                    s->last_item_asset_blit = blit;
                    s->last_item_asset_blit.draw_order = i;
                    s->last_item_asset_src_w = src_w;
                    s->last_item_asset_src_h = src_h;
                    s->last_item_asset_src_stride =
                        src_stride > 0 ? src_stride : src_w;
                    dm2_v1_viewport_note_item_material(s, 1, it->gdat_index);
                    if (direct_g1_scene_material) {
                        if (direct_static_material) {
                            ++s->g1_scene_static_item_material_consumed_count;
                        } else {
                            ++s->g1_scene_item_material_consumed_count;
                        }
                    }
                    drawn_asset = 1;
                }
            }
        }
        if (!drawn_asset) {
            /* DRAW_MAP_CHIP draws only the queried GDAT image. */
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_ITEM);
            return;
        }

    }

void dm2_v1_render_items(DM2_V1_ViewportState *s)
{
    if (!s || !s->framebuffer) return;
    DM2_V1_ItemRenderPlan plan;

    /* DM2 item rendering:
     * skproject SKWIN/SkWinCore.cpp lines 10523-10549 draws floor items
     * through QUERY_DUNGEON_MAP_CHIP_PICT(cls1, cls2) and
     * DRAW_CHIP_OF_MAGIC_MAP. The category must be carried by the original
     * record; an absent category has no source-owned GDAT image. */

    if (!dm2_v1_viewport_build_item_render_plan(s, &plan)) {
        return;
    }

    for (int i = 0; i < plan.item_count; i++) {
        dm2_v1_render_item_row(s, &plan.items[i], i);
    }
}

static void dm2_v1_render_gate_frame_before(
    DM2_V1_ViewportState *s, int pass, int display_index,
    const DM2_V1_WallReplayPlan *replay, const uint8_t *pre_objects,
    const DM2_V1_StairDoorReplay *door_replay);

static void dm2_v1_replay_missile_occluders(
    DM2_V1_ViewportState *s, const DM2_V1_WallReplayPlan *replay,
    const uint8_t *pre_objects, const DM2_V1_StairDoorReplay *door_replay,
    int pass, int slot)
{
    /* DRAW_STATIC_OBJECT draws a flying item at its position even when
     * no floor item or creature owns that display slot. Replay here on
     * every missile draw, including creature lookback draws. */
    dm2_v1_replay_same_pass_door_before_static(s, door_replay, pass, slot);
    dm2_v1_replay_stair_doors(s, door_replay, pass);
    dm2_v1_replay_nearer_walls_with_doors(
        s, replay, pre_objects, pass, 0, door_replay);
}

/* SKW_DRAW_STATIC_OBJECT (SKWINDOS/dm2byf.cpp:1980-1993)
 * invokes DRAW_FLYING_ITEM again after a successful creature draw. Run the
 * source material selection again for each call rather than reusing pixels. */
static void dm2_v1_render_live_missile_event(
    DM2_V1_ViewportState *s, const DM2_V1_IndoorLiveMissileEvent *missile,
    const DM2_V1_WallReplayPlan *replay, const uint8_t *pre_objects,
    const DM2_V1_StairDoorReplay *door_replay,
    int *partial)
{
    DM2_V1_IndoorLiveMissilePicstPlan picst;
    /* DRAW_STATIC_OBJECT applies the door masks to flying items as well
     * as to floor items and creatures. DRAW_DOOR_TILE(0) returns early. */
    if (!dm2_v1_static_slot_admitted(
            s, missile->source_pass, missile->display_index))
        return;
    dm2_v1_render_gate_frame_before(s, missile->source_pass,
        missile->display_index, replay, pre_objects, door_replay);
    if (missile->selector.class1 != 0x0du ||
        !dm2_v1_viewport_plan_indoor_live_missile_picst(s, missile, &picst) ||
        !dm2_v1_draw_indoor_live_missile_picst(s, &picst)) {
        DM2_V1_SourceImageRender image;
        const int cell = missile->source_cell;
        const int distance = s_dm2_source_forward_by_cell[cell];
        if (!dm2_v1_runtime_flying_item_picture(&missile->live,
                missile->selector.class1, missile->selector.class2,
                missile->selector.missile_object, cell, distance,
                s_dm2_source_lateral_by_cell[cell], s->party_dir & 3, &image)) {
            *partial = 1;
            return;
        }
        dm2_modern_tap_at(DM2_MODERN_MISSILE, distance, 0);
        if (!dm2_v1_draw_source_image(s, &image, 10)) {
            *partial = 1;
            return;
        }
        dm2_v1_replay_missile_occluders(s, replay, pre_objects, door_replay,
            missile->source_pass, missile->display_index);
        return;
    }
    s->last_indoor_live_missile_picst_plan = picst;
    ++s->asset_indoor_live_missile_picst_drawn_count;
    dm2_v1_replay_missile_occluders(s, replay, pre_objects, door_replay,
        missile->source_pass, missile->display_index);
}

static void dm2_v1_render_creature_missile_replay(
    DM2_V1_ViewportState *s, const DM2_V1_IndoorLiveMissilePlan *missiles,
    int pass, int slot, const DM2_V1_WallReplayPlan *replay,
    const uint8_t *pre_objects, const DM2_V1_StairDoorReplay *door_replay,
    int *partial)
{
    /* The source subtracts seven from an unsigned slot index. For slots
     * 0–6 the subtraction wraps and the replay loop does not execute. */
    if (slot < 7) return;
    int first_slot = slot - 7;
    /* Events are validated in source pass, display slot, and chain order
     * when the current-slot draw plan is built. The source excludes the
     * creature's current slot from this lookback. */
    for (int i = 0; i < missiles->event_count; ++i) {
        const DM2_V1_IndoorLiveMissileEvent *missile = &missiles->events[i];
        if (missile->source_pass == pass &&
            missile->display_index >= first_slot &&
            missile->display_index < slot)
            dm2_v1_render_live_missile_event(s, missile, replay, pre_objects,
                                             door_replay, partial);
    }
}

static void dm2_v1_render_current_missiles_through(
    DM2_V1_ViewportState *s,
    const DM2_V1_IndoorLiveMissilePlan *missiles,
    const DM2_V1_IndoorLiveMissileDrawPlan *draws,
    int *cursor, int pass, int slot,
    const DM2_V1_WallReplayPlan *replay, const uint8_t *pre_objects,
    const DM2_V1_StairDoorReplay *door_replay,
    int *partial)
{
    if (!s || !missiles || !draws || !cursor || !partial) return;
    while (*cursor < draws->event_count) {
        const DM2_V1_IndoorLiveMissileDrawEvent *draw =
            &draws->events[*cursor];
        const DM2_V1_IndoorLiveMissileEvent *missile;
        if (draw->source_pass > pass ||
            (draw->source_pass == pass && draw->display_index > slot))
            break;
        ++*cursor;
        if (draw->draw_kind != DM2_V1_INDOOR_LIVE_MISSILE_DRAW_CURRENT ||
            draw->missile_event_index >= missiles->event_count) {
            *partial = 1;
            continue;
        }
        missile = &missiles->events[draw->missile_event_index];
        dm2_v1_render_live_missile_event(s, missile, replay, pre_objects,
                                         door_replay, partial);
    }
}

/* While a step waits, pictures are cut to the part of the view that is shown
 * (c_rect.cpp:126, c_xrect.cpp:441). The rain runs on from one row of the cut
 * picture to the next, so its streaks fall apart into dots. */
static void dm2_v1_cut_to_half_step(const DM2_V1_ViewportState *s,
                                    int *x, int *y, int *w, int *h)
{
    int right = *x + *w, bottom = *y + *h;
    if (!s->half_step_light) return;
    if (*x < 21) *x = 21;
    if (*y < 8) *y = 8;
    if (right > 21 + 182) right = 21 + 182;
    if (bottom > 8 + 110) bottom = 8 + 110;
    *w = right - *x;
    *h = bottom - *y;
}

/* Rain in the hole of a floor picture (c_gui_vp.cpp:993-1053
 * DM2_guivp_32cb_0c7d). The source fills a buffer as large as the picture with
 * rain whose first colour is that of the hole, and draws the frame on it.
 * Here the hole is found by drawing the frame once more with its hole painted:
 * the two views differ only there. */
static void dm2_v1_render_hole_rain(DM2_V1_ViewportState *s,
                                    const DM2_V1_SourceImageRender *frame)
{
    const DM2_V1_ViewportRect *r = &frame->dst_rect;
    DM2_V1_RainfallParamReceipt rainfall;
    DM2_V1_SourceImageRender painted = *frame;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16], identity[16];
    uint8_t *image, *packed = NULL, *rain = NULL, *view = NULL;
    uint32_t palette_hash = 0u;
    int width = 0, height = 0, start, end, count;
    int cut_x = r->x, cut_y = r->y, cut_w = r->w, cut_h = r->h, row;

    dm2_v1_cut_to_half_step(s, &cut_x, &cut_y, &cut_w, &cut_h);
    row = (cut_w + 1) & ~1;

    if (!s->source_rain_valid || !s->source_rain_flag || !s->source_rand24 ||
        !frame->valid || frame->colorkey2 == 0u || cut_w <= 0 || cut_h <= 0 ||
        !dm2_v1_weather_query_rainfall_param_receipt(
            s->source_rain_flag, s->source_rain_wind,
            s->source_rain_party_direction, &rainfall)) return;
    image = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_ENVIRONMENT, s->source_rain_graphicsset,
        rainfall.image_field, &width, &height, &format);
    /* The width as it is, though its rows are even (c_gui_vp.cpp:1052). */
    count = cut_w * height;
    if (!image || width <= 0 || height <= 0 || count <= 92 || count > 32767 ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_ENVIRONMENT, s->source_rain_graphicsset,
            rainfall.image_field, palette, &palette_hash) || !palette_hash)
        goto done;
    start = (int)((s->source_rand24(s->source_rand_user) & 0xffffu) %
                  (uint32_t)(count - 60));
    end = count - 16 - (int)(s->source_rand24(s->source_rand_user) & 0x1fu);
    /* Modern mode lets its own rain fall. */
    dm2_modern_tap_rain(&rainfall);
    if (start >= end || dm2_modern_tap_armed()) goto done;
    packed = calloc((size_t)row * (size_t)height / 2u, 1u);
    rain = calloc((size_t)row * (size_t)cut_h, 1u);
    view = malloc((size_t)r->w * (size_t)r->h * 2u);
    if (!packed || !rain || !view) goto done;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < row && x < width; ++x) {
            const uint8_t c = image[y * width +
                (rainfall.mirror_phase ? width - 1 - x : x)] & 15u;
            packed[(y * row + x) / 2] |= (uint8_t)(x & 1 ? c : c << 4);
        }
    {
        DM2_V1_BlitRect rect = {0, 0, (int16_t)cut_w, (int16_t)cut_h};
        DM2_V1_BlitterState blitter;
        DM2_V1_BlitCallbacks callbacks = {0};
        for (int i = 0; i < 16; ++i) identity[i] = (uint8_t)i;
        callbacks.ctx = identity;
        callbacks.update_blit_palette = dm2_v1_source_effect_palette_update;
        callbacks.get_pal16to256 = dm2_v1_source_effect_palette_get;
        dm2_v1_blit_init(&blitter, NULL, callbacks);
        dm2_v1_blit_specialeffects(&blitter, packed, rain, NULL, &rect,
            (int16_t)end, (int16_t)start, (int16_t)row, -1, identity);
    }
    for (int y = 0; y < r->h; ++y)
        memcpy(view + y * r->w, s->framebuffer + (r->y + y) * s->fb_stride +
               r->x, (size_t)r->w);
    /* Only the colour of the hole differs between the two pictures. */
    painted.key_after_light_except = frame->colorkey2;
    painted.colorkey2 = 0u;
    (void)dm2_v1_draw_source_image(s, &painted, -1);
    for (int y = 0; y < r->h; ++y) {
        uint8_t *line = s->framebuffer + (r->y + y) * s->fb_stride + r->x;
        memcpy(view + (r->h + y) * r->w, line, (size_t)r->w);
        memcpy(line, view + y * r->w, (size_t)r->w);
    }
    for (int y = 0; y < cut_h; ++y)
        for (int x = 0; x < cut_w; ++x) {
            const int at = (cut_y - r->y + y) * r->w + cut_x - r->x + x;
            const uint8_t drop = rain[y * row + x];
            if (drop && view[at] != view[r->w * r->h + at])
                s->framebuffer[(cut_y + y) * s->fb_stride + cut_x + x] =
                    palette[drop];
        }
done:
    free(view);
    free(rain);
    free(packed);
    dm2_v1_asset_free_pixels(image);
}

/* c_gui_vp.cpp:4427-4800 DM2_DRAW_EXTERNAL_TILE. Returns 1 when drawn. The
 * frame of a gate in the middle column waits until the things in the far half
 * of its square are drawn; the one around the party comes last of all. */
static int dm2_v1_render_floor_picture(DM2_V1_ViewportState *s, int cell,
                                       int late_frame)
{
    const DM2_V1_FloorPictureRender *picture;
    uint8_t saved_palette[16];
    uint32_t saved_hash;
    int saved_ready, drawn = 0;

    if (!s || cell < 0 || cell >= DM2_V1_FLOOR_PICTURE_CELLS) return 0;
    picture = &s->floor_pictures[cell];
    if (!picture->frame.valid && !picture->behind.valid) return 0;
    memcpy(saved_palette, s->active_asset_palette16, sizeof(saved_palette));
    saved_hash = s->active_asset_palette_hash;
    saved_ready = s->active_asset_palette_ready;
    dm2_modern_tap_cell(DM2_MODERN_FLOOR, cell);
    if (!late_frame) {
        drawn |= dm2_v1_draw_source_image(s, &picture->behind, -1);
        for (int i = 0; i < picture->beyond_count; ++i)
            drawn |= dm2_v1_draw_source_image(s, &picture->beyond[i], -1);
    }
    if (!late_frame && picture->gate && cell <= 15 &&
        s_dm2_source_lateral_by_cell[cell] == 0) {
        s->gate_frame_pending = cell;
    } else {
        drawn |= dm2_v1_draw_source_image(s, &picture->frame, -1);
        if (picture->weather_hole) dm2_v1_render_hole_rain(s, &picture->frame);
    }
    memcpy(s->active_asset_palette16, saved_palette, sizeof(saved_palette));
    s->active_asset_palette_hash = saved_hash;
    s->active_asset_palette_ready = saved_ready;
    s->floor_picture_draw_count += drawn;
    return drawn;
}

/* DM2_DRAW_PLAYER_TILE (SKULLWIN c_gui_vp.cpp:5404-5455): the gate the party
 * stands in is drawn after everything in its square and after the rain. */
static void dm2_v1_render_own_gate(DM2_V1_ViewportState *s)
{
    if (s && s->framebuffer && s->floor_pictures[0].gate)
        (void)dm2_v1_render_floor_picture(s, 0, 1);
}

static void dm2_v1_render_gate_frame_before(
    DM2_V1_ViewportState *s, int pass, int display_index,
    const DM2_V1_WallReplayPlan *replay, const uint8_t *pre_objects,
    const DM2_V1_StairDoorReplay *door_replay)
{
    uint8_t order[25];
    const int cell = s->gate_frame_pending;

    if (cell <= 0 || cell > 15 || pass < 0 || pass >= 20 ||
        s_dm2_draw_dungeon_tiles_cells[pass] != cell) return;
    if (display_index >= 0 && display_index <
            dm2_v1_viewport_static_object_display_order(cell, order) &&
        order[display_index] < 10) return;
    s->gate_frame_pending = 0;
    if (dm2_v1_render_floor_picture(s, cell, 1)) {
        dm2_v1_replay_stair_doors(s, door_replay, pass);
        dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
            pass, 0, door_replay);
    }
}

static void dm2_v1_render_towns_stair_at_pass(
    DM2_V1_ViewportState *s, int pass, uint32_t *done,
    const DM2_V1_WallReplayPlan *replay, const uint8_t *pre_objects,
    const DM2_V1_StairDoorReplay *door_replay)
{
    int cell;
    if (pass == 20) {
        /* DRAW_PLAYER_TILE owns source cell zero after DUNGEON_TILES. */
        if (!(*done & (UINT32_C(1) << 20))) {
            *done |= UINT32_C(1) << 20;
            /* DRAW_PLAYER_TILE calls DRAW_PIT_TILE(0) before the roof
             * and static objects (skguivwp.cpp:5309, 5413). */
            (void)dm2_v1_render_source_pit(s, 0, door_replay);
            (void)dm2_v1_render_towns_player_stair(s);
            (void)dm2_v1_render_source_pit_roof(s, 0, door_replay);
            (void)dm2_v1_render_floor_picture(s, 0, 0);
        }
        return;
    }
    if (pass < 0 || pass >= (int)sizeof(s_dm2_draw_dungeon_tiles_cells) ||
        (*done & (UINT32_C(1) << pass))) return;
    cell = s_dm2_draw_dungeon_tiles_cells[pass];
    if (cell > 15) {
        *done |= UINT32_C(1) << pass;
        if (dm2_v1_render_floor_picture(s, cell, 0)) {
            dm2_v1_replay_stair_doors(s, door_replay, pass);
            dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
            pass, 0, door_replay);
        }
        return;
    }
    *done |= UINT32_C(1) << pass;
    if (dm2_v1_render_source_pit(s, cell, door_replay) > 0) {
        dm2_v1_replay_stair_doors(s, door_replay, pass);
        dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
            pass, 0, door_replay);
    }
    if (dm2_v1_render_floor_picture(s, cell, 0)) {
        dm2_v1_replay_stair_doors(s, door_replay, pass);
        dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
            pass, 0, door_replay);
    }
    if (dm2_v1_render_towns_stair_with_doors(s, cell, door_replay) > 0) {
        dm2_v1_replay_stair_doors(s, door_replay, pass);
        dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
            pass, 0, door_replay);
    }
    if (dm2_v1_render_source_pit_roof(s, cell, door_replay) > 0) {
        dm2_v1_replay_stair_doors(s, door_replay, pass);
        dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
            pass, 0, door_replay);
    }
}

/* The grain of a cloud in the party's own square, SKULLWIN/c_gui_vp.cpp:
 * 1322-1376: the picture's pixels run over the whole view from a random place
 * and leave those of colour 0 open. */
static int dm2_v1_draw_cloud_grain(DM2_V1_ViewportState *s, int type,
                                   int field)
{
    DM2_V1_BlitterState blitter;
    DM2_V1_BlitCallbacks callbacks = {0};
    DM2_V1_BlitRect rect;
    int x = 0, y = 0, w = DM2_GFX_BACKBUFFER_W, h = DM2_GFX_BACKBUFFER_H;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16];
    uint8_t *image, *packed = NULL;
    uint32_t palette_hash = 0u;
    int width = 0, height = 0, start, end, drawn = 0;
    size_t count;

    if (!s->source_rand24 || s->fb_stride != DM2_GFX_BACKBUFFER_W ||
        !s->render_dungeon_backbuffer_only) return 0;
    image = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_SPELL_MISSILES, type, field, &width, &height,
        &format);
    if (!image || width <= 0 || height <= 0 || (width & 1) ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_SPELL_MISSILES, type, field, palette,
            &palette_hash) || !palette_hash ||
        !dm2_v1_apply_wall_picture_light(s, palette, 16u,
            (int)DM2_V1_LIGHT_OF_THE_PARTY - 1, 0)) goto done;
    count = (size_t)width * (size_t)height;
    if (count < 72u || count > 32767u || !(packed = malloc(count / 2u)))
        goto done;
    for (size_t i = 0; i < count; i += 2u) {
        if (image[i] > 15u || image[i + 1u] > 15u) goto done;
        packed[i / 2u] = (uint8_t)((image[i] << 4) | image[i + 1u]);
    }
    start = (int)((s->source_rand24(s->source_rand_user) & 0xffffu) %
                  (count - 40u));
    end = (int)count - 40 +
          (int)(s->source_rand24(s->source_rand_user) & 0x1fu);
    dm2_v1_cut_to_half_step(s, &x, &y, &w, &h);
    rect = (DM2_V1_BlitRect){ (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h };
    callbacks.ctx = palette;
    callbacks.update_blit_palette = dm2_v1_source_effect_palette_update;
    callbacks.get_pal16to256 = dm2_v1_source_effect_palette_get;
    dm2_v1_blit_init(&blitter, NULL, callbacks);
    dm2_v1_blit_specialeffects(&blitter, packed, s->framebuffer, NULL,
        &rect, (int16_t)end, (int16_t)start, (int16_t)s->fb_stride, 0, palette);
    {
        uint8_t shown[256] = {0};
        memcpy(shown, palette, sizeof(palette));
        dm2_modern_tap_at(DM2_MODERN_MISSILE, 0, 0);
        dm2_modern_tap_image(DM2_GDAT_CATEGORY_SPELL_MISSILES, type, field);
        dm2_modern_tap_picture(s, s->framebuffer, x, y, w, h, image, 0, 0,
            width, height, width, 0, 0, shown);
    }
    drawn = 1;
done:
    free(packed);
    dm2_v1_asset_free_pixels(image);
    return drawn;
}

/* The clouds of a cell come after everything else in it, and the walls and
 * doors nearer to the party after them. */
static int dm2_v1_render_clouds_at_pass(DM2_V1_ViewportState *s, int pass,
    const DM2_V1_WallReplayPlan *replay, const uint8_t *pre_objects,
    const DM2_V1_StairDoorReplay *door_replay)
{
    int drawn = 0;
    if (!s || !s->asset_loader) return 0;
    for (int i = 0; i < s->cloud_count; ++i) {
        const DM2_V1_ViewportCloud *cloud = &s->clouds[i];
        if (cloud->source_pass != pass) continue;
        if (cloud->field) {
            DM2_V1_ViewportTeleporterTilePlan plan;
            dm2_modern_tap_cell(DM2_MODERN_TELEPORTER, cloud->source_cell);
            dm2_modern_tap_image(DM2_GDAT_CATEGORY_SPELL_MISSILES, cloud->type, 0);
            dm2_modern_tap_mark();
            drawn |= dm2_v1_viewport_plan_teleporter_tile(s,
                    cloud->source_cell, DM2_GDAT_CATEGORY_SPELL_MISSILES,
                    cloud->type, &plan) &&
                dm2_v1_draw_source_teleporter_effect(s, &plan);
            continue;
        }
        if (cloud->picture.valid) {
            dm2_modern_tap_at(DM2_MODERN_MISSILE,
                s_dm2_source_forward_by_cell[cloud->source_cell], 0);
            if (dm2_v1_draw_source_image(s, &cloud->picture, -1)) {
                drawn = 1;
                dm2_v1_replay_missile_occluders(s, replay, pre_objects,
                    door_replay, pass, cloud->display_index);
            }
        }
        if (cloud->grain)
            drawn |= dm2_v1_draw_cloud_grain(s, cloud->type, cloud->grain);
    }
    if (drawn) ++s->cloud_draw_count;
    return drawn;
}

static void dm2_v1_render_indoor_items_and_creatures_with_replay(
    DM2_V1_ViewportState *s, const DM2_V1_WallReplayPlan *replay,
    const uint8_t *pre_objects, const DM2_V1_StairDoorReplay *door_replay)
{
    DM2_V1_ItemRenderPlan item_plan;
    DM2_V1_CreatureRenderPlan creature_plan;
    DM2_V1_IndoorDrawOrderReceipt receipt;
    DM2_V1_IndoorLiveMissilePlan live_missile_plan;
    DM2_V1_IndoorLiveMissileDrawPlan current_missile_draws;
    int current_missile_cursor = 0;
    int current_missile_partial = 0;
    uint8_t creature_draw_success[
        DM2_V1_INDOOR_STATIC_OBJECT_PASS_COUNT]
        [DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT];

    if (!s) return;
    s->g1_pit_roof_drawn_mask = 0u;
    s->floor_picture_draw_count = 0;
    s->gate_frame_pending = 0;
    memset(&live_missile_plan, 0, sizeof(live_missile_plan));
    memset(&current_missile_draws, 0, sizeof(current_missile_draws));
    memset(creature_draw_success, 0, sizeof(creature_draw_success));
    memset(&s->last_indoor_live_missile_draw_plan, 0,
           sizeof(s->last_indoor_live_missile_draw_plan));
    memset(&s->last_indoor_live_missile_picst_plan, 0,
           sizeof(s->last_indoor_live_missile_picst_plan));
    s->asset_indoor_live_missile_picst_drawn_count = 0;
    (void)dm2_v1_viewport_build_indoor_live_missile_plan(
        s, &live_missile_plan);
    s->last_indoor_live_missile_plan = live_missile_plan;

    if (!s->framebuffer ||
        !dm2_v1_viewport_build_item_render_plan(s, &item_plan) ||
        !dm2_v1_viewport_build_creature_render_plan(s, &creature_plan) ||
        !dm2_v1_viewport_build_indoor_draw_order(
            s, &item_plan, &creature_plan, &receipt)) {
        return;
    }

    /* Clear creature receipts once for this combined pass; each interleaved
     * creature row then appends to the same frame-owned material list. */
    dm2_v1_reset_creature_render_receipts(s);
    s->last_indoor_draw_order_receipt = receipt;
    s->last_frame_composition.indoor_draw_order_valid = receipt.valid;
    s->last_frame_composition.indoor_draw_order_partial = receipt.partial;
    s->last_frame_composition.indoor_draw_order_event_count =
        receipt.event_count;
    s->last_frame_composition.indoor_draw_order_source_ordered_count =
        receipt.source_ordered_count;
    s->last_frame_composition.indoor_draw_order_fallback_item_count =
        receipt.fallback_item_count;
    s->last_frame_composition.indoor_draw_order_fallback_creature_count =
        receipt.fallback_creature_count;

    /* The initial plan contains current-slot missiles. Successful creature
     * draws replay their preceding slots immediately during the walk.
     * The final plan records both kinds for the frame receipt. */
    if (!dm2_v1_viewport_build_indoor_live_missile_draw_plan(
            &live_missile_plan, creature_draw_success,
            &current_missile_draws)) {
        memset(&current_missile_draws, 0, sizeof(current_missile_draws));
        current_missile_partial = 1;
    }

    int next_teleporter_pass = 0;
    uint32_t towns_stair_pass_done = 0u;
    for (int i = 0; i < receipt.event_count; ++i) {
        const DM2_V1_IndoorDrawOrderEvent *event = &receipt.events[i];
        /* DRAW_TELEPORTER_TILE follows the cell's static objects, including
         * cells with no object events. Unproven fallback events come last. */
        while (next_teleporter_pass < 21 &&
               (!event->source_key_proven ||
                next_teleporter_pass < event->source_pass)) {
            dm2_v1_render_towns_stair_at_pass(s, next_teleporter_pass,
                &towns_stair_pass_done, replay, pre_objects, door_replay);
            dm2_v1_render_current_missiles_through(s, &live_missile_plan,
                &current_missile_draws, &current_missile_cursor,
                next_teleporter_pass,
                DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT,
                replay, pre_objects, door_replay, &current_missile_partial);
            dm2_v1_render_gate_frame_before(s, next_teleporter_pass, -1,
                replay, pre_objects, door_replay);
            (void)dm2_v1_render_clouds_at_pass(s, next_teleporter_pass,
                replay, pre_objects, door_replay);
            if (dm2_v1_render_source_teleporters_at_pass(s, next_teleporter_pass)) {
                dm2_v1_replay_stair_doors(s, door_replay,
                                          next_teleporter_pass);
                dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
                    next_teleporter_pass, 0, door_replay);
            }
            ++next_teleporter_pass;
        }
        if (event->source_key_proven &&
            next_teleporter_pass == event->source_pass) {
            dm2_v1_render_towns_stair_at_pass(s, next_teleporter_pass,
                &towns_stair_pass_done, replay, pre_objects, door_replay);
        }
        if (event->source_key_proven)
            dm2_v1_render_gate_frame_before(s, event->source_pass,
                event->display_index, replay, pre_objects, door_replay);
        if (event->source_key_proven &&
            !dm2_v1_static_slot_admitted(
                s, event->source_pass, event->display_index)) {
            /* Not drawn in this pass. */
        } else if (event->kind == DM2_V1_INDOOR_DRAW_ORDER_ITEM &&
            event->plan_index < item_plan.item_count) {
            dm2_v1_render_item_row(s, &item_plan.items[event->plan_index], i);
        } else if (event->kind == DM2_V1_INDOOR_DRAW_ORDER_CREATURE &&
                   event->plan_index < creature_plan.creature_count) {
            if (dm2_v1_render_creature_row(
                    s, &creature_plan.creatures[event->plan_index], i,
                    !event->source_key_proven) &&
                event->source_pass >= 0 &&
                event->source_pass <
                    DM2_V1_INDOOR_STATIC_OBJECT_PASS_COUNT &&
                event->display_index >= 0 &&
                event->display_index <
                    DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT) {
                creature_draw_success[event->source_pass]
                                     [event->display_index] = 1u;
                if (event->source_key_proven && current_missile_draws.valid)
                    dm2_v1_render_creature_missile_replay(
                        s, &live_missile_plan, event->source_pass,
                        event->display_index, replay, pre_objects, door_replay,
                        &current_missile_partial);
            }
        }
        if (event->source_key_proven &&
            (i + 1 == receipt.event_count ||
             !receipt.events[i + 1].source_key_proven ||
             receipt.events[i + 1].source_pass != event->source_pass ||
             receipt.events[i + 1].display_index != event->display_index))
            dm2_v1_render_current_missiles_through(s, &live_missile_plan,
                &current_missile_draws, &current_missile_cursor,
                event->source_pass, event->display_index,
                replay, pre_objects, door_replay, &current_missile_partial);
        if (event->source_key_proven)
            dm2_v1_replay_same_pass_door_before_static(
                s, door_replay, event->source_pass, event->display_index);
        if (replay && event->source_key_proven &&
            (i + 1 == receipt.event_count ||
             receipt.events[i + 1].source_pass != event->source_pass))
        {
            /* Only strictly nearer doors are proven by pass order here.
             * Same-pass objects need the source's pre/post-door slot masks. */
            dm2_v1_replay_stair_doors(s, door_replay, event->source_pass);
            dm2_v1_replay_nearer_walls_with_doors(
                s, replay, pre_objects, event->source_pass, 1, door_replay);
        }
        if (event->source_key_proven && next_teleporter_pass == event->source_pass &&
            (i + 1 == receipt.event_count ||
             !receipt.events[i + 1].source_key_proven ||
             receipt.events[i + 1].source_pass != event->source_pass)) {
            dm2_v1_render_current_missiles_through(s, &live_missile_plan,
                &current_missile_draws, &current_missile_cursor,
                next_teleporter_pass,
                DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT,
                replay, pre_objects, door_replay, &current_missile_partial);
            dm2_v1_render_gate_frame_before(s, next_teleporter_pass, -1,
                replay, pre_objects, door_replay);
            (void)dm2_v1_render_clouds_at_pass(s, next_teleporter_pass,
                replay, pre_objects, door_replay);
            if (dm2_v1_render_source_teleporters_at_pass(s, next_teleporter_pass)) {
                dm2_v1_replay_stair_doors(s, door_replay,
                                          next_teleporter_pass);
                dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
                    next_teleporter_pass, 0, door_replay);
            }
            ++next_teleporter_pass;
        }
    }
    while (next_teleporter_pass < 21) {
        dm2_v1_render_towns_stair_at_pass(s, next_teleporter_pass,
            &towns_stair_pass_done, replay, pre_objects, door_replay);
        dm2_v1_render_current_missiles_through(s, &live_missile_plan,
            &current_missile_draws, &current_missile_cursor,
            next_teleporter_pass,
            DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT,
            replay, pre_objects, door_replay, &current_missile_partial);
        dm2_v1_render_gate_frame_before(s, next_teleporter_pass, -1,
            replay, pre_objects, door_replay);
        (void)dm2_v1_render_clouds_at_pass(s, next_teleporter_pass,
            replay, pre_objects, door_replay);
        if (dm2_v1_render_source_teleporters_at_pass(s, next_teleporter_pass)) {
            dm2_v1_replay_stair_doors(s, door_replay,
                                      next_teleporter_pass);
            dm2_v1_replay_nearer_walls_with_doors(s, replay, pre_objects,
                next_teleporter_pass, 0, door_replay);
        }
        ++next_teleporter_pass;
    }
    s->last_frame_composition.indoor_live_missile_draw_plan_valid =
        dm2_v1_viewport_build_indoor_live_missile_draw_plan(
            &live_missile_plan, creature_draw_success,
            &s->last_indoor_live_missile_draw_plan);
    s->last_frame_composition.indoor_live_missile_draw_plan_partial =
        s->last_indoor_live_missile_draw_plan.partial ||
        current_missile_partial;
    s->last_frame_composition.indoor_live_missile_draw_call_count =
        s->last_indoor_live_missile_draw_plan.event_count;
}

void dm2_v1_render_indoor_items_and_creatures(DM2_V1_ViewportState *s)
{
    dm2_v1_render_indoor_items_and_creatures_with_replay(s, NULL, NULL, NULL);
}

void dm2_v1_render_creature_possession_items(DM2_V1_ViewportState *s)
{
    DM2_V1_CreaturePossessionItemRenderPlan plan;
    uint8_t *vp;
    int stride;

    if (!s || !s->framebuffer) return;
    vp = s->framebuffer;
    stride = s->fb_stride;

    /* skproject SKWIN/SkWinCore.cpp DRAW_MAP_CHIP lines 10782-10817:
     * after drawing a creature, source-visible carried/embedded weapon..misc
     * records are rendered with QUERY_DUNGEON_MAP_CHIP_PICT and
     * DRAW_CHIP_OF_MAGIC_MAP(frame=0, flip=_4976_3fa4[(Dir-viewDir)&3]).
     * Runtime possession-chain extraction is a separate bridge; this pass is
     * the renderer-owned hook that keeps those overlays in source order. */
    if (!dm2_v1_viewport_build_creature_possession_item_render_plan(s,
                                                                    &plan)) {
        return;
    }
    for (int i = 0; i < plan.item_count; ++i) {
        const DM2_V1_ItemRender *it = &plan.items[i];
        int drawn_asset = 0;

        dm2_modern_tap_map(s, DM2_MODERN_ITEM, it->map_x, it->map_y);
        dm2_modern_tap_image(it->item_category, it->item_type,
                             it->source_gdat_field);
        s->last_item_render_valid = 1;
        s->last_item_asset_blit_valid = 0;
        s->last_item_source_kind = 2;
        s->last_item_draw_order = i;
        s->last_item_render = *it;
        memset(&s->last_item_asset_blit, 0, sizeof(s->last_item_asset_blit));
        s->last_item_asset_src_w = 0;
        s->last_item_asset_src_h = 0;
        s->last_item_asset_src_stride = 0;

        {
            const uint8_t *pixels = NULL;
            int src_w = 0;
            int src_h = 0;
            int src_stride = 0;
            if (it->gdat_index != 0 &&
                dm2_v1_fetch_viewport_local_material(
                    s, it->gdat_index, &pixels, &src_w, &src_h,
                    &src_stride) == 0 &&
                pixels && src_w > 0 && src_h > 0) {
                DM2_V1_ItemAssetBlit blit;
                if (dm2_v1_viewport_item_asset_blit(it,
                                                    src_w,
                                                    src_h,
                                                    src_stride,
                                                    s->party_dir,
                                                    4,
                                                    32,
                                                    &blit)) {
                    {
                    uint8_t lit[256];
                    /* The whole picture is stretched first and cut after. */
                    if (it->source_picture_state == 1u)
                        dm2_v1_set_blit_stretch(
                            s, &it->source_picture.stretch, src_w, src_h);
                    dm2_v1_blit_scaled_material_bitmap_region_mapped(
                        s, vp,
                        stride,
                        blit.dst_rect.x,
                        blit.dst_rect.y,
                        blit.dst_rect.w,
                        blit.dst_rect.h,
                        pixels,
                        blit.frame_x,
                        blit.frame_y,
                        blit.frame_w,
                        blit.frame_h,
                        blit.src_stride,
                        blit.transparent_color,
                        blit.flip_mirror,
                        &s->gdat_sprite_palette_consumed_count,
                        dm2_v1_lit_active_palette(s,
                            dm2_v1_object_light_distance(
                                s, it->map_x, it->map_y, it->depth),
                            blit.transparent_color, lit));
                    }
                    ++s->asset_creature_possession_item_drawn_count;
                    s->last_item_asset_blit_valid = 1;
                    s->last_item_asset_blit = blit;
                    s->last_item_asset_blit.draw_order = i;
                    s->last_item_asset_src_w = src_w;
                    s->last_item_asset_src_h = src_h;
                    s->last_item_asset_src_stride =
                        src_stride > 0 ? src_stride : src_w;
                    dm2_v1_viewport_note_item_material(s, 2, it->gdat_index);
                    drawn_asset = 1;
                }
            }
        }

        if (!drawn_asset) {
            /* Creature possession uses the same source-owned map-chip
             * route.  Do not invent a diamond when the GDAT material fails. */
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_POSSESSION);
            continue;
        }
    }
}

void dm2_v1_render_carried_item(DM2_V1_ViewportState *s)
{
    DM2_V1_CarriedItemRenderPlan plan;
    const DM2_V1_ItemRender *it;
    int drawn_asset = 0;
    uint8_t *vp;
    int stride;

    if (!s || !s->framebuffer) return;

    /* skproject SKWIN/SkWinCore.cpp DRAW_ITEM_IN_HAND lines 15753-15814
     * renders glbLeaderHandPossession from the object's GDAT class/type and
     * selected image into the leader-hand cursor buffer. Firestaff does not
     * expose that cursor buffer in this renderer yet, so the runtime binds
     * the carried object as a bounded viewport overlay using the same
     * item-map-chip asset path as floor objects. */
    if (!dm2_v1_viewport_build_carried_item_render_plan(s, &plan) ||
        !plan.item_present) {
        return;
    }

    it = &plan.item;
    vp = s->framebuffer;
    stride = s->fb_stride;
    s->last_item_render_valid = 1;
    s->last_item_asset_blit_valid = 0;
    s->last_item_source_kind = 3;
    s->last_item_draw_order = 0;
    s->last_item_render = *it;
    memset(&s->last_item_asset_blit, 0, sizeof(s->last_item_asset_blit));
    s->last_item_asset_src_w = 0;
    s->last_item_asset_src_h = 0;
    s->last_item_asset_src_stride = 0;

    {
        const uint8_t *pixels = NULL;
        int src_w = 0;
        int src_h = 0;
        int src_stride = 0;
        if (it->gdat_index != 0 &&
            dm2_v1_fetch_viewport_local_material(
                s, it->gdat_index, &pixels, &src_w, &src_h,
                &src_stride) == 0 &&
            pixels && src_w > 0 && src_h > 0) {
            DM2_V1_ItemAssetBlit blit;
            if (dm2_v1_viewport_item_asset_blit(it,
                                                src_w,
                                                src_h,
                                                src_stride,
                                                s->party_dir,
                                                8,
                                                40,
                                                &blit)) {
                dm2_v1_blit_scaled_material_bitmap_region_ex(
                    s, vp,
                    stride,
                    blit.dst_rect.x,
                    blit.dst_rect.y,
                    blit.dst_rect.w,
                    blit.dst_rect.h,
                    pixels,
                    blit.frame_x,
                    blit.frame_y,
                    blit.frame_w,
                    blit.frame_h,
                    blit.src_stride,
                    blit.transparent_color,
                    blit.flip_mirror,
                    &s->gdat_sprite_palette_consumed_count);
                ++s->asset_carried_item_drawn_count;
                s->last_item_asset_blit_valid = 1;
                s->last_item_asset_blit = blit;
                s->last_item_asset_blit.draw_order = 0;
                s->last_item_asset_src_w = src_w;
                s->last_item_asset_src_h = src_h;
                s->last_item_asset_src_stride =
                    src_stride > 0 ? src_stride : src_w;
                dm2_v1_viewport_note_item_material(s, 3, it->gdat_index);
                drawn_asset = 1;
            }
        }
    }

    if (!drawn_asset) {
        /* DRAW_ITEM_IN_HAND uses the object's selected GDAT image. */
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_CARRIED_ITEM);
        return;
    }
}

/* ── Projectiles ──────────────────────────────────────────────────── */

void dm2_v1_render_projectiles(DM2_V1_ViewportState *s)
{
    if (!s || !s->framebuffer) return;
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;
    DM2_V1_ProjectileRenderPlan plan;

    /* DM2 projectile rendering:
     * skproject SKWIN/SkWinCore.cpp lines 10672-10750 routes missiles and
     * clouds through QUERY_DUNGEON_MAP_CHIP_PICT before DRAW_CHIP_OF_MAGIC_MAP.
     * The runtime drain must supply that original GDAT category/type pair;
     * unmapped graphics have no source-owned draw. */

    if (!dm2_v1_viewport_build_projectile_render_plan(s, &plan)) {
        return;
    }

    for (int i = 0; i < plan.projectile_count; i++) {
        const DM2_V1_ProjectileRender *p = &plan.projectiles[i];
        int drawn_asset = 0;

        dm2_modern_tap_at(DM2_MODERN_MISSILE, p->depth, 0);
        s->last_projectile_render_valid = 1;
        s->last_projectile_asset_blit_valid = 0;
        s->last_projectile_draw_order = i;
        s->last_projectile_render = *p;
        memset(&s->last_projectile_asset_blit, 0,
               sizeof(s->last_projectile_asset_blit));
        s->last_projectile_asset_src_w = 0;
        s->last_projectile_asset_src_h = 0;
        s->last_projectile_asset_src_stride = 0;

        {
            const uint8_t *pixels = NULL;
            int src_w = 0;
            int src_h = 0;
            int src_stride = 0;
            if (p->gdat_index != 0 &&
                dm2_v1_fetch_viewport_local_material(
                    s, p->gdat_index, &pixels, &src_w, &src_h,
                    &src_stride) == 0 &&
                pixels && src_w > 0 && src_h > 0) {
                DM2_V1_ProjectileAssetBlit blit;
                if (dm2_v1_viewport_projectile_asset_blit(
                        p,
                        src_w,
                        src_h,
                        src_stride,
                        s->party_dir,
                        s->tick_count,
                        &s->random_seed,
                        &blit)) {
                    {
                    uint8_t lit[256];
                    dm2_v1_blit_scaled_material_bitmap_region_mapped(
                        s, vp,
                        stride,
                        blit.dst_rect.x,
                        blit.dst_rect.y,
                        blit.dst_rect.w,
                        blit.dst_rect.h,
                        pixels,
                        blit.frame_x,
                        blit.frame_y,
                        blit.frame_w,
                        blit.frame_h,
                        blit.src_stride,
                        blit.transparent_color,
                        blit.flip_mirror,
                        &s->gdat_sprite_palette_consumed_count,
                        dm2_v1_lit_active_palette(s,
                            dm2_v1_object_light_distance(
                                s, p->source_map_x, p->source_map_y, p->depth),
                            blit.transparent_color, lit));
                    }
                    ++s->asset_projectile_drawn_count;
                    if (s->projectile_material_drawn_count <
                        DM2_MAX_PROJECTILES) {
                        s->projectile_material_gdat_indices[
                            s->projectile_material_drawn_count++] =
                            p->gdat_index;
                    }
                    s->last_projectile_asset_blit_valid = 1;
                    s->last_projectile_asset_blit = blit;
                    s->last_projectile_asset_blit.draw_order = i;
                    s->last_projectile_asset_src_w = src_w;
                    s->last_projectile_asset_src_h = src_h;
                    s->last_projectile_asset_src_stride =
                        src_stride > 0 ? src_stride : src_w;
                    drawn_asset = 1;
                }
            }
        }
        if (!drawn_asset) {
            /* Missile/cloud map chips have no source-independent visual. */
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PROJECTILE);
            continue;
        }
    }
}

/* ── Weather overlay ──────────────────────────────────────────────── */

/* SKWINSPX skguivwp.cpp::DM2_DRAW_RAIN, skgdtqdb.cpp::
 * DM2_QUERY_RAINFALL_PARAM and gfxblit.cpp::DM2_blit_specialeffects.
 * The rain streaks are a separate RECT_702 pass over the dungeon bitmap.
 * The source consumes two RAND calls, in order, only after the zone and
 * rectangle gates. Never synthesize a weather flag or image. */
void dm2_v1_render_source_rain(DM2_V1_ViewportState *s)
{
    DM2_V1_InterfaceRect source_rect;
    DM2_V1_BlitRect rect;
    DM2_V1_BlitterState blitter;
    DM2_V1_BlitCallbacks callbacks = {0};
    DM2_V1_RainfallParamReceipt rainfall;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16];
    uint8_t *image = NULL, *packed = NULL;
    uint32_t palette_hash = 0u;
    int width = 0, height = 0, start, end;
    size_t count;

    if (!s || !s->source_rain_valid || !s->source_rain_flag ||
        s->source_rain_zone < 0 || s->source_rain_zone > 4 ||
        !dm2_v1_update_weather_table1d6b76[4 * s->source_rain_zone + 0x72] ||
        !s->asset_loader || !s->framebuffer || !s->source_rand24 ||
        s->fb_stride != DM2_GFX_BACKBUFFER_W ||
        !s->render_dungeon_backbuffer_only ||
        !dm2_v1_boot_query_blit_rect_from_loader(
            s->asset_loader, 0x2beu, DM2_GFX_BACKBUFFER_W,
            DM2_GFX_BACKBUFFER_H, &source_rect, NULL, NULL) ||
        source_rect.x < 0 || source_rect.y < 0 ||
        source_rect.w <= 0 || source_rect.h <= 0 ||
        source_rect.x + source_rect.w > DM2_GFX_BACKBUFFER_W ||
        source_rect.y + source_rect.h > DM2_GFX_BACKBUFFER_H ||
        !dm2_v1_weather_query_rainfall_param_receipt(
            s->source_rain_flag, s->source_rain_wind,
            s->source_rain_party_direction, &rainfall)) return;
    dm2_modern_tap_rain(&rainfall);
    image = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_ENVIRONMENT, s->source_rain_graphicsset,
        rainfall.image_field, &width, &height, &format);
    if (!image || width <= 0 || height <= 0 || (width & 1) ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_ENVIRONMENT, s->source_rain_graphicsset,
            rainfall.image_field, palette, &palette_hash) || !palette_hash)
        goto done;
    count = (size_t)width * (size_t)height;
    if (count < 72u || count > 32767u) goto done;
    packed = malloc(count / 2u);
    if (!packed) goto done;
    for (size_t i = 0; i < count; i += 2u) {
        size_t a = i, b = i + 1u;
        if (rainfall.mirror_phase) {
            size_t row = i / (size_t)width;
            size_t x = i % (size_t)width;
            a = row * (size_t)width + (size_t)width - 1u - x;
            b = a - 1u;
        }
        if (image[a] > 15u || image[b] > 15u) goto done;
        packed[i / 2u] = (uint8_t)((image[a] << 4) | image[b]);
    }
    start = (int)(s->source_rand24(s->source_rand_user) & 0xffu);
    end = (int)count - 40 -
          (int)(s->source_rand24(s->source_rand_user) & 0x1fu);
    /* The source blitter requires a positive first span. Retain the RNG
     * calls but defer an unrepresentable source span rather than read
     * outside the decoded image. */
    if (start >= end) goto done;
    dm2_v1_cut_to_half_step(s, &source_rect.x, &source_rect.y,
                            &source_rect.w, &source_rect.h);
    rect = (DM2_V1_BlitRect){(int16_t)source_rect.x, (int16_t)source_rect.y,
        (int16_t)source_rect.w, (int16_t)source_rect.h};
    callbacks.ctx = palette;
    callbacks.update_blit_palette = dm2_v1_source_effect_palette_update;
    callbacks.get_pal16to256 = dm2_v1_source_effect_palette_get;
    dm2_v1_blit_init(&blitter, NULL, callbacks);
    dm2_v1_blit_specialeffects(&blitter, packed, s->framebuffer, NULL,
        &rect, (int16_t)end, (int16_t)start, (int16_t)s->fb_stride, 0, palette);
    ++s->source_rain_draw_count;
done:
    free(packed);
    dm2_v1_asset_free_pixels(image);
}

void dm2_v1_render_weather_overlay(DM2_V1_ViewportState *s)
{
    const DM2_V1_WeatherRendererReceipt *receipt;
    const uint8_t *pixels[DM2_V1_WEATHER_MAX_SLOTS] = { NULL, NULL, NULL };
    int widths[DM2_V1_WEATHER_MAX_SLOTS] = { 0, 0, 0 };
    int heights[DM2_V1_WEATHER_MAX_SLOTS] = { 0, 0, 0 };
    int strides[DM2_V1_WEATHER_MAX_SLOTS] = { 0, 0, 0 };
    unsigned int i;

    if (!s) return;
    s->gdat_weather_renderer_consumed_hash = 0u;
    s->gdat_weather_renderer_consumed_command_count = 0u;
    if (!s->gdat_weather_renderer_receipt) return;
    receipt = s->gdat_weather_renderer_receipt;
    if (receipt->command_count == 0u) return;

    /* skproject c_weather.cpp:221-266 fills cloud then rain slots; each is
     * realized through c_querydb.cpp DM2_QUERY_TEMP_PICST:2381. Preflight
     * the complete source transaction so a later missing ENVIRONMENT image
     * cannot leave an earlier cloud layer on the frame. */
    for (i = 0u; i < receipt->command_count; ++i) {
        const DM2_V1_WeatherDrawPlan *draw = &receipt->draws[i];
        const DM2_V1_WeatherDestinationClip *clip = &receipt->clips[i];
        int gdat_index;
        if (!draw->valid || !clip->valid || draw->material_hash == 0u ||
            draw->image_field < DM2_V1_WEATHER_BOLT_CMD_BASE ||
            draw->image_field > DM2_V1_WEATHER_RAIN_STORM_CMD ||
            draw->source_right <= draw->source_left ||
            draw->source_bottom <= draw->source_top ||
            draw->scale_x == 0u || draw->scale_x > 0x40u ||
            draw->scale_y == 0u || draw->scale_y > 0x40u ||
            clip->w <= 0 || clip->h <= 0 ||
            dm2_v1_viewport_calc_stretched_size(clip->w, draw->scale_x) <= 0 ||
            dm2_v1_viewport_calc_stretched_size(clip->h, draw->scale_y) <= 0) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WEATHER);
            return;
        }
        gdat_index = dm2_v1_viewport_weather_environment_graphic_index(
            s->gdat_weather_renderer_graphicsset, draw->image_field);
        if (gdat_index == 0 || dm2_v1_fetch_viewport_local_material(
                s, gdat_index, &pixels[i], &widths[i], &heights[i],
                &strides[i]) != 0 || !pixels[i] ||
            widths[i] != draw->source_right - draw->source_left ||
            heights[i] != draw->source_bottom - draw->source_top ||
            strides[i] < widths[i] ||
            draw->decoded_pixel_count !=
                (uint32_t)((size_t)widths[i] * (size_t)heights[i]) ||
            dm2_v1_weather_pixels_hash(pixels[i], widths[i], heights[i],
                                       strides[i]) !=
                draw->decoded_pixels_hash ||
            s->active_asset_palette_hash != draw->local_palette_hash) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WEATHER);
            return;
        }
    }
    for (i = 0u; i < receipt->command_count; ++i) {
        const DM2_V1_WeatherDrawPlan *draw = &receipt->draws[i];
        const DM2_V1_WeatherDestinationClip *clip = &receipt->clips[i];
        int dst_w = dm2_v1_viewport_calc_stretched_size(
            clip->w, draw->scale_x);
        int dst_h = dm2_v1_viewport_calc_stretched_size(
            clip->h, draw->scale_y);

        /* skproject c_bkgrnd.cpp::ENVIRONMENT_DRAW_DISTANT_ELEMENT passes
         * the source slot's offset, stretch and FW-selected mirror through
         * DRAW_TEMP_PICST.  The receipt has already bound its original CD
         * clip and IMG3 bounds; consume those exact transform values here
         * instead of silently treating every layer as an unmirrored 1:1 blit.
         */
        dm2_v1_blit_scaled_material_bitmap_region_ex(
            s, s->framebuffer, s->fb_stride,
            clip->x + draw->draw_offset_x, clip->y + draw->draw_offset_y,
            dst_w, dst_h, pixels[i], 0, 0, widths[i], heights[i], strides[i],
            DM2_COLOR_TRANSPARENT, draw->mirror_flip ? 1 : 0,
            &s->gdat_scene_weather_consumed_count);
        ++s->asset_weather_drawn_count;
    }
    s->gdat_weather_renderer_consumed_hash = receipt->renderer_hash;
    s->gdat_weather_renderer_consumed_command_count = receipt->command_count;
}

/* ── UI Chrome ────────────────────────────────────────────────────── */

static uint32_t dm2_v1_viewport_hash_gdat_asset(uint32_t hash,
                                                int gdat_index,
                                                int w,
                                                int h)
{
    hash ^= (uint32_t)gdat_index;
    hash *= 16777619u;
    hash ^= (uint32_t)w;
    hash *= 16777619u;
    hash ^= (uint32_t)h;
    hash *= 16777619u;
    return hash;
}

static uint8_t dm2_v1_hud_palette_color(DM2_V1_ViewportState *s,
                                        uint8_t logical_color)
{
    if (!s || !s->gdat_interface_palette_ready || logical_color >= 16u) {
        return logical_color;
    }
    ++s->gdat_interface_palette_consumed_count;
    return s->gdat_interface_palette16[logical_color];
}

/* SKWINSPX skguidrw.cpp:218-228 offsets only the scaled rectangle for
 * its black shadow. dm2data.cpp:1437-1438 initializes both offsets to 1.
 * The unfilled part of the source pane must remain visible. */
static void dm2_v1_draw_hud_stat_fill(DM2_V1_ViewportState *s,
                                      const DM2_V1_ViewportRect *fill,
                                      uint8_t color)
{
    DM2_V1_ViewportRect shadow;
    if (!s || !fill || fill->w <= 0 || fill->h <= 0) return;
    shadow = *fill;
    ++shadow.x;
    ++shadow.y;
    dm2_v1_fill_rect(s, &shadow, dm2_v1_hud_palette_color(s, DM2_COL_BLACK));
    dm2_v1_fill_rect(s, fill, dm2_v1_hud_palette_color(s, color));
}


static uint8_t dm2_v1_hud_text_palette_color(DM2_V1_ViewportState *s,
                                             uint8_t logical_color)
{
    if (!s || logical_color >= 16u) return logical_color;
    if (s->gdat_interface_text_palette_ready) {
        ++s->gdat_interface_action_palette_consumed_count;
        return s->gdat_interface_text_palette16[logical_color];
    }
    return dm2_v1_hud_palette_color(s, logical_color);
}

typedef struct {
    DM2_V1_ViewportState *s;
    int x, y;
    uint8_t color;
    uint8_t *letters; /* the same dots for Modern, or NULL */
    int letters_x, letters_y, letters_width, letters_height;
    uint8_t letter;
} DM2_V1_KanaPen;

static void dm2_v1_kana_pen_dot(void *context, int x, int y)
{
    DM2_V1_KanaPen *pen = context;
    DM2_V1_ViewportRect pixel = { pen->x + x, pen->y + y, 1, 1 };
    dm2_v1_fill_rect(pen->s, &pixel, pen->color);
    x = pixel.x - pen->letters_x;
    y = pixel.y - pen->letters_y;
    if (pen->letters && x >= 0 && y >= 0 && x < pen->letters_width &&
        y < pen->letters_height)
        pen->letters[y * pen->letters_width + x] = pen->letter;
}

/* DRAW_STRONG_TEXT in the Japanese font. y is the top row that plain letters
 * would have at the same place. */
static void dm2_v1_render_kana_strong(DM2_V1_ViewportState *s, int x, int y,
    const char *text, uint8_t shadow, uint8_t color)
{
    DM2_V1_KanaPen pen;
    memset(&pen, 0, sizeof(pen));
    pen.s = s;
    for (int pass = 0; pass < 3; ++pass) {
        pen.x = x + (pass == 1);
        pen.y = y - DM2_V1_KANA_ABOVE_ASCII_TOP + (pass < 2);
        pen.color = pass < 2 ? shadow : color;
        (void)dm2_v1_kana_draw(text, dm2_v1_kana_pen_dot, &pen);
    }
}

static int dm2_v1_render_hud_source_font(
    DM2_V1_ViewportState *s,
    const DM2_V1_ViewportRect *rect,
    const char *text,
    uint8_t foreground,
    uint8_t background,
    int transparent_background)
{
    int glyph_count = 0;
    int skip_glyphs = 0;

    if (!s || !s->framebuffer || !rect || !text ||
        !s->gdat_interface_font_rows || s->gdat_interface_font_hash == 0u) {
        return 0;
    }
    /* DRAW_STRING has no glyph transaction for an empty source name.  A
     * resumed SKSAVE can retain such a champion slot; accepting its exact
     * no-draw result is distinct from accepting a missing font. */
    if (!text[0]) return 1;
    /* skproject DRAW_STRING dispatches high-bit text through DRAW_MBCS_STR.
     * The canonical PC G1 graphics corpus has no category-0x1c font entry,
     * so QUERY_CHAR_METRICS returns NULL and the original consumes the byte
     * without blitting a substitute glyph.  Keep that source-owned no-draw
     * outcome: the ASCII dt07/0 table is not a valid replacement font. */
    if (dm2_v1_text_is_kana(text)) {
        DM2_V1_KanaPen pen;
        memset(&pen, 0, sizeof(pen));
        pen.s = s;
        pen.x = rect->x;
        pen.y = rect->y - DM2_V1_KANA_ABOVE_ASCII_TOP;
        pen.color = dm2_v1_hud_text_palette_color(s, foreground);
        return dm2_v1_kana_draw(text, dm2_v1_kana_pen_dot, &pen);
    }
    for (int glyph = 0; text[glyph] && glyph < 80; ++glyph) {
        if ((unsigned char)text[glyph] & 0x80u) return 1;
    }
    /* skproject/SKWIN/SkWinCore.cpp QUERY_FONT expands each dt07/0 byte
     * into three pixels in the order 0x10, 0x04, 0x01 for six rows. */
    for (int glyph = 0; text[glyph] && glyph < 80; ++glyph) {
        unsigned char character = (unsigned char)text[glyph];
        if (character >= 128u) {
            break;
        }
        if (rect->x + glyph * 3 + 2 < 0 ||
            rect->x + glyph * 3 >= dm2_v1_viewport_draw_width(s)) {
            skip_glyphs++;
            continue;
        }
        for (int row = 0; row < 6; ++row) {
            uint8_t bits = s->gdat_interface_font_rows[row * 128 + character];
            for (int column = 0; column < 3; ++column) {
                DM2_V1_ViewportRect pixel = {
                    rect->x + glyph * 3 + column, rect->y + row, 1, 1
                };
                if (bits & (0x10u >> (column * 2))) {
                    dm2_v1_fill_rect(s, &pixel,
                        dm2_v1_hud_text_palette_color(s, foreground));
                } else if (!transparent_background) {
                    dm2_v1_fill_rect(s, &pixel,
                        dm2_v1_hud_text_palette_color(s, background));
                }
            }
        }
        ++glyph_count;
    }
    s->gdat_interface_font_consumed_count += glyph_count + skip_glyphs;
    return glyph_count + skip_glyphs > 0;
}

/* c_gfx_str.cpp:590 DM2_DRAW_TEXT_TO_BACKBUFF: the text is centred on x by
 * QUERY_STR_METRICS (six pixels a letter, one less in all) and DRAW_STRING
 * ends its six rows one pixel below y. DRAW_STRONG_TEXT writes two shadow
 * passes in colour 0 first. */
static void dm2_v1_render_shop_name(
    DM2_V1_ViewportState *s, const DM2_V1_WallOrnamentRender *entry)
{
    /* A Japanese letter can take 15 pixels for its two bytes. */
    enum { NAME_W = 8 * (int)sizeof(entry->shop_name) + 2, NAME_H = 16 };
    int text_width, text_height, rows;
    uint8_t letters[NAME_W * NAME_H] = {0}; /* the same name for Modern */
    uint8_t colors[256] = {0};
    const uint8_t *palette;
    const uint8_t *lit = NULL;
    uint8_t lit_palette[16];
    size_t length = strlen(entry->shop_name);
    int x, y;
    if (length == 0u || !s->gdat_interface_font_rows ||
        s->gdat_interface_font_hash == 0u || !s->gdat_interface_palette_ready ||
        (s->source_materials_required &&
         (!s->gdat_c_light_receipt_ready ||
          !s->gdat_interface_text_palette_ready))) return;
    palette = s->gdat_interface_text_palette_ready
        ? s->gdat_interface_text_palette16 : s->gdat_interface_palette16;
    /* DM2_query_B073 darkens the text palette to the scene (v1e12d2). */
    memcpy(lit_palette, palette, sizeof(lit_palette));
    if (dm2_v1_apply_wall_picture_light(s, lit_palette, 16u, 0, -1))
        lit = lit_palette;
    dm2_v1_text_size(entry->shop_name, &text_width, &text_height);
    x = entry->shop_name_x - (text_width >> 1);
    y = entry->shop_name_y - 4;
    rows = 8;
    if (dm2_v1_text_is_kana(entry->shop_name)) {
        y -= DM2_V1_KANA_ABOVE_ASCII_TOP;
        rows = NAME_H;
    }
    for (int pass = 0; pass < 3; ++pass) {
        uint8_t color = lit ? lit[pass < 2 ? 0 : 15] :
            dm2_v1_hud_text_palette_color(s, palette[pass < 2 ? 0 : 15]);
        colors[pass < 2 ? 1 : 2] = color;
        if (rows == NAME_H) {
            DM2_V1_KanaPen pen = { s, x + (pass == 1), y + (pass < 2), color,
                letters, x, y, NAME_W, NAME_H, (uint8_t)(pass < 2 ? 1 : 2) };
            (void)dm2_v1_kana_draw(entry->shop_name, dm2_v1_kana_pen_dot, &pen);
            continue;
        }
        for (size_t glyph = 0u; glyph < length; ++glyph) {
            unsigned char ch = (unsigned char)entry->shop_name[glyph];
            if (ch >= 128u) continue;
            for (int row = 0; row < 6; ++row) {
                uint8_t bits = s->gdat_interface_font_rows[row * 128 + ch];
                for (int col = 0; col < 5; ++col) {
                    DM2_V1_ViewportRect pixel = {
                        x + (int)glyph * 6 + col + (pass == 1),
                        y + row + (pass < 2), 1, 1 };
                    if (bits & (0x10u >> col)) {
                        letters[(row + (pass < 2)) * NAME_W + pixel.x - x] =
                            pass < 2 ? 1 : 2;
                        dm2_v1_fill_rect(s, &pixel, color);
                    }
                }
            }
        }
    }
    dm2_modern_tap_image(0, 0, 0);
    dm2_modern_tap_picture(s, s->framebuffer, x, y, text_width + 2, rows,
        letters, 0, 0, text_width + 2, rows, NAME_W, 0, 0, colors);
    s->gdat_interface_font_consumed_count += (int)length;
    s->gdat_interface_action_palette_consumed_count++;
    ++s->asset_wall_ornament_drawn_count;
}

/* SKWIN/SkWinCore.cpp:7948-7984, 7910-7946 and 33297-33405.
 * QUERY_STR_METRICS uses a six-pixel advance and QUERY_FONT expands
 * each row into six pixels. DRAW_STRONG_TEXT adds two shadow passes. */
static int dm2_v1_render_hud_name_at_rect(
    DM2_V1_ViewportState *s, uint16_t rect_id, const char *name, int leader)
{
    DM2_V1_InterfaceRect rect;
    size_t length = 0;
    if (!s || !name) return 0;
    if (dm2_v1_text_is_kana(name)) {
        int width, height;
        dm2_v1_text_size(name, &width, &height);
        if (width <= 0) return 1;
        if (!s->asset_profile || !dm2_v1_boot_query_blit_rect_for_dimensions(
                (const DM2_V1_BootProfile *)s->asset_profile, rect_id,
                width, height, &rect)) return 0;
        dm2_v1_render_kana_strong(s, rect.x, rect.y + rect.h - 5, name,
            dm2_v1_hud_text_palette_color(s, DM2_COL_BLACK),
            dm2_v1_hud_text_palette_color(
                s, leader ? DM2_COL_ORANGE : DM2_COL_WHITE));
        return 1;
    }
    while (length < DM2_V1_HUD_CHAMPION_NAME_MAX && name[length]) {
        if ((unsigned char)name[length] >= 128u) return 1;
        ++length;
    }
    if (!length) return 1;
    if (!s->asset_profile || !s->gdat_interface_font_rows || !s->gdat_interface_font_hash ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            (const DM2_V1_BootProfile *)s->asset_profile, rect_id,
            (int)length * 6 - 1, 5, &rect)) return 0;
    for (int pass = 0; pass < 3; ++pass) {
        int dx = pass == 1, dy = pass < 2;
        uint8_t color = dm2_v1_hud_text_palette_color(
            s, pass < 2 ? DM2_COL_BLACK : leader ? DM2_COL_ORANGE : DM2_COL_WHITE);
        for (size_t glyph = 0; glyph < length; ++glyph) {
            for (int row = 0; row < 6; ++row) {
                uint8_t bits = s->gdat_interface_font_rows[
                    row * 128 + (unsigned char)name[glyph]];
                for (int col = 0; col < 5; ++col) {
                    if (bits & (0x10u >> col)) {
                        DM2_V1_ViewportRect pixel = {
                            rect.x + (int)glyph * 6 + col + dx,
                            rect.y + row + dy, 1, 1 };
                        dm2_v1_fill_rect(s, &pixel, color);
                    }
                }
            }
        }
    }
    s->gdat_interface_font_consumed_count += (int)length;
    return 1;
}

static int dm2_v1_render_hud_champion_name(
    DM2_V1_ViewportState *s, int slot, const char *name, int leader)
{
    if (slot < 0 || slot >= 4) return 0;
    return dm2_v1_render_hud_name_at_rect(s, (uint16_t)(165 + slot),
                                          name, leader);
}

/* skguidr5.cpp:282-287 draws INTERFACE_GENERAL/4/14 at RECT_59
 * before the active name. The authentic Towns corpus contains this U4
 * picture; /4/20 from the preceding source call is absent in that corpus. */
static int dm2_v1_render_fmtowns_command_slot_button(DM2_V1_ViewportState *s)
{
    DM2_V1_InterfaceRect rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int width = 0, height = 0;
    int16_t source_x = 0, source_y = 0;
    uint8_t palette[16];
    uint32_t palette_hash = 0u;
    uint8_t *pixels;
    if (!s || !s->asset_loader || !s->asset_profile || !s->framebuffer ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, 14, palette,
            &palette_hash) || !palette_hash) return 0;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, 14, &width, &height, &format);
    if (!pixels) return 0;
    if (format != DM2_IMG_FMT_U4 || width != 17 || height != 9 ||
        !dm2_v1_boot_query_blit_rect_details(
            (const DM2_V1_BootProfile *)s->asset_profile, 0x3bu,
            width, height, &rect, &source_x, &source_y) ||
        source_x < 0 || source_y < 0 || rect.w <= 0 || rect.h <= 0 ||
        source_x + rect.w > width || source_y + rect.h > height ||
        rect.x < 0 || rect.y < 0 || rect.x + rect.w > DM2_VP_WIDTH ||
        rect.y + rect.h > dm2_v1_viewport_draw_height(s)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    /* Towns U4 selectors are physical palette indices. The source call
     * uses the default opaque blit, including its zero-valued pixels. */
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x)
            s->framebuffer[(rect.y + y) * s->fb_stride + rect.x + x] =
                pixels[(source_y + y) * width + source_x + x];
    dm2_v1_asset_free_pixels(pixels);
    return 1;
}

/* SKWINDOS/dm2bya.cpp:2515-2521 paints both opaque command-slot
 * pictures before the name. The DOS images carry their own local palettes. */
static int dm2_v1_render_dos_command_slot_buttons(DM2_V1_ViewportState *s)
{
    static const int fields[2] = {20, 14};
    static const uint16_t rects[2] = {0x3cu, 0x3bu};
    if (!s || !s->asset_loader || !s->asset_profile || !s->framebuffer)
        return 0;
    for (int i = 0; i < 2; ++i) {
        DM2_V1_InterfaceRect rect;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        int width = 0, height = 0;
        int16_t sx = 0, sy = 0;
        uint8_t palette[16];
        uint32_t hash = 0u;
        uint8_t *pixels;
        if (!dm2_v1_asset_load_image_local_palette(s->asset_loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, fields[i], palette,
                &hash) || !hash) return 0;
        pixels = dm2_v1_asset_load_image_field(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, fields[i],
            &width, &height, &format);
        if (!pixels) return 0;
        if ((format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4) || width != (i == 0 ? 74 : 17) ||
            height != 9 || !dm2_v1_boot_query_blit_rect_details(
                (const DM2_V1_BootProfile *)s->asset_profile, rects[i],
                width, height, &rect, &sx, &sy) || sx < 0 || sy < 0 ||
            rect.w <= 0 || rect.h <= 0 || sx + rect.w > width ||
            sy + rect.h > height || rect.x < 0 || rect.y < 0 ||
            rect.x + rect.w > DM2_VP_WIDTH ||
            rect.y + rect.h > dm2_v1_viewport_draw_height(s)) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        for (int y = 0; y < rect.h; ++y)
            for (int x = 0; x < rect.w; ++x) {
                uint8_t pixel = pixels[(sy + y) * width + sx + x];
                s->framebuffer[(rect.y + y) * s->fb_stride + rect.x + x] =
                    pixel < 16u ? palette[pixel] : pixel;
            }
        dm2_v1_asset_free_pixels(pixels);
    }
    return 1;
}

/* SKWINSPX/skguidr5.cpp:290-312 and SKULLWIN/c_gfx_str.cpp:166-185.
 * DRAW_PLAYER_DAMAGE paints the local-palette icon at B1+hero with ALPHA_A,
 * then DRAW_BUTTON_STR paints one unshadowed RAW7 number on the same button.
 * Without the 0x4000 flag DRAW_STRING fills the 6x6 box of every letter
 * with the background color. */
static int dm2_v1_render_hud_player_damage(DM2_V1_ViewportState *s, int slot)
{
    DM2_V1_SkprojectDrawPlayerDamageReceipt draw;
    DM2_V1_InterfaceRect icon_rect, text_rect;
    const DM2_V1_HudChampionState *hero;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16];
    uint32_t palette_hash = 0u;
    uint8_t *pixels;
    int width = 0, height = 0, text_width, text_length = 0;
    int16_t source_x = 0, source_y = 0;
    int16_t text_source_x = 0, text_source_y = 0;
    if (!s || slot < 0 || slot >= DM2_V1_HUD_CHAMPION_SLOT_COUNT ||
        !s->asset_profile || !s->asset_loader || !s->framebuffer)
        return 0;
    hero = &s->hud_party.champions[slot];
    if (!hero->damage_source_bound) return 0;
    /* REFRESH_PLAYER_STAT_DISP draws the bars and the star when flag 0x800 is
     * set, and then both stay on the screen. The flag is not a reason to
     * leave the star out of a whole new picture. */
    if (hero->current_hp <= 0 || hero->damage_timeridx < 0) return 1;
    if (hero->damage_suffered < 0 ||
        !dm2_v1_skproject_draw_player_damage((uint16_t)slot,
            (uint16_t)hero->damage_suffered, &draw) || !draw.valid ||
        draw.damage_icon.category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
        draw.damage_icon.cls2 != 2u || draw.damage_icon.entry != 3u ||
        draw.damage_icon.button_id != (uint16_t)(0xb1 + slot) ||
        draw.text_button_id != draw.damage_icon.button_id ||
        draw.foreground_color != 15u || draw.background_color != 8u ||
        !s->gdat_interface_font_rows || !s->gdat_interface_font_hash)
        return 0;
    while (text_length < 5 && draw.damage_text[text_length]) ++text_length;
    text_width = text_length * 6 - 1;
    if (text_length < 1 || text_length > 4 ||
        !dm2_v1_boot_query_blit_rect_details(
            (const DM2_V1_BootProfile *)s->asset_profile,
            draw.text_button_id, text_width, 5, &text_rect,
            &text_source_x, &text_source_y) ||
        text_rect.w <= 0 || text_rect.h <= 0 ||
        text_source_x < 0 || text_source_y < 0 ||
        text_source_x + text_rect.w > text_width ||
        text_source_y + text_rect.h > 5)
        return 0;
    for (int glyph = 0; glyph < text_length; ++glyph)
        if (draw.damage_text[glyph] < '0' ||
            draw.damage_text[glyph] > '9') return 0;
    if (!dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, 3,
            palette, &palette_hash) || !palette_hash) return 0;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, 3,
        &width, &height, &format);
    if (!pixels) return 0;
    if ((format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4) ||
        width <= 0 || height <= 0 ||
        !dm2_v1_boot_query_blit_rect_details(
            (const DM2_V1_BootProfile *)s->asset_profile,
            draw.damage_icon.button_id, width, height, &icon_rect,
            &source_x, &source_y) ||
        source_x < 0 || source_y < 0 || icon_rect.w <= 0 ||
        icon_rect.h <= 0 || source_x + icon_rect.w > width ||
        source_y + icon_rect.h > height || icon_rect.x < 0 ||
        icon_rect.y < 0 || icon_rect.x + icon_rect.w > DM2_VP_WIDTH ||
        icon_rect.y + icon_rect.h > dm2_v1_viewport_draw_height(s)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    for (int y = 0; y < icon_rect.h; ++y)
        for (int x = 0; x < icon_rect.w; ++x) {
            uint8_t pixel = pixels[(source_y + y) * width + source_x + x];
            if (pixel == 10u) continue;
            if (pixel >= 16u) {
                dm2_v1_asset_free_pixels(pixels);
                return 0;
            }
            s->framebuffer[(icon_rect.y + y) * s->fb_stride + icon_rect.x + x] =
                palette[pixel];
        }
    dm2_v1_asset_free_pixels(pixels);
    for (int glyph = 0; glyph < text_length; ++glyph) {
        uint8_t ch = (uint8_t)draw.damage_text[glyph];
        for (int row = 0; row < 6; ++row) {
            uint8_t bits = s->gdat_interface_font_rows[row * 128 + ch];
            for (int col = 0; col < 6; ++col) {
                DM2_V1_ViewportRect pixel = {
                    text_rect.x + glyph * 6 + col - text_source_x,
                    text_rect.y + row - text_source_y, 1, 1 };
                if (pixel.x < text_rect.x ||
                    pixel.x >= text_rect.x + text_rect.w + 1 ||
                    pixel.y < text_rect.y ||
                    pixel.y >= text_rect.y + text_rect.h + 1)
                    continue;
                dm2_v1_fill_rect(s, &pixel, dm2_v1_hud_text_palette_color(s,
                    col < 5 && (bits & (0x10u >> col)) ? 15u : 8u));
            }
        }
    }
    s->gdat_interface_font_consumed_count += text_length;
    return 1;
}

static const DM2_V1_GdatHudM11Command *dm2_v1_hud_plan_command(
    DM2_V1_ViewportState *s, int gdat_index,
    const DM2_V1_ViewportRect *rect, int kind)
{
    const DM2_V1_GdatHudM11CommandPlan *plan;

    if (!s || !rect || !(plan = s->gdat_hud_material_plan) ||
        !plan->valid ||
        plan->command_count < DM2_V1_GDAT_HUD_M11_STATIC_OUTDOOR_COMMAND_COUNT ||
        plan->command_count > DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
        plan->command_hash == 0u ||
        plan->command_hash !=
            dm2_v1_gdat_hud_m11_command_plan_hash(plan)) {
        return NULL;
    }
    for (int i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *command = &plan->commands[i];
        const int amiga_squad_panel =
            kind == DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL &&
            command->gdat_category == DM2_GDAT_CATEGORY_GRAPHICSSET &&
            command->gdat_field == 0xf5;
        int dest_match = kind == DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT ||
            amiga_squad_panel ||
            (command->destination.x == rect->x && command->destination.y == rect->y &&
             command->destination.w == rect->w && command->destination.h == rect->h);
        int pixel_ok = command->pixels && command->width > 0 && command->height > 0 &&
            command->palette_hash != 0u && command->decoded_hash != 0u &&
            command->material_source_bytes &&
            command->material_source_byte_count == command->raw_byte_count &&
            command->material_receipt_hash != 0u;
        int hash_ok = command->decoded_hash ==
                dm2_v1_gdat_hud_m11_command_pixel_hash(command) &&
            command->palette_hash ==
                dm2_v1_weather_pixels_hash(command->palette16, 16, 1, 16);
        if (command->kind == kind && command->viewport_gdat_index == gdat_index &&
            dest_match && pixel_ok && hash_ok) {
            return command;
        }
    }
    return NULL;
}

static int dm2_v1_render_hud_plan_command(DM2_V1_ViewportState *s,
                                           int gdat_index,
                                           const DM2_V1_ViewportRect *rect,
                                           int kind)
{
    const DM2_V1_GdatHudM11Command *command =
        dm2_v1_hud_plan_command(s, gdat_index, rect, kind);
    int amiga_squad_panel;
    if (!command) return 0;
    amiga_squad_panel = kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL &&
        command->gdat_category == DM2_GDAT_CATEGORY_GRAPHICSSET &&
        command->gdat_field == 0xf5;
    memcpy(s->active_asset_palette16, command->palette16,
           sizeof(s->active_asset_palette16));
    s->active_asset_palette_hash = command->palette_hash;
    s->active_asset_palette_ready = 1;
    if (amiga_squad_panel) {
        const DM2_V1_GdatSceneM11CommandPlan *scene =
            s->gdat_scene_material_plan;
        const DM2_V1_ViewportRect *destination = &command->destination;
        if (!s->asset_loader || s->asset_loader->gdat_version != 5u ||
            !s->asset_loader->big_endian ||
            !dm2_v1_asset_loader_uses_physical_16_color_palette(
                s->asset_loader) || !scene || !scene->valid ||
            command->gdat_index != scene->graphicsset ||
            command->destination_rect_id != 47u ||
            command->destination_table_hash == 0u ||
            command->format != DM2_IMG_FMT_IMG3 ||
            command->width != destination->w ||
            command->height != destination->h ||
            destination->x < 0 || destination->y < 0 ||
            destination->w <= 0 || destination->h <= 0 ||
            destination->x + destination->w > dm2_v1_viewport_draw_width(s) ||
            destination->y + destination->h > dm2_v1_viewport_draw_height(s)) {
            return 0;
        }
        for (int color = 0; color < 16; ++color) {
            if (command->palette16[color] != (uint8_t)color) return 0;
        }
        /* SKProject DRAW_ICON_PICT_ENTRY uses color key -1 for F5. The
         * loader has already composed its IMG3 runs with the tracked image
         * underlay, so paint the exact RECT_47-sized result without scaling
         * or dropping physical palette index zero. */
        for (int y = 0; y < destination->h; ++y) {
            for (int x = 0; x < destination->w; ++x) {
                uint8_t pixel = command->pixels[y * command->width + x];
                s->framebuffer[(destination->y + y) * s->fb_stride +
                               destination->x + x] =
                    dm2_v1_material_palette_color(
                        s, pixel, &s->gdat_interface_palette_consumed_count);
            }
        }
        ++s->gdat_hud_material_plan_consumed_count;
        return 1;
    }
    dm2_v1_blit_scaled_material_bitmap(s, s->framebuffer, s->fb_stride,
        rect->x, rect->y, rect->w, rect->h, command->pixels,
        command->width, command->height, command->width,
        DM2_V1_ICON_OPAQUE, &s->gdat_interface_palette_consumed_count);
    ++s->gdat_hud_material_plan_consumed_count;
    return 1;
}

static int dm2_v1_render_hud_core_asset(DM2_V1_ViewportState *s,
                                        const DM2_V1_ViewportRect *rect,
                                        int gdat_index)
{
    const DM2_V1_GdatHudM11Command *plan_command = NULL;
    const uint8_t *pixels = NULL;
    DM2_V1_ViewportHudMaterialRequest request;
    DM2_V1_ViewportHudPresentationCommand command;
    int w = 0;
    int h = 0;
    int stride = 0;
    int field;
    int command_kind;
    int amiga_squad_panel = 0;
    if (!s || !s->framebuffer || !rect || rect->w <= 0 || rect->h <= 0 ||
        gdat_index == 0) return 0;
    command_kind =
        gdat_index == dm2_v1_viewport_hud_core_graphic_index(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR)
            ? DM2_V1_GDAT_HUD_M11_COMMAND_TOP_BAR
        : gdat_index == dm2_v1_viewport_hud_core_graphic_index(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_STRIP)
            ? DM2_V1_GDAT_HUD_M11_COMMAND_ACTION_STRIP
        : gdat_index == dm2_v1_viewport_hud_core_graphic_index(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_GOLD_BOX)
            ? DM2_V1_GDAT_HUD_M11_COMMAND_GOLD_BOX
        : gdat_index == dm2_v1_viewport_hud_core_graphic_index(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_PORTRAIT_PANEL)
            ? DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL
            : DM2_V1_GDAT_HUD_M11_COMMAND_ACTION_ICON;
    if (s->source_materials_required && s->gdat_hud_material_plan) {
        plan_command = dm2_v1_hud_plan_command(s, gdat_index, rect,
                                                command_kind);
        if (!plan_command ||
            !dm2_v1_render_hud_plan_command(s, gdat_index, rect,
                                            command_kind)) return 0;
        /* The plan is the original GDAT material owner.  Retain its exact
         * decoded dimensions in the receipt below; otherwise a successful
         * source blit is recorded as a zero-sized host substitute. */
        pixels = plan_command->pixels;
        w = plan_command->width;
        h = plan_command->height;
        stride = plan_command->width;
        amiga_squad_panel = command_kind ==
                DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL &&
            plan_command->gdat_category == DM2_GDAT_CATEGORY_GRAPHICSSET &&
            plan_command->gdat_field == 0xf5;
    } else if (
        dm2_v1_fetch_viewport_asset(s,
                                    gdat_index,
                                    &pixels,
                                    &w,
                                    &h,
                                    &stride) != 0 ||
        !pixels || w <= 0 || h <= 0) {
        return 0;
    }
    if (!s->source_materials_required || !s->gdat_hud_material_plan) dm2_v1_blit_scaled_material_bitmap(s,
                              s->framebuffer,
                              s->fb_stride,
                              rect->x,
                              rect->y,
                              rect->w,
                              rect->h,
                              pixels,
                              w,
                              h,
                              stride > 0 ? stride : w,
                              DM2_V1_ICON_OPAQUE,
                              /* skproject LOAD_GDAT_INTERFACE_00_02
                               * initializes the INTERFACE_GENERAL palette
                               * used by these chrome images.  Keep its
                               * consumption distinct from map-chip sprite
                               * palettes in the frame ownership receipt. */
                              &s->gdat_interface_palette_consumed_count);
    /* skproject binds dtPalIRGB/dtPalette16 before selecting the chrome
     * bitmap.  Count that source palette binding even if this particular
     * image contains no logical index below 16 (where the pixel loop above
     * would otherwise have no individual remap to count). */
    if (s->gdat_interface_palette_ready) {
        ++s->gdat_interface_palette_consumed_count;
    }
    ++s->asset_hud_core_drawn_count;
    s->last_hud_core_gdat_hash =
        dm2_v1_viewport_hash_gdat_asset(s->last_hud_core_gdat_hash,
                                        gdat_index,
                                        w,
                                        h);
    s->last_hud_core_pixel_count += (uint32_t)(amiga_squad_panel
        ? plan_command->destination.w * plan_command->destination.h
        : rect->w * rect->h);
    field = DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE - gdat_index;
    if (s->source_materials_required &&
        (field == DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR ||
         field == DM2_V1_VIEWPORT_GFX_HUD_CORE_PORTRAIT_PANEL)) {
        const uint8_t *source_palette = plan_command
            ? plan_command->palette16 : s->gdat_interface_palette16;
        uint32_t source_palette_hash = plan_command
            ? plan_command->palette_hash : s->gdat_interface_palette_hash;
        memset(&request, 0, sizeof(request));
        /* A validated M11 HUD plan owns both its original indexed pixels
         * and its palette.  Do not discard that coupled receipt merely
         * because no separate viewport palette callback has run yet. */
        request.valid = source_palette_hash != 0u &&
            field >= 0 && field <= DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK;
        request.gdat_index = gdat_index;
        request.gdat_category = amiga_squad_panel
            ? plan_command->gdat_category
            : DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
        request.gdat_subcategory = amiga_squad_panel
            ? (uint8_t)plan_command->gdat_index : 0u;
        request.gdat_entry = amiga_squad_panel
            ? (uint8_t)plan_command->gdat_field : (uint8_t)field;
        request.field = request.gdat_entry;
        request.indexed_pixels = pixels;
        request.palette16 = source_palette;
        request.palette_hash = source_palette_hash;
        request.palette_entry_count = 16;
        request.width = w;
        request.height = h;
        request.stride = stride > 0 ? stride : w;
        request.transparent_color = amiga_squad_panel &&
                plan_command->source_transparency_key == UINT8_MAX
            ? -1 : DM2_COLOR_TRANSPARENT;
        request.colorkey_palette_index = request.transparent_color < 0
            ? UINT8_MAX : request.palette16[request.transparent_color];
        request.source_rect = (DM2_V1_ViewportRect){ 0, 0, w, h };
        request.destination_rect = amiga_squad_panel
            ? plan_command->destination : *rect;
        memset(&command, 0, sizeof(command));
        command.valid = request.valid && request.indexed_pixels &&
            request.palette16 && request.width > 0 && request.height > 0 &&
            request.stride >= request.width;
        command.material = request;
        command.indexed_pixels = request.indexed_pixels;
        command.palette16 = request.palette16;
        command.transparent_color = request.transparent_color;
        command.source_rect = request.source_rect;
        command.destination_rect = request.destination_rect;
        if (field == DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR) {
            s->last_hud_top_bar_material_request = request;
            s->last_hud_top_bar_presentation_command = command;
        } else {
            s->last_hud_status_panel_material_request = request;
            s->last_hud_status_panel_presentation_command = command;
        }
    }
    return 1;
}

/* ReDMCSB/skproject SKWINSPX/src/v4/skguidrw.cpp DRAW_HAND_ACTION_ICONS
 * selects INTERFACE_GENERAL/4 entry (possession<<1)+side+2 and expands the
 * matching 0x46/0x4a rectangle before DRAW_ICON_PICT_ENTRY. */
/* SKProject DRAW_ITEM_ON_WOOD_PANEL builds a 17x17 transparent temporary
 * picture from a 16x16 image. Held-item silhouettes are offset by one pixel,
 * then the item's 16-entry palette is translated through IG/0/RAW7/1. */
static int dm2_v1_render_hud_wood_panel_image(
    DM2_V1_ViewportState *s,
    const DM2_V1_HudHandActionSource *source,
    const uint8_t *pixels, int width, int height, int stride)
{
    uint8_t local_palette[16];
    const uint8_t *translation = NULL;
    const uint8_t *board_colors = NULL;
    size_t translation_size = 0u;
    int item_x;
    int item_y;
    int draw_width;
    int draw_height;
    uint8_t black;

    if (!s || !source || !pixels || width <= 0 || height <= 0 ||
        stride < width || !source->hand_activable) return 0;
    if (source->item_present && !source->empty_hand) {
        translation = dm2_v1_asset_load_typed_sized(
            s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
            DM2_GDAT_ENTRY_TYPE_RAW7, 1, &translation_size);
        if (!translation || translation_size < 256u) {
            translation = NULL;
            board_colors = dm2_v1_asset_hand_board_colors(s->asset_loader);
            if (!board_colors) return 0;
        }
    }
    for (int color = 0; color < 16; ++color) {
        local_palette[color] = s->active_asset_palette_ready
            ? s->active_asset_palette16[color] : (uint8_t)color;
    }
    item_x = source->destination_rect.x +
        (source->destination_rect.w - 17) / 2;
    item_y = source->destination_rect.y +
        (source->destination_rect.h - 17) / 2;
    draw_width = width < 16 ? width : 16;
    draw_height = height < 16 ? height : 16;
    black = dm2_v1_hud_palette_color(s, DM2_COL_BLACK);

    /* DRAW_ITEM_ON_WOOD_PANEL completes its silhouette pass before it draws
     * the translated item, so opaque pixels in the final icon cover shadow. */
    if (!source->empty_hand) {
        for (int y = 0; y < draw_height; ++y) {
            const int shadow_y = item_y + y + 1;
            if ((unsigned)shadow_y >=
                (unsigned)dm2_v1_viewport_draw_height(s)) continue;
            for (int x = 0; x < draw_width; ++x) {
                const uint8_t pixel = pixels[y * stride + x];
                const int shadow_x = item_x + x + 1;
                if (pixel == 12u ||
                    (unsigned)shadow_x >= (unsigned)dm2_v1_viewport_draw_width(s))
                    continue;
                s->framebuffer[shadow_y * s->fb_stride + shadow_x] = black;
                ++s->gdat_sprite_palette_consumed_count;
            }
        }
    }
    for (int y = 0; y < draw_height; ++y) {
        const int icon_y = item_y + y;
        if ((unsigned)icon_y >= (unsigned)dm2_v1_viewport_draw_height(s))
            continue;
        for (int x = 0; x < draw_width; ++x) {
            const uint8_t pixel = pixels[y * stride + x];
            uint8_t color;
            const int icon_x = item_x + x;
            if (pixel == 12u ||
                (unsigned)icon_x >= (unsigned)dm2_v1_viewport_draw_width(s))
                continue;
            color = pixel < 16u ? local_palette[pixel] : pixel;
            if (translation) color = translation[color];
            if (board_colors) {
                color = dm2_v1_hud_palette_color(s, board_colors[pixel & 15u]);
            } else if (!s->active_asset_palette_ready && color < 16u &&
                s->gdat_interface_palette_ready) {
                ++s->gdat_interface_palette_consumed_count;
                color = s->gdat_interface_palette16[color];
            }
            s->framebuffer[icon_y * s->fb_stride + icon_x] = color;
            ++s->gdat_sprite_palette_consumed_count;
        }
    }
    return 1;
}

void (*dm2_v1_viewport_hand_board_drawn)(const uint8_t *page, int stride,
                                         const DM2_V1_HandBoard *board);

static int dm2_v1_render_hud_hand_action_asset(
    DM2_V1_ViewportState *s,
    const DM2_V1_HudHandActionSource *source)
{
    DM2_V1_ViewportHudMaterialRequest request;
    DM2_V1_ViewportHudPresentationCommand command;
    const uint8_t *pixels = NULL;
    int width = 0;
    int height = 0;
    int stride = 0;
    int gdat_index;

    if (!s || !s->framebuffer) return 0;
    if (!source || !source->valid || !s->gdat_interface_palette_ready ||
        s->gdat_interface_palette_hash == 0u || !s->hud_party_valid ||
        source->player_index >= (uint8_t)s->hud_party.champion_count ||
        !s->hud_party.champions[source->player_index].occupied ||
        source->map_load_token != s->gdat_scene_map_load_token ||
        source->scene_control_hash != s->gdat_scene_control_hash ||
        source->palette_hash != s->gdat_interface_palette_hash) {
        return 0;
    }
    gdat_index = dm2_v1_viewport_hud_hand_action_graphic_index(
        source->possession_index, source->left_or_right);
    if (gdat_index == 0 ||
        dm2_v1_fetch_viewport_asset(s, gdat_index, &pixels, &width, &height,
                                    &stride) != 0 ||
        !pixels || width <= 0 || height <= 0 || stride < width) {
        return 0;
    }
    if (s->asset_loader) {
        const uint8_t *raw4;
        size_t raw4_size = 0u;
        uint32_t raw4_hash = 2166136261u;
        DM2_V1_GdatRaw4BlitPlacement raw4_placement;

        /* SKProject SkWinCore.cpp::DRAW_HAND_ACTION_ICONS (0x29EE:026C)
         * calls DRAW_ICON_PICT_ENTRY.  Its QUERY_BLIT_RECT invocation uses
         * the decoded source size and INTERFACE_GENERAL/0/RAW4/0 to choose
         * the destination.  A host coordinate or scaling transform is not
         * an alternative implementation of that call. */
        raw4 = dm2_v1_asset_load_typed_sized(
            s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
            DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw4_size);
        if (!raw4 || raw4_size == 0u ||
            !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                s->asset_loader, source->rectno, width, height,
                &raw4_placement)) {
            return 0;
        }
        for (size_t i = 0u; i < raw4_size; ++i) {
            /* Keep the boot receipt's identity algorithm so the M11
             * consumer is bound to the same immutable RAW4 owner. */
            raw4_hash ^= (uint32_t)raw4[i] + 0x9e3779b9u +
                (raw4_hash << 6) + (raw4_hash >> 2);
            if (raw4_hash == 0u) raw4_hash = 1u;
        }
        if (raw4_hash == 0u || source->raw4_hash != raw4_hash ||
            source->source_rect.x != raw4_placement.source_x ||
            source->source_rect.y != raw4_placement.source_y ||
            source->source_rect.w != raw4_placement.destination.w ||
            source->source_rect.h != raw4_placement.destination.h ||
            source->destination_rect.x != raw4_placement.destination.x ||
            source->destination_rect.y != raw4_placement.destination.y ||
            source->destination_rect.w != raw4_placement.destination.w ||
            source->destination_rect.h != raw4_placement.destination.h) {
            return 0;
        }
    }
    if (source->source_rect.x + source->source_rect.w > width ||
        source->source_rect.y + source->source_rect.h > height ||
        source->destination_rect.w != source->source_rect.w ||
        source->destination_rect.h != source->source_rect.h) {
        return 0;
    }
    if (source->black_fill_required) {
        dm2_v1_fill_rect(s, &source->destination_rect,
                         dm2_v1_hud_palette_color(s, DM2_COL_BLACK));
    } else {
        dm2_v1_blit_scaled_material_bitmap(
            s, s->framebuffer, s->fb_stride, source->destination_rect.x,
            source->destination_rect.y, source->destination_rect.w,
            source->destination_rect.h,
            pixels + source->source_rect.y * stride + source->source_rect.x,
            source->source_rect.w, source->source_rect.h, stride,
            DM2_V1_ICON_OPAQUE, &s->gdat_interface_palette_consumed_count);
    }
    if (!source->black_fill_required && source->item_present &&
        source->item_gdat_index != 0) {
        const uint8_t *item_pixels = NULL;
        int item_width = 0;
        int item_height = 0;
        int item_stride = 0;

        /* SUMMARY_IMAGE provides the image's source-local palette. The
         * wood-panel helper applies RAW7/1 for held items and keeps empty-hand
         * sprites in their original palette. */
        if (dm2_v1_fetch_viewport_local_material(
                s, source->item_gdat_index, &item_pixels, &item_width,
                &item_height, &item_stride) == 0 && item_pixels &&
            item_width > 0 && item_height > 0 && item_stride >= item_width) {
            (void)dm2_v1_render_hud_wood_panel_image(
                s, source, item_pixels, item_width, item_height, item_stride);
            /* This is a HUD hand-action icon pass, not a viewport item draw.
             * Keep it out of the item material identity transaction; its
             * presentation is reported by the HUD command receipt. */
        }
    }
    if (!source->black_fill_required && source->gray_overlay_required) {
        dm2_v1_apply_source_gray_overlay(s, &source->destination_rect);
    }
    if (!source->black_fill_required && dm2_v1_viewport_hand_board_drawn) {
        DM2_V1_HandBoard board = {source->destination_rect.x, source->destination_rect.y,
            source->destination_rect.w, source->destination_rect.h, 0, 0, 0,
            source->left_or_right != 0, source->gray_overlay_required};
        if (source->item_present && source->item_gdat_index != 0) {
            const int packed = DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - source->item_gdat_index;
            board.category = packed >> DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT & 0xff;
            board.type = packed >> DM2_V1_VIEWPORT_GFX_ITEM_INDEX_SHIFT & 0xff;
            board.field = packed & DM2_V1_VIEWPORT_GFX_ITEM_FIELD_MASK;
        }
        dm2_v1_viewport_hand_board_drawn(s->framebuffer, s->fb_stride, &board);
    }
    memset(&request, 0, sizeof(request));
    request.valid = !source->black_fill_required;
    request.gdat_index = gdat_index;
    request.gdat_category = source->gdat_category;
    request.gdat_subcategory = source->gdat_subcategory;
    request.gdat_entry = source->gdat_entry;
    request.field = source->gdat_entry;
    request.indexed_pixels = pixels;
    request.palette16 = s->gdat_interface_palette16;
    request.palette_hash = s->gdat_interface_palette_hash;
    request.palette_entry_count = 16;
    request.width = width;
    request.height = height;
    request.stride = stride;
    request.transparent_color = DM2_V1_ICON_OPAQUE;
    request.colorkey_palette_index = UINT8_MAX;
    request.source_rect = source->source_rect;
    request.destination_rect = source->destination_rect;
    memset(&command, 0, sizeof(command));
    command.valid = 1;
    command.material = request;
    command.indexed_pixels = source->black_fill_required
        ? NULL : request.indexed_pixels;
    command.palette16 = request.palette16;
    command.transparent_color = request.transparent_color;
    command.black_fill_required = source->black_fill_required;
    command.source_rect = request.source_rect;
    command.destination_rect = request.destination_rect;
    s->last_hud_hand_action_material_request = request;
    s->last_hud_hand_action_presentation_command = command;
    return 1;
}

/* skproject/SKWIN/SkWinCore.cpp CHECK_RECOMPUTE_LIGHT binds map-local
 * GRAPHICSSET light before later dungeon draws, including door frames. */
static int dm2_v1_viewport_frame_light_palette_owned(
    const DM2_V1_ViewportState *s)
{
    const DM2_V1_GraphicsSetStaticSceneReceipt *scene;

    if (!s || !s->gdat_scene_control_ready ||
        s->gdat_scene_map_load_token == 0u ||
        s->gdat_scene_control_hash == 0u ||
        !s->gdat_interface_palette_ready ||
        s->gdat_interface_palette_hash == 0u) {
        return 0;
    }
    scene = &s->gdat_static_scene_record;
    return scene->valid &&
        scene->map_load_token == s->gdat_scene_map_load_token &&
        scene->scene_control_hash == s->gdat_scene_control_hash &&
        s->gdat_static_light_control_owned &&
        s->gdat_static_light_map_load_token == s->gdat_scene_map_load_token &&
        s->gdat_static_light_scene_control_hash ==
            s->gdat_scene_control_hash;
}

static int dm2_v1_viewport_scene_control_command(
    const DM2_V1_ViewportState *s,
    DM2_V1_ViewportSceneControlCommand *out_command)
{
    const DM2_V1_GraphicsSetStaticSceneReceipt *scene;

    if (!out_command) return 0;
    memset(out_command, 0, sizeof(*out_command));
    if (!s || !s->source_materials_required ||
        !dm2_v1_viewport_frame_light_palette_owned(s) ||
        s->gdat_scene_colorkey > 15u ||
        !s->gdat_static_ambient_darkness_control_owned ||
        s->gdat_static_ambient_darkness_map_load_token !=
            s->gdat_scene_map_load_token ||
        s->gdat_static_ambient_darkness_scene_control_hash !=
            s->gdat_scene_control_hash ||
        !s->gdat_static_scene_colorkey_control_owned ||
        s->gdat_static_scene_colorkey_map_load_token !=
            s->gdat_scene_map_load_token ||
        s->gdat_static_scene_colorkey_scene_control_hash !=
            s->gdat_scene_control_hash) {
        return 0;
    }
    scene = &s->gdat_static_scene_record;
    if (!scene->valid || scene->map_load_token != s->gdat_scene_map_load_token ||
        scene->scene_control_hash != s->gdat_scene_control_hash ||
        scene->graphicsset != (uint8_t)s->gdat_scene_material_index ||
        scene->material_category != DM2_GDAT_CATEGORY_GRAPHICSSET ||
        scene->ambient_darkness != s->gdat_ambient_darkness) {
        return 0;
    }
    out_command->gdat_category = DM2_GDAT_CATEGORY_GRAPHICSSET;
    out_command->graphicsset = scene->graphicsset;
    out_command->field = DM2_GDAT_GFXSET_AMBIANT_DARKNESS;
    out_command->map_load_token = s->gdat_scene_map_load_token;
    out_command->scene_control_hash = s->gdat_scene_control_hash;
    out_command->palette_hash = s->gdat_interface_palette_hash;
    out_command->scene_colorkey = s->gdat_scene_colorkey;
    out_command->colorkey_palette_index =
        s->gdat_interface_palette16[out_command->scene_colorkey];
    out_command->ambient_darkness = s->gdat_ambient_darkness;
    out_command->light_floor = s->gdat_scene_light_floor;
    out_command->walk_path_depth = s->gdat_scene_light_search_depth;
    out_command->light_check_enabled = s->gdat_scene_light_recompute_enabled;
    out_command->valid = out_command->palette_hash != 0u &&
        out_command->colorkey_palette_index ==
            s->gdat_interface_palette16[out_command->scene_colorkey];
    return out_command->valid;
}

/* HME-242's native status wells and three narrow vital-sign strips are
 * addressed by the authentic INTERFACE/0 RAW4 layout. The earlier Towns
 * early-return drew the well art but skipped the live bars that the shared
 * PC/Mac path paints after loading that same source-owned table. */
int dm2_v1_render_fmtowns_status_bars(DM2_V1_ViewportState *s)
{
    if (!s || !s->framebuffer || !s->hud_party_valid ||
        !s->gdat_interface_hud_layout ||
        !s->gdat_interface_hud_layout->valid ||
        !s->gdat_interface_palette_ready ||
        s->gdat_interface_palette_hash == 0u ||
        s->hud_party.champion_count <= 0 ||
        s->hud_party.champion_count > DM2_V1_HUD_CHAMPION_SLOT_COUNT) {
        return 0;
    }

    for (int slot = 0; slot < s->hud_party.champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero =
            &s->hud_party.champions[slot];
        const uint8_t percentages[3] = {
            hero->hp_pct, hero->stamina_pct, hero->mana_pct
        };
        if (!hero->occupied) continue;
        /* SKProject SkWinCore.cpp::REFRESH_PLAYER_STAT_DISP:14684-14692
         * calls DRAW_PLAYER_3STAT_HEALTH_BAR only for a living champion.
         * A dead Towns slot retains its source death pane without overlays. */
        if (!hero->towns_current_hp_source_bound) return 0;
        if (hero->towns_current_hp == 0) continue;
        if (!hero->state_source_bound ||
            !hero->stat_bar_color_source_bound ||
            hero->stat_bar_color >= 16u ||
            s->gdat_interface_hud_layout->status_valid_mask[slot] != 0x07u)
            continue;

        for (int stat = 0; stat < 3; ++stat) {
            const DM2_V1_InterfaceRect *source_bar =
                &s->gdat_interface_hud_layout->status[slot][stat];
            DM2_V1_ViewportRect bar;
            DM2_V1_ViewportRect fill;
            if (source_bar->x < 0 || source_bar->y < 0 ||
                source_bar->w <= 0 || source_bar->h <= 0 ||
                source_bar->x + source_bar->w > 320 ||
                source_bar->y + source_bar->h > 200) {
                continue;
            }
            bar = (DM2_V1_ViewportRect){
                source_bar->x, source_bar->y,
                source_bar->w, source_bar->h
            };
            if (bar.w <= 0 || bar.h <= 0) continue;
            if (!dm2_v1_hud_stat_fill(s, slot, stat, &bar,
                                      percentages[stat], &fill)) return 0;
            dm2_v1_draw_hud_stat_fill(s, &fill, hero->stat_bar_color);
            s->last_hud_core_pixel_count += (uint32_t)(2 * fill.w * fill.h);
        }
    }
    return 1;
}

/* Under an Aura of Speed each figure is redrawn a point aside at every tick
 * (SKULLWIN/c_gui_draw.cpp:761-775, 5104-5118). The source takes the points
 * from the game's random numbers; this has its own, so that looking at the
 * panel does not change the game. */
static void dm2_v1_figure_tremble(const DM2_V1_ViewportState *s, int slot,
                                  int *x, int *y)
{
    uint32_t n;
    if (!s->hud_party.aura_of_speed) return;
    n = ((uint32_t)s->hud_party.towns_game_tick * 8u + (uint32_t)slot + 1u) *
        2654435761u;
    n ^= n >> 15;
    if ((n & 3u) == 0u) return;
    *y += (int)(n & 3u) - 2;
    if ((n >> 2) & 3u) *x += (int)((n >> 2) & 3u) - 2;
}

/* SKWINSPX v5 skguidrw.cpp:5126-5147 draws an enchanted hero's
 * aura immediately after that hero's formation figure. This is separate
 * from DRAW_PLAYER_ATTACK_DIR's selected-hero aura at offset 94. */
static int dm2_v1_render_aura_at(
    DM2_V1_ViewportState *s, uint8_t *target, int stride,
    const DM2_V1_HudChampionState *hero, uint16_t rect_id)
{
    const DM2_V1_BootProfile *profile;
    DM2_V1_InterfaceRect rect;
    DM2_V1_GdatImageMetadata metadata;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int16_t source_x = 0, source_y = 0;
    int width = 0, height = 0;
    uint8_t palette[16], *pixels;
    uint32_t palette_hash = 0u;
    int direction;
    if (!hero->towns_ench_aura_source_bound) return 0;
    if (!hero->towns_ench_power) return 1;
    if (!s->hud_party.towns_game_tick_source_bound) return 0;
    if (s->hud_party.dos_squad_route_valid) {
        if (!hero->dos_absdir_source_bound || hero->dos_absdir > 3u ||
            s->hud_party.dos_party_direction > 3u) return 0;
        direction = (hero->dos_absdir + 4 -
            s->hud_party.dos_party_direction) & 3;
    } else {
        if (!hero->towns_absdir_source_bound || hero->towns_absdir > 3u ||
            s->hud_party.towns_party_direction > 3u) return 0;
        direction = (hero->towns_absdir + 4 -
            s->hud_party.towns_party_direction) & 3;
    }
    profile = (const DM2_V1_BootProfile *)s->asset_profile;
    if (!dm2_v1_asset_load_image_metadata(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, hero->towns_ench_aura,
            &metadata) || metadata.bits_per_pixel != 4u ||
        metadata.width != 84u || metadata.height != 84u ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, hero->towns_ench_aura,
            palette, &palette_hash) || !palette_hash ||
        !dm2_v1_boot_query_blit_rect_details(profile, rect_id,
            21, 21, &rect, &source_x, &source_y) ||
        source_x < 0 || source_y < 0 || rect.w <= 0 || rect.h <= 0 ||
        source_x + rect.w > 21 || source_y + rect.h > 21) return 0;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, hero->towns_ench_aura,
        &width, &height, &format);
    /* Towns stores U4; DOS stores the same 4-by-4 sheet as IMG3/IMG9.
     * Each edition supplies its own palette and source rectangle. */
    if (!pixels || width != 84 || height != 84 ||
        (format != DM2_IMG_FMT_U4 && format != DM2_IMG_FMT_IMG3 &&
         format != DM2_IMG_FMT_IMG9)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    for (int y = 0; y < rect.h; ++y) {
        int fy = rect.y + y;
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
        for (int x = 0; x < rect.w; ++x) {
            int fx = rect.x + x;
            uint8_t pixel = pixels[((s->hud_party.towns_game_tick & 3u) * 21u +
                (unsigned)source_y + (unsigned)y) * 84u +
                (unsigned)direction * 21u + (unsigned)source_x + (unsigned)x];
            if (pixel == 12u ||
                (unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s)) continue;
            target[fy * stride + fx] = dm2_v1_material_palette_color(
                s, pixel, &s->gdat_interface_palette_consumed_count);
        }
    }
    dm2_v1_asset_free_pixels(pixels);
    return 1;
}

static int dm2_v1_render_formation_aura(
    DM2_V1_ViewportState *s, uint8_t *target, int stride,
    const DM2_V1_HudChampionState *hero, int relative)
{
    return relative >= 0 && relative <= 3 &&
        dm2_v1_render_aura_at(s, target, stride, hero,
                              (uint16_t)(0x35 + relative));
}

static int dm2_v1_render_fmtowns_squad_plan(
    DM2_V1_ViewportState *s,
    uint8_t *target,
    int stride,
    const DM2_V1_GdatHudM11CommandPlan *plan)
{
    int expected_count = 0;
    int formation_receipts = 0;
    int icons = 0;
    unsigned int movement_arrows_seen = 0u;
    int gdat_counter_base;

    if (!s || !target || stride <= 0 || !s->hud_party_valid ||
        !s->hud_party.towns_squad_route_valid ||
        !s->hud_party.dos_drag_position_source_bound ||
        s->hud_party.dos_drag_position > 4u ||
        !s->gdat_interface_palette_ready || !plan || !plan->valid ||
        (plan->source_push_pull_active != 0 &&
         plan->source_push_pull_active != 1) ||
        (plan->source_push_pull_active &&
         (plan->source_push_pull_selected_arrow < -1 ||
          plan->source_push_pull_selected_arrow >= 6)) ||
        plan->command_count <= 0 ||
        plan->command_count > DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
        !plan->command_hash ||
        plan->command_hash != dm2_v1_gdat_hud_m11_command_plan_hash(plan)) {
        return 0;
    }
    for (int slot = 0; slot < s->hud_party.champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero = &s->hud_party.champions[slot];
        size_t figure_raw_size = 0u;
        const uint8_t *figure_raw = NULL;
        int has_native_figure = 0;
        if (!hero->occupied || !hero->towns_party_position_source_bound ||
            !hero->towns_current_hp_source_bound ||
            !hero->towns_spell_cooldown_source_bound ||
            hero->towns_party_position > 3u) return 0;
        if (hero->towns_current_hp != 0 &&
            (((hero->towns_party_position + 4 -
                s->hud_party.towns_party_direction) & 3) + 1 !=
             s->hud_party.dos_drag_position)) {
            DM2_V1_GdatImageMetadata figure_metadata;
            figure_raw = dm2_v1_asset_load_typed_sized(
                s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                DM2_GDAT_ENTRY_TYPE_IMAGE,
                dm2_v1_asset_squad_figure_field(s->asset_loader, slot),
                &figure_raw_size);
            if (figure_raw) {
                if (figure_raw_size == 0u ||
                    !dm2_v1_asset_load_image_metadata(
                        s->asset_loader,
                        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                        dm2_v1_asset_squad_figure_field(s->asset_loader, slot),
                        &figure_metadata) ||
                    figure_metadata.bits_per_pixel != 4u ||
                    figure_metadata.width != 136u ||
                    figure_metadata.height != 17u) return 0;
                has_native_figure = 1;
            }
        }
        expected_count += 1 +
            (hero->towns_current_hp == 0 ? 1 : 3) + has_native_figure;
    }
    if (s->hud_party.towns_game_tick_source_bound &&
        s->hud_party.towns_selected_hero_source_bound) {
        const DM2_V1_HudChampionState *selected =
            &s->hud_party.champions[s->hud_party.towns_selected_hero_index];
        if (selected->towns_ench_aura_source_bound &&
            selected->towns_ench_power != 0) ++expected_count;
    }
    if (s->hud_party.towns_selected_hero_source_bound) {
        ++expected_count;
    }
    expected_count += 6;
    if (plan->command_count != expected_count) {
        return 0;
    }
    gdat_counter_base = s->gdat_hud_material_plan_consumed_count;

    for (int i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *command = &plan->commands[i];
        int hero_slot;
        int relative;
        int fill_command = command->kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FILL;
        int spell_command = command->kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_ICON;
        int status_command = command->kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_STATUS_ICON;
        int figure_command = command->kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FIGURE;
        int selected_icon_command = command->kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SELECTED_HERO_ICON;
        int aura_command = command->kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_ENCHANTMENT_AURA;
        int status_pane_command = command->kind ==
            DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_STATUS_PANE;
        uint8_t expected_flags;
        int expected_field;
        int expected_rect;

        if (command->kind == DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW) {
            int arrow = (int)command->destination_rect_id - 40;
            int field = plan->source_push_pull_active
                ? 14 + arrow * 2 +
                    (plan->source_push_pull_selected_arrow == arrow)
                : 2 + arrow * 2;
            const DM2_V1_BootProfile *profile =
                (const DM2_V1_BootProfile *)s->asset_profile;
            DM2_V1_BootExpandedRectReceipt rect_receipt;
            DM2_V1_InterfaceRect blit_rect;
            uint16_t table_identity_rect_id = profile &&
                profile->platform == DM2_PLATFORM_FMTOWNS_JA
                    ? 0x00a1u : (uint16_t)(40 + arrow);
            if (arrow < 0 || arrow >= 6 ||
                (movement_arrows_seen & (1u << arrow)) != 0u ||
                command->viewport_gdat_index != -1000 - arrow ||
                command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 3 ||
                command->gdat_field != field ||
                !command->destination_table_hash ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    profile, table_identity_rect_id, &rect_receipt) ||
                !rect_receipt.valid ||
                rect_receipt.raw4_hash != command->destination_table_hash ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, (uint16_t)(40 + arrow),
                    command->width, command->height, &blit_rect) ||
                blit_rect.x != command->destination.x ||
                blit_rect.y != command->destination.y ||
                blit_rect.w != command->destination.w ||
                blit_rect.h != command->destination.h ||
                !dm2_v1_render_hud_plan_command(
                    s, command->viewport_gdat_index,
                    &command->destination,
                    DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW)) {
                return 0;
            }
            movement_arrows_seen |= 1u << arrow;
            ++s->asset_hud_core_drawn_count;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count += (uint32_t)(
                command->destination.w * command->destination.h);
            ++icons;
            continue;
        }
        if (fill_command) hero_slot = command->viewport_gdat_index - 0x6200;
        else if (status_command) hero_slot = command->viewport_gdat_index - 0x6100;
        else if (figure_command) hero_slot = command->viewport_gdat_index - 0x6600;
        else if (spell_command) hero_slot = command->viewport_gdat_index - 0x6000;
        else if (selected_icon_command)
            hero_slot = command->viewport_gdat_index - 0x6300;
        else if (aura_command)
            hero_slot = command->viewport_gdat_index - 0x6400;
        else if (status_pane_command)
            hero_slot = command->viewport_gdat_index - 0x6500;
        else return 0;
        if (hero_slot < 0 || hero_slot >= s->hud_party.champion_count) return 0;
        const DM2_V1_HudChampionState *hero =
            &s->hud_party.champions[hero_slot];
        relative = (hero->towns_party_position + 4 -
                    s->hud_party.towns_party_direction) & 3;
        if (command->destination.x < 0 || command->destination.y < 0 ||
            command->destination.w <= 0 || command->destination.h <= 0 ||
            command->destination.x + command->destination.w > DM2_VP_WIDTH ||
            command->destination.y + command->destination.h > DM2_VP_HEIGHT ||
            !command->destination_table_hash) {
            return 0;
        }

        if (fill_command) {
            DM2_V1_BootExpandedRectReceipt rect_receipt;
            expected_flags = DM2_V1_GDAT_HUD_M11_TOWNS_FORMATION_FILL;
            expected_rect = 0x4f + relative;
            if (command->gdat_category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 0 || command->gdat_field != 0 ||
                command->source_state_flags != expected_flags ||
                command->destination_rect_id != (uint16_t)expected_rect ||
                command->pixels || command->width || command->height ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    (const DM2_V1_BootProfile *)s->asset_profile,
                    (uint16_t)expected_rect, &rect_receipt) ||
                !rect_receipt.valid ||
                rect_receipt.raw4_hash != command->destination_table_hash ||
                command->destination.x != rect_receipt.rect.x ||
                command->destination.y != rect_receipt.rect.y ||
                command->destination.w != rect_receipt.rect.w / 2 ||
                command->destination.h != rect_receipt.rect.h / 2) {
                return 0;
            }
            /* SKProject DRAW_SQUAD_SPELL_AND_LEADER_ICON:1053-1060
             * clears RECT_4F+relative before the zero-HP return. F5 is
             * drawn first, then this black well and the live icons. */
            dm2_v1_fill_rect(s, &command->destination,
                dm2_v1_hud_palette_color(s, DM2_COL_BLACK));
            ++s->gdat_hud_material_plan_consumed_count;
            ++formation_receipts;
            continue;
        }

        if (figure_command) {
            DM2_V1_BootExpandedRectReceipt rect_receipt;
            DM2_V1_InterfaceRect blit_rect;
            DM2_V1_GdatImageMetadata metadata;
            uint8_t expected_palette[16];
            uint32_t expected_palette_hash = 0u;
            const int figure_field = dm2_v1_asset_squad_figure_field(
                s->asset_loader, hero_slot);
            const int figure_direction = (hero->towns_absdir + 4u -
                s->hud_party.towns_party_direction) & 3u;
            const int invisible =
                s->hud_party.towns_savegames1_b02 != 0u;
            if (hero->towns_current_hp == 0 ||
                relative + 1 == s->hud_party.dos_drag_position ||
                !hero->towns_absdir_source_bound ||
                !s->hud_party.towns_savegames1_b02_source_bound ||
                command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 6 || command->gdat_field != figure_field ||
                command->destination_rect_id != (uint16_t)(0x35 + relative) ||
                command->width != 17 || command->height != 17 ||
                command->format != DM2_IMG_FMT_U4 || !command->pixels ||
                command->source_transparency_key != 12u ||
                command->source_state_flags !=
                    (uint8_t)((figure_direction <<
                        DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) |
                        (invisible
                            ? DM2_V1_GDAT_HUD_M11_TOWNS_INVISIBLE_FIGURE
                            : 0u)) ||
                !command->raw_hash || !command->raw_byte_count ||
                !command->material_source_bytes ||
                !command->material_source_byte_count ||
                !command->material_receipt_hash ||
                !command->destination_table_hash ||
                command->palette_hash == 0u ||
                command->palette_hash != dm2_v1_weather_pixels_hash(
                    command->palette16, 16, 1, 16) ||
                command->decoded_hash !=
                    dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
                !dm2_v1_asset_load_image_metadata(
                    s->asset_loader,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, figure_field,
                    &metadata) ||
                metadata.bits_per_pixel != 4u || metadata.width != 136u ||
                metadata.height != 17u ||
                !dm2_v1_asset_load_image_local_palette(
                    s->asset_loader,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, figure_field,
                    expected_palette,
                    &expected_palette_hash) ||
                command->palette_hash != expected_palette_hash ||
                memcmp(command->palette16, expected_palette,
                       sizeof(expected_palette)) != 0 ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    (const DM2_V1_BootProfile *)s->asset_profile,
                    (uint16_t)(0x4f + relative), &rect_receipt) ||
                !rect_receipt.valid ||
                rect_receipt.raw4_hash != command->destination_table_hash ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(
                    (const DM2_V1_BootProfile *)s->asset_profile,
                    (uint16_t)(0x35 + relative), 17, 17, &blit_rect) ||
                blit_rect.x != command->destination.x ||
                blit_rect.y != command->destination.y ||
                blit_rect.w != command->destination.w ||
                blit_rect.h != command->destination.h) return 0;
            memcpy(s->active_asset_palette16, command->palette16,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = command->palette_hash;
            s->active_asset_palette_ready = 1;
            dm2_v1_figure_tremble(s, hero_slot, &blit_rect.x, &blit_rect.y);
            for (int y = 0; y < 17; ++y) {
                const int fy = blit_rect.y + y;
                if ((unsigned)fy >=
                    (unsigned)dm2_v1_viewport_draw_height(s)) continue;
                for (int x = 0; x < 17; ++x) {
                    const int fx = blit_rect.x + x;
                    const uint8_t pixel = command->pixels[y * 17 + x];
                    if (pixel == command->source_transparency_key ||
                        (unsigned)fx >=
                            (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                    target[fy * stride + fx] = dm2_v1_material_palette_color(
                        s, pixel,
                        &s->gdat_interface_palette_consumed_count);
                }
            }
            if (!dm2_v1_render_formation_aura(
                    s, target, stride, hero, relative)) return 0;
            ++s->gdat_hud_material_plan_consumed_count;
            ++s->asset_hud_portrait_drawn_count;
            ++icons;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count += 17u * 17u;
            continue;
        }

        if (status_pane_command) {
            const int pane_field = hero->towns_current_hp == 0 ? 1
                : s->hud_party.towns_status_hero_index == hero_slot ? 9 : 0;
            DM2_V1_BootExpandedRectReceipt rect_receipt;
            DM2_V1_GdatImageMetadata metadata;
            if (!s->hud_party.towns_status_hero_source_bound ||
                command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 2 || command->gdat_field != pane_field ||
                command->destination_rect_id !=
                    (uint16_t)(0xa1 + hero_slot) ||
                command->source_state_flags != (uint8_t)pane_field ||
                command->format != DM2_IMG_FMT_U4 || !command->pixels ||
                command->width <= 0 || command->height <= 0 ||
                !command->raw_hash || !command->raw_byte_count ||
                !command->material_source_bytes ||
                !command->material_source_byte_count ||
                !command->material_receipt_hash ||
                !command->destination_table_hash ||
                command->palette_hash != dm2_v1_weather_pixels_hash(
                    command->palette16, 16, 1, 16) ||
                command->decoded_hash !=
                    dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
                !dm2_v1_asset_load_image_metadata(
                    s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                    2, pane_field, &metadata) ||
                metadata.bits_per_pixel != 4u ||
                metadata.width != (uint16_t)command->width ||
                metadata.height != (uint16_t)command->height ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    (const DM2_V1_BootProfile *)s->asset_profile,
                    (uint16_t)(0xa1 + hero_slot), &rect_receipt) ||
                !rect_receipt.valid ||
                rect_receipt.raw4_hash != command->destination_table_hash ||
                command->destination.x != rect_receipt.rect.x ||
                command->destination.y != rect_receipt.rect.y ||
                command->destination.w != rect_receipt.rect.w ||
                command->destination.h != rect_receipt.rect.h) {
                return 0;
            }
            memcpy(s->active_asset_palette16, command->palette16,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = command->palette_hash;
            s->active_asset_palette_ready = 1;
            for (int y = 0; y < command->destination.h; ++y) {
                const int fy = command->destination.y + y;
                const int sy = (y * command->height) /
                    command->destination.h;
                if ((unsigned)fy >=
                    (unsigned)dm2_v1_viewport_draw_height(s)) continue;
                for (int x = 0; x < command->destination.w; ++x) {
                    const int fx = command->destination.x + x;
                    const int sx = (x * command->width) /
                        command->destination.w;
                    if ((unsigned)fx >=
                        (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                    target[fy * stride + fx] = dm2_v1_material_palette_color(
                        s, command->pixels[sy * command->width + sx],
                        &s->gdat_interface_palette_consumed_count);
                }
            }
            ++s->gdat_hud_material_plan_consumed_count;
            ++s->asset_hud_core_drawn_count;
            ++icons;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count +=
                (uint32_t)(command->destination.w * command->destination.h);
            continue;
        }

        if (selected_icon_command) {
            DM2_V1_BootExpandedRectReceipt rect_receipt;
            DM2_V1_InterfaceRect blit_rect;
            uint8_t expected_flags;
            if (!s->hud_party.towns_selected_hero_source_bound ||
                s->hud_party.towns_selected_hero_index != hero_slot ||
                !hero->towns_absdir_source_bound ||
                !s->hud_party.towns_savegames1_b02_source_bound ||
                hero->towns_current_hp_source_bound == 0 ||
                command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 6 || command->gdat_field !=
                    dm2_v1_asset_squad_figure_field(s->asset_loader,
                                                    hero_slot) ||
                command->destination_rect_id != 0x5eu ||
                command->width != 17 || command->height != 17 ||
                command->format != DM2_IMG_FMT_U4 || !command->pixels ||
                !command->material_source_bytes ||
                !command->material_source_byte_count ||
                !command->material_receipt_hash || !command->raw_hash ||
                command->raw_byte_count == 0u ||
                command->palette_hash == 0u ||
                command->palette_hash != dm2_v1_weather_pixels_hash(
                    command->palette16, 16, 1, 16) ||
                command->decoded_hash !=
                    dm2_v1_gdat_hud_m11_command_pixel_hash(command)) {
                return 0;
            }
            relative = (hero->towns_absdir + 4u -
                s->hud_party.towns_party_direction) & 3u;
            expected_flags = (uint8_t)(
                DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4 |
                (relative << DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) |
                (s->hud_party.towns_savegames1_b02 != 0u
                    ? DM2_V1_GDAT_HUD_M11_TOWNS_SELECTED_ICON_VARIANT
                    : 0u));
            if (command->source_state_flags != expected_flags ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    (const DM2_V1_BootProfile *)s->asset_profile, 0x5eu,
                    &rect_receipt) || !rect_receipt.valid ||
                rect_receipt.raw4_hash != command->destination_table_hash ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(
                    (const DM2_V1_BootProfile *)s->asset_profile, 0x5eu,
                    17, 17, &blit_rect) ||
                blit_rect.x != command->destination.x ||
                blit_rect.y != command->destination.y ||
                blit_rect.w != command->destination.w ||
                blit_rect.h != command->destination.h) {
                return 0;
            }
            s->active_asset_palette_ready = 1;
            s->active_asset_palette_hash = command->palette_hash;
            memcpy(s->active_asset_palette16, command->palette16,
                   sizeof(s->active_asset_palette16));
            dm2_v1_figure_tremble(s, hero_slot, &blit_rect.x, &blit_rect.y);
            for (int y = 0; y < 17; ++y) {
                const int fy = blit_rect.y + y;
                if ((unsigned)fy >=
                    (unsigned)dm2_v1_viewport_draw_height(s)) continue;
                for (int x = 0; x < 17; ++x) {
                    const int fx = blit_rect.x + x;
                    const uint8_t pixel = command->pixels[y * 17 + x];
                    if (pixel == 12u || /* SKULL.EXP 0x326c1 */
                        (unsigned)fx >=
                            (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                    target[fy * stride + fx] = dm2_v1_material_palette_color(
                        s, pixel,
                        &s->gdat_interface_palette_consumed_count);
                }
            }
            ++s->gdat_hud_material_plan_consumed_count;
            ++s->asset_hud_portrait_drawn_count;
            ++icons;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count += 17u * 17u;
            continue;
        }

        if (aura_command) {
            const int aura_direction =
                (hero->towns_absdir + 4u -
                 s->hud_party.towns_party_direction) & 3u;
            const uint8_t aura_frame = (uint8_t)(
                s->hud_party.towns_game_tick & 3u);
            DM2_V1_BootExpandedRectReceipt rect_receipt;
            DM2_V1_GdatImageMetadata metadata;
            uint8_t expected_palette[16];
            uint32_t expected_palette_hash = 0u;
            if (!s->hud_party.towns_selected_hero_source_bound ||
                s->hud_party.towns_selected_hero_index != hero_slot ||
                !s->hud_party.towns_game_tick_source_bound ||
                !hero->towns_ench_aura_source_bound ||
                hero->towns_ench_power == 0 ||
                !hero->towns_absdir_source_bound ||
                command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 7 ||
                command->gdat_field != hero->towns_ench_aura ||
                command->animation_direction != aura_direction ||
                command->animation_frame != aura_frame ||
                command->destination_rect_id != 0x5eu ||
                command->width != 21 || command->height != 21 ||
                command->format != DM2_IMG_FMT_U4 || !command->pixels ||
                !command->raw_hash || !command->raw_byte_count ||
                !command->material_source_bytes ||
                !command->material_source_byte_count ||
                !command->material_receipt_hash ||
                command->source_state_flags !=
                    DM2_V1_GDAT_HUD_M11_TOWNS_AURA_COLOR_KEY_12 ||
                command->decoded_hash !=
                    dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
                !dm2_v1_asset_load_image_metadata(
                    s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                    7, hero->towns_ench_aura, &metadata) ||
                metadata.bits_per_pixel != 4u || metadata.width != 84u ||
                metadata.height != 84u ||
                !dm2_v1_asset_load_image_local_palette(
                    s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                    7, hero->towns_ench_aura, expected_palette,
                    &expected_palette_hash) ||
                command->palette_hash != expected_palette_hash ||
                memcmp(command->palette16, expected_palette,
                       sizeof(expected_palette)) != 0 ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    (const DM2_V1_BootProfile *)s->asset_profile, 0x5eu,
                    &rect_receipt) || !rect_receipt.valid ||
                rect_receipt.raw4_hash != command->destination_table_hash ||
                command->destination.x != 265 ||
                command->destination.y != 108 ||
                command->destination.w != 21 ||
                command->destination.h != 21) return 0;
            for (int y = 0; y < 21; ++y) {
                for (int x = 0; x < 21; ++x) {
                    const int source_x = aura_direction * 21 + x;
                    const int source_y = aura_frame * 21 + y;
                    if ((unsigned)source_x >= metadata.width ||
                        (unsigned)source_y >= metadata.height) return 0;
                }
            }
            s->active_asset_palette_ready = 1;
            s->active_asset_palette_hash = command->palette_hash;
            memcpy(s->active_asset_palette16, command->palette16,
                   sizeof(s->active_asset_palette16));
            for (int y = 0; y < 21; ++y) {
                const int fy = command->destination.y + y;
                if ((unsigned)fy >=
                    (unsigned)dm2_v1_viewport_draw_height(s)) continue;
                for (int x = 0; x < 21; ++x) {
                    const int fx = command->destination.x + x;
                    const uint8_t pixel = command->pixels[y * 21 + x];
                    /* SKWINSPX v5 skguidrw.cpp:796 passes key 0x0c
                     * to DM2_image_0b36_11c0 for this aura. */
                    if (pixel == 12u || (unsigned)fx >=
                            (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                    target[fy * stride + fx] = dm2_v1_material_palette_color(
                        s, pixel, &s->gdat_interface_palette_consumed_count);
                }
            }
            ++s->gdat_hud_material_plan_consumed_count;
            ++s->asset_hud_portrait_drawn_count;
            ++icons;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count += 21u * 21u;
            continue;
        }

        if (hero->towns_current_hp == 0) return 0;
        expected_flags = (relative == 1 || relative == 2)
            ? (DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR |
               DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4)
            : DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4;
        if ((s->hud_party.towns_sleeping ||
             (spell_command && hero->towns_spell_cooldown != 0u)) &&
            (spell_command || status_command)) {
            expected_flags |= DM2_V1_GDAT_HUD_M11_TOWNS_GRAY_OVERLAY;
        }
        if (status_command && hero->leader) {
            expected_flags |= DM2_V1_GDAT_HUD_M11_TOWNS_LEADER_ICON;
        }
        expected_field = spell_command
            ? (relative <= 1 ? 6 : 8)
            : (relative <= 1 ? 10 : 12) + (hero->leader ? 1 : 0);
        expected_rect = spell_command
            ? 0x57 + relative : 0x53 + relative;
        if ((!spell_command && !status_command) ||
            command->gdat_category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
            command->gdat_index != 4 || command->gdat_field != expected_field ||
            command->destination_rect_id != (uint16_t)expected_rect ||
            command->source_state_flags != expected_flags || !command->pixels ||
            command->width <= 0 || command->height <= 0 ||
            command->palette_hash == 0u ||
            command->palette_hash != dm2_v1_weather_pixels_hash(
                command->palette16, 16, 1, 16) ||
            command->decoded_hash !=
                dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
            !command->material_source_bytes ||
            !command->material_source_byte_count ||
            !command->material_receipt_hash) {
            return 0;
        }

        memcpy(s->active_asset_palette16, command->palette16,
               sizeof(s->active_asset_palette16));
        s->active_asset_palette_hash = command->palette_hash;
        s->active_asset_palette_ready = 1;
        for (int y = 0; y < command->destination.h; ++y) {
            int fy = command->destination.y + y;
            int sy = dm2_v1_stretch_source(y, command->height, command->destination.h);
            if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
            for (int x = 0; x < command->destination.w; ++x) {
                int fx = command->destination.x + x;
                int sx = dm2_v1_stretch_source(x, command->width, command->destination.w);
                uint8_t pixel;
                if ((command->source_state_flags &
                     DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR) != 0u) {
                    sx = command->width - 1 - sx;
                }
                if ((unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                pixel = command->pixels[sy * command->width + sx];
                /* SKProject DRAW_SQUAD_SPELL_AND_LEADER_ICON passes 4 to
                 * _0b36_11c0 for both INTERFACE_GENERAL/4 blits; its 4->8
                 * FIRE_BLIT path treats that U4 palette index as the
                 * transparent color key. source_state_flags carries this
                 * material rule inside the hashed Towns command receipt. */
                if (pixel == 4u) continue;
                target[fy * stride + fx] =
                    dm2_v1_material_palette_color(
                        s, pixel, &s->gdat_interface_palette_consumed_count);
            }
        }
        if (command->source_state_flags &
            DM2_V1_GDAT_HUD_M11_TOWNS_GRAY_OVERLAY) {
            dm2_v1_apply_source_gray_overlay(s, &command->destination);
        }
        ++s->gdat_hud_material_plan_consumed_count;
        ++s->asset_hud_portrait_drawn_count;
        ++icons;
        s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
            s->last_hud_core_gdat_hash, command->viewport_gdat_index,
            command->width, command->height);
        s->last_hud_core_pixel_count +=
            (uint32_t)(command->destination.w * command->destination.h);
    }
    return dm2_v1_render_fmtowns_status_bars(s) &&
        movement_arrows_seen == 0x3fu &&
        formation_receipts == s->hud_party.champion_count &&
        icons == (expected_count - formation_receipts) &&
        s->gdat_hud_material_plan_consumed_count - gdat_counter_base ==
            expected_count;
}

/* SKProject SKWIN/SkWinCore.cpp:7816-7845 DRAW_SQUAD_POS_INTERFACE draws
 * GRAPHICSSET/<MapGraphicsStyle>/0xF5 to RECT_47 before it paints the
 * dynamic party icons into RECT_53..RECT_56. */
void (*dm2_v1_viewport_squad_board_drawn)(const uint8_t *page, int stride,
                                          const DM2_V1_SquadBoard *board);
static DM2_V1_SquadBoard dm2_v1_squad_board; /* Filled in while it is drawn. */

static int dm2_v1_render_squad_backdrop(
    DM2_V1_ViewportState *s, uint8_t *target, int stride)
{
    const DM2_V1_GdatSceneM11CommandPlan *scene;
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_V1_GdatGfxRawMaterialReceipt raw_material;
    DM2_V1_BootExpandedRectReceipt destination;
    uint8_t palette16[16];
    uint8_t prior_palette16[16];
    uint8_t *pixels;
    uint32_t palette_hash = 0u;
    uint32_t prior_palette_hash;
    int prior_palette_ready;
    int width = 0;
    int height = 0;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;

    const int towns = s && s->asset_loader &&
        s->asset_loader->gdat_version == 4u;
    const int dos = s && s->asset_loader &&
        s->asset_loader->gdat_version == 5u;
    if (!s || !target || stride < DM2_VP_WIDTH || !s->asset_loader ||
        (!towns && !dos) || !s->asset_profile ||
        !s->gdat_scene_material_plan ||
        !s->gdat_scene_material_plan->valid ||
        !s->hud_party_valid || (towns && !s->hud_party.towns_squad_route_valid &&
                                 !s->hud_party.dos_squad_route_valid) ||
        !s->gdat_interface_palette_ready) return 0;
    scene = s->gdat_scene_material_plan;
    if (!dm2_v1_query_gdat_summary_image_receipt(
            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
            scene->graphicsset, 0xf5, &summary) ||
        !summary.accepted || summary.colors != 16u ||
        !summary.palette_hash ||
        !dm2_v1_gdat_image_raw_material_receipt(
            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
            scene->graphicsset, 0xf5, &raw_material) ||
        !raw_material.accepted || !raw_material.source_bytes ||
        !raw_material.source_byte_count || !raw_material.receipt_hash ||
        !dm2_v1_boot_query_expanded_rect_receipt(
            (const DM2_V1_BootProfile *)s->asset_profile, 47u,
            &destination) || !destination.valid || !destination.receipt_hash ||
        destination.rect.x < 0 || destination.rect.y < 0 ||
        destination.rect.w <= 0 || destination.rect.h <= 0 ||
        !dm2_v1_asset_load_image_local_palette(
            s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
            scene->graphicsset, 0xf5, palette16, &palette_hash) ||
        !palette_hash || palette_hash != summary.palette_hash) return 0;

    pixels = dm2_v1_asset_load_image_field(
        s->asset_loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
        scene->graphicsset, 0xf5, &width, &height, &format);
    if (!pixels || width <= 0 || height <= 0 ||
        (towns ? format != DM2_IMG_FMT_U4 :
            (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_IMG9)) ||
        width != destination.rect.w || height != destination.rect.h ||
        width > stride || destination.rect.x + width > DM2_VP_WIDTH ||
        destination.rect.y + height > dm2_v1_viewport_draw_height(s)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    memcpy(prior_palette16, s->active_asset_palette16, sizeof(prior_palette16));
    prior_palette_hash = s->active_asset_palette_hash;
    prior_palette_ready = s->active_asset_palette_ready;
    memcpy(s->active_asset_palette16, palette16, sizeof(palette16));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint8_t pixel = pixels[y * width + x];
            target[(destination.rect.y + y) * stride +
                   destination.rect.x + x] = towns ? pixel :
                dm2_v1_material_palette_color(
                    s, pixel, &s->gdat_interface_palette_consumed_count);
        }
    }
    s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
        s->last_hud_core_gdat_hash, 0x08f5, width, height);
    s->last_hud_core_pixel_count += (uint32_t)(width * height);
    ++s->asset_hud_core_drawn_count;
    dm2_v1_squad_board.x = destination.rect.x;
    dm2_v1_squad_board.y = destination.rect.y;
    dm2_v1_squad_board.ground = scene->graphicsset;
    if (dos || s->hud_party.dos_squad_route_valid) {
        memcpy(s->active_asset_palette16, prior_palette16,
               sizeof(prior_palette16));
        s->active_asset_palette_hash = prior_palette_hash;
        s->active_asset_palette_ready = prior_palette_ready;
    }
    dm2_v1_asset_free_pixels(pixels);
    return 1;
}

/* Palette of an INTERFACE_GENERAL/2 status pane in a big-endian GDAT. Amiga
 * pictures address the 16-colour interface palette; Macintosh pictures carry
 * their own palette tail like the PC ones (SKULLWIN c_querydb.cpp:228-253). */
static int dm2_v1_big_endian_pane_palette(const DM2_V1_AssetLoader *loader,
                                          int field, uint8_t out[16])
{
    DM2_V1_InterfacePalette interface_palette;
    uint32_t hash = 0u;
    if (!dm2_v1_asset_loader_uses_physical_16_color_palette(loader))
        return dm2_v1_asset_load_image_local_palette(
            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, field, out,
            &hash) && hash != 0u;
    memset(&interface_palette, 0, sizeof(interface_palette));
    if (!dm2_v1_asset_load_interface_palette(
            loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
            DM2_GDAT_INTERFACE_PALETTE_FIELD, &interface_palette) ||
        interface_palette.hash == 0u) return 0;
    memcpy(out, interface_palette.palette16, 16u);
    return 1;
}

static int dm2_v1_render_amiga_status_panes(
    DM2_V1_ViewportState *s, uint8_t *target, int stride,
    const DM2_V1_GdatHudM11CommandPlan *plan)
{
    int drawn = 0;
    if (!s || !target || stride < DM2_VP_WIDTH || !plan || !plan->valid ||
        !s->asset_loader || s->asset_loader->gdat_version != 5u ||
        !s->asset_loader->big_endian || !s->asset_profile ||
        !s->hud_party_valid || !s->hud_party.status_hero_source_bound)
        return 0;
    for (int i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *command = &plan->commands[i];
        DM2_V1_BootExpandedRectReceipt rect_receipt;
        DM2_V1_GdatImageMetadata metadata;
        uint8_t palette16[16];
        uint32_t palette_hash;
        int hero_slot;
        int expected_field;
        if (command->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MAC_STATUS_PANE)
            continue;
        hero_slot = command->viewport_gdat_index - 0x6500;
        if (hero_slot < 0 || hero_slot >= s->hud_party.champion_count ||
            hero_slot >= DM2_V1_HUD_CHAMPION_SLOT_COUNT) return 0;
        const DM2_V1_HudChampionState *hero =
            &s->hud_party.champions[hero_slot];
        expected_field = !hero->current_hp_source_bound ? -1
            : hero->current_hp == 0 ? 1
            : s->hud_party.status_hero_index == hero_slot ? 9 : 0;
        memset(&rect_receipt, 0, sizeof(rect_receipt));
        memset(&metadata, 0, sizeof(metadata));
        if (!hero->occupied || expected_field < 0 ||
            command->gdat_category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
            command->gdat_index != 2 || command->gdat_field != expected_field ||
            command->source_state_flags != (uint8_t)expected_field ||
            command->destination_rect_id != (uint16_t)(0xa1 + hero_slot) ||
            (command->format != DM2_IMG_FMT_IMG3 &&
             command->format != DM2_IMG_FMT_U4) || !command->pixels ||
            command->width <= 0 || command->height <= 0 ||
            !command->raw_hash || !command->raw_byte_count ||
            !command->material_source_bytes ||
            !command->material_source_byte_count ||
            !command->material_receipt_hash ||
            !command->destination_table_hash ||
            command->decoded_hash !=
                dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
            !dm2_v1_big_endian_pane_palette(
                s->asset_loader, expected_field, palette16) ||
            !dm2_v1_asset_load_image_metadata(
                s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                2, expected_field, &metadata) || metadata.bits_per_pixel != 4u ||
            metadata.width != (uint16_t)command->width ||
            metadata.height != (uint16_t)command->height ||
            memcmp(command->palette16, palette16,
                   sizeof(palette16)) != 0 ||
            command->palette_hash != dm2_v1_weather_pixels_hash(
                command->palette16, 16, 1, 16) ||
            !dm2_v1_boot_query_expanded_rect_receipt(
                (const DM2_V1_BootProfile *)s->asset_profile,
                (uint16_t)(0xa1 + hero_slot), &rect_receipt) ||
            !rect_receipt.valid ||
            rect_receipt.raw4_hash != command->destination_table_hash ||
            command->destination.x != rect_receipt.rect.x ||
            command->destination.y != rect_receipt.rect.y ||
            command->destination.w != rect_receipt.rect.w ||
            command->destination.h != rect_receipt.rect.h ||
            command->width != rect_receipt.rect.w ||
            command->height != rect_receipt.rect.h) return 0;
        palette_hash = dm2_v1_weather_pixels_hash(palette16, 16, 1, 16);
        if (!palette_hash || palette_hash != command->palette_hash) return 0;
        memcpy(s->active_asset_palette16, palette16,
               sizeof(s->active_asset_palette16));
        s->active_asset_palette_hash = palette_hash;
        s->active_asset_palette_ready = 1;
        for (int y = 0; y < command->destination.h; ++y) {
            const int fy = command->destination.y + y;
            const int sy = y * command->height / command->destination.h;
            if ((unsigned)fy >=
                (unsigned)dm2_v1_viewport_draw_height(s)) continue;
            for (int x = 0; x < command->destination.w; ++x) {
                const int fx = command->destination.x + x;
                const int sx = x * command->width / command->destination.w;
                if ((unsigned)fx >=
                    (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                target[fy * stride + fx] = dm2_v1_material_palette_color(
                    s, command->pixels[sy * command->width + sx],
                    &s->gdat_interface_palette_consumed_count);
            }
        }
        ++s->gdat_hud_material_plan_consumed_count;
        ++s->asset_hud_core_drawn_count;
        s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
            s->last_hud_core_gdat_hash, command->viewport_gdat_index,
            command->width, command->height);
        s->last_hud_core_pixel_count += (uint32_t)(
            command->destination.w * command->destination.h);
        ++drawn;
    }
    return drawn > 0;
}

/* SKWINSPX src/v4/skguidrw.cpp:560-575 draws the aura immediately after
 * each figure, using the figure's rectangle 53+relative (0x35, not 0x53) as the clipping zone.
 * The 4x4 sheet is indexed by relative facing and game tick respectively. */
static int dm2_v1_render_amiga_squad_aura(
    DM2_V1_ViewportState *s, uint8_t *target, int stride,
    const DM2_V1_HudChampionState *hero, int relative, int direction)
{
    const DM2_V1_BootProfile *profile;
    DM2_V1_InterfaceRect rect;
    DM2_V1_GdatImageMetadata metadata;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    int16_t source_x = 0, source_y = 0;
    int width = 0, height = 0;
    uint8_t palette[16], *pixels;
    uint32_t palette_hash = 0u;
    if (!hero->towns_ench_aura_source_bound)
        return 0;
    if (!hero->towns_ench_power) return 1;
    if (!s->hud_party.towns_game_tick_source_bound ||
        relative < 0 || relative > 3 || direction < 0 || direction > 3)
        return 0;
    profile = (const DM2_V1_BootProfile *)s->asset_profile;
    if (!dm2_v1_asset_load_image_metadata(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, hero->towns_ench_aura,
            &metadata) || metadata.bits_per_pixel != 4u ||
        metadata.width != 84u || metadata.height != 84u ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, hero->towns_ench_aura,
            palette, &palette_hash) || !palette_hash ||
        !dm2_v1_boot_query_blit_rect_details(profile, (uint16_t)(0x35 + relative),
            21, 21, &rect, &source_x, &source_y) ||
        source_x < 0 || source_y < 0 || rect.w <= 0 || rect.h <= 0 ||
        source_x + rect.w > 21 || source_y + rect.h > 21)
        return 0;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, hero->towns_ench_aura,
        &width, &height, &format);
    if (!pixels || width != 84 || height != 84 ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    for (int y = 0; y < rect.h; ++y) {
        int fy = rect.y + y;
        if ((unsigned)fy >= (unsigned)dm2_v1_viewport_draw_height(s)) continue;
        for (int x = 0; x < rect.w; ++x) {
            int fx = rect.x + x;
            uint8_t pixel = pixels[((s->hud_party.towns_game_tick & 3u) * 21u +
                (unsigned)source_y + (unsigned)y) * 84u +
                (unsigned)direction * 21u + (unsigned)source_x + (unsigned)x];
            if (pixel == 12u ||
                (unsigned)fx >= (unsigned)dm2_v1_viewport_draw_width(s)) continue;
            target[fy * stride + fx] = dm2_v1_material_palette_color(
                s, pixel, &s->gdat_interface_palette_consumed_count);
        }
    }
    dm2_v1_asset_free_pixels(pixels);
    return 1;
}

static int dm2_v1_render_amiga_squad_figures(
    DM2_V1_ViewportState *s, uint8_t *target, int stride,
    const DM2_V1_GdatHudM11CommandPlan *plan)
{
    uint8_t seen_positions = 0u;
    if (!s || !target || stride < DM2_VP_WIDTH || !plan || !plan->valid ||
        !s->asset_loader || s->asset_loader->gdat_version != 5u ||
        !s->asset_loader->big_endian || !s->asset_profile ||
        !s->hud_party_valid || !s->hud_party.amiga_squad_route_valid ||
        !s->hud_party.amiga_invisibility_source_bound ||
        s->hud_party.amiga_party_direction > 3u) return 0;
    for (int i = 0; i < plan->command_count; ++i) {
        const DM2_V1_GdatHudM11Command *command = &plan->commands[i];
        DM2_V1_GdatImageMetadata metadata;
        DM2_V1_BootExpandedRectReceipt formation;
        DM2_V1_InterfaceRect figure_rect;
        uint8_t palette16[16];
        uint32_t palette_hash = 0u;
        int hero_slot;
        int relative;
        int direction;
        uint8_t flags;
        if (command->kind !=
                DM2_V1_GDAT_HUD_M11_COMMAND_AMIGA_SQUAD_FIGURE) continue;
        hero_slot = -0x7100 - command->viewport_gdat_index;
        if (hero_slot < 0 || hero_slot >= s->hud_party.champion_count ||
            hero_slot >= DM2_V1_HUD_CHAMPION_SLOT_COUNT) return 0;
        const DM2_V1_HudChampionState *hero =
            &s->hud_party.champions[hero_slot];
        const int figure_field = dm2_v1_asset_squad_figure_field(
            s->asset_loader, hero_slot);
        if (!hero->occupied || !hero->current_hp_source_bound ||
            hero->current_hp == 0 ||
            !hero->amiga_party_position_source_bound ||
            !hero->amiga_absdir_source_bound ||
            hero->amiga_party_position > 3u || hero->amiga_absdir > 3u)
            return 0;
        relative = (hero->amiga_party_position + 4 -
            s->hud_party.amiga_party_direction) & 3;
        direction = (hero->amiga_absdir + 4 -
            s->hud_party.amiga_party_direction) & 3;
        flags = (uint8_t)((direction <<
            DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT) |
            (s->hud_party.amiga_invisibility
                ? DM2_V1_GDAT_HUD_M11_TOWNS_INVISIBLE_FIGURE : 0u));
        if ((seen_positions & (uint8_t)(1u << relative)) ||
            command->gdat_category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
            command->gdat_index != 6 || command->gdat_field != figure_field ||
            command->destination_rect_id != (uint16_t)(0x35 + relative) ||
            command->source_state_flags != flags ||
            command->source_transparency_key != 12u ||
            command->animation_direction != (uint8_t)direction ||
            command->animation_frame !=
                (uint8_t)(s->hud_party.amiga_invisibility ? 1u : 0u) ||
            command->destination.w != 17 || command->destination.h != 17 ||
            command->width != 17 || command->height != 17 ||
            command->format != DM2_IMG_FMT_IMG3 || !command->pixels ||
            !command->raw_hash || !command->raw_byte_count ||
            !command->material_source_bytes ||
            !command->material_source_byte_count ||
            !command->material_receipt_hash ||
            !command->destination_table_hash || !command->palette_hash ||
            command->decoded_hash !=
                dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
            !dm2_v1_asset_load_image_metadata(
                s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                6, figure_field, &metadata) ||
            metadata.bits_per_pixel != 4u || metadata.width != 136u ||
            metadata.height != 17u ||
            !dm2_v1_asset_load_image_local_palette(
                s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                6, figure_field, palette16, &palette_hash) ||
            !palette_hash || palette_hash != command->palette_hash ||
            memcmp(palette16, command->palette16, sizeof(palette16)) != 0 ||
            !dm2_v1_boot_query_expanded_rect_receipt(
                (const DM2_V1_BootProfile *)s->asset_profile,
                (uint16_t)(0x4f + relative), &formation) ||
            !formation.valid ||
            formation.raw4_hash != command->destination_table_hash ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(
                (const DM2_V1_BootProfile *)s->asset_profile,
                (uint16_t)(0x35 + relative), 17, 17, &figure_rect) ||
            figure_rect.x != command->destination.x ||
            figure_rect.y != command->destination.y ||
            figure_rect.w != command->destination.w ||
            figure_rect.h != command->destination.h) return 0;

        memcpy(s->active_asset_palette16, command->palette16,
               sizeof(s->active_asset_palette16));
        s->active_asset_palette_hash = command->palette_hash;
        s->active_asset_palette_ready = 1;
        dm2_v1_figure_tremble(s, hero_slot, &figure_rect.x, &figure_rect.y);
        for (int y = 0; y < 17; ++y) {
            int fy = figure_rect.y + y;
            if ((unsigned)fy >=
                (unsigned)dm2_v1_viewport_draw_height(s)) continue;
            for (int x = 0; x < 17; ++x) {
                int fx = figure_rect.x + x;
                uint8_t pixel = command->pixels[y * 17 + x];
                if (pixel == command->source_transparency_key ||
                    (unsigned)fx >=
                        (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                target[fy * stride + fx] = dm2_v1_material_palette_color(
                    s, pixel,
                    &s->gdat_interface_palette_consumed_count);
            }
        }
        if (!dm2_v1_render_amiga_squad_aura(
                s, target, stride, hero, relative, direction)) return 0;
        seen_positions |= (uint8_t)(1u << relative);
        ++s->gdat_hud_material_plan_consumed_count;
        ++s->asset_hud_portrait_drawn_count;
        ++s->asset_hud_core_drawn_count;
        s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
            s->last_hud_core_gdat_hash, command->viewport_gdat_index,
            command->width, command->height);
        s->last_hud_core_pixel_count += 17u * 17u;
    }
    return 1;
}

/* SKWINDOS/dm2byh.cpp:1048-1109 draws the spell icon at RECT_57+relative
 * and leader icon at RECT_53+relative with transparent index 4. */
static int dm2_v1_render_dos_squad_icon(
    DM2_V1_ViewportState *s, uint8_t *target, int stride,
    int field, uint16_t rect_id, int mirror,
    DM2_V1_ViewportRect *out_rect)
{
    DM2_V1_GdatImageMetadata metadata;
    DM2_V1_InterfaceRect rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16];
    uint32_t palette_hash = 0u;
    uint8_t *pixels;
    int width = 0, height = 0;
    if (!s || !target || !out_rect || !s->asset_loader ||
        !s->asset_profile || stride < DM2_VP_WIDTH ||
        !dm2_v1_asset_load_image_metadata(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, field, &metadata) ||
        metadata.bits_per_pixel != 4u ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            (const DM2_V1_BootProfile *)s->asset_profile,
            rect_id, metadata.width, metadata.height, &rect) ||
        rect.w != metadata.width || rect.h != metadata.height ||
        rect.x < 0 || rect.y < 0 ||
        rect.x + rect.w > DM2_VP_WIDTH ||
        rect.y + rect.h > dm2_v1_viewport_draw_height(s) ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, field,
            palette, &palette_hash) || !palette_hash) return 0;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, field,
        &width, &height, &format);
    if (!pixels) return 0;
    if ((format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4) || width != metadata.width ||
        height != metadata.height) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint8_t pixel = pixels[y * width + (mirror ? width - 1 - x : x)];
            if (pixel == 4u) continue;
            target[(rect.y + y) * stride + rect.x + x] =
                dm2_v1_material_palette_color(s, pixel,
                    &s->gdat_interface_palette_consumed_count);
        }
    }
    *out_rect = (DM2_V1_ViewportRect){rect.x, rect.y, rect.w, rect.h};
    dm2_v1_asset_free_pixels(pixels);
    ++s->asset_hud_core_drawn_count;
    s->last_hud_core_pixel_count += (uint32_t)(width * height);
    return 1;
}

static int dm2_v1_render_dos_squad_spell_leader_icons(
    DM2_V1_ViewportState *s, uint8_t *target, int stride)
{
    uint8_t prior_palette[16];
    uint32_t prior_hash;
    int prior_ready;
    if (!s || !target || stride < DM2_VP_WIDTH ||
        !s->hud_party_valid || !s->hud_party.dos_squad_route_valid ||
        !s->hud_party.dos_spell_selection_source_bound ||
        !s->hud_party.dos_sleeping_source_bound ||
        !s->gdat_interface_palette_ready || !s->asset_profile) return 0;
    memcpy(prior_palette, s->active_asset_palette16, sizeof(prior_palette));
    prior_hash = s->active_asset_palette_hash;
    prior_ready = s->active_asset_palette_ready;
    memset(&dm2_v1_squad_board, 0, sizeof(dm2_v1_squad_board));
    for (int slot = 0; slot < s->hud_party.champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero = &s->hud_party.champions[slot];
        DM2_V1_BootExpandedRectReceipt well;
        DM2_V1_ViewportRect well_rect, icon_rect;
        int relative, mirror, spell_field, leader_field;
        if (slot + 1 == s->hud_party.dos_trial_champion) continue;
        if (!hero->occupied || !hero->dos_party_position_source_bound ||
            !hero->current_hp_source_bound ||
            !hero->dos_spell_cooldown_source_bound ||
            hero->dos_party_position > 3u) return 0;
        relative = (hero->dos_party_position + 4 -
            s->hud_party.dos_party_direction) & 3;
        if (!dm2_v1_boot_query_expanded_rect_receipt(
                (const DM2_V1_BootProfile *)s->asset_profile,
                (uint16_t)(0x4fu + relative), &well) ||
            !well.valid || !well.raw4_hash ||
            well.rect.w != 24 || well.rect.h != 19) return 0;
        well_rect = (DM2_V1_ViewportRect){
            well.rect.x, well.rect.y,
            well.rect.w, well.rect.h};
        dm2_v1_fill_rect(s, &well_rect, s->gdat_interface_palette16[0]);
        if (hero->current_hp == 0) continue;
        mirror = relative == 1 || relative == 2;
        spell_field = (relative <= 1 ? 6 : 8) +
            (s->hud_party.dos_spell_selected_hero_index == slot);
        leader_field = (relative <= 1 ? 10 : 12) +
            (s->hud_party.leader_index == slot);
        if (!dm2_v1_render_dos_squad_icon(s, target, stride,
                spell_field, (uint16_t)(0x57u + relative), mirror,
                &icon_rect)) return 0;
        if (s->hud_party.dos_sleeping || hero->dos_spell_cooldown)
            dm2_v1_apply_source_gray_overlay(s, &icon_rect);
        if (!dm2_v1_render_dos_squad_icon(s, target, stride,
                leader_field, (uint16_t)(0x53u + relative), mirror,
                &icon_rect)) return 0;
        dm2_v1_squad_board.corners[relative].shown = 1;
        dm2_v1_squad_board.corners[relative].x = well_rect.x;
        dm2_v1_squad_board.corners[relative].y = well_rect.y;
        dm2_v1_squad_board.corners[relative].low = relative > 1;
        dm2_v1_squad_board.corners[relative].mirrored = mirror;
        dm2_v1_squad_board.corners[relative].chosen = s->hud_party.dos_spell_selected_hero_index == slot;
        dm2_v1_squad_board.corners[relative].leader = s->hud_party.leader_index == slot;
        dm2_v1_squad_board.corners[relative].dim_bubble = s->hud_party.dos_sleeping || hero->dos_spell_cooldown;
        dm2_v1_squad_board.corners[relative].dim_card = s->hud_party.dos_sleeping != 0;
        if (s->hud_party.dos_sleeping)
            dm2_v1_apply_source_gray_overlay(s, &icon_rect);
    }
    memcpy(s->active_asset_palette16, prior_palette, sizeof(prior_palette));
    s->active_asset_palette_hash = prior_hash;
    s->active_asset_palette_ready = prior_ready;
    return 1;
}

/* SKProject SkWinCore.cpp:7820-7899 draws each live hero's
 * INTERFACE_GENERAL/6 strip at RECT_53+relative after GRAPHICSSET/F5.
 * QUERY_GDAT_SQUAD_ICON (38434-38461) selects one of eight 17-pixel
 * frames from the hero's own 136x17 strip and uses transparency key 12. */
static int dm2_v1_render_dos_squad_figures(
    DM2_V1_ViewportState *s, uint8_t *target, int stride)
{
    uint8_t prior_palette[16];
    uint32_t prior_hash;
    int prior_ready;
    int covered = 0; /* By the light of a spell around a champion. */
    uint8_t seen = 0u;
    if (!s || !target || stride < DM2_VP_WIDTH || !s->asset_loader ||
        !s->asset_profile ||
        !s->hud_party_valid || !s->hud_party.dos_squad_route_valid ||
        !s->hud_party.dos_invisibility_source_bound ||
        !s->hud_party.dos_drag_position_source_bound ||
        s->hud_party.dos_party_direction > 3u) return 0;
    memcpy(prior_palette, s->active_asset_palette16, sizeof(prior_palette));
    prior_hash = s->active_asset_palette_hash;
    prior_ready = s->active_asset_palette_ready;
    for (int slot = 0; slot < s->hud_party.champion_count; ++slot) {
        const DM2_V1_HudChampionState *hero = &s->hud_party.champions[slot];
        DM2_V1_GdatImageMetadata metadata;
        DM2_V1_BootExpandedRectReceipt formation;
        DM2_V1_InterfaceRect rect;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t palette[16];
        uint32_t palette_hash = 0u;
        uint8_t *pixels;
        int width = 0, height = 0;
        int relative, direction, frame;
        size_t raw_size = 0u;
        const int field = dm2_v1_asset_squad_figure_field(
            s->asset_loader, slot);
        if (slot + 1 == s->hud_party.dos_trial_champion) continue;
        if (!hero->occupied || !hero->current_hp_source_bound) return 0;
        if (hero->current_hp == 0) continue;
        if (!hero->dos_party_position_source_bound ||
            !hero->dos_absdir_source_bound ||
            hero->dos_party_position > 3u || hero->dos_absdir > 3u) return 0;
        if (!dm2_v1_asset_load_typed_sized(s->asset_loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                DM2_GDAT_ENTRY_TYPE_IMAGE, field, &raw_size)) continue;
        relative = (hero->dos_party_position + 4 -
                    s->hud_party.dos_party_direction) & 3;
        /* SkWinCore.cpp:7833 omits the figure currently carried by the
         * formation cursor (_4976_5dbc is one-based relative position). */
        if (relative + 1 == s->hud_party.dos_drag_position) continue;
        direction = (hero->dos_absdir + 4 -
                     s->hud_party.dos_party_direction) & 3;
        frame = direction + (s->hud_party.dos_invisibility ? 4 : 0);
        if ((seen & (uint8_t)(1u << relative)) || raw_size == 0u ||
            !dm2_v1_asset_load_image_metadata(s->asset_loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, field, &metadata) ||
            metadata.bits_per_pixel != 4u || metadata.width != 136u ||
            metadata.height != 17u ||
            !dm2_v1_boot_query_expanded_rect_receipt(
                (const DM2_V1_BootProfile *)s->asset_profile,
                (uint16_t)(0x4fu + relative), &formation) ||
            !formation.valid || !formation.raw4_hash ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(
                (const DM2_V1_BootProfile *)s->asset_profile,
                (uint16_t)(0x35u + relative), 17, 17, &rect) ||
            rect.w != 17 || rect.h != 17 || rect.x < 0 || rect.y < 0 ||
            rect.x + rect.w > DM2_VP_WIDTH ||
            rect.y + rect.h > dm2_v1_viewport_draw_height(s) ||
            !dm2_v1_asset_load_image_local_palette(s->asset_loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, field,
                palette, &palette_hash) || !palette_hash) return 0;
        pixels = dm2_v1_asset_load_image_field(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, field,
            &width, &height, &format);
        if (!pixels) return 0;
        if (width != 136 || height != 17 ||
            (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
             format != DM2_IMG_FMT_IMG9)) {
            dm2_v1_asset_free_pixels(pixels);
            return 0;
        }
        dm2_v1_asset_color_squad_figure(s->asset_loader, slot, pixels,
                                        136u * 17u);
        memcpy(s->active_asset_palette16, palette, sizeof(palette));
        s->active_asset_palette_hash = palette_hash;
        s->active_asset_palette_ready = 1;
        dm2_v1_figure_tremble(s, slot, &rect.x, &rect.y);
        for (int y = 0; y < 17; ++y) {
            for (int x = 0; x < 17; ++x) {
                uint8_t pixel = pixels[y * 136 + frame * 17 + x];
                if (pixel == 12u ||
                    (unsigned)(rect.x + x) >= DM2_VP_WIDTH ||
                    (unsigned)(rect.y + y) >=
                        (unsigned)dm2_v1_viewport_draw_height(s)) continue;
                target[(rect.y + y) * stride + rect.x + x] =
                    dm2_v1_material_palette_color(s, pixel,
                        &s->gdat_interface_palette_consumed_count);
            }
        }
        dm2_v1_squad_board.champions[relative].shown = 1;
        dm2_v1_squad_board.champions[relative].x = rect.x;
        dm2_v1_squad_board.champions[relative].y = rect.y;
        dm2_v1_squad_board.champions[relative].direction = direction;
        dm2_v1_squad_board.champions[relative].faint = frame > 3;
        /* The shoulder of the figure that faces like the party. */
        dm2_v1_squad_board.champions[relative].cloth = dm2_v1_material_palette_color(
            s, pixels[11 * 136 + 4], NULL);
        dm2_v1_asset_free_pixels(pixels);
        /* SKWINDOS/dm2bya.cpp:2494-2505 overlays the aura after
         * each visible figure, before the next figure is painted. */
        if (!dm2_v1_render_formation_aura(s, target, stride, hero, relative))
            return 0;
        covered |= hero->towns_ench_power != 0;
        seen |= (uint8_t)(1u << relative);
        ++s->asset_hud_core_drawn_count;
        s->last_hud_core_pixel_count += 17u * 17u;
    }
    if (dm2_v1_viewport_squad_board_drawn && !covered)
        dm2_v1_viewport_squad_board_drawn(target, stride, &dm2_v1_squad_board);
    memcpy(s->active_asset_palette16, prior_palette, sizeof(prior_palette));
    s->active_asset_palette_hash = prior_hash;
    s->active_asset_palette_ready = prior_ready;
    return 1;
}

void dm2_v1_render_ui_chrome(DM2_V1_ViewportState *s)
{
    DM2_V1_HudChromeRenderPlan plan;
    int fmtowns_unmapped_chrome;
    if (!s || !s->framebuffer) return;
    memset(&s->last_hud_top_bar_material_request, 0,
           sizeof(s->last_hud_top_bar_material_request));
    memset(&s->last_hud_top_bar_presentation_command, 0,
           sizeof(s->last_hud_top_bar_presentation_command));
    memset(&s->last_hud_status_panel_material_request, 0,
           sizeof(s->last_hud_status_panel_material_request));
    memset(&s->last_hud_status_panel_presentation_command, 0,
           sizeof(s->last_hud_status_panel_presentation_command));
    memset(&s->last_hud_hand_action_material_request, 0,
           sizeof(s->last_hud_hand_action_material_request));
    memset(&s->last_hud_hand_action_presentation_command, 0,
           sizeof(s->last_hud_hand_action_presentation_command));
    uint8_t *vp = s->framebuffer;
    int stride = s->fb_stride;
    fmtowns_unmapped_chrome = s->source_materials_required &&
        s->asset_loader && s->asset_loader->gdat_version == 4u;
    if (fmtowns_unmapped_chrome && s->hud_party_valid &&
        s->hud_party.towns_squad_route_valid) {
        if (!dm2_v1_render_squad_backdrop(s, vp, stride)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        /* UPDATE_RIGHT_PANEL draws both live hand positions for each hero
         * before DRAW_SQUAD_SPELL_AND_LEADER_ICON and the formation pass.
         * Keep this inside the Towns branch: it returns before generic PC
         * chrome and must not silently skip the source hand materials. */
        for (uint8_t hand_source_index = 0u;
             hand_source_index < s->hud_hand_action_source_count;
             ++hand_source_index) {
            const DM2_V1_HudHandActionSource *hand_source =
                &s->hud_hand_action_sources[hand_source_index];
            if (hand_source->player_index >=
                    (uint8_t)s->hud_party.champion_count ||
                !s->hud_party.champions[
                    hand_source->player_index].occupied) continue;
            if (!dm2_v1_render_hud_hand_action_asset(s, hand_source) &&
                s->source_materials_required) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
        }
        if (!dm2_v1_render_fmtowns_squad_plan(
                s, vp, stride, s->gdat_hud_material_plan)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        /* SKWINSPX src/v5/skguidrw.cpp:5035-5075 applies the gray
         * overlay to expanded RECT_47 after the squad figures. */
        if (s->hud_party.towns_sleeping &&
            !dm2_v1_render_source_sleeping_squad_overlay(s)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        /* SKProject SkWinCore.cpp::REFRESH_PLAYER_STAT_DISP:14674,
         * 14775-14875 draws the first name in RECT_165+player after the
         * status pane. The inventory-selected living hero's name belongs
         * to the character sheet instead. Dead heroes retain the top name. */
        for (int slot = 0; slot < s->hud_party.champion_count; ++slot) {
            const DM2_V1_HudChampionState *hero = &s->hud_party.champions[slot];
            if (!hero->occupied) continue;
            if (!hero->towns_current_hp_source_bound ||
                !s->hud_party.towns_status_hero_source_bound) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
            if (hero->towns_current_hp != 0 &&
                s->hud_party.towns_status_hero_index == slot) continue;
            if (!dm2_v1_render_hud_champion_name(
                    s, slot, hero->name,
                    hero->towns_current_hp != 0 && hero->leader &&
                    s->hud_party.towns_next_champion_number == 0)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
        }
        /* skguidr5.cpp:282-287 draws the active hero's name at RECT_61
         * after the squad pass, with the live event hero controlling color. */
        if (s->hud_party.towns_command_slot_name_source_bound) {
            const int slot = s->hud_party.towns_selected_hero_index;
            if (!s->hud_party.towns_selected_hero_source_bound || slot < 0 ||
                slot >= s->hud_party.champion_count ||
                !s->hud_party.champions[slot].occupied ||
                !dm2_v1_render_fmtowns_command_slot_button(s) ||
                !dm2_v1_render_hud_name_at_rect(s, 0x3du,
                    s->hud_party.champions[slot].name,
                    s->hud_party.champions[slot].leader)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            }
        }
        return;
    }

    /* DM2 UI chrome:
     *   Top status bar: 28px (champion health/magic/conditions)
     *   Bottom action strip: 28px (Attack/Cast/Use/Drop/Move icons)
     *   Right portrait panel: 80px wide × 144px (champion portraits)
     *   Gold counter in top bar (DM2 specific — DM1 doesn't have gold display)
     *
     * DM2 portrait panel uses portrait graphics from GRAPHICS.DAT.
     * Source: SKULL.ASM T560 (status bar rendering)
     *         DM2_V1_CompanionUI via dm2_v2_companion_ui.c
     *
     * skproject/SKWIN/SkWinCore.cpp DRAW_CHAMPION_PICTURE (12866-12880)
     * draws decoded CHAMPIONS pixels, then DRAW_PLAYER_3STAT_HEALTH_BAR
     * (12885-12947) overlays live champion state. A real GDAT profile must
     * therefore leave missing static HUD material untouched while retaining
     * the dynamic state overlays below.
     */
    if (!dm2_v1_viewport_build_hud_chrome_plan_for_party(
            s->is_outdoor, s->hud_party_valid ? &s->hud_party : NULL,
            &plan)) {
        return;
    }
    if (s->source_materials_required && s->gdat_hud_material_plan &&
        s->gdat_hud_material_plan->amiga_native_move_arrows) {
        const DM2_V1_GdatHudM11CommandPlan *amiga_plan =
            s->gdat_hud_material_plan;
        if (!s->asset_loader || s->asset_loader->gdat_version != 5u ||
            !s->asset_loader->big_endian || !amiga_plan->valid ||
            amiga_plan->command_count < 7 ||
            amiga_plan->command_hash == 0u ||
            amiga_plan->command_hash !=
                dm2_v1_gdat_hud_m11_command_plan_hash(amiga_plan)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        for (int arrow = 0; arrow < 6; ++arrow) {
            const DM2_V1_GdatHudM11Command *command = NULL;
            for (int i = 0; i < amiga_plan->command_count; ++i) {
                const DM2_V1_GdatHudM11Command *candidate =
                    &amiga_plan->commands[i];
                if (candidate->kind ==
                        DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW &&
                    candidate->destination_rect_id ==
                        (uint16_t)(40 + arrow)) {
                    command = candidate;
                    break;
                }
            }
            if (!command || command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 3 ||
                command->gdat_field != 2 + arrow * 2 ||
                !dm2_v1_render_hud_plan_command(
                    s, command->viewport_gdat_index,
                    &command->destination,
                    DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
            ++s->asset_hud_core_drawn_count;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count += (uint32_t)(
                command->destination.w * command->destination.h);
        }
        if (s->hud_party_valid &&
            s->hud_party.status_hero_source_bound &&
            !dm2_v1_render_amiga_status_panes(
                s, vp, stride, amiga_plan)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
    }

    if (s->source_materials_required && s->gdat_hud_material_plan &&
        s->gdat_hud_material_plan->source_native_layout) {
        const DM2_V1_GdatHudM11CommandPlan *source_plan =
            s->gdat_hud_material_plan;
        if (!source_plan->valid || source_plan->command_count < 6 ||
            source_plan->command_count > DM2_V1_GDAT_HUD_M11_COMMAND_MAX ||
            (source_plan->source_push_pull_active != 0 &&
             source_plan->source_push_pull_active != 1) ||
            (source_plan->source_push_pull_active &&
             (source_plan->source_push_pull_selected_arrow < -1 ||
              source_plan->source_push_pull_selected_arrow >= 6)) ||
            source_plan->command_hash == 0u ||
            source_plan->command_hash !=
                dm2_v1_gdat_hud_m11_command_plan_hash(source_plan)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        for (int arrow = 0; arrow < 6; ++arrow) {
            const DM2_V1_GdatHudM11Command *command =
                &source_plan->commands[arrow];
            const int expected_field = source_plan->source_push_pull_active
                ? 14 + arrow * 2 +
                    (source_plan->source_push_pull_selected_arrow == arrow)
                : 2 + arrow * 2;
            if (command->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW ||
                command->destination_rect_id != (uint16_t)(40 + arrow) ||
                command->gdat_category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 3 ||
                command->gdat_field != expected_field ||
                !dm2_v1_render_hud_plan_command(
                    s, command->viewport_gdat_index,
                    &command->destination,
                    DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
            ++s->asset_hud_core_drawn_count;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count +=
                (uint32_t)(command->destination.w * command->destination.h);
        }
        if (!s->hud_party_valid ||
            !s->hud_party.status_hero_source_bound) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        for (int i = 6; i < source_plan->command_count; ++i) {
            const DM2_V1_GdatHudM11Command *command =
                &source_plan->commands[i];
            int hero_slot;
            int expected_field;
            DM2_V1_BootExpandedRectReceipt rect_receipt;
            DM2_V1_GdatImageMetadata metadata;
            DM2_V1_InterfacePalette source_interface_palette;
            uint8_t source_image_palette[16];
            uint8_t palette16[16];
            uint32_t palette_hash = 0u;
            uint32_t source_image_palette_hash = 0u;
            memset(&rect_receipt, 0, sizeof(rect_receipt));
            memset(&metadata, 0, sizeof(metadata));
            if (command->kind ==
                    DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT) {
                /* The normal portrait pass below consumes this same plan. */
                continue;
            }
            if (command->kind !=
                    DM2_V1_GDAT_HUD_M11_COMMAND_MAC_STATUS_PANE) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
            hero_slot = command->viewport_gdat_index - 0x6500;
            if (hero_slot < 0 || hero_slot >= s->hud_party.champion_count ||
                !s->hud_party.champions[hero_slot].occupied ||
                !s->hud_party.champions[hero_slot].current_hp_source_bound) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
            expected_field = s->hud_party.champions[hero_slot].current_hp == 0
                ? 1 : s->hud_party.status_hero_index == hero_slot ? 9 : 0;
            /* SKProject skguidrw.cpp::DM2_DRAW_PLAYER_3STAT_PANE selects
             * INTERFACE_GENERAL/2/field for this state. Validate that image's
             * own GDAT palette: retail DOS stores a palette here which is
             * deliberately different from INTERFACE_GENERAL/0's palette. */
            memset(&source_interface_palette, 0,
                   sizeof(source_interface_palette));
            if (dm2_v1_asset_loader_uses_physical_16_color_palette(
                    s->asset_loader)) {
                if (!dm2_v1_asset_load_interface_palette(
                        s->asset_loader,
                        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
                        DM2_GDAT_INTERFACE_PALETTE_FIELD,
                        &source_interface_palette) ||
                    source_interface_palette.hash == 0u) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                    return;
                }
                memcpy(source_image_palette,
                       source_interface_palette.palette16,
                       sizeof(source_image_palette));
            } else if (!dm2_v1_asset_load_image_local_palette(
                    s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                    2, command->gdat_field, source_image_palette,
                    &source_image_palette_hash) ||
                source_image_palette_hash == 0u) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
            memcpy(palette16, source_image_palette, sizeof(palette16));
            palette_hash = dm2_v1_weather_pixels_hash(
                palette16, 16, 1, 16);
            if (command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 2 ||
                command->gdat_field != expected_field ||
                command->source_state_flags != (uint8_t)expected_field ||
                command->destination_rect_id !=
                    (uint16_t)(0xa1 + hero_slot) ||
                (command->format != DM2_IMG_FMT_IMG3 &&
                 command->format != DM2_IMG_FMT_U4) || !command->pixels ||
                command->width <= 0 || command->height <= 0 ||
                !command->raw_hash || !command->raw_byte_count ||
                !command->material_source_bytes ||
                !command->material_source_byte_count ||
                !command->material_receipt_hash ||
                !command->destination_table_hash ||
                command->palette_hash != dm2_v1_weather_pixels_hash(
                    command->palette16, 16, 1, 16) ||
                command->decoded_hash !=
                    dm2_v1_gdat_hud_m11_command_pixel_hash(command) ||
                !dm2_v1_asset_load_image_metadata(
                    s->asset_loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                    2, expected_field, &metadata) ||
                memcmp(command->palette16, source_image_palette,
                       sizeof(source_image_palette)) != 0 ||
                metadata.bits_per_pixel != 4u ||
                metadata.width != (uint16_t)command->width ||
                metadata.height != (uint16_t)command->height ||
                palette_hash == 0u ||
                palette_hash != command->palette_hash ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    (const DM2_V1_BootProfile *)s->asset_profile,
                    (uint16_t)(0xa1 + hero_slot), &rect_receipt) ||
                !rect_receipt.valid ||
                rect_receipt.raw4_hash != command->destination_table_hash ||
                command->destination.x != rect_receipt.rect.x ||
                command->destination.y != rect_receipt.rect.y ||
                command->destination.w != rect_receipt.rect.w ||
                command->destination.h != rect_receipt.rect.h ||
                command->width != rect_receipt.rect.w ||
                command->height != rect_receipt.rect.h) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
            memcpy(s->active_asset_palette16, command->palette16,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = command->palette_hash;
            s->active_asset_palette_ready = 1;
            for (int y = 0; y < command->destination.h; ++y) {
                int fy = command->destination.y + y;
                int sy = y * command->height / command->destination.h;
                if ((unsigned)fy >=
                    (unsigned)dm2_v1_viewport_draw_height(s)) continue;
                for (int x = 0; x < command->destination.w; ++x) {
                    int fx = command->destination.x + x;
                    int sx = x * command->width / command->destination.w;
                    if ((unsigned)fx >=
                        (unsigned)dm2_v1_viewport_draw_width(s)) continue;
                    vp[fy * stride + fx] = dm2_v1_material_palette_color(
                        s, command->pixels[sy * command->width + sx],
                        &s->gdat_interface_palette_consumed_count);
                }
            }
            ++s->gdat_hud_material_plan_consumed_count;
            ++s->asset_hud_core_drawn_count;
            s->last_hud_core_gdat_hash = dm2_v1_viewport_hash_gdat_asset(
                s->last_hud_core_gdat_hash, command->viewport_gdat_index,
                command->width, command->height);
            s->last_hud_core_pixel_count +=
                (uint32_t)(command->destination.w * command->destination.h);
        }
    }
    if (!plan.outdoor && s->gdat_interface_hud_layout) {
        /* skproject _098d_1208 places the top bar by the expanded RAW4
         * rectangles of the 320x200 page. */
        for (int slot = 0; slot < plan.champion_slot_count; ++slot) {
            const DM2_V1_InterfaceHudLayout *layout = s->gdat_interface_hud_layout;
            DM2_V1_HudChampionSlotRender *champ = &plan.champion_slots[slot];
            if (s->hud_party.champions[slot].occupied && s->asset_profile &&
                (!s->hud_party.champions[slot].current_hp_source_bound ||
                 s->hud_party.champions[slot].current_hp != 0)) {
                DM2_V1_InterfaceRect portrait;
                if (!dm2_v1_boot_hud_portrait_rect(
                        (const DM2_V1_BootProfile *)s->asset_profile, slot,
                        s->hud_party.champions[slot].portrait_index, &portrait)) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_PORTRAIT);
                    return;
                }
                champ->portrait_rect = (DM2_V1_ViewportRect){
                    portrait.x, portrait.y, portrait.w, portrait.h };
            } else {
                champ->portrait_rect = (DM2_V1_ViewportRect){
                    layout->portrait[slot].x, layout->portrait[slot].y,
                    layout->portrait[slot].w, layout->portrait[slot].h };
            }
            champ->name_marker_rect = (DM2_V1_ViewportRect){
                layout->name[slot].x, layout->name[slot].y,
                layout->name[slot].w, layout->name[slot].h };
            champ->hp_bar_rect = (DM2_V1_ViewportRect){
                layout->status[slot][0].x, layout->status[slot][0].y,
                layout->status[slot][0].w, layout->status[slot][0].h };
            champ->stamina_bar_rect = (DM2_V1_ViewportRect){
                layout->status[slot][1].x, layout->status[slot][1].y,
                layout->status[slot][1].w, layout->status[slot][1].h };
            champ->mana_bar_rect = (DM2_V1_ViewportRect){
                layout->status[slot][2].x, layout->status[slot][2].y,
                layout->status[slot][2].w, layout->status[slot][2].h };
            if (s->hud_party.champions[slot].occupied &&
                (!s->hud_party.champions[slot].current_hp_source_bound ||
                 s->hud_party.champions[slot].current_hp != 0) &&
                (!dm2_v1_hud_stat_fill(s, slot, 0, &champ->hp_bar_rect,
                     champ->hp_pct, &champ->hp_fill_rect) ||
                 !dm2_v1_hud_stat_fill(s, slot, 1, &champ->stamina_bar_rect,
                     champ->stamina_pct, &champ->stamina_fill_rect) ||
                 !dm2_v1_hud_stat_fill(s, slot, 2, &champ->mana_bar_rect,
                     champ->mana_pct, &champ->mana_fill_rect))) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                return;
            }
        }
    }

    const int amiga_move_arrow_hud = s->source_materials_required &&
        s->gdat_hud_material_plan &&
        s->gdat_hud_material_plan->amiga_native_move_arrows;
    const int source_native_hud = s->source_materials_required &&
        s->gdat_hud_material_plan &&
        (s->gdat_hud_material_plan->source_native_layout ||
         amiga_move_arrow_hud);
    if (!plan.outdoor && source_native_hud &&
        s->hud_party_valid && s->hud_party.dos_squad_route_valid &&
        !dm2_v1_render_dos_squad_spell_leader_icons(s, vp, stride)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    if (!plan.outdoor && source_native_hud &&
        s->asset_loader && !dm2_v1_render_squad_backdrop(s, vp, stride)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    if (!plan.outdoor && source_native_hud &&
        s->hud_party_valid && s->hud_party.dos_squad_route_valid &&
        !dm2_v1_render_dos_squad_figures(s, vp, stride)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    /* SKProject c_gui_draw.cpp:390-411 crops INTERFACE_GENERAL/6/heroIndex
     * by the hero's relative direction for RECT 0x5e. Its field zero is
     * therefore not a full-width top bar. c_gui_draw.cpp:1732-1768 uses
     * INTERFACE_GENERAL/2/0 for a dialogue fragment, not a gold box.
     * c_gui_draw.cpp:2341-2384 selects INTERFACE_GENERAL/4 fields 2..5 for
     * live hand actions and RECT 0x46..0x4d, not field 1 as a portrait panel.
     * SKProject c_events.cpp:2684-2724 uses INTERFACE_GENERAL/5/11 only on
     * a spell failure at RECT 92, not as a persistent action strip.
     * Do not stretch these source images into generic chrome rectangles. */
    if (!fmtowns_unmapped_chrome && !source_native_hud && !dm2_v1_render_hud_core_asset(s,
                                      &plan.top_bar_rect,
                                      plan.top_bar_gdat_index)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
    }
    if (!fmtowns_unmapped_chrome && !source_native_hud && !dm2_v1_render_hud_core_asset(s,
                                      &plan.action_strip_rect,
                                      plan.action_strip_gdat_index)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
    }
    if (!fmtowns_unmapped_chrome && !source_native_hud && !dm2_v1_render_hud_core_asset(s,
                                      &plan.gold_box_rect,
                                      plan.gold_box_gdat_index)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
    }
    /* DRAW_HAND_ACTION_ICONS is not part of the static chrome. It needs the
     * live possession, formation and facing tuple to select
     * INTERFACE_GENERAL/4 and RECT_46..RECT_4d. The source-gated hand-action
     * route below owns that draw; never substitute its old generic icon row. */

    if (!plan.outdoor) {
        if (!fmtowns_unmapped_chrome &&
            (!source_native_hud || amiga_move_arrow_hud) &&
            !dm2_v1_render_hud_core_asset(s,
                                          &plan.portrait_panel_rect,
                                          plan.portrait_panel_gdat_index)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        }
        if (amiga_move_arrow_hud && s->hud_party_valid &&
            s->hud_party.amiga_squad_route_valid &&
            !dm2_v1_render_amiga_squad_figures(
                s, vp, stride, s->gdat_hud_material_plan)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        /* SKWINSPX src/v4/skguidrw.cpp:578-583 applies the sleeping
         * overlay to RECT_47 after DRAW_SQUAD_POS_INTERFACE's figures. */
        if (amiga_move_arrow_hud && s->hud_party_valid &&
            s->hud_party.amiga_squad_route_valid &&
            s->hud_party.dos_sleeping &&
            !dm2_v1_render_source_sleeping_squad_overlay(s)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        for (int slot = 0; slot < plan.champion_slot_count; ++slot) {
            if (plan.champion_slots[slot].occupied) {
                if (!dm2_v1_viewport_hud_dynamic_overlay_ready(
                        s, &plan.champion_slots[slot], slot)) {
                    /* A live state value without its source dt04/dt07/palette
                     * contract is not drawable HUD material.  In particular,
                     * do not turn health percentages into host-colour bars.
                     * This applies to every caller: the public renderer must
                     * not make a data-free test or compatibility route into a
                     * production substitute. */
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                    continue;
                }
                const int dead = s->hud_party.champions[slot].current_hp_source_bound &&
                    s->hud_party.champions[slot].current_hp == 0;
                /* REFRESH_PLAYER_STAT_DISP draws the dead pane and name without
                 * DRAW_CHAMPION_PICTURE or DRAW_PLAYER_3STAT_HEALTH_BAR. */
                /* SKWIN/SkWinCore.cpp:14588,14661 keeps the DOS champion
                 * picture inside the selected inventory hero's panel. */
                const int dos_inventory_portrait_only =
                    s->source_materials_required && s->asset_profile &&
                    (dm2_v1_boot_uses_pc_interface((const DM2_V1_BootProfile *)s->asset_profile));
                if (!dead && (!dos_inventory_portrait_only ||
                    s->hud_party.status_hero_index == slot)) {
                    const uint8_t *portrait_pixels = NULL;
                    int portrait_w = 0;
                    int portrait_h = 0;
                    int portrait_stride = 0;
                    int portrait_gdat =
                        dm2_v1_viewport_hud_portrait_graphic_index(
                            plan.champion_slots[slot].portrait_index);
                    const DM2_V1_GdatHudM11Command *portrait_command = NULL;
                    /* DRAW_CHAMPION_PICTURE uses glbChampionSquad.HeroType(),
                     * not Firestaff's session-tail portrait ordinal. Until the
                     * original save/session parser binds that field, a real-data
                     * profile must not select a CHAMPIONS image by inference. */
                    if (!plan.champion_slots[slot].portrait_type_source_bound) {
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_PORTRAIT);
                    } else if (s->source_materials_required &&
                        s->gdat_hud_material_plan &&
                        (portrait_command = dm2_v1_hud_plan_command(
                            s, portrait_gdat,
                            &plan.champion_slots[slot].portrait_rect,
                            DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT)) != NULL) {
                        memcpy(s->active_asset_palette16, portrait_command->palette16,
                               sizeof(s->active_asset_palette16));
                        s->active_asset_palette_hash = portrait_command->palette_hash;
                        s->active_asset_palette_ready = 1;
                        DM2_V1_InterfaceRect crop;
                        int16_t source_x = 0, source_y = 0;
                        /* DRAW_ICON_PICT_BUFF uses the source offsets returned
                         * by QUERY_BLIT_RECT, including for the larger generic
                         * portrait. Preserve pixels at 1:1 when clipped. */
                        if (!dm2_v1_boot_query_blit_rect_details(
                                (const DM2_V1_BootProfile *)s->asset_profile,
                                (uint16_t)(173 + slot), portrait_command->width,
                                portrait_command->height, &crop,
                                &source_x, &source_y) ||
                            crop.x != portrait_command->destination.x ||
                            crop.y != portrait_command->destination.y ||
                            crop.w != portrait_command->destination.w ||
                            crop.h != portrait_command->destination.h ||
                            source_x < 0 || source_y < 0 ||
                            source_x + crop.w > portrait_command->width ||
                            source_y + crop.h > portrait_command->height) {
                            dm2_v1_block_source_material(
                                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_PORTRAIT);
                            continue;
                        }
                        dm2_v1_blit_scaled_material_bitmap_region(s, vp, stride,
                            crop.x, crop.y, crop.w, crop.h, portrait_command->pixels,
                            source_x, source_y, crop.w, crop.h,
                            portrait_command->width, -1,
                            &s->gdat_interface_palette_consumed_count);
                        ++s->gdat_hud_material_plan_consumed_count;
                        ++s->asset_hud_portrait_drawn_count;
                    } else if (!s->source_materials_required &&
                        portrait_gdat != 0 &&
                        dm2_v1_fetch_viewport_local_material(
                            s, portrait_gdat, &portrait_pixels, &portrait_w,
                            &portrait_h, &portrait_stride) == 0 &&
                        portrait_pixels && portrait_w > 0 && portrait_h > 0 &&
                        portrait_stride >= portrait_w) {
                        dm2_v1_blit_scaled_material_bitmap(s,
                                                  vp,
                                                  stride,
                                                  plan.champion_slots[slot].portrait_rect.x,
                                                  plan.champion_slots[slot].portrait_rect.y,
                                                  plan.champion_slots[slot].portrait_rect.w,
                                                  plan.champion_slots[slot].portrait_rect.h,
                                                  portrait_pixels,
                                                  portrait_w,
                                                  portrait_h,
                                                  portrait_stride,
                                                  DM2_COLOR_TRANSPARENT,
                                                  &s->gdat_interface_palette_consumed_count);
                        if (s->gdat_interface_palette_ready) {
                            ++s->gdat_interface_palette_consumed_count;
                        }
                        ++s->asset_hud_portrait_drawn_count;
                    } else {
                        /* DRAW_CHAMPION_PICTURE has only the selected CHAMPIONS
                         * GDAT bitmap route. Do not invent a portrait fill. */
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_PORTRAIT);
                    }
                }
                /* REFRESH_PLAYER_STAT_DISP (c_gui_draw.cpp:4500): the name of a
                 * living champion whose sheet is open stands on the sheet. */
                if (!dead && s->source_materials_required &&
                    s->hud_party.status_hero_source_bound &&
                    s->hud_party.status_hero_index == slot) {
                } else if (!(s->asset_profile
                    ? dm2_v1_render_hud_champion_name(
                          s, slot, plan.champion_slots[slot].name,
                          plan.champion_slots[slot].leader && !dead)
                    : dm2_v1_render_hud_source_font(
                          s, &plan.champion_slots[slot].name_marker_rect,
                          plan.champion_slots[slot].name,
                          DM2_COL_WHITE, DM2_COL_BLACK, 0))) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                }
                if (dead) continue;
                /* DM2_DRAW_PLAYER_3STAT_HEALTH_BAR fills only when
                 * DM2_SCALE_RECT succeeds. A zero scale returns NULL, so
                 * leave the source status-pane image visible in that strip. */
                {
                    DM2_V1_HudChampionSlotRender *slot_plan =
                        &plan.champion_slots[slot];
                    const DM2_V1_HudChampionState *hero =
                        &s->hud_party.champions[slot];
                    const DM2_V1_ViewportRect *fills[3] = {
                        &slot_plan->hp_fill_rect, &slot_plan->stamina_fill_rect,
                        &slot_plan->mana_fill_rect };
                    for (int stat = 0; stat < 3; ++stat) {
                        if (hero->stat_scale_source_bound &&
                            hero->stat_scale[stat] == 0) continue;
                        dm2_v1_draw_hud_stat_fill(s, fills[stat],
                            slot_plan->stat_bar_color);
                    }
                    if (s->source_materials_required && s->asset_profile &&
                        s->hud_party.dos_squad_route_valid &&
                        !dm2_v1_render_hud_player_damage(s, slot))
                        dm2_v1_block_source_material(
                            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                }
                if (plan.champion_slots[slot].leader && !s->asset_profile) {
                    dm2_v1_fill_rect(
                        s,
                        &plan.champion_slots[slot].leader_mark_rect,
                        dm2_v1_hud_palette_color(s, DM2_COL_WHITE));
                }
            }
        }
        /* DISPLAY_RIGHT_PANEL_SQUAD_HANDS does not draw a hand panel when
         * the persisted current-hero selector names an empty squad slot.
         * This is a normal resumed-SKSAVE no-draw state, not evidence that
         * the selected INTERFACE_GENERAL material is missing. */
        if (s->hud_party_valid) {
            for (uint8_t hand_source_index = 0u;
                 hand_source_index < s->hud_hand_action_source_count;
                 ++hand_source_index) {
                const DM2_V1_HudHandActionSource *hand_source =
                    &s->hud_hand_action_sources[hand_source_index];
                if (hand_source->player_index <
                        (uint8_t)s->hud_party.champion_count &&
                    s->hud_party.champions[
                        hand_source->player_index].occupied &&
                    !dm2_v1_render_hud_hand_action_asset(s, hand_source) &&
                    s->source_materials_required) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
                }
            }
        }
        /* SKW_UPDATE_RIGHT_PANEL calls SKW_DRAW_PLAYER_NAME_AT_CMDSLOT
         * for the normal active panel. The event hero controls name color. */
        if (source_native_hud && s->hud_party.dos_squad_route_valid &&
            s->hud_party.dos_command_slot_name_source_bound) {
            int slot = s->hud_party.dos_command_slot_hero_index;
            DM2_V1_InterfaceRect panel;
            /* The panel starts from a black RECT 11 (c_gui_draw.cpp:683-691),
             * which shows between the name, the cross and the picture. */
            if (dm2_v1_boot_query_blit_rect_for_dimensions(
                    (const DM2_V1_BootProfile *)s->asset_profile, 11u,
                    DM2_VP_WIDTH, DM2_VP_HEIGHT, &panel)) {
                DM2_V1_ViewportRect area = { panel.x, panel.y, panel.w, panel.h };
                dm2_v1_fill_rect(s, &area, dm2_v1_hud_text_palette_color(
                                     s, DM2_COL_BLACK));
            }
            if (slot < 0 || slot >= s->hud_party.champion_count ||
                !s->hud_party.champions[slot].occupied ||
                !dm2_v1_render_dos_command_slot_buttons(s) ||
                !dm2_v1_render_hud_name_at_rect(s, 0x3du,
                    s->hud_party.champions[slot].name,
                    slot == s->hud_party.dos_command_slot_event_hero_index)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            }
        }
        /* SKWINDOS/dm2bya.cpp:2458-2512, SKW_29ee_0396:
         * DRAW_SQUAD_POS_INTERFACE applies DRAW_GRAY_OVERLAY to expanded
         * RECT_47 after the figures when the player is sleeping. */
        if (source_native_hud && s->asset_loader &&
            s->hud_party_valid && s->hud_party.dos_squad_route_valid &&
            s->hud_party.dos_sleeping_source_bound &&
            s->hud_party.dos_sleeping) {
            if (!dm2_v1_render_source_sleeping_squad_overlay(s)) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            }
        }
    }
}

/* skproject/SKULLWIN/c_dialog.cpp::DM2_dialog_2066_3820 expands RECT_453
 * and blits DIALOG_BOXES/0x81/0 over the already drawn interface. The M11
 * owner alone supplies the active command, so an admitted material cannot
 * leak into normal dungeon frames. */
void dm2_v1_render_dialogue_box(DM2_V1_ViewportState *s)
{
    const DM2_V1_DialogueBoxHostCommand *command;
    const uint8_t *pixels = NULL;
    int width = 0;
    int height = 0;
    int stride = 0;
    int gdat_index;

    if (!s || !s->framebuffer || !s->gdat_dialogue_box_active) return;
    command = &s->gdat_dialogue_box_command;
    if (!command->valid || !command->draw.valid ||
        command->draw.gdat_category != DM2_GDAT_CATEGORY_DIALOG_BOXES ||
        command->draw.gdat_index != DM2_V1_DIALOGUE_BOX_INDEX ||
        command->draw.gdat_field != DM2_V1_DIALOGUE_BOX_FIELD ||
        command->draw.expanded_rect_index != DM2_V1_DIALOGUE_BOX_RECT_INDEX ||
        command->draw.plan_hash == 0u || command->command_hash == 0u ||
        command->rect.w <= 0 || command->rect.h <= 0) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    gdat_index = dm2_v1_viewport_dialogue_box_graphic_index();
    if (dm2_v1_fetch_viewport_local_material(s, gdat_index, &pixels, &width,
                                             &height, &stride) != 0 ||
        !pixels || width <= 0 || height <= 0 || stride < width ||
        !s->active_asset_palette_ready || s->active_asset_palette_hash == 0u) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    dm2_v1_blit_scaled_material_bitmap(
        s, s->framebuffer, s->fb_stride,
        command->rect.x, command->rect.y,
        command->rect.w / 2, command->rect.h / 2,
        pixels, width, height, stride, DM2_COLOR_TRANSPARENT,
        &s->gdat_interface_palette_consumed_count);
    s->gdat_dialogue_box_consumed_count = 1;
    s->gdat_dialogue_box_consumed_hash = command->command_hash;
}

static DM2_V1_ViewportRect dm2_v1_dialogue_text_rect(
    const DM2_V1_InterfaceRect *source_rect)
{
    DM2_V1_ViewportRect rect = { 0, 0, 0, 0 };

    if (!source_rect) return rect;
    rect.x = source_rect->x;
    rect.y = source_rect->y;
    rect.w = source_rect->w;
    rect.h = source_rect->h;
    if (rect.w <= 0 || rect.h < 6) {
        rect.w = 0;
        rect.h = 0;
    }
    return rect;
}

/* skproject/SKULLWIN/c_dialog.cpp::DM2_dialog_OPEN_DIALOG_PANEL loads the
 * exact DIALOG_BOXES image, then its source-owned V1.0 heading and two GDAT
 * text fields at their original destination rectangles. */
void dm2_v1_render_dialogue_open_panel(DM2_V1_ViewportState *s)
{
    const DM2_V1_DialogueOpenPanelHostCommand *command;
    const uint8_t *pixels = NULL;
    DM2_V1_ViewportRect panel;
    DM2_V1_ViewportRect version_text;
    DM2_V1_ViewportRect primary_text;
    DM2_V1_ViewportRect secondary_text;
    int width = 0;
    int height = 0;
    int stride = 0;
    int gdat_index;

    if (!s || !s->framebuffer || !s->gdat_dialogue_open_panel_active) return;
    command = &s->gdat_dialogue_open_panel_command;
    if (!command->valid || !command->draw.valid ||
        !command->draw.material.valid ||
        command->draw.material.metadata.bits_per_pixel != 4u ||
        command->draw.material.palette_hash == 0u ||
        command->draw.panel_rect_index != DM2_V1_DIALOGUE_OPEN_PANEL_RECT_INDEX ||
        command->command_hash == 0u || command->draw.version_text_size !=
            DM2_V1_DIALOGUE_OPEN_PANEL_VERSION_TEXT_SIZE ||
        command->draw.version_text_hash == 0u || !command->draw.text[0] ||
        memcmp(command->draw.version_text,
               DM2_V1_DIALOGUE_OPEN_PANEL_VERSION_TEXT,
               DM2_V1_DIALOGUE_OPEN_PANEL_VERSION_TEXT_SIZE) != 0 ||
        !command->draw.text[1] || command->draw.text_size[0] == 0u ||
        command->draw.text_size[1] == 0u || command->panel_rect.w <= 0 ||
        command->panel_rect.h <= 0 || command->version_text_rect.w <= 0 ||
        command->version_text_rect.h <= 0 || command->primary_text_rect.w <= 0 ||
        command->primary_text_rect.h <= 0 || command->secondary_text_rect.w <= 0 ||
        command->secondary_text_rect.h <= 0 || command->save_list_rect.w <= 0 ||
        command->save_list_rect.h <= 0 || command->save_list_selected_row > 9u) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    gdat_index = dm2_v1_viewport_dialogue_box_graphic_index();
    if (dm2_v1_fetch_viewport_local_material(s, gdat_index, &pixels, &width,
                                             &height, &stride) != 0 ||
        !pixels || width <= 0 || height <= 0 || stride < width ||
        !s->active_asset_palette_ready || s->active_asset_palette_hash == 0u) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    panel = (DM2_V1_ViewportRect){ command->panel_rect.x,
        command->panel_rect.y, command->panel_rect.w,
        command->panel_rect.h };
    version_text = dm2_v1_dialogue_text_rect(&command->version_text_rect);
    primary_text = dm2_v1_dialogue_text_rect(&command->primary_text_rect);
    secondary_text = dm2_v1_dialogue_text_rect(&command->secondary_text_rect);
    if (panel.w <= 0 || panel.h <= 0 || version_text.w <= 0 ||
        primary_text.w <= 0 ||
        secondary_text.w <= 0 || !s->gdat_interface_font_rows ||
        s->gdat_interface_font_hash == 0u ||
        !s->gdat_interface_text_palette_ready ||
        s->gdat_interface_text_palette_hash == 0u) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    /* c_dialog draws the panel before its compiled heading and GDAT labels. */
    dm2_v1_blit_scaled_material_bitmap(
        s, s->framebuffer, s->fb_stride, panel.x, panel.y, panel.w, panel.h,
        pixels, width, height, stride, DM2_COLOR_TRANSPARENT,
        &s->gdat_interface_palette_consumed_count);
    if (!dm2_v1_render_hud_source_font(s, &version_text,
            (const char *)command->draw.version_text,
            command->draw.version_palette_slot, 0u, 1) ||
        !dm2_v1_render_hud_source_font(s, &primary_text,
            (const char *)command->draw.text[0],
            command->draw.button_palette_slot, 0u, 1) ||
        !dm2_v1_render_hud_source_font(s, &secondary_text,
            (const char *)command->draw.text[1],
            command->draw.button_palette_slot, 0u, 1)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    s->gdat_dialogue_open_panel_consumed_count = 4;
    for (unsigned int row = 0u; row < 10u; ++row) {
        uint16_t bit = (uint16_t)(1u << row);
        DM2_V1_ViewportRect row_rect = {
            command->save_list_rect.x,
            command->save_list_rect.y + 4 + (int)row * 7,
            command->save_list_rect.w,
            6
        };
        if ((command->save_list_present_mask & bit) == 0u) continue;
        if (!dm2_v1_render_hud_source_font(
                s, &row_rect, command->save_list_names[row],
                row == command->save_list_selected_row ? 15u : 11u,
                0u, 1)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            return;
        }
        ++s->gdat_dialogue_open_panel_consumed_count;
    }
    s->gdat_dialogue_open_panel_consumed_hash = command->command_hash;
}

/* ── Main render entry ─────────────────────────────────────────────── */

static int dm2_v1_viewport_build_m11_frame_receipt(
    const DM2_V1_ViewportState *s,
    DM2_V1_ViewportM11FrameReceipt *out_receipt);

void dm2_v1_viewport_render(DM2_V1_ViewportState *s)
{
    if (!s) return;

    /* If not dirty and no pending world update, skip full redraw.
     * For Phase 3, always render when called (dirty flag tracking
     * is wired but full optimization deferred to Phase 4). */
    if (!s->dirty && !s->framebuffer) return;
    /* DRAW_VIEWPORT rebuilds c_rwbb for the current source frame.  Do not
     * retain a clickable rectangle after its original material was no longer
     * drawn on a later frame. */
    dm2_v1_viewport_reset_source_click_targets(s);
    s->asset_floor_ceiling_drawn_count = 0;
    s->fallback_floor_ceiling_drawn_count = 0;
    s->asset_teleporter_drawn_count = 0;
    s->source_teleporter_effect_drawn_count = 0;
    memset(&s->last_source_teleporter_tile_plan, 0,
        sizeof(s->last_source_teleporter_tile_plan));
    s->blocked_material_draw_count = 0;
    s->blocked_material_mask = 0u;
    s->asset_outdoor_sky_drawn_count = 0;
    s->asset_outdoor_ground_drawn_count = 0;
    s->asset_wall_drawn_count = 0;
    s->fallback_wall_drawn_count = 0;
    s->asset_wall_ornament_drawn_count = 0;
    s->asset_wall_ornament_alcove_item_drawn_count = 0u;
    s->fallback_wall_ornament_drawn_count = 0;
    s->asset_door_panel_drawn_count = 0;
    s->asset_door_overlay_drawn_count = 0;
    s->asset_door_frame_drawn_count = 0;
    s->asset_door_button_drawn_count = 0;
    s->fallback_door_drawn_count = 0;
    memset(&s->last_original_door_presentation_command, 0,
           sizeof(s->last_original_door_presentation_command));
    memset(&s->last_dungeon_floor_presentation_command, 0,
           sizeof(s->last_dungeon_floor_presentation_command));
    memset(&s->last_dungeon_ceiling_presentation_command, 0,
           sizeof(s->last_dungeon_ceiling_presentation_command));
    memset(&s->last_dungeon_wall_presentation_command, 0,
           sizeof(s->last_dungeon_wall_presentation_command));
    memset(&s->last_wall_ornament_presentation_command, 0,
           sizeof(s->last_wall_ornament_presentation_command));
    s->last_dungeon_wall_material_required_mask = 0u;
    s->last_dungeon_wall_material_consumed_mask = 0u;
    s->last_wall_ornament_material_required_mask = 0u;
    s->last_wall_ornament_material_consumed_mask = 0u;
    memset(&s->last_scene_control_presentation_command, 0,
           sizeof(s->last_scene_control_presentation_command));
    memset(&s->last_creature_presentation_command, 0,
           sizeof(s->last_creature_presentation_command));
    memset(&s->last_item_presentation_command, 0,
           sizeof(s->last_item_presentation_command));
    memset(&s->last_frame_composition, 0, sizeof(s->last_frame_composition));
    memset(&s->last_indoor_draw_order_receipt, 0,
           sizeof(s->last_indoor_draw_order_receipt));
    memset(&s->last_m11_frame_receipt, 0, sizeof(s->last_m11_frame_receipt));
    s->asset_creature_drawn_count = 0;
    s->fallback_creature_drawn_count = 0;
    s->asset_item_drawn_count = 0;
    s->fallback_item_drawn_count = 0;
    s->asset_creature_possession_item_drawn_count = 0;
    s->fallback_creature_possession_item_drawn_count = 0;
    s->asset_carried_item_drawn_count = 0;
    s->fallback_carried_item_drawn_count = 0;
    s->item_material_drawn_count = 0;
    s->item_material_trace_count = 0;
    memset(s->item_material_gdat_indices, 0,
           sizeof(s->item_material_gdat_indices));
    memset(s->item_material_source_kinds, 0,
           sizeof(s->item_material_source_kinds));
    memset(s->item_material_traces, 0,
           sizeof(s->item_material_traces));
    s->last_item_render_valid = 0;
    s->last_item_asset_blit_valid = 0;
    s->last_item_source_kind = 0;
    s->last_item_draw_order = -1;
    s->last_item_asset_src_w = 0;
    s->last_item_asset_src_h = 0;
    s->last_item_asset_src_stride = 0;
    memset(&s->last_item_render, 0, sizeof(s->last_item_render));
    memset(&s->last_item_asset_blit, 0, sizeof(s->last_item_asset_blit));
    s->asset_projectile_drawn_count = 0;
    s->fallback_projectile_drawn_count = 0;
    s->projectile_material_drawn_count = 0;
    memset(s->projectile_material_gdat_indices, 0,
           sizeof(s->projectile_material_gdat_indices));
    s->last_projectile_render_valid = 0;
    s->last_projectile_asset_blit_valid = 0;
    s->last_projectile_draw_order = -1;
    s->last_projectile_asset_src_w = 0;
    s->last_projectile_asset_src_h = 0;
    s->last_projectile_asset_src_stride = 0;
    memset(&s->last_projectile_render, 0,
           sizeof(s->last_projectile_render));
    memset(&s->last_projectile_asset_blit, 0,
           sizeof(s->last_projectile_asset_blit));
    s->asset_hud_core_drawn_count = 0;
    s->fallback_hud_core_drawn_count = 0;
    s->gdat_interface_palette_consumed_count = 0;
    s->gdat_interface_action_palette_consumed_count = 0;
    s->gdat_interface_font_consumed_count = 0;
    s->gdat_material_palette_floor_ceiling_consumed_count = 0;
    s->gdat_material_palette_wall_consumed_count = 0;
    s->gdat_material_palette_door_frame_consumed_count = 0;
    s->gdat_scene_light_consumed_count = 0;
    s->gdat_c_light_consumed_count = 0;
    s->gdat_scene_material_consumed_count = 0;
    s->gdat_scene_weather_consumed_count = 0;
    s->gdat_sprite_palette_consumed_count = 0;
    s->gdat_local_palette_consumed_count = 0;
    s->last_outdoor_scene_material_required_mask = 0u;
    s->last_outdoor_scene_material_consumed_mask = 0u;
    s->last_hud_core_gdat_hash = 2166136261u;
    s->last_hud_core_pixel_count = 0u;
    s->asset_hud_portrait_drawn_count = 0;
    s->fallback_hud_portrait_drawn_count = 0;
    if (s->gdat_scene_control_ready) {
        dm2_v1_viewport_scene_light_control(
            s->gdat_highest_light_level,
            s->gdat_ambient_darkness,
            &s->gdat_scene_light_floor,
            &s->gdat_scene_light_search_depth,
            &s->gdat_scene_light_recompute_enabled);
        if (s->gdat_ambient_light != 0u ||
            s->gdat_scene_light_floor != 0u ||
            s->gdat_scene_light_search_depth != 0u) {
            ++s->gdat_scene_light_consumed_count;
        }
    }
    s->last_frame_composition.indoor_viewport = !s->is_outdoor;
    s->last_frame_composition.scene_record_owned =
        s->gdat_static_scene_record.valid &&
        s->gdat_static_scene_record.map_load_token ==
            s->gdat_scene_map_load_token &&
        s->gdat_static_scene_record.scene_control_hash ==
            s->gdat_scene_control_hash;
    s->last_frame_composition.scene_light_owned =
        dm2_v1_viewport_frame_light_palette_owned(s);
    s->last_frame_composition.palette_owned =
        s->gdat_interface_palette_ready &&
        s->gdat_interface_palette_hash != 0u;
    s->last_frame_composition.map_load_token = s->gdat_scene_map_load_token;
    s->last_frame_composition.scene_control_hash = s->gdat_scene_control_hash;
    s->last_frame_composition.palette_hash = s->gdat_interface_palette_hash;
    s->last_frame_composition.light_floor = s->gdat_scene_light_floor;
    s->last_frame_composition.light_search_depth =
        s->gdat_scene_light_search_depth;

    /* c_gui_vp consumes the already recomputed light state as part of the
     * dungeon frame setup. This is deliberately metadata-only until the
     * source palette branch is recovered; counting it must not imply a host
     * palette transform or a generated brightness pixel. */
    if (s->source_materials_required && s->gdat_c_light_receipt_ready &&
        s->gdat_c_light_receipt_hash != 0u &&
        s->gdat_c_light_scene_control_hash == s->gdat_scene_control_hash) {
        ++s->gdat_c_light_consumed_count;
    }

    /* When source materials are required and the action text palette is
     * source-bound, count it as consumed even if no HUD text path runs this
     * frame. The palette is already part of the frame's source contract; this
     * prevents M11 from rejecting no-party outdoor frames where no text is
     * drawn. */
    if (s->source_materials_required &&
        s->gdat_interface_text_palette_ready &&
        s->gdat_interface_text_palette_hash != 0u) {
        s->gdat_interface_action_palette_consumed_count = 1;
    }

    /* DM2 has two fundamentally different render paths:
     *   1. Indoor dungeon (is_outdoor=0): first-person 3D dungeon view
     *   2. Outdoor (is_outdoor=1): sky gradient + ground + buildings
     *
     * Source: SKULL.ASM T560 (dungeon), SKULL.ASM T600 (outdoor) */

    dm2_modern_tap_begin(s);
    if (s->is_outdoor) {
        typedef struct {
            const uint8_t *pixels;
            int width;
            int height;
            int stride;
            uint8_t palette16[16];
            uint32_t palette_hash;
            int ready;
        } DM2_V1_OutdoorSceneMaterial;
        enum {
            DM2_OUTDOOR_SCENE_SKY = 1u << 0,
            DM2_OUTDOOR_SCENE_GROUND = 1u << 1
        };
        /* T600's source path is an UPDATE_GFXSET-owned pair of one-shot
         * scene planes. Repeating a generic fetched texture is not an
         * equivalent fallback: it produces striped outdoor frames. */
        if (s->source_materials_required && !s->gdat_scene_material_plan) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
            return;
        }
        /* DM2 outdoor rendering:
         * Source: SKULL.ASM T600 (outdoor tick, sky and ground draw)
         *         skproject/SKWIN/SkWinCore.cpp GRAPHICSSET material route
         *
         * Do not substitute a generated gradient for source material.  The
         * active map GRAPHICSSET already supplies the ceiling/floor GDAT
         * records used by the scene; route them through the same palette
         * binding as the indoor viewport before weather and HUD are layered. */
        uint8_t *vp = s->framebuffer;
        int stride = s->fb_stride;
        const uint8_t *sky_pixels = NULL;
        int sky_w = 0;
        int sky_h_src = 0;
        int sky_stride = 0;
        int sky_x = 0;
        int sky_y = 0;
        int sky_w_dst = dm2_v1_viewport_draw_width(s);
        int sky_h_dst = dm2_v1_viewport_draw_height(s) / 2;
        int ground_x = 0;
        int ground_y = sky_h_dst;
        int ground_w_dst = dm2_v1_viewport_draw_width(s);
        int ground_h_dst = dm2_v1_viewport_draw_height(s) - sky_h_dst;
        int sky_gdat_index = dm2_v1_viewport_scene_material_graphic_index(
            s->gdat_scene_material_index,
            DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_CEILING);
        int ground_gdat_index = dm2_v1_viewport_scene_material_graphic_index(
            s->gdat_scene_material_index,
            DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_FLOOR);
        DM2_V1_OutdoorSceneMaterial sky_material = { 0 };
        DM2_V1_OutdoorSceneMaterial ground_material = { 0 };
        int sky_asset;
        int ground_asset;
        dm2_modern_tap_at(DM2_MODERN_PLANE, 0, 0);
        /* T600 resolves each GRAPHICSSET IMG3 with its own local palette;
         * source-required outdoor frames must not borrow an interface palette. */
        if (s->source_materials_required) {
            const DM2_V1_GdatSceneM11CommandPlan *plan =
                s->gdat_scene_material_plan;
            int graphicsset_index = 0;
            int material_field = 0;

            s->last_outdoor_scene_material_required_mask =
                DM2_OUTDOOR_SCENE_SKY | DM2_OUTDOOR_SCENE_GROUND;
            if (!s->gdat_scene_control_ready ||
                (!plan && (!s->asset_fetch || !s->asset_palette_fetch))) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            if (plan) {
                const DM2_V1_GdatSceneM11Command *ground =
                    &plan->commands[0];
                const DM2_V1_GdatSceneM11Command *sky = &plan->commands[1];
                const DM2_V1_GdatSceneBlitRect *ground_rect = &plan->rects[0];
                const DM2_V1_GdatSceneBlitRect *sky_rect = &plan->rects[1];

                if (plan->graphicsset != (uint8_t)s->gdat_scene_material_index ||
                    plan->command_hash != s->gdat_scene_control_hash ||
                    plan->highest_light_level != s->gdat_highest_light_level ||
                    plan->ambient_darkness != s->gdat_ambient_darkness ||
                    ground->field != DM2_GDAT_GFXSET_FLOOR ||
                    sky->field != DM2_GDAT_GFXSET_CEIL ||
                    !ground->pixels || !sky->pixels ||
                    ground->width == 0u || ground->height == 0u ||
                    sky->width == 0u || sky->height == 0u ||
                    ground->decoded_hash == 0u || sky->decoded_hash == 0u ||
                    ground->palette_hash == 0u || sky->palette_hash == 0u ||
                    ground->decoded_hash !=
                        dm2_v1_gdat_scene_m11_command_pixel_hash(ground) ||
                    sky->decoded_hash !=
                        dm2_v1_gdat_scene_m11_command_pixel_hash(sky) ||
                    (ground->lit_palette256_hash &&
                     ground->lit_palette256_hash != dm2_v1_weather_pixels_hash(
                         ground->lit_palette256, 256, 1, 256)) ||
                    (sky->lit_palette256_hash &&
                     sky->lit_palette256_hash != dm2_v1_weather_pixels_hash(
                         sky->lit_palette256, 256, 1, 256)) ||
                    ground->palette_hash !=
                        dm2_v1_weather_pixels_hash(ground->palette16, 16, 1,
                                                   16) ||
                    sky->palette_hash !=
                        dm2_v1_weather_pixels_hash(sky->palette16, 16, 1,
                                                   16) ||
                    ground->geometry_hash == 0u || sky->geometry_hash == 0u ||
                    ground->geometry_hash !=
                        dm2_v1_gdat_scene_m11_command_geometry_hash(
                            ground, ground_rect) ||
                    sky->geometry_hash !=
                        dm2_v1_gdat_scene_m11_command_geometry_hash(
                            sky, sky_rect) ||
                    !plan->query_blit_rect.valid ||
                    plan->query_blit_rect.floor_rect_number !=
                        DM2_V1_GDAT_SCENE_FLOOR_RECT_NUMBER ||
                    plan->query_blit_rect.ceiling_rect_number !=
                        DM2_V1_GDAT_SCENE_CEILING_RECT_NUMBER ||
                    plan->query_blit_rect_hash == 0u ||
                    plan->query_blit_rect_hash !=
                        dm2_v1_gdat_scene_query_blit_rect_hash(
                            &plan->query_blit_rect) ||
                    !dm2_v1_gdat_scene_m11_command_plan_draw_order_valid(plan) ||
                    ground_rect->rect_number !=
                        DM2_V1_GDAT_SCENE_FLOOR_RECT_NUMBER ||
                    sky_rect->rect_number !=
                        DM2_V1_GDAT_SCENE_CEILING_RECT_NUMBER ||
                    ground_rect->width != ground->width ||
                    ground_rect->height != ground->height ||
                    sky_rect->width != sky->width ||
                    sky_rect->height != sky->height ||
                    ground_rect->x < 0 || ground_rect->y < 0 ||
                    sky_rect->x < 0 || sky_rect->y < 0 ||
                    (unsigned)ground_rect->x + ground_rect->width >
                        (unsigned)dm2_v1_viewport_draw_width(s) ||
                    (unsigned)ground_rect->y + ground_rect->height >
                        (unsigned)dm2_v1_viewport_draw_height(s) ||
                    (unsigned)sky_rect->x + sky_rect->width >
                        (unsigned)dm2_v1_viewport_draw_width(s) ||
                    (unsigned)sky_rect->y + sky_rect->height >
                        (unsigned)dm2_v1_viewport_draw_height(s)) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                    return;
                }
                if ((ground->palette_light_receipt_hash != 0u ||
                     sky->palette_light_receipt_hash != 0u) &&
                    (!s->gdat_c_light_receipt_ready ||
                     ground->palette_light_receipt_hash == 0u ||
                     sky->palette_light_receipt_hash == 0u ||
                     ground->palette_light_receipt_hash !=
                         s->gdat_c_light_receipt_hash ||
                     sky->palette_light_receipt_hash !=
                         s->gdat_c_light_receipt_hash ||
                     ground->palette_transform_hash == 0u ||
                     sky->palette_transform_hash == 0u)) {
                    dm2_v1_block_source_material(
                        s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                    return;
                }

                sky_material.pixels = sky->pixels;
                sky_material.width = sky->width;
                sky_material.height = sky->height;
                sky_material.stride = sky->width;
                memcpy(sky_material.palette16, sky->palette16,
                       sizeof(sky_material.palette16));
                sky_material.palette_hash = sky->palette_hash;
                sky_material.ready = 1;
                ground_material.pixels = ground->pixels;
                ground_material.width = ground->width;
                ground_material.height = ground->height;
                ground_material.stride = ground->width;
                memcpy(ground_material.palette16, ground->palette16,
                       sizeof(ground_material.palette16));
                ground_material.palette_hash = ground->palette_hash;
                ground_material.ready = 1;
                sky_x = sky_rect->x;
                sky_y = sky_rect->y;
                sky_w_dst = sky_rect->width;
                sky_h_dst = sky_rect->height;
                ground_x = ground_rect->x;
                ground_y = ground_rect->y;
                ground_w_dst = ground_rect->width;
                ground_h_dst = ground_rect->height;
            } else {
            /* skproject T600 resolves both active GRAPHICSSET materials
             * before it presents the outdoor scene. Cache the real IMG3 plus
             * local-palette pairs, so a rejected ground cannot leave a sky
             * rendered through an invented or stale palette. */
            if (!dm2_v1_viewport_scene_material_graphic_address(
                    sky_gdat_index, &graphicsset_index, &material_field) ||
                graphicsset_index != s->gdat_scene_material_index ||
                material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_CEILING ||
                dm2_v1_fetch_viewport_local_material(
                    s, sky_gdat_index, &sky_material.pixels,
                    &sky_material.width, &sky_material.height,
                    &sky_material.stride) != 0 ||
                !sky_material.pixels || sky_material.width <= 0 ||
                sky_material.height <= 0 || !s->active_asset_palette_ready ||
                s->active_asset_palette_hash == 0u) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            memcpy(sky_material.palette16, s->active_asset_palette16,
                   sizeof(sky_material.palette16));
            sky_material.palette_hash = s->active_asset_palette_hash;
            sky_material.ready = 1;

            if (!dm2_v1_viewport_scene_material_graphic_address(
                    ground_gdat_index, &graphicsset_index, &material_field) ||
                graphicsset_index != s->gdat_scene_material_index ||
                material_field != DM2_V1_VIEWPORT_GFX_SCENE_MATERIAL_FLOOR ||
                dm2_v1_fetch_viewport_local_material(
                    s, ground_gdat_index, &ground_material.pixels,
                    &ground_material.width, &ground_material.height,
                    &ground_material.stride) != 0 ||
                !ground_material.pixels || ground_material.width <= 0 ||
                ground_material.height <= 0 || !s->active_asset_palette_ready ||
                s->active_asset_palette_hash == 0u) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            memcpy(ground_material.palette16, s->active_asset_palette16,
                   sizeof(ground_material.palette16));
            ground_material.palette_hash = s->active_asset_palette_hash;
            ground_material.ready = 1;
            }
            /* T600 binds each GRAPHICSSET IMG3 to its own local palette
             * before either scene plane is presented. The palette receipt hash
             * is owned by the source decoder/provider, so the viewport only
             * requires that each plane carries a nonzero local-palette
             * receipt; it must not reinterpret that receipt as an FNV of the
             * already-decoded bytes. */
            if (sky_material.palette_hash == 0u ||
                ground_material.palette_hash == 0u) {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
                return;
            }
            sky_pixels = sky_material.pixels;
            sky_w = sky_material.width;
            sky_h_src = sky_material.height;
            sky_stride = sky_material.stride;
            memcpy(s->active_asset_palette16, sky_material.palette16,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = sky_material.palette_hash;
            s->active_asset_palette_ready = sky_material.ready;
            sky_asset = 1;
        } else {
            sky_asset = dm2_v1_fetch_viewport_local_material(
                            s, sky_gdat_index, &sky_pixels, &sky_w,
                            &sky_h_src, &sky_stride) == 0 &&
                sky_pixels && sky_w > 0 && sky_h_src > 0;
        }
        if (sky_asset) {
            /* Outdoor GRAPHICSSET planes use the same DRAW_PICST primitive;
             * they are complete source images, not repeating textures. */
            if (s->source_materials_required && s->gdat_scene_material_plan) {
                dm2_v1_blit_scaled_material_bitmap_region_mapped(
                    s, vp, stride, sky_x, sky_y, sky_w_dst, sky_h_dst, sky_pixels,
                    0, 0, sky_w, sky_h_src,
                    sky_stride > 0 ? sky_stride : sky_w, -1, 0,
                    &s->gdat_material_palette_floor_ceiling_consumed_count,
                    s->gdat_scene_material_plan->commands[1].lit_palette256_hash
                        ? s->gdat_scene_material_plan->commands[1].lit_palette256 : NULL);
            } else {
                dm2_v1_blit_tiled_material_bitmap(
                    s, vp, stride, sky_x, sky_y, sky_w_dst, sky_h_dst, sky_pixels,
                    sky_w, sky_h_src, sky_stride > 0 ? sky_stride : sky_w,
                    -1, 0, &s->gdat_material_palette_floor_ceiling_consumed_count);
            }
            ++s->asset_floor_ceiling_drawn_count;
            ++s->asset_outdoor_sky_drawn_count;
            ++s->gdat_scene_material_consumed_count;
            if (s->gdat_scene_control_ready) {
                ++s->gdat_scene_control_consumed_count;
            }
            if (s->source_materials_required) {
                s->last_outdoor_scene_material_consumed_mask |=
                    DM2_OUTDOOR_SCENE_SKY;
            }
        } else if (s->source_materials_required) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
        }
        /* Keep the ground query after the sky draw for the same reason as
         * indoor ceiling/floor: its local IMG3 palette must not replace the
         * palette paired with already-decoded sky pixels. */
        const uint8_t *ground_pixels = NULL;
        int ground_w = 0;
        int ground_h_src = 0;
        int ground_stride = 0;
        if (s->source_materials_required) {
            ground_pixels = ground_material.pixels;
            ground_w = ground_material.width;
            ground_h_src = ground_material.height;
            ground_stride = ground_material.stride;
            memcpy(s->active_asset_palette16, ground_material.palette16,
                   sizeof(s->active_asset_palette16));
            s->active_asset_palette_hash = ground_material.palette_hash;
            s->active_asset_palette_ready = ground_material.ready;
            ground_asset = 1;
        } else {
            ground_asset = dm2_v1_fetch_viewport_local_material(
                               s, ground_gdat_index, &ground_pixels,
                               &ground_w, &ground_h_src, &ground_stride) == 0 &&
                ground_pixels && ground_w > 0 && ground_h_src > 0;
        }
        if (ground_asset) {
            if (s->source_materials_required && s->gdat_scene_material_plan) {
                dm2_v1_blit_scaled_material_bitmap_region_mapped(
                    s, vp, stride, ground_x, ground_y, ground_w_dst,
                    ground_h_dst, ground_pixels, 0, 0,
                    ground_w, ground_h_src,
                    ground_stride > 0 ? ground_stride : ground_w, -1, 0,
                    &s->gdat_material_palette_floor_ceiling_consumed_count,
                    s->gdat_scene_material_plan->commands[0].lit_palette256_hash
                        ? s->gdat_scene_material_plan->commands[0].lit_palette256 : NULL);
            } else {
                dm2_v1_blit_tiled_material_bitmap(
                    s, vp, stride, ground_x, ground_y, ground_w_dst,
                    ground_h_dst, ground_pixels, ground_w,
                    ground_h_src, ground_stride > 0 ? ground_stride : ground_w,
                    -1, 0, &s->gdat_material_palette_floor_ceiling_consumed_count);
            }
            ++s->asset_floor_ceiling_drawn_count;
            ++s->asset_outdoor_ground_drawn_count;
            ++s->gdat_scene_material_consumed_count;
            if (s->gdat_scene_control_ready) {
                ++s->gdat_scene_control_consumed_count;
            }
            if (s->source_materials_required) {
                s->last_outdoor_scene_material_consumed_mask |=
                    DM2_OUTDOOR_SCENE_GROUND;
            }
        } else if (s->source_materials_required) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
        }
        if (s->source_materials_required &&
            s->last_outdoor_scene_material_required_mask !=
                s->last_outdoor_scene_material_consumed_mask) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_FLOOR_CEILING);
            return;
        }
        /* SKProject skguivwp.cpp DRAW_DUNGEON_TILES calls
         * DRAW_STATIC_OBJECT after DRAW_EXTERNAL_TILE on outdoor cells.
         * The DB10 objects use their DRAW_ITEM F0 receipt and placement. */
        dm2_v1_render_items(s);
        if (s->source_materials_required &&
            s->last_item_presentation_command.valid) {
            s->last_frame_composition.item_presentation_stage = 7;
            s->last_frame_composition.item_command_consumed = 1;
            s->last_frame_composition.item_command =
                s->last_item_presentation_command;
        }
    } else {
        DM2_V1_WallReplayPlan wall_replay;
        DM2_V1_StairDoorReplay stair_doors = {0};
        uint8_t *stair_door_storage = NULL;
        uint8_t *pre_layers = NULL;
        size_t frame_bytes = 0u;
        /* DM2 indoor dungeon rendering:
         * Draw order (same as DM1): D3→D2→D1→D0 per depth.
         * Source: DUNGEON.C:1371-1421; DUNVIEW.C:8466-8542 */

        /* 1. Background (black) */
        dm2_v1_render_background(s);

        /* 2. Floor and ceiling, then ENVIRONMENT_DISPLAY_ELEMENTS
         * (skguidrw.cpp:6446): everything outside that is behind the walls. */
        dm2_v1_render_floor_ceiling(s);
        s->environment_picture_draw_count = 0;
        dm2_modern_tap_at(DM2_MODERN_ENVIRONMENT, 0, 0);
        for (int i = 0; i < s->environment_picture_count; ++i)
            s->environment_picture_draw_count += dm2_v1_draw_source_image(
                s, &s->environment_pictures[i], -1);
        if (s->source_materials_required &&
            s->last_dungeon_ceiling_presentation_command.valid) {
            s->last_frame_composition.dungeon_ceiling_presentation_stage = 1;
            s->last_frame_composition.dungeon_ceiling_command_consumed = 1;
            s->last_frame_composition.dungeon_ceiling_command =
                s->last_dungeon_ceiling_presentation_command;
        }
        if (s->source_materials_required &&
            s->last_dungeon_floor_presentation_command.valid) {
            s->last_frame_composition.dungeon_floor_presentation_stage = 2;
            s->last_frame_composition.dungeon_floor_command_consumed = 1;
            s->last_frame_composition.dungeon_floor_command =
                s->last_dungeon_floor_presentation_command;
        }

        /* 2b. Source-owned TELEPORTERS/0/F9 map-chip fields. */
        if (!s->source_materials_required || !s->gdat_scene_control_ready)
            dm2_v1_render_teleporter_fields(s);

        /* 3. Walls — source GRAPHICS.DAT material pass. */
        dm2_v1_render_walls_with_replay(s, &wall_replay);
        if (s->source_materials_required &&
            s->last_dungeon_wall_presentation_command.valid) {
            s->last_frame_composition.dungeon_wall_presentation_stage = 3;
            s->last_frame_composition.dungeon_wall_command_consumed = 1;
            s->last_frame_composition.dungeon_wall_command =
                s->last_dungeon_wall_presentation_command;
            s->last_frame_composition.dungeon_wall_material_required_mask =
                s->last_dungeon_wall_material_required_mask;
            s->last_frame_composition.dungeon_wall_material_consumed_mask =
                s->last_dungeon_wall_material_consumed_mask;
        }

        int draw_height = dm2_v1_viewport_draw_height(s);
        if (s->source_materials_required && wall_replay.plan.panel_count > 0 &&
            s->fb_stride > 0 && draw_height > 0 &&
            (size_t)s->fb_stride <= SIZE_MAX / (size_t)draw_height) {
            frame_bytes = (size_t)s->fb_stride * (size_t)draw_height;
            pre_layers = malloc(frame_bytes);
            if (pre_layers) memcpy(pre_layers, s->framebuffer, frame_bytes);
        }
        if (s->source_materials_required && wall_replay.plan.panel_count > 0 &&
            !pre_layers)
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WALL);

        if (pre_layers) wall_replay.ornament_passes = calloc(frame_bytes, 1u);

        /* 3b. Wall ornaments (alcoves, wall features). */
        dm2_v1_render_wall_ornaments_with_replay(
            s, &wall_replay, pre_layers);
        if (s->source_materials_required &&
            s->last_wall_ornament_presentation_command.valid) {
            s->last_frame_composition.wall_ornament_presentation_stage = 4;
            s->last_frame_composition.wall_ornament_command_consumed = 1;
            s->last_frame_composition.wall_ornament_command =
                s->last_wall_ornament_presentation_command;
            s->last_frame_composition.wall_ornament_material_required_mask =
                s->last_wall_ornament_material_required_mask;
            s->last_frame_composition.wall_ornament_material_consumed_mask =
                s->last_wall_ornament_material_consumed_mask;
        }

        /* Wall replay needs the wall/ornament surface before doors are
         * painted. Door pixels have their own source-pass capture below. */
        if (pre_layers) memcpy(pre_layers, s->framebuffer, frame_bytes);

        /* 4. Doors */
        if (s->source_materials_required && s->fb_stride > 0) {
            int has_door = 0;
            int height = dm2_v1_viewport_draw_height(s);
            for (int i = 0; i < DM2_SQ_COUNT; ++i)
                has_door |= (s->squares[i].flags & DM2_SQF_HAS_DOOR) != 0;
            has_door |= ((s->outer_wall_ornament_squares[DM2_SQ_D3L2 - DM2_SQ_COUNT].flags |
                          s->outer_wall_ornament_squares[DM2_SQ_D3R2 - DM2_SQ_COUNT].flags) &
                         DM2_SQF_HAS_DOOR) != 0;
            if (has_door && height > 0 &&
                (size_t)s->fb_stride <= SIZE_MAX / (size_t)height / 2u) {
                size_t bytes = (size_t)s->fb_stride * (size_t)height;
                stair_door_storage = calloc(bytes, 2u);
                if (stair_door_storage) {
                    stair_doors.passes = stair_door_storage;
                    stair_doors.pixels = stair_door_storage + bytes;
                    stair_doors.stride = s->fb_stride;
                    stair_doors.height = height;
                }
            }
        }
        if (s->source_materials_required &&
            !s->last_frame_composition.scene_light_owned) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR);
        } else {
            dm2_v1_render_doors_with_stair_capture(s, &stair_doors);
            dm2_v1_hide_doors_behind_walls(s, &wall_replay, pre_layers,
                                           &stair_doors);
            if (s->source_materials_required &&
                s->last_original_door_presentation_command.valid) {
                s->last_frame_composition.door_presentation_stage = 4;
                s->last_frame_composition.door_command_consumed = 1;
                s->last_frame_composition.door_command =
                    s->last_original_door_presentation_command;
            }
        }

        if (s->source_materials_required) {
            DM2_V1_ViewportSceneControlCommand command;
            if (dm2_v1_viewport_scene_control_command(s, &command)) {
                s->last_scene_control_presentation_command = command;
                s->last_frame_composition.scene_control_presentation_stage = 5;
                s->last_frame_composition.scene_control_command_consumed = 1;
                s->last_frame_composition.scene_control_command = command;
            } else {
                dm2_v1_block_source_material(
                    s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_SCENE_CONTROL);
            }
        }

        /* 5–6. Floor items and creatures share the source-owned indoor
         * table1d7029 painter walk. */
        dm2_v1_render_indoor_items_and_creatures_with_replay(
            s, &wall_replay, pre_layers, &stair_doors);
        free(stair_door_storage);
        free(pre_layers);
        free(wall_replay.ornament_passes);
        if (s->source_materials_required &&
            s->last_item_presentation_command.valid) {
            s->last_frame_composition.item_presentation_stage = 7;
            s->last_frame_composition.item_command_consumed = 1;
            s->last_frame_composition.item_command =
                s->last_item_presentation_command;
        }

        if (s->source_materials_required &&
            s->last_creature_presentation_command.valid) {
            s->last_frame_composition.creature_presentation_stage = 6;
            s->last_frame_composition.creature_command_consumed = 1;
            s->last_frame_composition.creature_command =
                s->last_creature_presentation_command;
        }

        /* 7. Creature possession/item overlays */
        dm2_v1_render_creature_possession_items(s);

        /* 8. Projectiles */
        dm2_v1_render_projectiles(s);
    }

    /* The leader-hand item and all interface material are screen-owned.
     * They must not be written into gfxsys.bitmapptr before RECT_7 presents
     * the separate dungeon surface. */
    dm2_modern_tap_at(DM2_MODERN_OTHER, 0, 0);
    if (s->render_dungeon_backbuffer_only) {
        /* Weather is a dungeon pass on both indoor and outdoor maps. */
        dm2_v1_render_weather_overlay(s);
        dm2_v1_render_source_rain(s);
        dm2_v1_render_own_gate(s);
        dm2_modern_tap_end(s);
        s->dirty = 0;
        return;
    }

    /* 9. Carried leader-hand item overlay */
    dm2_v1_render_carried_item(s);

    /* 10. Weather overlay (applies to both indoor and outdoor) */
    dm2_v1_render_weather_overlay(s);
    dm2_v1_render_source_rain(s);
    dm2_v1_render_own_gate(s);

    /* 11. UI chrome (always on top) */
    dm2_v1_render_ui_chrome(s);
    if (!s->is_outdoor) {
        s->last_frame_composition.hud_presentation_stage = 11;
        if (s->source_materials_required &&
            s->last_hud_top_bar_material_request.valid) {
            s->last_frame_composition.hud_top_bar_material_consumed = 1;
            s->last_frame_composition.hud_top_bar_request =
                s->last_hud_top_bar_material_request;
        }
        if (s->source_materials_required &&
            s->last_hud_top_bar_presentation_command.valid) {
            s->last_frame_composition.hud_top_bar_command_consumed = 1;
            s->last_frame_composition.hud_top_bar_command =
                s->last_hud_top_bar_presentation_command;
            s->last_frame_composition.hud_top_bar_order = 1;
        }
        if (s->source_materials_required &&
            s->last_hud_status_panel_material_request.valid) {
            s->last_frame_composition.hud_status_panel_material_consumed = 1;
            s->last_frame_composition.hud_status_panel_request =
                s->last_hud_status_panel_material_request;
        }
        if (s->source_materials_required &&
            s->last_hud_status_panel_presentation_command.valid) {
            s->last_frame_composition.hud_status_panel_command_consumed = 1;
            s->last_frame_composition.hud_status_panel_command =
                s->last_hud_status_panel_presentation_command;
            s->last_frame_composition.hud_status_panel_order = 2;
        }
        if (s->source_materials_required &&
            s->hud_hand_action_source.valid &&
            (s->last_hud_hand_action_material_request.valid ||
             s->last_hud_hand_action_presentation_command.black_fill_required)) {
            s->last_frame_composition.hud_hand_action_command_consumed = 1;
            s->last_frame_composition.hud_hand_action_request =
                s->last_hud_hand_action_material_request;
            s->last_frame_composition.hud_hand_action_order = 3;
        }
        if (s->source_materials_required &&
            s->hud_hand_action_source.valid &&
            s->last_hud_hand_action_presentation_command.valid) {
            s->last_frame_composition.hud_hand_action_command =
                s->last_hud_hand_action_presentation_command;
        }
        s->last_frame_composition.moneybox_panel_required =
            s->moneybox_panel_active;
        s->last_frame_composition.moneybox_panel_consumed =
            !s->moneybox_panel_active ||
            (s->moneybox_panel_draw_hash != 0u &&
             s->moneybox_panel_draw_count > 0);
        s->last_frame_composition.moneybox_object_id =
            s->moneybox_panel_active ? s->moneybox_object_id : 0xffffu;
        s->last_frame_composition.moneybox_container_cls2 =
            s->moneybox_panel_active ? s->moneybox_container_cls2 : 0xffu;
        s->last_frame_composition.moneybox_panel_hash =
            s->moneybox_panel_draw_hash;
        s->last_frame_composition.moneybox_panel_draw_count =
            s->moneybox_panel_draw_count;
        s->last_frame_composition.chest_panel_required = s->chest_panel_active;
        s->last_frame_composition.chest_panel_consumed =
            !s->chest_panel_active ||
            (s->chest_panel_draw_hash != 0u &&
             s->chest_panel_draw_count > 0);
        s->last_frame_composition.chest_panel_owner =
            s->chest_panel_active ? s->chest_panel_object_id : 0xffffu;
        s->last_frame_composition.chest_panel_hash =
            s->chest_panel_draw_hash;
        s->last_frame_composition.chest_panel_draw_count =
            s->chest_panel_draw_count;
        s->last_frame_composition.valid =
            !s->source_materials_required ||
            (s->last_frame_composition.scene_light_owned &&
             s->last_frame_composition.dungeon_ceiling_command_consumed &&
             s->last_frame_composition.dungeon_floor_command_consumed &&
             s->last_frame_composition.dungeon_wall_command_consumed &&
             s->last_frame_composition.scene_control_command_consumed &&
             s->last_frame_composition.hud_top_bar_material_consumed &&
             s->last_frame_composition.hud_top_bar_command_consumed &&
             s->last_frame_composition.hud_status_panel_material_consumed &&
             s->last_frame_composition.hud_status_panel_command_consumed &&
             s->last_frame_composition.moneybox_panel_consumed &&
             s->last_frame_composition.chest_panel_consumed &&
             (!s->hud_hand_action_source.valid ||
              (s->last_frame_composition.hud_hand_action_command_consumed &&
               s->last_frame_composition.hud_hand_action_command.valid)));
        if (!s->last_frame_composition.chest_panel_consumed)
            s->last_frame_composition.valid = 0;
    }
    (void)dm2_v1_viewport_build_m11_frame_receipt(
        s, &s->last_m11_frame_receipt);

    /* 12. Original M11-owned dialogue surfaces, when source state is active. */
    dm2_v1_render_dialogue_open_panel(s);
    dm2_v1_render_dialogue_box(s);

    s->dirty = 0;
}

/* SKProject c_gui_draw.cpp::table1d275a. Keep the active M11 renderer's
 * source scatter data in its production translation unit; the legacy
 * callback transcription carrying the original public symbol is test-only. */
static const int8_t dm2_v1_moneybox_scatter_offsets[32][2] = {
    {-2,10}, {-8,3}, {7,-3}, {-6,10}, {8,-7}, {-8,11}, {2,-2},
    {8,-11}, {0,0}, {4,8}, {-8,-10}, {6,7}, {2,2}, {-6,9}, {-3,-11},
    {2,11}, {0,-11}, {-5,-7}, {-3,3}, {8,11}, {0,-5}, {6,-9},
    {-7,3}, {5,1}, {4,-7}, {-8,-3}, {8,3}, {-3,-2}, {0,7}, {-3,-4},
    {-4,0}, {2,-11}
};

static uint32_t dm2_v1_moneybox_hash_step(uint32_t hash, uint32_t value)
{
    for (int byte = 0; byte < 4; ++byte) {
        hash ^= (uint8_t)(value >> (byte * 8));
        hash *= 16777619u;
    }
    return hash;
}

static int dm2_v1_render_moneybox_image(
    DM2_V1_ViewportState *s, int category, int index, int field,
    uint16_t rect_id, const DM2_V1_InterfaceRect *panel_clip,
    int transparent_key, const int8_t offsets[32][2], int scatter_count,
    uint32_t *draw_hash)
{
    const DM2_V1_BootProfile *profile;
    const uint8_t *pixels;
    DM2_V1_InterfaceRect placement;
    uint32_t palette_hash = 0u;
    int16_t source_x = 0, source_y = 0;
    int width = 0, height = 0;
    DM2_ImageFormat format;
    if (!s || !panel_clip || !draw_hash || !s->asset_loader ||
        !(profile = (const DM2_V1_BootProfile *)s->asset_profile) ||
        !(pixels = dm2_v1_asset_load_image_field(
            s->asset_loader, category, index, field,
            &width, &height, &format)) || width <= 0 || height <= 0)
        return 0;
    if (!dm2_v1_asset_load_image_local_palette(
            s->asset_loader, category, index, field,
            s->active_asset_palette16, &palette_hash) || !palette_hash) {
        if (format != DM2_IMG_FMT_IMG9) {
            dm2_v1_asset_free_pixels((uint8_t *)pixels);
            return 0;
        }
        for (int i = 0; i < 16; ++i)
            s->active_asset_palette16[i] = (uint8_t)i;
        palette_hash = 1u;
    }
    if (scatter_count <= 0 || scatter_count > 32 ||
        !dm2_v1_boot_query_blit_rect_details(
            profile, rect_id, width, height, &placement,
            &source_x, &source_y)) {
        dm2_v1_asset_free_pixels((uint8_t *)pixels);
        return 0;
    }
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    for (int scatter = 0; scatter < scatter_count; ++scatter) {
        DM2_V1_InterfaceRect draw = placement;
        int offset_x = offsets ? offsets[scatter][0] : 0;
        int offset_y = offsets ? offsets[scatter][1] : 0;
        int left, top, right, bottom;
        draw.x += offset_x;
        draw.y += offset_y;
        left = draw.x > panel_clip->x ? draw.x : panel_clip->x;
        top = draw.y > panel_clip->y ? draw.y : panel_clip->y;
        right = draw.x + draw.w < panel_clip->x + panel_clip->w
            ? draw.x + draw.w : panel_clip->x + panel_clip->w;
        bottom = draw.y + draw.h < panel_clip->y + panel_clip->h
            ? draw.y + draw.h : panel_clip->y + panel_clip->h;
        if (left >= right || top >= bottom) continue;
        for (int y = top; y < bottom; ++y) {
            for (int x = left; x < right; ++x) {
                int sx = source_x + x - draw.x;
                int sy = source_y + y - draw.y;
                uint8_t pixel;
                if (sx < 0 || sy < 0 || sx >= width || sy >= height ||
                    x < 0 || y < 0 || x >= s->surface_snapshot.width ||
                    y >= s->surface_snapshot.height) continue;
                pixel = pixels[sy * width + sx];
                if (transparent_key >= 0 && pixel == (uint8_t)transparent_key)
                    continue;
                s->framebuffer[y * s->fb_stride + x] =
                    dm2_v1_material_palette_color(
                        s, pixel, &s->gdat_interface_palette_consumed_count);
                *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash, pixel);
            }
        }
        *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash,
                                               (uint32_t)offset_x);
        *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash,
                                               (uint32_t)offset_y);
    }
    *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash, (uint32_t)category);
    *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash, (uint32_t)index);
    *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash, (uint32_t)field);
    *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash, rect_id);
    *draw_hash = dm2_v1_moneybox_hash_step(*draw_hash, palette_hash);
    s->moneybox_panel_draw_count += scatter_count;
    dm2_v1_asset_free_pixels((uint8_t *)pixels);
    (void)format;
    return 1;
}

static void dm2_v1_render_moneybox_panel(DM2_V1_ViewportState *s)
{
    const DM2_V1_BootProfile *profile;
    DM2_V1_InterfaceRect clip;
    uint8_t saved_palette[16];
    uint32_t saved_palette_hash;
    int saved_palette_ready;
    uint32_t hash = 2166136261u;
    if (!s || !s->moneybox_panel_active ||
        s->render_dungeon_backbuffer_only) return;
    profile = (const DM2_V1_BootProfile *)s->asset_profile;
    memset(&clip, 0, sizeof(clip));
    /* glbScreenBufferRightPanel covers rectangle 11 of the screen. */
    if (!profile || !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 11u, DM2_VP_WIDTH, DM2_VP_HEIGHT, &clip) ||
        clip.w <= 0 || clip.h <= 0) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        return;
    }
    memcpy(saved_palette, s->active_asset_palette16, sizeof(saved_palette));
    saved_palette_hash = s->active_asset_palette_hash;
    saved_palette_ready = s->active_asset_palette_ready;
    hash = dm2_v1_moneybox_hash_step(hash, s->moneybox_object_id);
    hash = dm2_v1_moneybox_hash_step(hash, s->moneybox_container_cls2);
    for (int denomination = 0; denomination < 10; ++denomination) {
        hash = dm2_v1_moneybox_hash_step(
            hash, s->moneybox_coin_values[denomination]);
    }
    if (!dm2_v1_render_moneybox_image(
            s, DM2_GDAT_CATEGORY_CONTAINERS,
            s->moneybox_container_cls2, 0x10, 0x5c,
            &clip, -1, NULL, 1, &hash)) {
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
        goto done;
    }
    for (int slot = 0; slot < 10; ++slot) {
        int order = s->moneybox_coin_order[slot];
        int count;
        uint16_t item;
        int position;
        int8_t offsets[32][2];
        if (order < 0 || order >= 10) continue;
        count = s->moneybox_coin_counts[order];
        if (count <= 0) continue;
        item = s->moneybox_item_ids[order];
        if (item < 0x100u) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            goto done;
        }
        position = (slot << 3) + (count > 32 ? count - 32 : 0);
        if (count > 32) count = 32;
        for (int coin = 0; coin < count; ++coin) {
            position = (position + 1) & 31;
            offsets[coin][0] = dm2_v1_moneybox_scatter_offsets[position][0];
            offsets[coin][1] = dm2_v1_moneybox_scatter_offsets[position][1];
        }
        if (!dm2_v1_render_moneybox_image(
                s, DM2_GDAT_CATEGORY_MISCELLANEOUS, item & 0xffu,
                0x18, (uint16_t)(slot + 0xddu), &clip,
                12, offsets, count, &hash)) {
            dm2_v1_block_source_material(
                s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
            goto done;
        }
    }
    s->moneybox_panel_draw_hash = hash ? hash : 1u;
done:
    memcpy(s->active_asset_palette16, saved_palette, sizeof(saved_palette));
    s->active_asset_palette_hash = saved_palette_hash;
    s->active_asset_palette_ready = saved_palette_ready;
}

#include "dm2_v1_viewport_action_panel.inc"

void dm2_v1_viewport_render_screen_owned_passes(DM2_V1_ViewportState *s)
{
    if (!s || !s->framebuffer || s->render_dungeon_backbuffer_only) return;

    /* c_gui_vp's leader hand and interface run on dm2screen after
     * DM2_DRAWINGS_COMPLETED has presented gfxsys.bitmapptr. */
    dm2_v1_render_carried_item(s);
    dm2_v1_render_ui_chrome(s);
    dm2_v1_render_action_panel(s);
    dm2_v1_render_moneybox_panel(s);
    if (s->chest_panel_active && s->asset_profile &&
        s->asset_loader) {
        const DM2_V1_BootProfile *profile =
            (const DM2_V1_BootProfile *)s->asset_profile;
        DM2_V1_InterfaceRect clip;
        uint32_t hash = 2166136261u;
        uint8_t palette[16];
        uint32_t palette_hash = s->active_asset_palette_hash;
        int palette_ready = s->active_asset_palette_ready;
        int count = s->moneybox_panel_draw_count;
        memset(&clip, 0, sizeof(clip));
        if (dm2_v1_boot_query_blit_rect_for_dimensions(
                profile, 0x5c, DM2_VP_WIDTH, DM2_VP_HEIGHT, &clip)) {
            memcpy(palette, s->active_asset_palette16, sizeof(palette));
            if (dm2_v1_render_moneybox_image(s, DM2_GDAT_CATEGORY_CONTAINERS,
                    s->chest_panel_cls2, 0x10, 0x5c, &clip, -1,
                    NULL, 1, &hash)) {
                if (!dm2_v1_render_moneybox_image(
                    s, DM2_GDAT_CATEGORY_CONTAINERS,
                    s->chest_panel_cls2, 0x12, 0xe3, &clip, 10,
                    NULL, 1, &hash)) hash = 0u;
                for (int i = 0; hash && i < 8; ++i)
                    if (s->chest_panel_categories[i] &&
                        !dm2_v1_render_moneybox_image(
                            s, s->chest_panel_categories[i],
                            s->chest_panel_types[i], s->chest_panel_fields[i],
                            (uint16_t)(0xe5 + i), &clip, 12,
                            NULL, 1, &hash)) {
                            hash = 0u;
                            break;
                        }
                if (hash) {
                    s->chest_panel_draw_hash = hash;
                    s->chest_panel_draw_count =
                        s->moneybox_panel_draw_count - count;
                }
            }
            memcpy(s->active_asset_palette16, palette, sizeof(palette));
            s->active_asset_palette_hash = palette_hash;
            s->active_asset_palette_ready = palette_ready;
            s->moneybox_panel_draw_count = count;
        }
    }
    if (!s->is_outdoor) {
        s->last_frame_composition.hud_presentation_stage = 11;
        if (s->source_materials_required &&
            s->last_hud_top_bar_material_request.valid) {
            s->last_frame_composition.hud_top_bar_material_consumed = 1;
            s->last_frame_composition.hud_top_bar_request =
                s->last_hud_top_bar_material_request;
        }
        if (s->source_materials_required &&
            s->last_hud_top_bar_presentation_command.valid) {
            s->last_frame_composition.hud_top_bar_command_consumed = 1;
            s->last_frame_composition.hud_top_bar_command =
                s->last_hud_top_bar_presentation_command;
            s->last_frame_composition.hud_top_bar_order = 1;
        }
        if (s->source_materials_required &&
            s->last_hud_status_panel_material_request.valid) {
            s->last_frame_composition.hud_status_panel_material_consumed = 1;
            s->last_frame_composition.hud_status_panel_request =
                s->last_hud_status_panel_material_request;
        }
        if (s->source_materials_required &&
            s->last_hud_status_panel_presentation_command.valid) {
            s->last_frame_composition.hud_status_panel_command_consumed = 1;
            s->last_frame_composition.hud_status_panel_command =
                s->last_hud_status_panel_presentation_command;
            s->last_frame_composition.hud_status_panel_order = 2;
        }
        if (s->source_materials_required &&
            s->hud_hand_action_source.valid &&
            (s->last_hud_hand_action_material_request.valid ||
             s->last_hud_hand_action_presentation_command.black_fill_required)) {
            s->last_frame_composition.hud_hand_action_command_consumed = 1;
            s->last_frame_composition.hud_hand_action_request =
                s->last_hud_hand_action_material_request;
            s->last_frame_composition.hud_hand_action_order = 3;
        }
        if (s->source_materials_required &&
            s->hud_hand_action_source.valid &&
            s->last_hud_hand_action_presentation_command.valid) {
            s->last_frame_composition.hud_hand_action_command =
                s->last_hud_hand_action_presentation_command;
        }
        s->last_frame_composition.moneybox_panel_required =
            s->moneybox_panel_active;
        s->last_frame_composition.moneybox_panel_consumed =
            !s->moneybox_panel_active ||
            (s->moneybox_panel_draw_hash != 0u &&
             s->moneybox_panel_draw_count > 0);
        s->last_frame_composition.moneybox_object_id =
            s->moneybox_panel_active ? s->moneybox_object_id : 0xffffu;
        s->last_frame_composition.moneybox_container_cls2 =
            s->moneybox_panel_active ? s->moneybox_container_cls2 : 0xffu;
        s->last_frame_composition.moneybox_panel_hash =
            s->moneybox_panel_draw_hash;
        s->last_frame_composition.moneybox_panel_draw_count =
            s->moneybox_panel_draw_count;
        s->last_frame_composition.chest_panel_required = s->chest_panel_active;
        s->last_frame_composition.chest_panel_consumed =
            !s->chest_panel_active ||
            (s->chest_panel_draw_hash != 0u &&
             s->chest_panel_draw_count > 0);
        s->last_frame_composition.chest_panel_owner =
            s->chest_panel_active ? s->chest_panel_object_id : 0xffffu;
        s->last_frame_composition.chest_panel_hash =
            s->chest_panel_draw_hash;
        s->last_frame_composition.chest_panel_draw_count =
            s->chest_panel_draw_count;
        s->last_frame_composition.valid =
            !s->source_materials_required ||
            (s->last_frame_composition.scene_light_owned &&
             s->last_frame_composition.dungeon_ceiling_command_consumed &&
             s->last_frame_composition.dungeon_floor_command_consumed &&
             s->last_frame_composition.dungeon_wall_command_consumed &&
             s->last_frame_composition.scene_control_command_consumed &&
             s->last_frame_composition.hud_top_bar_material_consumed &&
             s->last_frame_composition.hud_top_bar_command_consumed &&
             s->last_frame_composition.hud_status_panel_material_consumed &&
             s->last_frame_composition.hud_status_panel_command_consumed &&
             s->last_frame_composition.moneybox_panel_consumed &&
             s->last_frame_composition.chest_panel_consumed &&
             (!s->hud_hand_action_source.valid ||
              (s->last_frame_composition.hud_hand_action_command_consumed &&
               s->last_frame_composition.hud_hand_action_command.valid)));
        if (!s->last_frame_composition.chest_panel_consumed)
            s->last_frame_composition.valid = 0;
    }
    (void)dm2_v1_viewport_build_m11_frame_receipt(
        s, &s->last_m11_frame_receipt);
    dm2_v1_render_dialogue_open_panel(s);
    dm2_v1_render_dialogue_box(s);
    s->dirty = 0;
}

/* ── GDAT-backed graphic fetch ───────────────────────────────────── */

static int dm2_v1_viewport_build_m11_frame_receipt(
    const DM2_V1_ViewportState *s,
    DM2_V1_ViewportM11FrameReceipt *out_receipt)
{
    const DM2_V1_ViewportFrameCompositionReceipt *c;
    int door_required = 0;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!s) return 0;
    for (int i = 0; i < DM2_SQ_COUNT; ++i) {
        if (s->squares[i].flags & DM2_SQF_HAS_DOOR) {
            door_required = 1;
            break;
        }
    }

    c = &s->last_frame_composition;
    out_receipt->source_materials_required = s->source_materials_required;
    out_receipt->map_load_token = c->map_load_token;
    out_receipt->scene_control_hash = c->scene_control_hash;
    out_receipt->palette_hash = c->palette_hash;
    out_receipt->composition = *c;
    out_receipt->valid =
        s->source_materials_required && c->valid && c->indoor_viewport &&
        c->scene_record_owned && c->scene_light_owned && c->palette_owned &&
        c->map_load_token != 0u && c->scene_control_hash != 0u &&
        c->palette_hash != 0u &&
        c->dungeon_ceiling_command_consumed &&
        c->dungeon_ceiling_command.valid &&
        c->dungeon_floor_command_consumed &&
        c->dungeon_floor_command.valid &&
        c->dungeon_wall_command_consumed && c->dungeon_wall_command.valid &&
        c->dungeon_wall_material_required_mask != 0u &&
        c->dungeon_wall_material_required_mask ==
            c->dungeon_wall_material_consumed_mask &&
        c->scene_control_command_consumed && c->scene_control_command.valid &&
        (!door_required ||
         (c->door_command_consumed && c->door_command.valid)) &&
        (!s->creature_count ||
         (c->creature_command_consumed && c->creature_command.valid)) &&
        (!s->item_count ||
         (c->item_command_consumed && c->item_command.valid)) &&
        c->hud_top_bar_material_consumed && c->hud_top_bar_request.valid &&
        c->hud_top_bar_command_consumed && c->hud_top_bar_command.valid &&
        c->hud_status_panel_material_consumed &&
        c->hud_status_panel_request.valid &&
        c->hud_status_panel_command_consumed &&
        c->hud_status_panel_command.valid &&
        (!c->moneybox_panel_required ||
         (c->moneybox_panel_consumed && c->moneybox_panel_hash != 0u &&
          c->moneybox_panel_draw_count > 0 &&
          c->moneybox_object_id != 0xffffu &&
          c->moneybox_container_cls2 != 0xffu)) &&
        (!c->chest_panel_required ||
         (c->chest_panel_consumed && c->chest_panel_hash != 0u &&
          c->chest_panel_draw_count > 0 &&
          c->chest_panel_owner != 0xffffu)) &&
        (!s->hud_hand_action_source.valid ||
         (c->hud_hand_action_command_consumed &&
          c->hud_hand_action_command.valid &&
          (c->hud_hand_action_command.black_fill_required ||
           c->hud_hand_action_request.valid)));
    out_receipt->m11_consume_frame = out_receipt->valid;
    return out_receipt->valid;
}

int dm2_v1_viewport_last_hud_hand_action_presentation_command(
    const DM2_V1_ViewportState *s,
    DM2_V1_ViewportHudPresentationCommand *out_command)
{
    if (!out_command) return 0;
    memset(out_command, 0, sizeof(*out_command));
    if (!s || !s->last_hud_hand_action_presentation_command.valid) {
        return 0;
    }
    *out_command = s->last_hud_hand_action_presentation_command;
    return 1;
}

int dm2_v1_gfx_fetch(int gdat_index,
                     const uint8_t **out_pixels,
                     int *out_w, int *out_h,
                     int *out_stride)
{
    /* DM2 GRAPHICS.DAT asset loading.
     * gdat_index: category<<8 | entry (see dm2_v1_gfx_asset_loader.h)
     *
     * DM2 graphics categories:
     *   Wall graphics:    negative indices (G2107 wall set base)
     *   Floor graphics:   -1 (floor), -2 (ceiling)
     *   Door graphics:    G2116-G2119 + G2196
     *   Ornament:         G0103_as_CurrentMapDoorOrnamentsInfo[17]
     *   Creature:         SKULL.ASM creature graphic indices
     *   Item:             SKULL.ASM object graphic indices
     *   Projectile:       G0075_apuc_PaletteChanges_Projectile
     *
     * Phase 3: returns NULL/0 (no asset system yet).
     * Full GDAT loading deferred to Phase 3 asset system integration.
     *
     * Source: SKULL.ASM T560 (GDAT loading)
     *         DUNVIEW.C F0096 (LoadCurrentMapGraphics)
     *         asset_loader_m11.c (shared asset system)
     */
    (void)gdat_index;
    if (out_pixels) *out_pixels = NULL;
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (out_stride) *out_stride = 0;
    return -1;
}

int dm2_v1_viewport_build_flying_item_m11_delivery_plan(
    const DM2_V1_RuntimeFlyingItemReceipt *receipt,
    DM2_V1_FlyingItemM11DeliveryPlan *out_plan)
{
    uint32_t hash = 2166136261u;
    const DM2_V1_G1FlyingItemSourceReceipt *source;

    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!receipt || !receipt->valid || !receipt->no_draw ||
        !receipt->raw_gfx256_hash || !receipt->raw_gfx256_receipt_hash ||
        !receipt->palette_hash || !receipt->raw4_hash ||
        !receipt->raw4_receipt_hash || !receipt->timer_receipt_hash ||
        !receipt->identity_hash) return 0;
    source = &receipt->source;
    if (!source->valid || source->missile_object_id == 0xfffeu ||
        (source->category != 0x0du && source->category != 0x0eu) ||
        (source->image_field != 8u && source->image_field != 9u &&
         source->image_field != 10u && source->image_field != 12u) ||
        source->flip_flags > 3u || source->cell_pos > 22u ||
        source->position_5x5 > 24u || !source->clip_rect_id ||
        !source->stretch_factor64 || !source->identity_hash) return 0;
    out_plan->missile_object_id = source->missile_object_id;
    out_plan->category = source->category;
    out_plan->item_type = source->item_type;
    out_plan->image_field = source->image_field;
    out_plan->flip_flags = source->flip_flags;
    out_plan->cell_pos = source->cell_pos;
    out_plan->position_5x5 = source->position_5x5;
    out_plan->clip_rect_id = source->clip_rect_id;
    out_plan->stretch_factor64 = source->stretch_factor64;
    out_plan->raw_gfx256_hash = receipt->raw_gfx256_hash;
    out_plan->raw_gfx256_receipt_hash = receipt->raw_gfx256_receipt_hash;
    out_plan->palette_hash = receipt->palette_hash;
    out_plan->raw4_hash = receipt->raw4_hash;
    out_plan->raw4_receipt_hash = receipt->raw4_receipt_hash;
    out_plan->timer_receipt_hash = receipt->timer_receipt_hash;
    hash ^= source->identity_hash; hash *= 16777619u;
    hash ^= receipt->raw_gfx256_hash; hash *= 16777619u;
    hash ^= receipt->raw_gfx256_receipt_hash; hash *= 16777619u;
    hash ^= receipt->palette_hash; hash *= 16777619u;
    hash ^= receipt->raw4_hash; hash *= 16777619u;
    hash ^= receipt->raw4_receipt_hash; hash *= 16777619u;
    hash ^= receipt->timer_receipt_hash; hash *= 16777619u;
    hash ^= receipt->identity_hash; hash *= 16777619u;
    out_plan->identity_hash = hash ? hash : 1u;
    /* Exact material delivery is complete, but no original pixel decode has
     * been evidenced. M11 receives a no-draw plan only. */
    out_plan->valid = 1;
    out_plan->no_draw = 1;
    out_plan->pixel_decoder_ready = 0;
    out_plan->m11_delivery_ready = 1;
    return 1;
}

int dm2_v1_viewport_build_flying_item_m11_delivery_plan_from_viewport_evidence(
    const DM2_V1_RuntimeFlyingItemReceipt *receipt,
    const DM2_V1_RuntimeFlyingItemViewportEvidence *evidence,
    DM2_V1_FlyingItemM11DeliveryPlan *out_plan)
{
    if (!evidence || !evidence->valid || !evidence->no_draw ||
        !evidence->identity_hash || !evidence->session_identity ||
        !evidence->map_load_token || !receipt ||
        evidence->timer_receipt_hash != receipt->timer_receipt_hash ||
        evidence->gdat_identity_hash != receipt->identity_hash ||
        !dm2_v1_viewport_build_flying_item_m11_delivery_plan(receipt, out_plan)) return 0;
    out_plan->viewport_evidence_hash = evidence->identity_hash;
    out_plan->viewport_session_identity = evidence->session_identity;
    out_plan->viewport_map_load_token = evidence->map_load_token;
    return 1;
}

int dm2_v1_viewport_build_static_object_m11_delivery_plan(
    const DM2_V1_G1StaticObjectMaterialReceipt *material,
    const DM2_V1_StaticObjectSourcePlan *source_plan,
    uint32_t session_identity,
    DM2_V1_StaticObjectM11DeliveryPlan *out_plan)
{
    const DM2_V1_G1StaticObjectMaterialSelector *selector;
    uint32_t hash = 2166136261u;

    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!material || !source_plan || !session_identity ||
        !material->raw_gfx256_bytes || !material->raw_gfx256_byte_count ||
        !material->raw_gfx256_hash || !material->raw_gfx256_receipt_hash ||
        !material->local_palette_hash || !material->raw4_hash ||
        !material->raw4_receipt_hash) return 0;
    selector = &material->selector;
    if (!selector->valid || !selector->object_id || !selector->identity_hash ||
        (selector->category < 0x10u || selector->category > 0x15u) ||
        (selector->category != 0x14u &&
         (selector->image_field != 0u || selector->container_open)) ||
        (selector->category == 0x14u &&
         (selector->image_field != 0u && selector->image_field != 4u)) ||
        selector->image_field == 0xf9u || source_plan->source_cell < 0 ||
        source_plan->source_pass !=
            (source_plan->source_cell == 0 ? 20 :
                dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                    source_plan->source_cell)) ||
        source_plan->position_5x5 < 0 ||
        source_plan->position_5x5 > 24 || source_plan->clip_rect_id == 0 ||
        (uint16_t)(source_plan->clip_rect_id & 0x7fffu) !=
            material->clip_rect_id || source_plan->image_field !=
            selector->image_field || source_plan->stretch_factor64 <= 0 ||
        source_plan->record_list_ordinal == 0u ||
        source_plan->visibility_mask_5x5 == 0u ||
        (source_plan->visibility_mask_5x5 &
         (1u << (unsigned)source_plan->position_5x5)) == 0u) return 0;
    out_plan->session_identity = session_identity;
    out_plan->object_id = selector->object_id;
    out_plan->category = selector->category;
    out_plan->item_type = selector->item_type;
    out_plan->image_field = selector->image_field;
    out_plan->direction = selector->direction;
    out_plan->container_open = selector->container_open;
    out_plan->image_offset = selector->image_offset;
    out_plan->source_cell = source_plan->source_cell;
    out_plan->source_pass = source_plan->source_pass;
    out_plan->position_5x5 = source_plan->position_5x5;
    out_plan->clip_rect_id = material->clip_rect_id;
    out_plan->stretch_factor64 = source_plan->stretch_factor64;
    out_plan->flip_mirror = source_plan->rect14_applied
        ? source_plan->rect14_flip_mirror
        : source_plan->flip_mirror;
    out_plan->selector_identity_hash = selector->identity_hash;
    out_plan->raw_gfx256_hash = material->raw_gfx256_hash;
    out_plan->raw_gfx256_receipt_hash = material->raw_gfx256_receipt_hash;
    out_plan->palette_hash = material->local_palette_hash;
    out_plan->raw4_hash = material->raw4_hash;
    out_plan->raw4_receipt_hash = material->raw4_receipt_hash;
    out_plan->rect14_row_hash = source_plan->rect14_applied
        ? source_plan->rect14_row_hash : 0u;
    out_plan->rect14_placement_hash = source_plan->rect14_applied
        ? source_plan->rect14_placement_hash : 0u;
    out_plan->visibility_mask_5x5 = source_plan->visibility_mask_5x5;
    out_plan->record_list_ordinal = source_plan->record_list_ordinal;
    hash ^= session_identity; hash *= 16777619u;
    hash ^= selector->identity_hash; hash *= 16777619u;
    hash ^= material->raw_gfx256_hash; hash *= 16777619u;
    hash ^= material->raw_gfx256_receipt_hash; hash *= 16777619u;
    hash ^= material->local_palette_hash; hash *= 16777619u;
    hash ^= material->raw4_hash; hash *= 16777619u;
    hash ^= material->raw4_receipt_hash; hash *= 16777619u;
    hash ^= (uint32_t)source_plan->clip_rect_id; hash *= 16777619u;
    hash ^= (uint32_t)source_plan->stretch_factor64; hash *= 16777619u;
    hash ^= source_plan->visibility_mask_5x5; hash *= 16777619u;
    hash ^= (uint32_t)source_plan->record_list_ordinal; hash *= 16777619u;
    if (source_plan->rect14_applied) {
        hash ^= source_plan->rect14_row_hash; hash *= 16777619u;
        hash ^= source_plan->rect14_placement_hash; hash *= 16777619u;
    }
    out_plan->identity_hash = hash ? hash : 1u;
    out_plan->valid = 1;
    out_plan->no_draw = 1;
    out_plan->pixel_decoder_ready = 0;
    out_plan->m11_delivery_ready = 1;
    return 1;
}

int dm2_v1_viewport_static_object_m11_delivery_plan_matches(
    const DM2_V1_StaticObjectM11DeliveryPlan *plan,
    const DM2_V1_G1StaticObjectMaterialReceipt *material,
    const DM2_V1_StaticObjectSourcePlan *source_plan,
    uint32_t session_identity)
{
    DM2_V1_StaticObjectM11DeliveryPlan candidate;
    return plan && plan->valid && plan->no_draw && plan->m11_delivery_ready &&
        !plan->pixel_decoder_ready &&
        dm2_v1_viewport_build_static_object_m11_delivery_plan(
            material, source_plan, session_identity, &candidate) &&
        candidate.identity_hash == plan->identity_hash;
}

/* ── Source evidence ─────────────────────────────────────────────── */

const char *dm2_v1_viewport_source_evidence(void)
{
    return
        "DM2 V1 Viewport Renderer — Phase 3\n"
        "Source: SKULL.ASM T560  — dungeon viewport rendering pipeline\n"
        "Source: SKULL.ASM T600  — outdoor viewport rendering (sky gradient, buildings)\n"
        "Source: SKULL.ASM T520  — party/movement tick, map coordinate resolution\n"
        "Source: ReDMCSB DUNGEON.C:1371-1421 — draw order, map coordinate resolution\n"
        "Source: ReDMCSB DUNVIEW.C:575-586  — G0163 wall frame table (12 entries)\n"
        "Source: ReDMCSB DUNVIEW.C:140-175  — wall set indices (G3011-G3066)\n"
        "Source: ReDMCSB DUNVIEW.C:126-127  — G2108_Floor=-1, G2109_Ceiling=-2\n"
        "Source: ReDMCSB DUNVIEW.C:148-157  — door frame indices (G2116-G2119, G2196)\n"
        "Source: ReDMCSB DUNVIEW.C:2962-3070 — F0098 DrawFloorAndCeiling, F0100 DrawWallSetBitmap\n"
        "Source: ReDMCSB DUNVIEW.C:3082-3112 — F0102 DrawDoorBitmap, F0103 DrawDoorFrameBitmapFlipped\n"
        "Source: ReDMCSB DUNVIEW.C:3940-4015 — F0108 DrawFloorOrnament, F0109 DrawDoorOrnament\n"
        "Source: ReDMCSB DUNVIEW.C:4119-4270 — F0110 DrawDoorButton, F0111 DrawDoor\n"
        "Source: ReDMCSB DUNVIEW.C:4351-4382 — F0112 DrawCeilingPit (outdoor ceiling)\n"
        "Source: ReDMCSB DUNVIEW.C:4960-5039 — object depth scale and palette changes\n"
        "Source: ReDMCSB DUNVIEW.C:4567-4581 — creature/object/projectile layer specs\n"
        "Source: ReDMCSB DUNVIEW.C:5681-5883 — projectile occlusion specs\n"
        "Source: ReDMCSB DUNVIEW.C:361        — G0103_as_CurrentMapDoorOrnamentsInfo[17]\n"
        "Source: ReDMCSB DUNVIEW.C:8466-8542 — draw order (D4L→D4R→D4C→D3L→...→D0C)\n"
        "Source: skproject/SKWIN/SkWinCore.cpp:1001-1037 — DRAW_CHIP_OF_MAGIC_MAP frame atlas offset\n"
        "Source: skproject/SKWIN/SkWinCore.cpp:10782-10817 — DRAW_MAP_CHIP creature possession item overlays\n"
        "Source: SKULLWIN/SKWIN/c_gui_vp.cpp  — viewport blit order (reference)\n"
        "Source: docs/dm2/dm2_graphics.md         — drawing pipeline audit\n"
        "Source: docs/dm2/dm2_walls.md            — wall/door/floor rendering specifics\n"
        "Source: docs/dm2/dm2_palette.md          — DM2 palette system\n"
        "Reference: dm1_v1_viewport_3d_pc34_compat.c (DM1 draw order, wall blit patterns)\n";
}
