#include "csb_v22_wide_draw_packet.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int wall(void *context, int level, int x, int y)
{
    (void)context; (void)level; (void)x; (void)y;
    return 0;
}

int main(void)
{
    static CSB_V22_WideCells cells;
    static CSB_V22_WideMesh mesh;
    static CSB_V22_WideDrawPacket packet, before;
    static CSB_V22_SceneMesh narrow;
    static CSB_V22_DrawPacket reference;
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    memset(rects, 0, sizeof(rects));
    for (int i = 0; i < CSB_V22_F31_SURFACE_COUNT; ++i) {
        rects[i].width = rects[i].height = 16;
        rects[i].u0 = rects[i].v0 = 0.1f;
        rects[i].u1 = rects[i].v1 = 0.9f;
    }
    assert(csb_v22_wide_cells_build(wall, NULL, 0, 10, 10, 0, 32, 9, &cells));
    assert(csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh));
    assert(csb_v22_wide_draw_packet_build(&mesh, rects, &packet));
    /* D4 retains horizontal surfaces but omits wall faces at the
     * source horizon. An all-wall fixture has no D4 quads. */
    int wall_cells = 0;
    for (int i = 0; i < cells.count; ++i)
        wall_cells += cells.cells[i].depth < 4;
    assert(packet.vertex_count == wall_cells * 4 * 6 &&
           packet.wall_count == wall_cells * 4);
    narrow.quad_count = 19 * 4;
    memcpy(narrow.quads, mesh.quads, (size_t)narrow.quad_count * sizeof(narrow.quads[0]));
    assert(csb_v22_draw_packet_build(&narrow, rects, &reference));
    assert(reference.vertex_count == 19 * 4 * 6 && reference.wall_count == 19 * 4);
    assert(!memcmp(packet.vertices, reference.vertices,
                   (size_t)reference.vertex_count * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float)));
    assert(!memcmp(packet.walls, reference.walls,
                   (size_t)reference.wall_count * sizeof(reference.walls[0])));

    /* A masked panel repeated in different batches has one shadow entry. */
    mesh.quad_count = 2;
    mesh.quads[0] = narrow.quads[0];
    mesh.quads[0].surface = CSB_V22_MESH_DOOR;
    mesh.quads[0].door_set = 0;
    mesh.quads[0].source_square = 0;
    mesh.quads[1] = mesh.quads[0];
    mesh.quads[1].source_square = 19;
    assert(csb_v22_wide_draw_packet_build(&mesh, rects, &packet));
    assert(packet.vertex_count == 12 && packet.wall_count == 1 && packet.walls[0].masked);
    before = packet;
    mesh.quads[1].source_square = -1;
    assert(!csb_v22_wide_draw_packet_build(&mesh, rects, &packet));
    assert(!memcmp(&before, &packet, sizeof(packet)));
    mesh.quads[1].source_square = 19;
    mesh.quads[1].vertices[0].u = -1;
    assert(!csb_v22_wide_draw_packet_build(&mesh, rects, &packet));
    assert(!memcmp(&before, &packet, sizeof(packet)));
    puts("CSB wide draw packet: batch equivalence, capacity and masked shadows passed");
    return 0;
}
