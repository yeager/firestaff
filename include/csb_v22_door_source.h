#ifndef FIRESTAFF_CSB_V22_DOOR_SOURCE_H
#define FIRESTAFF_CSB_V22_DOOR_SOURCE_H

#include "csb_v1_dungeon_loader_pc34_compat.h"

/* Adapter for CSB_V22_ReadDoorVertical. Returns -1 on missing or malformed
 * source metadata; neither gameplay nor the dungeon record is modified. */
int csb_v22_door_vertical_from_dungeon(void *context,
                                       int level, int x, int y);

#endif
