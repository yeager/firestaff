#ifndef FIRESTAFF_CSB_V22_SCENE_SNAPSHOT_H
#define FIRESTAFF_CSB_V22_SCENE_SNAPSHOT_H

#include "csb_v22_scene_cell.h"

#define CSB_V22_SCENE_SNAPSHOT_CELLS 19

/* The simulation supplies source F0151 square bytes for the active edition.
 * A negative return means that the view cannot be admitted this frame. */
typedef int (*CSB_V22_ReadSquare)(void *context, int level, int x, int y);
/* Return 0 for split horizontal, 1 for vertical, -1 if unavailable. */
typedef int (*CSB_V22_ReadDoorVertical)(void *context, int level, int x, int y);

typedef struct CSB_V22_SnapshotCell {
    CSB_V22_SceneCell local;
    int map_x;
    int map_y;
    int raw_square;
    int square_type;
    int door_state;
    int door_vertical;
} CSB_V22_SnapshotCell;

typedef struct CSB_V22_SceneSnapshot {
    int level;
    int party_x;
    int party_y;
    int party_direction;
    CSB_V22_SnapshotCell cells[CSB_V22_SCENE_SNAPSHOT_CELLS];
} CSB_V22_SceneSnapshot;

/* Read-only; leaves output untouched on a missing or invalid source square. */
int csb_v22_scene_snapshot_build(CSB_V22_ReadSquare read_square,
                                  void *context, int level, int party_x,
                                  int party_y, int party_direction,
                                  CSB_V22_SceneSnapshot *output);

/* Supplies optional source DOOR.Vertical for moving-door geometry. */
int csb_v22_scene_snapshot_build_with_doors(
    CSB_V22_ReadSquare read_square, CSB_V22_ReadDoorVertical read_vertical,
    void *context, int level, int party_x, int party_y, int party_direction,
    CSB_V22_SceneSnapshot *output);

#endif
