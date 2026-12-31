#include "csb_v1_atari_f0115_click_bounds.h"

#include <assert.h>
#include <limits.h>

int main(void)
{
    CSB_V1_AtariF0115ClickBounds bounds[4];
    csb_v1_atari_f0115_click_bounds_clear(bounds);
    assert(!csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 12, 18));
    assert(csb_v1_atari_f0115_click_bounds_add(bounds, 0, 10, 20, 5, 4));
    assert(csb_v1_atari_f0115_click_bounds_add(bounds, 0, 16, 18, 3, 5));
    assert(bounds[0].left == 10 && bounds[0].right == 18 &&
           bounds[0].top == 18 && bounds[0].bottom == 23);
    assert(csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 10, 18));
    assert(csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 18, 23));
    assert(!csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 19, 23));
    assert(!csb_v1_atari_f0115_click_bounds_contains(bounds, 1, 12, 18));
    assert(!csb_v1_atari_f0115_click_bounds_add(bounds, 4, 0, 0, 1, 1));
    assert(!csb_v1_atari_f0115_click_bounds_add(bounds, 0, 0, 0, 0, 1));
    /* Inclusive endpoints may equal INT_MAX without overflowing the
     * intermediate addition. Reject rectangles extending beyond it. */
    assert(csb_v1_atari_f0115_click_bounds_add(bounds, 1, INT_MAX, INT_MAX, 1, 1));
    assert(csb_v1_atari_f0115_click_bounds_contains(bounds, 1, INT_MAX, INT_MAX));
    assert(!csb_v1_atari_f0115_click_bounds_add(bounds, 2, INT_MAX, 0, 2, 1));
    assert(!csb_v1_atari_f0115_click_bounds_add(bounds, 2, 0, INT_MAX, 1, 2));
    /* ReDMCSB DUNVIEW.C F0107/F0110 replaces G0291[C05] whenever a new
     * ornament or door-button rectangle is selected; only floor-object rows
     * union bounds. Model that replacement with clear then add. */
    csb_v1_atari_f0115_click_bounds_clear(bounds);
    assert(csb_v1_atari_f0115_click_bounds_add(bounds, 0, 30, 40, 6, 7));
    assert(csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 31, 42));
    csb_v1_atari_f0115_click_bounds_clear(bounds);
    assert(csb_v1_atari_f0115_click_bounds_add(bounds, 0, 80, 90, 4, 5));
    assert(!csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 31, 42));
    assert(csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 83, 94));
    /* A low first object grows upwards and a little down; a later one does
     * not, and neither does a tall one. */
    csb_v1_atari_f0115_click_bounds_clear(bounds);
    assert(csb_v1_atari_f0115_click_bounds_add_object(bounds, 0, 80, 90, 4, 5));
    assert(bounds[0].left == 80 && bounds[0].right == 83 &&
           bounds[0].top == 85 && bounds[0].bottom == 95);
    assert(csb_v1_atari_f0115_click_bounds_add_object(bounds, 0, 84, 90, 4, 12));
    assert(bounds[0].right == 87 && bounds[0].top == 85 &&
           bounds[0].bottom == 101);
    assert(csb_v1_atari_f0115_click_bounds_add_object(bounds, 1, 0, 90, 4, 12));
    assert(bounds[1].top == 88 && bounds[1].bottom == 101);
    assert(csb_v1_atari_f0115_click_bounds_add_object(bounds, 2, 0, 90, 4, 15));
    assert(bounds[2].top == 90 && bounds[2].bottom == 104);
    csb_v1_atari_f0115_click_bounds_clear(bounds);
    assert(!csb_v1_atari_f0115_click_bounds_contains(bounds, 0, 12, 18));
    /* F0375: inclusive source boundaries, both sides of the divider.
     * A door-facing square narrows the ordinary 32..191 throw box. */
    assert(csb_v1_atari_f0375_throw_contains(32, 14, 0));
    assert(csb_v1_atari_f0375_throw_contains(191, 69, 0));
    assert(!csb_v1_atari_f0375_throw_contains(31, 14, 0));
    assert(!csb_v1_atari_f0375_throw_contains(192, 69, 0));
    assert(!csb_v1_atari_f0375_throw_contains(64, 13, 1));
    assert(!csb_v1_atari_f0375_throw_contains(163, 70, 1));
    assert(csb_v1_atari_f0375_throw_contains(64, 14, 1));
    assert(csb_v1_atari_f0375_throw_contains(163, 69, 1));
    assert(!csb_v1_atari_f0375_throw_contains(63, 30, 1));
    assert(!csb_v1_atari_f0375_throw_contains(164, 30, 1));
    assert(csb_v1_atari_f0375_throw_contains(63, 30, 0));
    assert(csb_v1_atari_f0375_throw_contains(164, 30, 0));
    /* F0172: a closed fake wall is C00, an open one is corridor.
     * F0377 never calls F0375 for either physical or closed fake walls. */
    assert(csb_v1_atari_f0377_front_is_wall(-1));
    for (int flags = 0; flags < 32; ++flags) {
        assert(csb_v1_atari_f0377_front_is_wall(flags));
        assert(csb_v1_atari_f0377_front_is_wall((6 << 5) | flags) ==
               ((flags & 4) == 0));
        for (int type = 1; type < 6; ++type)
            assert(!csb_v1_atari_f0377_front_is_wall((type << 5) | flags));
        assert(!csb_v1_atari_f0377_front_is_wall((7 << 5) | flags));
    }
    /* Invalidated and provisional pages cannot authorize G0291.
     * Moving during the wait leaves the completed frame owner intact. */
    {
        int owner = 0, other = 0;
        assert(csb_v1_atari_frame_click_owned(&owner, &owner, 1));
        assert(!csb_v1_atari_frame_click_owned(&owner, &owner, 0));
        assert(!csb_v1_atari_frame_click_owned(&owner, &owner, 2));
        assert(!csb_v1_atari_frame_click_owned(&other, &owner, 1));
        assert(!csb_v1_atari_frame_click_owned(0, 0, 1));
    }
    return 0;
}
