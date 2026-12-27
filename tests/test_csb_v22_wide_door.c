#include "csb_v22_wide_door.h"

#include <assert.h>
#include <math.h>
#include <string.h>

typedef struct DoorInfo { int vertical, set, calls_v, calls_s; } DoorInfo;

static int vertical(void *context, int level, int x, int y)
{
    DoorInfo *d = context;
    assert(level == 2 && x == 12 && y == 13);
    ++d->calls_v; return d->vertical;
}

static int door_set(void *context, int level, int x, int y)
{
    DoorInfo *d = context;
    assert(level == 2 && x == 12 && y == 13);
    ++d->calls_s; return d->set;
}

int main(void)
{
    CSB_V22_WideCells cells = {0};
    CSB_V22_WideDoor door, old;
    DoorInfo info = {0, 3, 0, 0};
    cells.count = 1;
    cells.cells[0] = (CSB_V22_WideCell){2, 3, 12, 13, 0};
    for (int direction = 0; direction < 4; ++direction)
        for (int side = 0; side < 2; ++side)
            for (int split = 0; split < 2; ++split)
                for (int state = 0; state <= 5; ++state) {
                    cells.cells[0].raw_square = 0x80 | (side << 3) | state;
                    info.vertical = split;
                    info.calls_v = info.calls_s = 0;
                    assert(csb_v22_wide_door_build(&cells, 0, 2, direction,
                        vertical, door_set, &info, &door));
                    assert(door.cell_index == 0 && door.map_x == 12 && door.map_y == 13);
                    assert(door.state == state);
                    assert(info.calls_v == (state >= 1 && state <= 3));
                    assert(info.calls_s == (state != 0));
                    assert(door.door_set == (state ? 3 : -1));
                    assert(door.quad_count == (state == 0 ? 0 :
                        (state < 4 && split == 0 ? 12 : 6)));
                    for (int q = 0; q < door.quad_count; ++q) {
                        const CSB_V22_MeshQuad *quad = &door.quads[q];
                        assert(quad->source_square == 0 && quad->door_set == 3);
                        assert(quad->surface == (state == 5 ?
                            CSB_V22_MESH_DOOR_DESTROYED : CSB_V22_MESH_DOOR));
                        assert(quad->door_shadow_skip >= 0 && quad->door_shadow_skip <= 2);
                        for (int v = 0; v < 4; ++v)
                            assert(isfinite(quad->vertices[v].x) &&
                                   isfinite(quad->vertices[v].y) &&
                                   isfinite(quad->vertices[v].z));
                    }
                }
    old = door;
    cells.cells[0].raw_square = 0x86;
    assert(!csb_v22_wide_door_build(&cells, 0, 2, 0, vertical, door_set, &info, &door));
    cells.cells[0].raw_square = 0x81;
    info.vertical = -1;
    assert(!csb_v22_wide_door_build(&cells, 0, 2, 0, vertical, door_set, &info, &door));
    info.vertical = 1; info.set = 4;
    assert(!csb_v22_wide_door_build(&cells, 0, 2, 0, vertical, door_set, &info, &door));
    cells.cells[0].raw_square = 0x20;
    assert(!csb_v22_wide_door_build(&cells, 0, 2, 0, vertical, door_set, &info, &door));
    assert(!memcmp(&old, &door, sizeof(old)));
    cells.cells[0].raw_square = 0x80;
    assert(csb_v22_wide_door_build(&cells, 0, 2, 0, NULL, NULL, NULL, &door));
    assert(!door.quad_count);
    return 0;
}
