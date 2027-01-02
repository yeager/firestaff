#include "csb_v22_wide_floor_footprints.h"
#include "csb_v22_scene_source.h"

static int source_slot(int depth, int lateral)
{
    /* DUNVIEW.C G0191 MEDIA720 order, with nearest-lane extension. */
    if (depth == 3) {
        if (lateral <= -2) return 0;
        if (lateral >= 2) return 1;
        return lateral + 3;
    }
    if (depth == 2) return lateral < 0 ? 5 : lateral > 0 ? 7 : 6;
    if (depth == 1) return lateral < 0 ? 8 : lateral > 0 ? 10 : 9;
    return -1;
}

int csb_v22_wide_floor_footprints_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCells *cells,
    int index, CSB_V22_WideFloorFootprints *output)
{
    CSB_V22_WideFloorFootprints next = {0, -1, -1, -1, 0};
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    const CSB_V22_WideCell *cell;
    int x, y, raw, slot, offset;
    if (!profile || !cells || !output ||
        !csb_v22_scene_variant_supported((int)profile->variant_id) ||
        cells->count < 1 || cells->count > CSB_V22_WIDE_MAX_CELLS ||
        index < 0 || index >= cells->count) return 0;
    runtime = &profile->runtime;
    dungeon = runtime->dungeon_handle;
    cell = &cells->cells[index];
    if (!dungeon || dungeon->square_bytes != 1 || runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        runtime->party_dir < 0 || runtime->party_dir > 3 ||
        cell->depth < 0 || cell->depth > CSB_V22_WIDE_MAX_DEPTH ||
        cell->lateral < -16 || cell->lateral > 16 ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir, cell->depth, cell->lateral,
            runtime->party_x, runtime->party_y, &x, &y) ||
        x != cell->map_x || y != cell->map_y) return 0;
    raw = csb_v1_dungeon_f0151_get_square_pc34(dungeon, runtime->current_level, x, y);
    if (raw < 0 || raw > 255 || !csb_v22_wide_same_square(raw, cell->raw_square)) return 0;
    slot = source_slot(cell->depth, cell->lateral);
    next.source_slot = slot;
    /* F0172:2700-2719 permits scents for all doors. F0124/F0121/F0118
     * draw floor ornaments for C17_DOOR_FRONT, while their center views
     * have no C16_DOOR_SIDE floor pass. Side lanes do have a floor pass
     * for C16. Extend the nearest source lane to the extra wide lanes. */
    if ((raw >> 5) == 4) {
        if ((raw & 7) > 5) return 0;
        if (cell->lateral == 0 && ((raw >> 3) & 1) == (runtime->party_dir & 1)) {
            *output = next;
            return 1;
        }
    }
    if (slot < 0 || !csb_v1_boot_floor_footprints_visible_pc34(
            profile, cell->depth, cell->lateral)) {
        *output = next;
        return 1;
    }
    offset = csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(slot);
    if (offset < 0 || offset > 5) return 0;
    /* F0108:3960-4008 recursively draws C15 after the ordinary floor
     * ornament. G0076 controls the center flip; right lanes are mirrored.
     * MEDIA720 M639/M749-M753 are graphics 379..384. */
    next.present = 1;
    next.graphic_index = 379 + offset;
    next.zone_index = 1500 + slot;
    next.mirror = cell->lateral > 0 ||
        (cell->lateral == 0 &&
         ((runtime->party_x ^ runtime->party_y ^ runtime->party_dir) & 1));
    *output = next;
    return 1;
}

int csb_v22_floor_footprints_world_build(
    const uint8_t *layout, size_t layout_size,
    const CSB_V22_WideFloorFootprints *footprints,
    const CSB_V22_WideCell *cell, int width, int height,
    CSB_V22_FloorOrnamentWorld *output)
{
    CSB_V22_WideFloorOrnament anchor;
    int slot, offset;
    if (!footprints || !cell || !output || !footprints->present) return 0;
    slot = footprints->source_slot;
    offset = csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(slot);
    if (slot < 0 || slot > 10 || offset < 0 ||
        footprints->graphic_index != 379 + offset ||
        footprints->zone_index != 1500 + slot ||
        (footprints->mirror != 0 && footprints->mirror != 1) ||
        (cell->lateral < 0 && footprints->mirror) ||
        (cell->lateral > 0 && !footprints->mirror)) return 0;
    /* The existing inverse projection accepts the same C696 anchor family.
     * Its ornament-specific mirror is only used to validate the anchor;
     * replace the UVs with the C15 F0108 flip below. */
    anchor = (CSB_V22_WideFloorOrnament){
        1, 1, footprints->graphic_index, footprints->zone_index, slot, slot == 1
    };
    if (!csb_v22_floor_ornament_world_build(
            layout, layout_size, &anchor, cell, width, height, output)) return 0;
    for (int i = 0; i < 4; ++i) {
        int right = i == 1 || i == 2;
        output->uv[i][0] = (float)(footprints->mirror ? !right : right);
    }
    return 1;
}
