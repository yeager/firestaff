#include "csb_v22_wide_floor_object.h"
#include "csb_v1_viewport_pc34_compat.h"

int csb_v22_wide_floor_object_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction, int pile_ordinal,
    CSB_V22_WideFloorObjectPlacement *output)
{
    CSB_V22_WideFloorObjectPlacement next;
    const CSB_V22_SceneThing *object;
    const CSB_V22_WideCell *cell;
    int index, shift_x, shift_y, shift_view;
    if (!things || !cells || !output || things->count < 0 ||
        things->count > CSB_V22_WIDE_MAX_THINGS || thing_index < 0 ||
        thing_index >= things->count || cells->count < 0 ||
        cells->count > CSB_V22_WIDE_MAX_CELLS ||
        party_direction < 0 || party_direction > 3 || pile_ordinal < 0 ||
        pile_ordinal >= CSB_V22_SCENE_MAX_THINGS) return 0;
    index = things->cell_indices[thing_index];
    if (index < 0 || index >= cells->count) return 0;
    cell = &cells->cells[index];
    object = &things->items[thing_index];
    if (object->type < 5 || object->type > 10 || object->type == 8 ||
        object->cell > 3 || cell->depth < 0 || cell->depth > CSB_V22_WIDE_MAX_DEPTH ||
        cell->lateral < -16 || cell->lateral > 16 ||
        object->depth != cell->depth || object->lateral != cell->lateral ||
        object->map_x != cell->map_x || object->map_y != cell->map_y) return 0;
    /* F0141/G0209 owns the native key used by the existing Modern model
     * selection. Do not select an alcove bitmap for a floor object. */
    next.native_graphic = csb_v1_viewport_f0115_first_object_native_graphic_pc34(
        object->type, object->object_subtype);
    if (next.native_graphic < 498 || next.native_graphic > 583) return 0;
    if (object->view_square != CSB_V22_NO_SOURCE_VIEW_SQUARE) {
        CSB_V22_SceneCell local;
        if (!csb_v22_scene_cell_from_pc34_view_square(object->view_square, &local) ||
            local.depth != cell->depth || local.lateral != cell->lateral ||
            !csb_v22_scene_floor_object_position_pc34(object, party_direction,
                next.native_graphic, &next.visible, &next.mirror,
                &next.x, &next.z)) return 0;
        shift_view = object->view_square;
    } else {
        /* Reuse the world transform with a temporary valid source ID. Its
         * source visibility/mirror are discarded for this non-source cell. */
        static const int depth_view[5] = {0, 3, 6, 11, 11};
        CSB_V22_SceneThing positioned = *object;
        int ignored_visible, ignored_mirror;
        for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
            CSB_V22_SceneCell local;
            if (!csb_v22_scene_cell_from_pc34_view_square(square, &local) ||
                (local.depth == cell->depth && local.lateral == cell->lateral))
                return 0;
        }
        positioned.view_square = 0;
        if (!csb_v22_scene_floor_object_position_pc34(&positioned, party_direction,
                next.native_graphic, &ignored_visible, &ignored_mirror,
                &next.x, &next.z)) return 0;
        next.visible = 1;
        next.mirror = (next.native_graphic == 498 || next.native_graphic == 562 ||
                       next.native_graphic == 578) && cell->lateral > 0;
        /* Modern-only cells use the nearest source depth's pile cycle.
         * Depth 4 has no F31 floor zone, so retain the D3 cycle there. */
        shift_view = depth_view[cell->depth];
    }
    if (next.visible) {
        if (!csb_v22_scene_floor_pile_shift_pc34(shift_view, object->cell,
                party_direction, pile_ordinal, &shift_x, &shift_y)) return 0;
        /* Match the central Modern projection of F31's pixel shifts. */
        float depth_scale = -next.z > 0.5f ? -next.z : 0.5f;
        next.x += (float)shift_x * depth_scale * 0.010f;
        next.z += (float)shift_y * 0.025f;
    }
    *output = next;
    return 1;
}
