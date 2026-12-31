#ifndef FIRESTAFF_TESTS_DM2_TEST_SHOP_GOODS_H
#define FIRESTAFF_TESTS_DM2_TEST_SHOP_GOODS_H

#include "dm2_v1_dungeon_loader.h"

/* The goods of a shop lie on a square with a type 0x30 actuator, which keeps
 * them out of sight and out of reach (SKULLWIN c_gui_vp.cpp:2905, 3299). A
 * test that only needs a large pile of original items turns it off. Returns
 * the number of actuators changed. */
static int dm2_test_show_shop_goods(const DM2_V1_DungeonData *dungeon,
                                    int map, int x, int y)
{
    int changed = 0, guard = 0;
    int thing = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (; thing >= 0 && thing != 0xfffe && guard < 256; ++guard,
         thing = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)thing)) {
        uint8_t *record;
        uint16_t word;
        if (((thing >> 10) & 15) != 3) continue;
        record = (uint8_t *)dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)thing, NULL, NULL, NULL);
        if (!record) continue;
        word = dm2_v1_dungeon_read_record_u16(dungeon, record + 2);
        if ((word & 0x7fu) != 0x30u) continue;
        /* The type is in the low byte of the little-endian DOS word. */
        record[2] = (uint8_t)(record[2] & 0x80u);
        ++changed;
    }
    return changed;
}

#endif
