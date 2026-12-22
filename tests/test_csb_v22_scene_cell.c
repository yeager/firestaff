#include "csb_v22_scene_cell.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    CSB_V22_SceneCell cell;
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
    puts("csb_v22_scene_cell: 19 cells and 5 boundary checks passed");
    return 0;
}
