#include "csb_v22_wide_visibility.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    CSB_V22_WideCells cells = {0};
    CSB_V22_WideVisibility result, previous;
    cells.count = 4;
    cells.cells[0] = (CSB_V22_WideCell){.depth=1, .lateral=0, .raw_square=0};
    cells.cells[1] = (CSB_V22_WideCell){.depth=3, .lateral=0, .raw_square=32};
    cells.cells[2] = (CSB_V22_WideCell){.depth=3, .lateral=3, .raw_square=32};
    cells.cells[3] = (CSB_V22_WideCell){.depth=2, .lateral=0, .raw_square=32};
    assert(csb_v22_wide_visibility_build(&cells, &result));
    assert(result.blocker[0] == -1 && result.blocker[1] == 0);
    assert(result.blocker[2] == -1 && result.blocker[3] == -1);
    /* Closed fake walls block; open fake walls and doors do not. */
    cells.cells[0].raw_square = 192;
    assert(csb_v22_wide_visibility_build(&cells, &result) && result.blocker[1] == 0);
    cells.cells[0].raw_square = 196;
    assert(csb_v22_wide_visibility_build(&cells, &result) && result.blocker[1] == -1);
    cells.cells[0].raw_square = 128 | 4;
    assert(csb_v22_wide_visibility_build(&cells, &result) && result.blocker[1] == -1);
    cells.cells[0].raw_square = 0;
    /* Geometry can extend outside the cell, so these targets are retained. */
    for (int type = 2; type <= 5; ++type) {
        cells.cells[1].raw_square = type << 5;
        assert(csb_v22_wide_visibility_build(&cells, &result) && result.blocker[1] == -1);
    }
    cells.cells[1].raw_square = 192;
    assert(csb_v22_wide_visibility_build(&cells, &result) && result.blocker[1] == 0);
    previous = result;
    cells.cells[3].lateral = 17;
    assert(!csb_v22_wide_visibility_build(&cells, &result));
    assert(!memcmp(&result, &previous, sizeof(result)));
    puts("Wide visibility: wall proofs, grazing and special geometry retention passed");
    return 0;
}
