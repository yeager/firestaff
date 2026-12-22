#include "csb_v22_scene_snapshot.h"

#include <string.h>

int csb_v22_scene_snapshot_build_with_doors(
    CSB_V22_ReadSquare read_square, CSB_V22_ReadDoorVertical read_vertical,
    void *context, int level, int party_x, int party_y, int party_direction,
    CSB_V22_SceneSnapshot *output)
{
    CSB_V22_SceneSnapshot next;
    int square;
    if (!read_square || !output || level < 0 || level > 255) {
        return 0;
    }
    memset(&next, 0, sizeof(next));
    next.level = level;
    next.party_x = party_x;
    next.party_y = party_y;
    next.party_direction = party_direction;
    for (square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        CSB_V22_SnapshotCell *cell = &next.cells[square];
        if (!csb_v22_scene_cell_from_pc34_view_square(square, &cell->local) ||
            !csb_v22_scene_cell_map_position(square, party_x, party_y,
                                              party_direction, &cell->map_x,
                                              &cell->map_y)) {
            return 0;
        }
        cell->raw_square = read_square(context, level, cell->map_x,
                                       cell->map_y);
        if (cell->raw_square < 0 || cell->raw_square > 255) {
            return 0;
        }
        /* ReDMCSB DUNGEON.C F0151: byte square type occupies bits 5..7;
         * DEFS.H door state occupies bits 0..2 for type 4. */
        cell->square_type = cell->raw_square >> 5;
        cell->door_state = cell->square_type == 4
            ? (cell->raw_square & 7) : -1;
        cell->door_vertical = cell->square_type == 4 && read_vertical
            ? read_vertical(context, level, cell->map_x, cell->map_y) : -1;
        if (cell->door_vertical < -1 || cell->door_vertical > 1) return 0;
    }
    *output = next;
    return 1;
}

int csb_v22_scene_snapshot_build(CSB_V22_ReadSquare read_square,
                                  void *context, int level, int party_x,
                                  int party_y, int party_direction,
                                  CSB_V22_SceneSnapshot *output)
{
    return csb_v22_scene_snapshot_build_with_doors(
        read_square, NULL, context, level, party_x, party_y,
        party_direction, output);
}
