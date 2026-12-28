#ifndef FIRESTAFF_CSB_V22_WIDE_DOOR_H
#define FIRESTAFF_CSB_V22_WIDE_DOOR_H

#include "csb_v22_wide_mesh.h"

#define CSB_V22_WIDE_DOOR_MAX_QUADS 16

typedef struct CSB_V22_WideDoor {
    int cell_index, map_x, map_y;
    int state, vertical, door_set;
    int quad_count;
    /* Positions are party-relative. source_square is the wide cell index,
     * never a source view ID. Includes panel faces and extrusion edges only. */
    CSB_V22_MeshQuad quads[CSB_V22_WIDE_DOOR_MAX_QUADS];
} CSB_V22_WideDoor;

/* Build one door's Modern panel geometry from the live square byte in cells.
 * State 0 emits no panel; 1..4 are moving/closed and 5 is destroyed.
 * The vertical callback is required for states 1..3 and the set callback for
 * states 1..5. Unknown states or missing metadata reject the request without
 * changing output. This does not emit ornaments, buttons, floor or ceiling. */
int csb_v22_wide_door_build(
    const CSB_V22_WideCells *cells, int cell_index, int level, int direction,
    CSB_V22_ReadDoorVertical read_vertical, CSB_V22_ReadDoorSet read_set,
    void *context, CSB_V22_WideDoor *output);

#endif
