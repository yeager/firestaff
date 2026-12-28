#include "csb_v22_actor_packet.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    CSB_V22_ActorPacket *packet = calloc(1, sizeof(*packet));
    float bounds[5], patches[8];
    assert(packet);
    packet->vertex_count = 3;
    packet->vertices[0] = 1.0f;
    packet->vertices[2] = 2.0f;
    packet->vertices[8] = 1.04f;
    packet->vertices[10] = 2.02f;
    /* An outstretched upper limb must not enlarge the floor shadow. */
    packet->vertices[16] = 3.0f;
    packet->vertices[17] = 0.6f;
    packet->vertices[18] = 4.0f;
    assert(csb_v22_actor_contact_bounds(packet, bounds));
    assert(fabsf(bounds[0] - 1.02f) < 0.0001f);
    assert(fabsf(bounds[1] - 2.01f) < 0.0001f);
    assert(bounds[2] < 0.06f && bounds[3] < 0.04f);
    assert(csb_v22_actor_shadow_bounds(packet, bounds));
    assert(bounds[2] >= 0.025f && bounds[2] <= 0.30f);
    assert(fabsf(bounds[3] - 0.6f) < 0.0001f);
    assert(bounds[4] == 0.0f);
    packet->vertices[1] = packet->vertices[9] = 0.4f;
    assert(!csb_v22_actor_contact_bounds(packet, bounds));
    assert(!csb_v22_actor_contact_patches(packet, patches));
    assert(csb_v22_actor_shadow_bounds(packet, bounds));
    assert(fabsf(bounds[4] - 0.4f) < 0.0001f);
    assert(fabsf(bounds[3] - 0.2f) < 0.0001f);
    packet->vertices[1] = packet->vertices[9] = -1.0f;
    assert(!csb_v22_actor_contact_bounds(packet, bounds));
    assert(!csb_v22_actor_contact_patches(packet, patches));
    assert(!csb_v22_actor_shadow_bounds(packet, bounds));
    packet->vertices[17] = NAN;
    assert(!csb_v22_actor_contact_bounds(packet, bounds));
    assert(!csb_v22_actor_contact_patches(packet, patches));
    assert(!csb_v22_actor_shadow_bounds(packet, bounds));
    /* Two soles separated in depth. The upper triangle spans the gap
     * only above the contact band. */
    const float points[][3] = {
        {0,0,-0.2f}, {0,0,-0.1f}, {0.1f,0,-0.1f},
        {0,0, 0.2f}, {0,0, 0.1f}, {0.1f,0, 0.1f},
        {0,0.2f,-0.1f}, {0,0.2f,0.1f}, {0.1f,0.2f,0.1f}
    };
    packet->vertex_count = 9;
    for (int i = 0; i < 9; ++i)
        memcpy(&packet->vertices[8*i], points[i], sizeof(points[i]));
    assert(csb_v22_actor_contact_patches(packet, patches) == 2);
    assert(patches[1]+patches[3] < 0 && patches[5]-patches[7] > 0);
    /* A continuous base with no middle vertices must stay connected. */
    for (int i = 6; i < 9; ++i) packet->vertices[8*i+1] = 0;
    assert(csb_v22_actor_contact_bounds(packet, bounds));
    assert(csb_v22_actor_contact_patches(packet, patches) == 1);
    assert(!memcmp(bounds, patches, 4*sizeof(float)));
    /* A short gap inside the penumbra is not a two-foot stance. */
    packet->vertex_count = 6;
    for (int i = 0; i < 6; ++i)
        packet->vertices[8*i+2] += i < 3 ? 0.09f : -0.09f;
    assert(csb_v22_actor_contact_patches(packet, patches) == 1);
    free(packet);
    puts("CSB actor contact bounds passed");
    return 0;
}
