#include "csb_v22_wide_door.h"
#include "csb_v22_scene_mesh_internal.h"

#include <string.h>

int csb_v22_wide_door_build(
    const CSB_V22_WideCells *cells, int cell_index, int level, int direction,
    CSB_V22_ReadDoorVertical read_vertical, CSB_V22_ReadDoorSet read_set,
    void *context, CSB_V22_WideDoor *output)
{
    CSB_V22_WideDoor next;
    CSB_V22_SnapshotCell cell;
    CSB_V22_SceneMesh mesh;
    if (!cells || !output || cells->count < 1 ||
        cells->count > CSB_V22_WIDE_MAX_CELLS ||
        cell_index < 0 || cell_index >= cells->count ||
        level < 0 || level > 255 || direction < 0 || direction > 3) return 0;
    const CSB_V22_WideCell *wide = &cells->cells[cell_index];
    if (wide->depth < 0 || wide->depth > CSB_V22_WIDE_MAX_DEPTH ||
        wide->lateral < -16 || wide->lateral > 16 ||
        wide->map_x < 0 || wide->map_x > 31 || wide->map_y < 0 || wide->map_y > 31 ||
        wide->raw_square < 0 || wide->raw_square > 255 ||
        (wide->raw_square >> 5) != 4) return 0;
    memset(&next, 0, sizeof(next));
    memset(&cell, 0, sizeof(cell));
    next.cell_index = cell_index;
    next.map_x = cell.map_x = wide->map_x;
    next.map_y = cell.map_y = wide->map_y;
    next.state = cell.door_state = wide->raw_square & 7;
    next.vertical = cell.door_vertical = -1;
    next.door_set = -1;
    if (next.state > 5) return 0;
    if (next.state >= 1 && next.state <= 3) {
        if (!read_vertical || (next.vertical = cell.door_vertical = read_vertical(
                context, level, wide->map_x, wide->map_y)) < 0 ||
            next.vertical > 1) return 0;
    }
    if (next.state) {
        if (!read_set || (next.door_set = read_set(
                context, level, wide->map_x, wide->map_y)) < 0 ||
            next.door_set > 3) return 0;
    }
    cell.local.depth = wide->depth;
    cell.local.lateral = wide->lateral;
    cell.raw_square = wide->raw_square;
    cell.square_type = 4;
    /* ReDMCSB DUNVIEW.C F0111:4247-4249,4307-4336 selects open,
     * partial, closed and destroyed door panels. Reuse the central Modern
     * geometry and its extrusion, UV clipping and shadow flags verbatim. */
    if (!csb_v22_scene_mesh_build_cell(&cell, direction, &mesh)) return 0;
    for (int q = 0; q < mesh.quad_count; ++q) {
        CSB_V22_MeshQuad quad = mesh.quads[q];
        if (quad.surface != CSB_V22_MESH_DOOR &&
            quad.surface != CSB_V22_MESH_DOOR_DESTROYED) continue;
        if (next.quad_count >= CSB_V22_WIDE_DOOR_MAX_QUADS) return 0;
        quad.source_square = cell_index;
        quad.door_set = next.door_set;
        next.quads[next.quad_count++] = quad;
    }
    if ((next.state == 0) != (next.quad_count == 0)) return 0;
    *output = next;
    return 1;
}
