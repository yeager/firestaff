#include "theron_v1_grid_step.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    TheronV1GridPosition p = {17, 29};
    for (unsigned x = 0; x < 256; ++x) {
        for (unsigned y = 0; y < 256; ++y) {
            for (unsigned dir = 0; dir < 4; ++dir) {
                unsigned expected_x = x, expected_y = y;
                switch (dir) {
                case 0: expected_y = (y + 255u) % 256u; break;
                case 1: expected_x = (x + 1u) % 256u; break;
                case 2: expected_y = (y + 1u) % 256u; break;
                case 3: expected_x = (x + 255u) % 256u; break;
                }
                assert(theron_v1_grid_step(x, y, dir, &p));
                assert(p.x == expected_x && p.y == expected_y);
            }
        }
    }
    p = (TheronV1GridPosition){17, 29};
    for (unsigned dir = 4; dir < 256; ++dir) {
        assert(!theron_v1_grid_step(0, 0, dir, &p));
        assert(p.x == 17 && p.y == 29);
    }
    assert(!theron_v1_grid_step(0, 0, 0, NULL));
    puts("PASS: byte-wrapped source grid step");
    return 0;
}
