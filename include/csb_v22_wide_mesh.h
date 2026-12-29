#ifndef FIRESTAFF_CSB_V22_WIDE_MESH_H
#define FIRESTAFF_CSB_V22_WIDE_MESH_H

#include "csb_v22_scene_mesh.h"
#include "csb_v22_wide_cells.h"

/* Standalone Modern geometry. Each cell emits at most the base quad limit,
 * with additional centered D1/D2/D3 stair detail allowances. Door panels use
 * source alpha masks and are not fully opaque.
 * Transparent teleporter fields and all Things are deliberately excluded. */
#define CSB_V22_WIDE_MAX_QUADS (CSB_V22_WIDE_MAX_CELLS * CSB_V22_CELL_BASE_MAX_QUADS + CSB_V22_STAIR_DETAIL_EXTRA_QUADS)

typedef int (*CSB_V22_ReadDoorSet)(void *context, int level, int x, int y);

typedef struct CSB_V22_WideMesh {
    int quad_count;
    /* source_square indexes the input WideCells, not a ReDMCSB view ID. */
    CSB_V22_MeshQuad quads[CSB_V22_WIDE_MAX_QUADS];
} CSB_V22_WideMesh;

/* Callbacks return source door metadata, or -1 on failure. The vertical
 * callback is required for partially open doors and the set callback for
 * visible door panels. On failure output is unchanged. This emits candidates
 * without occlusion filtering. It does not render or modify game state. */
int csb_v22_wide_mesh_build(const CSB_V22_WideCells *cells, int level,
                            int direction, CSB_V22_ReadDoorVertical read_vertical,
                            CSB_V22_ReadDoorSet read_door_set, void *context,
                            CSB_V22_WideMesh *output);

#endif
