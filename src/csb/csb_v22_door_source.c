#include "csb_v22_door_source.h"

static int read_door_word(const CSB_V1_DungeonData *dungeon,
                          int level, int x, int y)
{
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
    door_word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
    return door_word;
}

int csb_v22_door_vertical_from_dungeon(void *context,
                                       int level, int x, int y)
{
    int word = read_door_word((const CSB_V1_DungeonData *)context, level, x, y);
    /* ReDMCSB DEFS.H DOOR.Vertical occupies bit 5. */
    return word < 0 ? -1 : (word & 0x0020) != 0;
}

int csb_v22_door_set_from_dungeon(const CSB_V1_DungeonData *dungeon,
                                  int level, int x, int y)
{
    int word = read_door_word(dungeon, level, x, y);
    int set;
    if (word < 0 || level < 0 || level >= dungeon->level_count) return -1;
    /* F0174 copies MAP.D DoorSet0/1 and F0111 selects by DOOR.Type. */
    set = (word & 1) ? dungeon->map_door_set1[level] :
                       dungeon->map_door_set0[level];
    return set >= 0 && set < 4 ? set : -1;
}
