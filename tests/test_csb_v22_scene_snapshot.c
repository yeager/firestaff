#include "csb_v22_scene_snapshot.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct TestMap {
    int calls;
    int fail_at;
    int vertical;
} TestMap;

static int read_square(void *context, int level, int x, int y)
{
    TestMap *map = (TestMap *)context;
    ++map->calls;
    if (level != 2 || map->calls == map->fail_at) return -1;
    if (x == 8 && y == 7) return (4 << 5) | 3;
    return 1 << 5;
}

static int read_door_vertical(void *context, int level, int x, int y)
{
    TestMap *map = (TestMap *)context;
    return level == 2 && x == 8 && y == 7 ? map->vertical : -1;
}

int main(void)
{
    TestMap map = {0, 0, 1};
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneSnapshot before;
    memset(&snapshot, 0x5a, sizeof(snapshot));
    assert(csb_v22_scene_snapshot_build(read_square, &map, 2, 10, 10,
                                         0, &snapshot));
    assert(map.calls == 19);
    assert(snapshot.cells[14].map_x == 8 && snapshot.cells[14].map_y == 7);
    assert(snapshot.cells[14].square_type == 4);
    assert(snapshot.cells[14].door_state == 3);
    assert(snapshot.cells[14].door_vertical == -1);
    assert(snapshot.cells[0].door_state == -1);
    assert(csb_v22_scene_snapshot_build_with_doors(
        read_square, read_door_vertical, &map, 2, 10, 10, 0,
        &snapshot));
    assert(snapshot.cells[14].door_vertical == 1);
    before = snapshot;
    map.vertical = 2;
    assert(!csb_v22_scene_snapshot_build_with_doors(
        read_square, read_door_vertical, &map, 2, 10, 10, 0,
        &snapshot));
    assert(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
    map.vertical = 1;
    map.calls = 0;
    map.fail_at = 9;
    assert(!csb_v22_scene_snapshot_build(read_square, &map, 2, 10, 10,
                                          0, &snapshot));
    assert(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
    assert(!csb_v22_scene_snapshot_build(read_square, &map, 2, 10, 10,
                                          4, &snapshot));
    puts("csb_v22_scene_snapshot: source cells and atomic rejection passed");
    return 0;
}
