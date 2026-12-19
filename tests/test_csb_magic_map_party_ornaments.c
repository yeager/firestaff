#include "csb_v1_runtime_pc34_compat.h"
#include <stdio.h>
#include <string.h>

typedef struct M11_CsbMagicMap {
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    int map;
} M11_CsbMagicMap;

#include "../src/engine/m11_csb_magic_map_ornaments.inc"

static int failures;

static void check(int condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", description);
        ++failures;
    }
}

int main(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile runtime;
    M11_CsbMagicMap map;
    uint8_t raw[] = {0, 2, 0, 0, 0, 35, 0, 0};
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&runtime, 0, sizeof(runtime));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_offsets[i] = i * 4;
        dungeon.level_widths[i] = dungeon.level_heights[i] = 1;
        dungeon.map_wall_ornament_count[i] = 1;
        dungeon.map_floor_ornament_count[i] = 1;
    }
    dungeon.map_floor_ornament_indices[0][0] = 7;
    dungeon.map_floor_ornament_indices[1][0] = 19;
    map.runtime = &runtime;
    map.dungeon = &dungeon;
    runtime.current_level = 0;
    map.map = 1; /* F0173 selected priest map, party tables remain loaded. */
    check(m11_csb_map_alcove(&map, 0), "m11_csb_map_alcove(&map, 0)");
    check(!m11_csb_map_fountain(&map, 0), "!m11_csb_map_fountain(&map, 0)");
    check(m11_csb_map_floor(&map, 0) == 7, "m11_csb_map_floor(&map, 0) == 7");
    runtime.current_level = 1;
    map.map = 0;
    check(!m11_csb_map_alcove(&map, 0), "!m11_csb_map_alcove(&map, 0)");
    check(m11_csb_map_fountain(&map, 0), "m11_csb_map_fountain(&map, 0)");
    check(m11_csb_map_floor(&map, 0) == 19, "m11_csb_map_floor(&map, 0) == 19");
    check(m11_csb_map_floor(&map, 1) == 0, "m11_csb_map_floor(&map, 1) == 0");
    if (failures) return 1;
    puts("CSB magic map party ornament tables: ok");
    return 0;
}
