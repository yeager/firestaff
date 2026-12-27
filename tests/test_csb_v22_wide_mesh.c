#include "csb_v22_wide_mesh.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int corridor(void *context, int level, int x, int y)
{
    (void)context; (void)level; (void)x; (void)y;
    return 32;
}

static int bad_door(void *context, int level, int x, int y)
{
    (void)context; (void)level; (void)x; (void)y;
    return -1;
}

int main(void)
{
    CSB_V22_WideCells cells;
    CSB_V22_WideMesh mesh, previous;
    assert(csb_v22_wide_cells_build(corridor, NULL, 0, 10, 10, 0, 32, 9, &cells));
    assert(csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh));
    assert(mesh.quad_count == 186);
    for (int i = 0; i < mesh.quad_count; ++i) {
        assert(mesh.quads[i].source_square == i / 2);
        assert(mesh.quads[i].surface == (i % 2 ? CSB_V22_MESH_CEILING : CSB_V22_MESH_FLOOR));
    }
    previous = mesh;
    cells.cells[92].raw_square = 128 | 1;
    assert(!csb_v22_wide_mesh_build(&cells, 0, 0, bad_door, bad_door, NULL, &mesh));
    assert(!memcmp(&mesh, &previous, sizeof(mesh)));
    cells.cells[92].raw_square = 128 | 4;
    assert(!csb_v22_wide_mesh_build(&cells, 0, 0, NULL, bad_door, NULL, &mesh));
    assert(!memcmp(&mesh, &previous, sizeof(mesh)));
    cells.cells[92].raw_square = 160 | 12;
    assert(csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh));
    assert(mesh.quad_count == 186);
    for (int i = 0; i < mesh.quad_count; ++i)
        assert(mesh.quads[i].surface != CSB_V22_MESH_TELEPORTER_FIELD);
    puts("Wide mesh: bounded corridors, door failures, atomicity and field exclusion passed");
    return 0;
}
