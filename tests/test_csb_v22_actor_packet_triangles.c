#include "csb_v22_actor_packet.h"

#include <assert.h>
#include <math.h>
#include <string.h>

int main(void)
{
    CSB_V22_MummyMesh mesh;
    CSB_V22_ActorPacket packet;
    memset(&mesh, 0, sizeof(mesh));
    mesh.quad_count = 2;
    for (int q = 0; q < 2; ++q) mesh.quads[q].normal[2] = 1;
    mesh.quads[0].vertices[1].x = 1;
    mesh.quads[0].vertices[2].x = 1;
    mesh.quads[0].vertices[2].y = 1;
    mesh.quads[0].vertices[3] = mesh.quads[0].vertices[2];
    mesh.quads[1].vertices[1].x = 1;
    mesh.quads[1].vertices[2].x = 1;
    mesh.quads[1].vertices[2].y = 1;
    mesh.quads[1].vertices[3].y = 1;
    assert(csb_v22_actor_packet_from_mummy(&mesh, 0, 0, &packet));
    assert(packet.vertex_count == 9);
    assert(packet.vertices[3*8] == 0 && packet.vertices[3*8+1] == 0);
    mesh.quads[0].vertices[3].u = NAN;
    assert(!csb_v22_actor_packet_from_mummy(&mesh, 0, 0, &packet));
    return 0;
}
