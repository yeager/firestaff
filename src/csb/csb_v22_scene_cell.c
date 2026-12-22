#include "csb_v22_scene_cell.h"

int csb_v22_scene_cell_from_pc34_view_square(int view_square,
                                              CSB_V22_SceneCell *out_cell)
{
    static const CSB_V22_SceneCell cells[] = {
        {0, 0}, {0, -1}, {0, 1},
        {1, 0}, {1, -1}, {1, 1},
        {2, 0}, {2, -1}, {2, 1}, {2, -2}, {2, 2},
        {3, 0}, {3, -1}, {3, 1}, {3, -2}, {3, 2},
        {4, 0}, {4, -1}, {4, 1}
    };
    if (!out_cell || view_square < 0 ||
        view_square >= (int)(sizeof(cells) / sizeof(cells[0]))) {
        return 0;
    }
    *out_cell = cells[view_square];
    return 1;
}

int csb_v22_scene_cell_map_position(int view_square, int party_x,
                                     int party_y, int party_direction,
                                     int *out_x, int *out_y)
{
    static const int forward_x[4] = {0, 1, 0, -1};
    static const int forward_y[4] = {-1, 0, 1, 0};
    CSB_V22_SceneCell cell;
    if (!out_x || !out_y || party_x < 0 || party_x > 31 ||
        party_y < 0 || party_y > 31 ||
        party_direction < 0 || party_direction > 3 ||
        !csb_v22_scene_cell_from_pc34_view_square(view_square, &cell)) {
        return 0;
    }
    *out_x = party_x + cell.depth * forward_x[party_direction] +
             cell.lateral * forward_x[(party_direction + 1) & 3];
    *out_y = party_y + cell.depth * forward_y[party_direction] +
             cell.lateral * forward_y[(party_direction + 1) & 3];
    return 1;
}
