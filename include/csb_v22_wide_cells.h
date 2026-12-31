#ifndef FIRESTAFF_CSB_V22_WIDE_CELLS_H
#define FIRESTAFF_CSB_V22_WIDE_CELLS_H

#include "csb_v22_scene_snapshot.h"

/* Standalone Modern geometry candidates. These are not ReDMCSB view IDs.
 * The source-calibrated projection uses depth 0..4.
 * At 32:9 the conservative cell bounds contain 93 cells. */
#define CSB_V22_WIDE_MAX_CELLS 93
#define CSB_V22_WIDE_MAX_DEPTH 4

typedef struct CSB_V22_WideCell {
    int depth, lateral;
    int map_x, map_y;
    int raw_square;
    int ceiling_pit; /* An open pit on the level above. Set by wide_scene. */
} CSB_V22_WideCell;

typedef struct CSB_V22_WideCells {
    int count;
    /* Whether the wall to the left and right of the party goes on behind the
     * party, where the outer ends of a wide picture still see it. */
    int wall_behind[2];
    CSB_V22_WideCell cells[CSB_V22_WIDE_MAX_CELLS];
} CSB_V22_WideCells;

/* Enumerate cells intersecting the horizontal projection cone through the
 * far edge of depth 4. Width/height are the intended aperture aspect, up to
 * 32:9. The source F0151 reader supplies square bytes and boundary semantics.
 * No visibility, Thing admission or rendering is implied. On failure output
 * is unchanged. Cells are ordered near to far, then left to right. */
int csb_v22_wide_cells_build(CSB_V22_ReadSquare read_square, void *context,
                             int level, int party_x, int party_y, int direction,
                             int width, int height, CSB_V22_WideCells *output);

#endif
