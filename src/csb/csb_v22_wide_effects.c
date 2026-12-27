#include "csb_v22_wide_effects.h"

int csb_v22_wide_effect_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction,
    CSB_V22_WideEffectPlacement *output)
{
    CSB_V22_WideEffectPlacement next = {0};
    CSB_V22_SceneThing positioned;
    const CSB_V22_SceneThing *thing;
    const CSB_V22_WideCell *cell;
    int index, extra;
    if (!things || !cells || !output || things->count < 0 ||
        things->count > CSB_V22_WIDE_MAX_THINGS || thing_index < 0 ||
        thing_index >= things->count || cells->count < 0 ||
        cells->count > CSB_V22_WIDE_MAX_CELLS ||
        party_direction < 0 || party_direction > 3) return 0;
    index = things->cell_indices[thing_index];
    if (index < 0 || index >= cells->count) return 0;
    cell = &cells->cells[index];
    thing = &things->items[thing_index];
    if ((thing->type != 7 && thing->type != 9 &&
         thing->type != 14 && thing->type != 15) ||
        ((thing->type == 7 || thing->type == 9) && thing->object_subtype != 0) ||
        thing->cell > 3 || (thing->type == 15 &&
        (thing->explosion_centered > 1 ||
         !(thing->explosion_type <= 4 || thing->explosion_type == 6 ||
           thing->explosion_type == 7 || thing->explosion_type == 40))) ||
        cell->depth < 0 || cell->depth > CSB_V22_WIDE_MAX_DEPTH ||
        cell->lateral < -16 || cell->lateral > 16 ||
        thing->depth != cell->depth || thing->lateral != cell->lateral ||
        thing->map_x != cell->map_x || thing->map_y != cell->map_y) return 0;
    extra = thing->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE;
    if (extra) {
        for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
            CSB_V22_SceneCell local;
            if (!csb_v22_scene_cell_from_pc34_view_square(square, &local) ||
                (local.depth == cell->depth && local.lateral == cell->lateral))
                return 0;
        }
    } else {
        CSB_V22_SceneCell local;
        if (!csb_v22_scene_cell_from_pc34_view_square(thing->view_square, &local) ||
            local.depth != cell->depth || local.lateral != cell->lateral ||
            (thing->type == 15 && thing->view_square == 0)) return 0;
    }
    positioned = *thing;
    if (extra) {
        /* Use a valid source ID solely for the shared quarter-square
         * transform. D4 extends the nearest source scale calculation. */
        static const int depth_square[5] = {0, 3, 6, 11, 16};
        positioned.view_square = depth_square[cell->depth];
    }
    switch (thing->type) {
    case 7:
        if (!csb_v22_scene_scroll_position_pc34(&positioned, party_direction,
                &next.visible, &next.x, &next.z)) return 0;
        break;
    case 9:
        if (!csb_v22_scene_chest_position_pc34(&positioned, party_direction,
                &next.visible, &next.mirror, &next.x, &next.z)) return 0;
        break;
    case 14:
        if (!csb_v22_scene_projectile_position_pc34(&positioned, party_direction,
                &next.visible, &next.x, &next.z)) return 0;
        break;
    case 15:
        if (!csb_v22_scene_explosion_position_pc34(&positioned, party_direction,
                &next.visible, &next.x, &next.z) ||
            !(next.explosion_scale =
                csb_v22_scene_explosion_scale_pc34(&positioned))) return 0;
        break;
    default:
        return 0;
    }
    if (extra) {
        /* Extra cells have no F0115 screen-zone clipping. Chest mirroring
         * follows G0209 FLIP_ON_RIGHT using the view-relative lane. */
        next.visible = 1;
        if (thing->type == 9) {
            int view_cell = ((int)thing->cell - party_direction + 4) & 3;
            next.mirror = cell->lateral > 0 ||
                (cell->lateral == 0 && (view_cell == 1 || view_cell == 2));
        }
    }
    next.type = thing->type;
    *output = next;
    return 1;
}
