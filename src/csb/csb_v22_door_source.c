#include "csb_v22_door_source.h"

int csb_v22_door_vertical_from_dungeon(void *context,
                                       int level, int x, int y)
{
    const CSB_V1_DungeonData *dungeon =
        (const CSB_V1_DungeonData *)context;
    const uint8_t *record;
    int raw, thing, type, size;
    uint16_t door_word;
    if (!dungeon) return -1;
    raw = csb_v1_dungeon_get_raw_square(dungeon, level, x, y);
    if (raw < 0 || (raw >> 5) != 4) return -1;
    thing = csb_v1_dungeon_get_first_thing(dungeon, level, x, y);
    if (thing < 0 || thing == 0xfffe || thing == 0xffff) return -1;
    record = csb_v1_dungeon_get_thing_record(
        dungeon, (uint16_t)thing, &type, NULL, &size);
    if (!record || type != 0 || size < 4) return -1;
    /* ReDMCSB DEFS.H DOOR:1123-1135 has Vertical at bit 5 for F31;
     * DUNVIEW.C F0111:4307-4311 selects vertical or split panels. */
    door_word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
    return (door_word & 0x0020u) != 0;
}
