#ifndef DM2_TEST_ALLOW_KIND_H
#define DM2_TEST_ALLOW_KIND_H

#include "dm2_v1_dungeon_loader.h"

/* A creature that moves on a level whose list lacks its kind is deleted
 * (SKULLWIN/c_moverec.cpp:520-540).  Tests that turn a creature into another
 * kind put that kind first in the level's list, which follows its tiles. */
static void dm2_test_allow_kind(DM2_V1_DungeonData *dungeon, int map, int type)
{
    const int base = dungeon->raw_map_data_base + dungeon->level_offsets[map] +
        dungeon->level_widths[map] * dungeon->level_heights[map];
    if (base > 0 && base < dungeon->raw_size)
        dungeon->raw_data[base] = (uint8_t)type;
}

#endif
