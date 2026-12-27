#include "csb_v22_draw_packet.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const int family[11] = {2, 0, 1, 3, 0, 2, 4, 2, 5, 6, 7};
    CSB_V22_SceneMesh mesh;
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    CSB_V22_DrawPacket packet, before;
    int surface, vertex;
    memset(&mesh, 0, sizeof(mesh));
    memset(rects, 0, sizeof(rects));
    for (surface = 0; surface < CSB_V22_F31_SURFACE_COUNT; ++surface) {
        rects[surface].u0 = (float)surface / 16.0f;
        rects[surface].u1 = (float)(surface + 1) / 16.0f;
        rects[surface].v0 = 0.125f;
        rects[surface].v1 = 0.25f;
        rects[surface].width = 1;
        rects[surface].height = 1;
    }
    mesh.quad_count = 11;
    for (surface = 0; surface < mesh.quad_count; ++surface) {
        CSB_V22_MeshQuad *quad = &mesh.quads[surface];
        quad->surface = (CSB_V22_MeshSurface)surface;
        quad->normal[2] = 1.0f;
        for (vertex = 0; vertex < 4; ++vertex) {
            quad->vertices[vertex].x = (float)vertex;
            quad->vertices[vertex].u = vertex == 1 || vertex == 2;
            quad->vertices[vertex].v = vertex >= 2;
        }
    }
    assert(csb_v22_draw_packet_build(&mesh, rects, &packet));
    assert(packet.vertex_count == 66);
    {
        CSB_V22_MeshQuad *wall = &mesh.quads[0];
        wall->vertices[0].x = wall->vertices[3].x = 2.0f;
        wall->vertices[1].x = wall->vertices[2].x = 5.0f;
        wall->vertices[0].z = wall->vertices[1].z = -3.0f;
        wall->vertices[2].z = wall->vertices[3].z = -3.0f;
        wall->vertices[0].y = wall->vertices[1].y = 0.0f;
        wall->vertices[2].y = wall->vertices[3].y = 1.0f;
        assert(csb_v22_draw_packet_build(&mesh, rects, &packet));
        assert(packet.wall_count == 1);
        assert(packet.walls[0].bottom == 0.0f && packet.walls[0].top == 1.0f);
        assert(packet.walls[0].z0 == -3.0f && packet.walls[0].z1 == -3.0f);
        assert(fabsf(packet.walls[0].x1 - packet.walls[0].x0) == 3.0f);
    }
    for (surface = 0; surface < mesh.quad_count; ++surface) {
        const float *v = &packet.vertices[
            surface * 6 * CSB_V22_DRAW_VERTEX_FLOATS];
        assert(v[3] == rects[family[surface]].u0);
        assert(v[4] == rects[family[surface]].v0);
        assert(v[7] == 1.0f);
    }
    for (int set = 0; set < 4; ++set) {
        static const int intact[] = {3, 8, 9, 10};
        static const int destroyed[] = {7, 11, 12, 13};
        mesh.quad_count = 2;
        mesh.quads[0].surface = CSB_V22_MESH_DOOR;
        mesh.quads[1].surface = CSB_V22_MESH_DOOR_DESTROYED;
        mesh.quads[0].door_set = mesh.quads[1].door_set = set;
        assert(csb_v22_draw_packet_build(&mesh, rects, &packet));
        assert(packet.vertices[3] == rects[intact[set]].u0);
        assert(packet.vertices[6 * CSB_V22_DRAW_VERTEX_FLOATS + 3] ==
               rects[destroyed[set]].u0);
    }
    before = packet;
    mesh.quads[0].door_set = 4;
    assert(!csb_v22_draw_packet_build(&mesh, rects, &packet));
    assert(memcmp(&packet, &before, sizeof(packet)) == 0);
    mesh.quads[0].door_set = 0;
    mesh.quads[0].surface = (CSB_V22_MeshSurface)11;
    assert(!csb_v22_draw_packet_build(&mesh, rects, &packet));
    assert(memcmp(&packet, &before, sizeof(packet)) == 0);
    mesh.quads[0].surface = CSB_V22_MESH_WALL;
    rects[CSB_V22_F31_WALL_D1C_SET0].u1 = 2.0f;
    assert(!csb_v22_draw_packet_build(&mesh, rects, &packet));
    assert(memcmp(&packet, &before, sizeof(packet)) == 0);
    rects[CSB_V22_F31_WALL_D1C_SET0].u1 = 0.375f;
    rects[CSB_V22_F31_WALL_D1C_SET0].u0 = NAN;
    assert(!csb_v22_draw_packet_build(&mesh, rects, &packet));
    assert(memcmp(&packet, &before, sizeof(packet)) == 0);
    rects[CSB_V22_F31_WALL_D1C_SET0].u0 = 0.25f;
    mesh.quads[0].vertices[0].u = 2.0f;
    assert(!csb_v22_draw_packet_build(&mesh, rects, &packet));
    assert(memcmp(&packet, &before, sizeof(packet)) == 0);
    puts("csb_v22_draw_packet: all surfaces and atomic admission passed");
    return 0;
}
