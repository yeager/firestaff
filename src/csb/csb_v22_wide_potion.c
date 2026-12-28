#include "csb_v22_wide_potion.h"
#include "csb_v22_actor_packet.h"

#include <math.h>

int csb_v22_wide_potion_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction,
    CSB_V22_WidePotionPlacement *output)
{
    CSB_V22_WidePotionPlacement next;
    const CSB_V22_SceneThing *thing;
    const CSB_V22_WideCell *cell;
    int index;
    if (!things || !cells || !output || things->count < 0 ||
        things->count > CSB_V22_WIDE_MAX_THINGS || thing_index < 0 ||
        thing_index >= things->count || cells->count < 0 ||
        cells->count > CSB_V22_WIDE_MAX_CELLS ||
        party_direction < 0 || party_direction > 3) return 0;
    index = things->cell_indices[thing_index];
    if (index < 0 || index >= cells->count) return 0;
    cell = &cells->cells[index];
    thing = &things->items[thing_index];
    if (thing->type != 8 || thing->object_subtype > 20 || thing->cell > 3 ||
        cell->depth < 0 || cell->depth > CSB_V22_WIDE_MAX_DEPTH ||
        cell->lateral < -16 || cell->lateral > 16 ||
        thing->depth != cell->depth || thing->lateral != cell->lateral ||
        thing->map_x != cell->map_x || thing->map_y != cell->map_y) return 0;
    /* F31 G0209:566/501/567/579 select the four potion silhouettes.
     * The same variant routing is used by the central Modern renderer. */
    next.variant = thing->object_subtype <= 5 ? 3 :
                   thing->object_subtype <= 15 ? 0 :
                   thing->object_subtype <= 19 ? 1 : 2;
    if (thing->view_square != CSB_V22_NO_SOURCE_VIEW_SQUARE) {
        CSB_V22_SceneCell local;
        if (!csb_v22_scene_cell_from_pc34_view_square(thing->view_square, &local) ||
            local.depth != cell->depth || local.lateral != cell->lateral ||
            !csb_v22_scene_potion_position_pc34(thing, party_direction,
                &next.visible, &next.x, &next.z)) return 0;
    } else {
        /* ReDMCSB DEFS.H:445-448 and F0115:4830 identify NW, NE,
         * SE, SW cells. Beyond the 19 source squares, use the same
         * quarter-square world placement without inventing a view ID. */
        for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
            CSB_V22_SceneCell local;
            if (!csb_v22_scene_cell_from_pc34_view_square(square, &local) ||
                (local.depth == cell->depth && local.lateral == cell->lateral))
                return 0;
        }
        static const float dx[4] = {-0.25f, 0.25f, 0.25f, -0.25f};
        static const float dy[4] = {-0.25f, -0.25f, 0.25f, 0.25f};
        static const int fx[4] = {0, 1, 0, -1}, fy[4] = {-1, 0, 1, 0};
        int right = (party_direction + 1) & 3;
        next.visible = 1;
        next.x = (float)cell->lateral + dx[thing->cell] * fx[right] +
            dy[thing->cell] * fy[right];
        next.z = -(float)cell->depth - dx[thing->cell] * fx[party_direction] -
            dy[thing->cell] * fy[party_direction];
    }
    *output = next;
    return 1;
}

int csb_v22_wide_potion_translate(
    const CSB_V22_WidePotionPlacement *placement, const float *local_vertices,
    int vertex_count, float *output, size_t capacity)
{
    if (!placement || !local_vertices || !output || vertex_count < 1 ||
        vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES ||
        capacity < (size_t)vertex_count * 8u ||
        placement->visible != 1 || placement->variant < 0 || placement->variant > 3 ||
        !isfinite(placement->x) || !isfinite(placement->z)) return 0;
    for (int i = 0; i < vertex_count * 8; ++i)
        if (!isfinite(local_vertices[i])) return 0;
    for (int i = 0; i < vertex_count; ++i) {
        for (int c = 0; c < 8; ++c) output[i*8+c] = local_vertices[i*8+c];
        output[i*8] += placement->x;
        output[i*8+2] += placement->z;
        if (placement->variant == 1) output[i*8+1] *= 17.0f / 18.0f;
    }
    return 1;
}
