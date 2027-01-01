#include "csb_v22_wide_mesh.h"

#include <assert.h>
#include <stdio.h>
#include <math.h>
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

/* The ceiling of the party's row goes on behind it. Take those quads out
 * and return their number, so that the rest can be compared by square. */
static int take_ceiling_behind(CSB_V22_WideMesh *mesh)
{
    int kept = 0, taken = 0;
    for (int i = 0; i < mesh->quad_count; ++i) {
        const CSB_V22_MeshQuad q = mesh->quads[i];
        float z = 0;
        for (int v = 0; v < 4; ++v) z += q.vertices[v].z;
        if (q.surface == CSB_V22_MESH_CEILING && z == 4.0f) ++taken;
        else mesh->quads[kept++] = q;
    }
    mesh->quad_count = kept;
    return taken;
}

int main(void)
{
    CSB_V22_WideCells cells;
    CSB_V22_WideMesh mesh, previous;
    assert(csb_v22_wide_cells_build(corridor, NULL, 0, 10, 10, 0, 32, 9, &cells));
    int row = 0;
    for (int i = 0; i < cells.count; ++i) row += cells.cells[i].depth == 0;
    assert(row > 1);
    assert(csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh));
    assert(take_ceiling_behind(&mesh) == row);
    assert(mesh.quad_count == 186);
    for (int i = 0; i < mesh.quad_count; ++i) {
        assert(mesh.quads[i].source_square == i / 2);
        assert(mesh.quads[i].surface == (i % 2 ? CSB_V22_MESH_CEILING : CSB_V22_MESH_FLOOR));
    }
    /* D4 retains only horizontal surfaces even for a closed door. */
    cells.cells[92].raw_square = 128 | 1;
    assert(csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh));
    assert(take_ceiling_behind(&mesh) == row);
    assert(mesh.quad_count == 186);
    for (int i = 0; i < mesh.quad_count; ++i)
        if (mesh.quads[i].source_square == 92)
            assert(mesh.quads[i].surface == CSB_V22_MESH_FLOOR ||
                   mesh.quads[i].surface == CSB_V22_MESH_CEILING);
    cells.cells[92].raw_square = 32;
    previous = mesh;
    /* D4 intentionally omits door geometry. Exercise door validation
     * at D3, where the source still draws the panel. */
    int door_cell = -1;
    for (int i = 0; i < cells.count; ++i)
        if (cells.cells[i].depth == 3 && cells.cells[i].lateral == 0)
            door_cell = i;
    assert(door_cell >= 0);
    cells.cells[door_cell].raw_square = 128 | 1;
    assert(!csb_v22_wide_mesh_build(&cells, 0, 0, bad_door, bad_door, NULL, &mesh));
    assert(!memcmp(&mesh, &previous, sizeof(mesh)));
    cells.cells[door_cell].raw_square = 128 | 4;
    assert(!csb_v22_wide_mesh_build(&cells, 0, 0, NULL, bad_door, NULL, &mesh));
    assert(!memcmp(&mesh, &previous, sizeof(mesh)));
    cells.cells[door_cell].raw_square = 160 | 12;
    assert(csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh));
    assert(take_ceiling_behind(&mesh) == row);
    assert(mesh.quad_count == 186);
    for (int i = 0; i < mesh.quad_count; ++i)
        assert(mesh.quads[i].surface != CSB_V22_MESH_TELEPORTER_FIELD);
    /* Entering an imaginary wall is legal. Only the occupied cell loses
     * enclosing faces; adjacent closed fake walls retain their geometry. */
    /* An open pit above turns the ceiling into a rim and a shaft (F0112). */
    cells.cells[door_cell].raw_square = 32;
    cells.cells[door_cell].ceiling_pit = 1;
    assert(csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh));
    assert(take_ceiling_behind(&mesh) == row);
    assert(mesh.quad_count == 186 + 7);
    int rims = 0, shafts = 0;
    for (int i = 0; i < mesh.quad_count; ++i) {
        const CSB_V22_MeshQuad *q = &mesh.quads[i];
        if (q->source_square != door_cell) continue;
        if (q->surface == CSB_V22_MESH_CEILING) {
            /* No part of the rim covers the opening. */
            float x = 0, z = 0;
            for (int v = 0; v < 4; ++v) {
                assert(q->vertices[v].y == 1.0f);
                x += q->vertices[v].x / 4; z += (q->vertices[v].z + 3.0f) / 4;
            }
            assert(fabsf(x) > 0.43f || fabsf(z) > 0.43f);
            ++rims;
        }
        if (q->surface == CSB_V22_MESH_PIT_SHAFT) {
            assert(q->vertices[0].y == 1.0f && q->vertices[2].y == 2.0f);
            ++shafts;
        }
    }
    assert(rims == 4 && shafts == 4);
    cells.cells[door_cell].ceiling_pit = 0;
    cells.cells[92].raw_square = 32;
    int center=-1, other=-1;
    for (int i=0;i<cells.count;++i) {
        if (!cells.cells[i].depth && !cells.cells[i].lateral) center=i;
        if (cells.cells[i].depth==1 && !cells.cells[i].lateral) other=i;
    }
    assert(center>=0 && other>=0);
    cells.cells[center].raw_square=0xc1;
    cells.cells[other].raw_square=0xc1;
    assert(csb_v22_wide_mesh_build(&cells,0,0,NULL,NULL,NULL,&mesh));
    (void)take_ceiling_behind(&mesh);
    int center_count=0,other_walls=0;
    for (int i=0;i<mesh.quad_count;++i) {
        const CSB_V22_MeshQuad *q=&mesh.quads[i];
        if (q->source_square==center) {
            assert(q->surface==CSB_V22_MESH_FLOOR || q->surface==CSB_V22_MESH_CEILING);
            ++center_count;
        }
        if (q->source_square==other && q->surface==CSB_V22_MESH_WALL) ++other_walls;
    }
    assert(center_count==2 && other_walls==4 && cells.cells[center].raw_square==0xc1);
    /* A wall beside the party goes on behind it. Two squares away it shows
     * its front face. */
    for (int lateral=1;lateral<3;++lateral) {
        assert(csb_v22_wide_cells_build(corridor,NULL,0,10,10,0,32,9,&cells));
        for (int i=0;i<cells.count;++i)
            if (!cells.cells[i].depth && cells.cells[i].lateral==lateral)
                cells.cells[i].raw_square=0;
        assert(csb_v22_wide_mesh_build(&cells,0,0,NULL,NULL,NULL,&mesh));
        int front=0,back_wall=0;
        for (int i=0;i<mesh.quad_count;++i) {
            const CSB_V22_MeshQuad *q=&mesh.quads[i];
            if (q->surface!=CSB_V22_MESH_WALL) continue;
            if (q->normal[2]>0.5f) ++front;
            if (q->normal[0]<-0.5f && q->vertices[0].z+q->vertices[1].z>1.5f) {
                assert(q->vertices[0].x==0.5f);
                ++back_wall;
            }
        }
        assert(front==(lateral==2) && back_wall==(lateral==1));
    }
    puts("Wide mesh: bounded corridors, door failures, atomicity and field exclusion passed");
    return 0;
}
