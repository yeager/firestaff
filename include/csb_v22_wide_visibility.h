#ifndef FIRESTAFF_CSB_V22_WIDE_VISIBILITY_H
#define FIRESTAFF_CSB_V22_WIDE_VISIBILITY_H

#include "csb_v22_wide_cells.h"

/* A proof applies only to camera-visible, cell-bounded opaque geometry.
 * It must not be used to discard shadow casters, Things or effects. */
typedef struct CSB_V22_WideVisibility {
    int count;
    /* -1 means retain. Otherwise this is the input index of a full-height
     * wall that strictly occludes the cell from the current camera. */
    int blocker[CSB_V22_WIDE_MAX_CELLS];
} CSB_V22_WideVisibility;

/* Conservative single-wall proof for the current 90-degree projection.
 * Pits, stairs, doors, fields and other potentially unbounded geometry
 * are always retained. Unknown square types are retained; invalid inputs leave output unchanged. */
int csb_v22_wide_visibility_build(const CSB_V22_WideCells *cells,
                                 CSB_V22_WideVisibility *output);

#endif
