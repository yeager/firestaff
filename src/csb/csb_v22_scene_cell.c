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
