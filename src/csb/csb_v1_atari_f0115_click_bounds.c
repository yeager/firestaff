#include "csb_v1_atari_f0115_click_bounds.h"

#include <limits.h>
#include <string.h>

void csb_v1_atari_f0115_click_bounds_clear(
    CSB_V1_AtariF0115ClickBounds bounds[4])
{
    if (bounds) memset(bounds, 0, sizeof(*bounds) * 4u);
}

int csb_v1_atari_f0115_click_bounds_add(
    CSB_V1_AtariF0115ClickBounds bounds[4], int view_cell,
    int left, int top, int width, int height)
{
    CSB_V1_AtariF0115ClickBounds *box;
    int right;
    int bottom;
    if (!bounds || view_cell < 0 || view_cell >= 4 ||
        width <= 0 || height <= 0 || left > INT_MAX - width + 1 ||
        top > INT_MAX - height + 1) return 0;
    right = left + (width - 1);
    bottom = top + (height - 1);
    box = &bounds[view_cell];
    if (!box->valid) {
        box->valid = 1;
        box->left = left;
        box->right = right;
        box->top = top;
        box->bottom = bottom;
        return 1;
    }
    if (left < box->left) box->left = left;
    if (right > box->right) box->right = right;
    if (top < box->top) box->top = top;
    if (bottom > box->bottom) box->bottom = bottom;
    return 1;
}

int csb_v1_atari_f0115_click_bounds_add_object(
    CSB_V1_AtariF0115ClickBounds bounds[4], int view_cell,
    int left, int top, int width, int height)
{
    const int first = bounds && view_cell >= 0 && view_cell < 4 &&
        !bounds[view_cell].valid;
    if (!csb_v1_atari_f0115_click_bounds_add(
            bounds, view_cell, left, top, width, height)) return 0;
    if (first && height - 1 < 14) {
        CSB_V1_AtariF0115ClickBounds *box = &bounds[view_cell];
        const int half = (height - 1) >> 1;
        box->top += half - 7;
        if (half < 4) box->bottom -= half - 3;
    }
    return 1;
}

int csb_v1_atari_f0115_click_bounds_contains(
    const CSB_V1_AtariF0115ClickBounds bounds[4], int view_cell,
    int x, int y)
{
    const CSB_V1_AtariF0115ClickBounds *box;
    if (!bounds || view_cell < 0 || view_cell >= 4) return 0;
    box = &bounds[view_cell];
    return box->valid && x >= box->left && x <= box->right &&
           y >= box->top && y <= box->bottom;
}

int csb_v1_atari_f0375_throw_contains(int local_x, int local_y,
                                      int front_door)
{
    /* CLIKVIEW.C F0375: P0753 is screen Y (47..102). F0377
     * subtracts viewport X only on later media; ST G0291 is local X
     * and screen Y minus 33. A front door narrows X to 64..163. */
    return local_y >= 47 - 33 && local_y <= 102 - 33 &&
           local_x >= (front_door ? 64 : 32) &&
           local_x <= (front_door ? 163 : 191);
}

int csb_v1_atari_f0377_front_is_wall(int raw_square)
{
    unsigned int type;
    if (raw_square < 0) return 1;
    type = ((unsigned int)raw_square >> 5) & 7u;
    return type == 0u || (type == 6u && (raw_square & 4) == 0);
}
