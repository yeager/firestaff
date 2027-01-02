#include "csb_v22_wide_floor_ornament.h"
#include "csb_v22_scene_source.h"
#include "csb_v1_inscription_presentation.h"

static int source_slot(int depth, int lateral)
{
    /* DUNVIEW.C G0191 / MEDIA720 F0108 order. The outer extension
     * reuses the nearest available source lane at the same depth. */
    if (depth == 3) {
        if (lateral <= -2) return 0;
        if (lateral >= 2) return 1;
        return lateral + 3;
    }
    if (depth == 2) return lateral < 0 ? 5 : lateral > 0 ? 7 : 6;
    if (depth == 1) return lateral < 0 ? 8 : lateral > 0 ? 10 : 9;
    return -1;
}

int csb_v22_wide_floor_ornament_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCells *cells,
    int cell_index, CSB_V22_WideFloorOrnament *output)
{
    CSB_V22_WideFloorOrnament next = {0};
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    const CSB_V22_WideCell *cell;
    int x, y, raw, ordinal, slot, global, offset, level;
    if (!profile || !cells || !output ||
        !csb_v22_scene_variant_supported((int)profile->variant_id) ||
        cells->count < 1 || cells->count > CSB_V22_WIDE_MAX_CELLS ||
        cell_index < 0 || cell_index >= cells->count) return 0;
    runtime = &profile->runtime;
    dungeon = runtime->dungeon_handle;
    level = runtime->current_level;
    cell = &cells->cells[cell_index];
    if (!dungeon || dungeon->square_bytes != 1 || level < 0 ||
        level >= dungeon->level_count || runtime->party_dir < 0 ||
        runtime->party_dir > 3 || cell->depth < 0 ||
        cell->depth > CSB_V22_WIDE_MAX_DEPTH ||
        cell->lateral < -16 || cell->lateral > 16 ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir, cell->depth, cell->lateral,
            runtime->party_x, runtime->party_y, &x, &y) ||
        x != cell->map_x || y != cell->map_y) return 0;
    raw = csb_v1_dungeon_f0151_get_square_pc34(dungeon, level, x, y);
    if (raw < 0 || raw > 255 || !csb_v22_wide_same_square(raw, cell->raw_square)) return 0;
    slot = source_slot(cell->depth, cell->lateral);
    next.source_slot = slot;
    next.graphic_index = next.zone_index = -1;
    if (slot < 0) { *output = next; return 1; }
    ordinal = csb_v1_boot_floor_ornament_ordinal_pc34(
        profile, cell->depth, cell->lateral);
    if (ordinal < 0 || ordinal > 15 ||
        dungeon->map_floor_ornament_count[level] < 0 ||
        dungeon->map_floor_ornament_count[level] > 15) return 0;
    if (ordinal && ordinal <= dungeon->map_floor_ornament_count[level]) {
        global = dungeon->map_floor_ornament_indices[level][ordinal - 1];
        offset = csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(slot);
        if (global < 0 || global >= 9 || offset < 0) return 0;
        next.present = 1;
        next.ordinal = ordinal;
        next.graphic_index = 385 + global * 6 + offset;
        next.zone_index = 1500 + slot;
        /* F0108 flips the D3R2 bitmap horizontally. */
        next.mirror = slot == 1;
    }
    *output = next;
    return 1;
}

int csb_v22_wide_floor_ornament_origin(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideFloorOrnament *ornament,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    if (!profile || !ornament || !ornament->present ||
        !csb_v22_scene_layout(profile)) return 0;
    return csb_v1_fmtowns_media720_floor_ornament_layout_origin(
        csb_v22_scene_layout(profile), csb_v22_scene_layout_size(profile),
        ornament->graphic_index, ornament->zone_index, bitmap_width, bitmap_height,
        out_x, out_y);
}
