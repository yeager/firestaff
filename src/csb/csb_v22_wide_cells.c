#include "csb_v22_wide_cells.h"

#include <stdint.h>
#include <string.h>

int csb_v22_wide_cells_build(CSB_V22_ReadSquare read_square, void *context,
                             int level, int party_x, int party_y, int direction,
                             int width, int height, CSB_V22_WideCells *output)
{
    static const int forward_x[4] = {0, 1, 0, -1};
    static const int forward_y[4] = {-1, 0, 1, 0};
    CSB_V22_WideCells next;
    if (!read_square || !output || level < 0 || level > 255 ||
        party_x < 0 || party_x > 31 || party_y < 0 || party_y > 31 ||
        direction < 0 || direction > 3 || width <= 0 || height <= 0 ||
        (int64_t)width * 9 > (int64_t)height * 32) return 0;
    memset(&next, 0, sizeof(next));
    for (int depth = 0; depth <= CSB_V22_WIDE_MAX_DEPTH; ++depth) {
        /* Reproduce the horizontal projection in
         * csb_v22_gl_frame_bridge_projection. A cell spans lateral +/- 0.5
         * and z = -depth +/- 0.5. Test its nearest-to-axis edge against the
         * cone at its farthest depth using integers, retaining touching cells.
         * The maximum at depth 4 and 32:9 is lateral 16. */
        for (int lateral = -16; lateral <= 16; ++lateral) {
            int magnitude = lateral < 0 ? -lateral : lateral;
            CSB_V22_WideCell *cell;
            if (magnitude && (int64_t)(2 * magnitude - 1) * height >
                             (int64_t)(2 * depth + 1) * width) continue;
            if (next.count >= CSB_V22_WIDE_MAX_CELLS) return 0;
            cell = &next.cells[next.count++];
            cell->depth = depth;
            cell->lateral = lateral;
            /* ReDMCSB DEFS.H:2596-2635 and CLIKMENU.C F0366 use
             * north/east/south/west and positive lanes to the right.
             * Unlike source view IDs, these coordinates can exceed D4R2. */
            cell->map_x = party_x + depth * forward_x[direction] +
                lateral * forward_x[(direction + 1) & 3];
            cell->map_y = party_y + depth * forward_y[direction] +
                lateral * forward_y[(direction + 1) & 3];
            cell->raw_square = read_square(context, level, cell->map_x, cell->map_y);
            if (cell->raw_square < 0 || cell->raw_square > 255) return 0;
        }
    }
    *output = next;
    return 1;
}
