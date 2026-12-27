#include "csb_v22_scene_cell.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    CSB_V22_SceneCell cell;
    int x;
    int y;
    static const int lateral[19] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2,
        0, -1, 1, -2, 2, 0, -1, 1
    };
    int square;
    for (square = 0; square < 19; ++square) {
        assert(csb_v22_scene_cell_from_pc34_view_square(square, &cell));
        assert(cell.depth == (square < 3 ? 0 :
                              square < 6 ? 1 : square < 11 ? 2 :
                              square < 16 ? 3 : 4));
        assert(cell.lateral == lateral[square]);
    }
    assert(csb_v22_scene_cell_from_pc34_view_square(9, &cell));
    assert(cell.depth == 2 && cell.lateral == -2);
    assert(csb_v22_scene_cell_from_pc34_view_square(15, &cell));
    assert(cell.depth == 3 && cell.lateral == 2);
    assert(!csb_v22_scene_cell_from_pc34_view_square(-1, &cell));
    assert(!csb_v22_scene_cell_from_pc34_view_square(19, &cell));
    assert(!csb_v22_scene_cell_from_pc34_view_square(0, NULL));
    assert(csb_v22_scene_cell_map_position(14, 10, 10, 0, &x, &y));
    assert(x == 8 && y == 7);
    assert(csb_v22_scene_cell_map_position(14, 10, 10, 1, &x, &y));
    assert(x == 13 && y == 8);
    assert(csb_v22_scene_cell_map_position(14, 10, 10, 2, &x, &y));
    assert(x == 12 && y == 13);
    assert(csb_v22_scene_cell_map_position(14, 10, 10, 3, &x, &y));
    assert(x == 7 && y == 12);
    assert(!csb_v22_scene_cell_map_position(0, 10, 10, 4, &x, &y));
    assert(!csb_v22_scene_cell_map_position(0, -1, 10, 0, &x, &y));
    assert(!csb_v22_scene_cell_map_position(0, 10, 32, 0, &x, &y));
    assert(!csb_v22_scene_cell_map_position(0, 10, 10, 0, NULL, &y));
    puts("csb_v22_scene_cell: 19 cells, 4 directions and bounds passed");
    return 0;
}
