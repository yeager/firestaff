#include "csb_v22_wide_creature.h"
#include "csb_v22_actor_packet.h"

#include <math.h>

int csb_v22_wide_creature_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction, int creature_index,
    CSB_V22_WideCreaturePlacement *output)
{
    CSB_V22_WideCreaturePlacement next;
    const CSB_V22_SceneThing *group;
    const CSB_V22_WideCell *cell;
    int index, direction;
    if (!things || !cells || !output || things->count < 0 ||
        things->count > CSB_V22_WIDE_MAX_THINGS || thing_index < 0 ||
        thing_index >= things->count || cells->count < 0 ||
        cells->count > CSB_V22_WIDE_MAX_CELLS ||
        party_direction < 0 || party_direction > 3) return 0;
    index = things->cell_indices[thing_index];
    if (index < 0 || index >= cells->count) return 0;
    cell = &cells->cells[index];
    group = &things->items[thing_index];
    if (group->type != 4 || group->creature_type > 26 ||
        !group->active_group_resolved || group->creature_count < 1 ||
        group->creature_count > 4 || creature_index < 0 ||
        creature_index >= group->creature_count ||
        cell->depth < 0 || cell->depth > CSB_V22_WIDE_MAX_DEPTH ||
        cell->lateral < -16 || cell->lateral > 16 ||
        group->depth != cell->depth || group->lateral != cell->lateral ||
        group->map_x != cell->map_x || group->map_y != cell->map_y) return 0;
    if (!csb_v22_scene_creature_position_pc34(
            group, party_direction, creature_index, &next.x, &next.z)) return 0;
    if (group->view_square != CSB_V22_NO_SOURCE_VIEW_SQUARE) {
        CSB_V22_SceneCell local;
        if (!csb_v22_scene_cell_from_pc34_view_square(group->view_square, &local) ||
            local.depth != cell->depth || local.lateral != cell->lateral ||
            !csb_v22_scene_creature_in_f0115_order_pc34(
                group, party_direction, creature_index, &next.visible)) return 0;
    } else {
        /* Extra cells have no F0115 screen-zone clipping. The existing
         * position helper uses the live absolute Cells and the same
         * quarter-square transform independently of source view IDs. */
        for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
            CSB_V22_SceneCell local;
            if (!csb_v22_scene_cell_from_pc34_view_square(square, &local) ||
                (local.depth == cell->depth && local.lateral == cell->lateral))
                return 0;
        }
        next.visible = 1;
    }
    direction = (group->active_directions >> (creature_index * 2)) & 3;
    next.heading_delta = (party_direction - direction + 4) & 3;
    next.aspect = group->active_aspects[creature_index];
    /* DUNVIEW.C F0115 draws a creature in the middle of the square, and a
     * half-square one (G0243: types 4, 5 and 15) seen from the front
     * or the back, after the door of a front door square. Its body would stand
     * in the panel here, so let it stand on the near side. */
    {
        const int type = group->creature_type;
        const int state = cell->raw_square & 7;
        const int before = group->active_cells == 0xffu ||
            ((type == 4 || type == 5 || type == 15) && !(next.heading_delta & 1));
        if (before && (cell->raw_square >> 5) == 4 && state >= 1 && state <= 4 &&
            cell->depth > 0 && ((cell->raw_square >> 3) & 1) != (party_direction & 1))
            next.z = fmaxf(next.z, 0.30f - (float)cell->depth);
    }
    *output = next;
    return 1;
}

int csb_v22_wide_creature_translate(
    const CSB_V22_WideCreaturePlacement *placement, const float *local_vertices,
    int vertex_count, float *output, size_t capacity)
{
    if (!placement || !local_vertices || !output || vertex_count < 1 ||
        vertex_count > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        capacity < (size_t)vertex_count * 8u || placement->visible != 1 ||
        placement->heading_delta < 0 || placement->heading_delta > 3 ||
        !isfinite(placement->x) || !isfinite(placement->z)) return 0;
    for (int i = 0; i < vertex_count * 8; ++i)
        if (!isfinite(local_vertices[i])) return 0;
    for (int i = 0; i < vertex_count; ++i) {
        for (int c = 0; c < 8; ++c) output[i*8+c] = local_vertices[i*8+c];
        output[i*8] += placement->x;
        output[i*8+2] += placement->z;
    }
    return 1;
}
