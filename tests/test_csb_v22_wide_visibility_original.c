#include "csb_v22_wide_visibility.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes, size_t *size)
{
    (void)path; (void)bytes; (void)size;
    return 0;
}

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

/* Independent segment/AABB intersection in the horizontal plane. */
static int ray_hits_wall(const CSB_V22_WideCell *wall, double x, double t)
{
    /* Independent projection eye in positive source depth coordinates. */
    const double origin[2] = {0, -71.0/58.0}, end[2] = {x, t};
    const double low[2] = {wall->lateral - 0.5, wall->depth - 0.5};
    const double high[2] = {wall->lateral + 0.5, wall->depth + 0.5};
    double enter = 0.0, leave = 1.0;
    for (int axis = 0; axis < 2; ++axis) {
        double delta = end[axis] - origin[axis];
        if (delta == 0.0) {
            if (origin[axis] <= low[axis] || origin[axis] >= high[axis]) return 0;
        } else {
            double a = (low[axis] - origin[axis]) / delta;
            double b = (high[axis] - origin[axis]) / delta;
            if (a > b) { double tmp = a; a = b; b = tmp; }
            if (a > enter) enter = a;
            if (b < leave) leave = b;
        }
    }
    return enter < leave && enter > 0.0 && leave < 1.0;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
    CSB_V1_DungeonData dungeon;
    CSB_V22_WideCells cells;
    CSB_V22_WideVisibility visibility;
    int poses = 0, proofs = 0;
    if (!path || !*path) return 77;
    if (csb_v1_dungeon_load_from_file(&dungeon, path)) return 1;
    for (int level = 0; level < dungeon.level_count; ++level) {
        int w = dungeon.level_widths[level], h = dungeon.level_heights[level];
        for (int x = 0; x < w && x <= 31; x += 3)
            for (int y = 0; y < h && y <= 31; y += 3)
                for (int dir = 0; dir < 4; ++dir) {
                    if (!csb_v22_wide_cells_build(read_square, &dungeon, level,
                            x, y, dir, 32, 9, &cells) ||
                        !csb_v22_wide_visibility_build(&cells, &visibility)) goto fail;
                    ++poses;
                    for (int i = 0; i < cells.count; ++i) {
                        int j = visibility.blocker[i];
                        if (j < 0) continue;
                        const CSB_V22_WideCell *target = &cells.cells[i];
                        const CSB_V22_WideCell *wall = &cells.cells[j];
                        int type = wall->raw_square >> 5;
                        int target_type = target->raw_square >> 5;
                        if (j >= cells.count || !(type == 0 ||
                            (type == 6 && !(wall->raw_square & 4))) ||
                            !(target_type == 0 || target_type == 1 || target_type == 6) ||
                            wall->depth + 1 >= target->depth) goto fail;
                        for (int sx = -1; sx <= 1; sx += 2)
                            for (int st = -1; st <= 1; st += 2)
                                if (!ray_hits_wall(wall, target->lateral + sx * 0.5,
                                                   target->depth + st * 0.5)) goto fail;
                        ++proofs;
                    }
                }
    }
    csb_v1_dungeon_free(&dungeon);
    printf("Original wide visibility: %d poses, %d wall proofs, four rays each\n",
           poses, proofs);
    return poses && proofs ? 0 : 1;
fail:
    fputs("Original wide visibility proof failed\n", stderr);
    csb_v1_dungeon_free(&dungeon);
    return 1;
}
