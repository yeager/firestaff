#include "csb_v22_wide_visibility.h"
#include "csb_v22_source_projection.h"

#include <string.h>

typedef struct Ratio {
    int numerator, denominator;
} Ratio;

typedef struct Interval {
    Ratio low, high;
} Interval;

static int less(Ratio a, Ratio b)
{
    /* Coordinates are bounded to depth 0..4 and lateral +/-16. */
    return a.numerator * b.denominator < b.numerator * a.denominator;
}

static int full_wall(int raw)
{
    /* ReDMCSB DUNGEON.C F0172:2651-2664 resolves closed fake walls
     * to walls and open fake walls to corridors. Door alpha masks,
     * stairs and pits are not full-height blockers. */
    return (raw >> 5) == 0 || ((raw >> 5) == 6 && !(raw & 4));
}

static int bounded_target(int raw)
{
    int type = raw >> 5;
    return type == 0 || type == 1 || type == 6;
}

static Interval cell_angles(const CSB_V22_WideCell *cell)
{
    /* The calibrated projection's virtual eye is at z=a/b=71/58.
     * Scale x and z distances by 58 to keep the proof rational. */
    const int unit = CSB_V22_PROJECTION_EYE_Z_DEN;
    const int eye = CSB_V22_PROJECTION_EYE_Z_NUM;
    int left = (2 * cell->lateral - 1) * (unit/2), right = left + unit;
    int near = unit * cell->depth - unit/2 + eye;
    int far = unit * cell->depth + unit/2 + eye;
    Interval result;
    Ratio corners[4] = {{left, near}, {left, far},
                        {right, near}, {right, far}};
    result.low = result.high = corners[0];
    for (int i = 1; i < 4; ++i) {
        if (less(corners[i], result.low)) result.low = corners[i];
        if (less(result.high, corners[i])) result.high = corners[i];
    }
    return result;
}

int csb_v22_wide_visibility_build(const CSB_V22_WideCells *cells,
                                  CSB_V22_WideVisibility *output)
{
    CSB_V22_WideVisibility next;
    Interval angles[CSB_V22_WIDE_MAX_CELLS];
    if (!cells || !output || cells->count < 1 ||
        cells->count > CSB_V22_WIDE_MAX_CELLS) return 0;
    memset(&next, 0, sizeof(next));
    next.count = cells->count;
    for (int i = 0; i < cells->count; ++i) {
        const CSB_V22_WideCell *c = &cells->cells[i];
        if (c->depth < 0 || c->depth > CSB_V22_WIDE_MAX_DEPTH ||
            c->lateral < -16 || c->lateral > 16 ||
            c->raw_square < 0 || c->raw_square > 255) return 0;
        angles[i] = cell_angles(c);
        next.blocker[i] = -1;
    }
    for (int i = 0; i < cells->count; ++i) {
        const CSB_V22_WideCell *target = &cells->cells[i];
        if (!bounded_target(target->raw_square)) continue;
        for (int j = 0; j < cells->count; ++j) {
            const CSB_V22_WideCell *wall = &cells->cells[j];
            /* Keep touching depth planes. At depth zero the center cell
             * contains the camera and cannot prove a valid occlusion. */
            if (wall->depth + 1 >= target->depth ||
                (wall->depth == 0 && wall->lateral == 0) ||
                !full_wall(wall->raw_square)) continue;
            /* Strict containment preserves grazing rays and silhouettes.
             * Every ray to the target footprint crosses the wall prism
             * before reaching the target. Both span y=0..1, with the
             * calibrated virtual eye within y=0..1. No union of partial
             * shadows is attempted. */
            if (less(angles[j].low, angles[i].low) &&
                less(angles[i].high, angles[j].high)) {
                next.blocker[i] = j;
                break;
            }
        }
    }
    *output = next;
    return 1;
}
