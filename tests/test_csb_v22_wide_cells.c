#include "csb_v22_wide_cells.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int square(void *context, int level, int x, int y)
{
    (void)context;
    assert(level == 2);
    return ((x + 64) * 31 + y + 64) & 255;
}

static int invalid_square(void *context, int level, int x, int y)
{
    (void)context; (void)level; (void)x; (void)y;
    return -1;
}

int main(void)
{
    static const int fx[4] = {0, 1, 0, -1}, fy[4] = {-1, 0, 1, 0};
    static const int wide_limits[5] = {2, 5, 9, 12, 16};
    static const int hd_limits[5] = {1, 3, 4, 6, 8};
    CSB_V22_WideCells cells, previous;
    for (int direction = 0; direction < 4; ++direction) {
        for (int mode = 0; mode < 2; ++mode) {
            const int *limits = mode ? wide_limits : hd_limits;
            assert(csb_v22_wide_cells_build(square, NULL, 2, 10, 11, direction,
                       mode ? 32 : 16, 9, &cells));
            assert(cells.count == (mode ? 93 : 49));
            int i = 0;
            for (int depth = 0; depth <= 4; ++depth)
                for (int lateral = -limits[depth]; lateral <= limits[depth]; ++lateral) {
                    const CSB_V22_WideCell *c = &cells.cells[i++];
                    int x = 10 + depth * fx[direction] + lateral * fx[(direction+1)&3];
                    int y = 11 + depth * fy[direction] + lateral * fy[(direction+1)&3];
                    assert(c->depth == depth && c->lateral == lateral);
                    assert(c->map_x == x && c->map_y == y);
                    assert(c->raw_square == square(NULL, 2, x, y));
                }
            assert(i == cells.count);
        }
    }
    previous = cells;
    assert(!csb_v22_wide_cells_build(invalid_square, NULL, 2, 10, 11, 0, 32, 9, &cells));
    assert(!memcmp(&previous, &cells, sizeof(cells)));
    assert(!csb_v22_wide_cells_build(square, NULL, 2, 10, 11, 0, 33, 9, &cells));
    assert(!csb_v22_wide_cells_build(square, NULL, 2, 10, 11, 4, 32, 9, &cells));
    assert(!csb_v22_wide_cells_build(square, NULL, 2, -1, 11, 0, 32, 9, &cells));
    assert(!csb_v22_wide_cells_build(square, NULL, 2, 10, 11, 0, 32, 0, &cells));
    assert(!memcmp(&previous, &cells, sizeof(cells)));
    puts("Wide cells: 16:9 and 32:9, four directions and failure atomicity passed");
    return 0;
}
