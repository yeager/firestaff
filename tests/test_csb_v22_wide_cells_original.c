#include "csb_v22_wide_cells.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Loose original DAT only; no virtual archive is used by this test. */
int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes, size_t *size)
{
    (void)path; (void)bytes; (void)size;
    return 0;
}

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
    static const int fx[4] = {0, 1, 0, -1}, fy[4] = {-1, 0, 1, 0};
    CSB_V1_DungeonData dungeon;
    CSB_V22_WideCells cells;
    int checked = 0, boundary = 0, directional = 0;
    if (!path || !*path) return 77;
    if (csb_v1_dungeon_load_from_file(&dungeon, path)) return 1;
    for (int level = 0; level < dungeon.level_count; ++level) {
        int w = dungeon.level_widths[level], h = dungeon.level_heights[level];
        for (int edge = 0; edge < 4; ++edge) {
            int length = edge & 1 ? h : w;
            for (int t = 0; t < length; ++t) {
                int px = edge == 1 ? w-1 : edge == 3 ? 0 : t;
                int py = edge == 0 ? 0 : edge == 2 ? h-1 : t;
                if (px > 31 || py > 31) continue;
                if (!csb_v22_wide_cells_build(read_square, &dungeon, level,
                            px, py, edge, 32, 9, &cells)) goto fail;
                for (int i = 0; i < cells.count; ++i) {
                    const CSB_V22_WideCell *c = &cells.cells[i];
                    int x = px + c->depth*fx[edge] + c->lateral*fx[(edge+1)&3];
                    int y = py + c->depth*fy[edge] + c->lateral*fy[(edge+1)&3];
                    int expected = 0;
                    if (c->map_x != x || c->map_y != y) goto fail;
                    if (x >= 0 && x < w && y >= 0 && y < h) {
                        expected = csb_v1_dungeon_get_raw_square(&dungeon, level, x, y);
                        if (expected < 0) goto fail;
                    } else {
                        /* ReDMCSB DUNGEON.C F0151 returns the directional
                         * wall ornament bit beside a corridor or pit only
                         * immediately outside the corresponding map edge. */
                        int ax = x < 0 ? 0 : x >= w ? w-1 : x;
                        int ay = y < 0 ? 0 : y >= h ? h-1 : y;
                        int one_x = (x == -1 || x == w) && y >= 0 && y < h;
                        int one_y = (y == -1 || y == h) && x >= 0 && x < w;
                        int adjacent = csb_v1_dungeon_get_raw_square(&dungeon, level, ax, ay);
                        if (adjacent < 0) goto fail;
                        if ((one_x || one_y) && ((adjacent >> 5) == 1 ||
                                                 (adjacent >> 5) == 2)) {
                            expected = one_x ? (x == -1 ? 4 : 1) : (y == -1 ? 2 : 8);
                            ++directional;
                        }
                        ++boundary;
                    }
                    if (c->raw_square != expected) goto fail;
                    ++checked;
                }
            }
        }
    }
    csb_v1_dungeon_free(&dungeon);
    printf("Original wide cells: %d bytes, %d boundary, %d directional walls checked\n",
           checked, boundary, directional);
    return checked && boundary ? 0 : 1;
fail:
    fputs("Original wide-cell coordinate or F0151 boundary mismatch\n", stderr);
    csb_v1_dungeon_free(&dungeon);
    return 1;
}
