#include "csb_v22_actor_packet.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    CSB_V22_ActorPacket *packet = calloc(1, sizeof(*packet));
    float bounds[5];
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
    assert(csb_v22_actor_shadow_bounds(packet, bounds));
    assert(fabsf(bounds[4] - 0.4f) < 0.0001f);
    assert(fabsf(bounds[3] - 0.2f) < 0.0001f);
    packet->vertices[1] = packet->vertices[9] = -1.0f;
    assert(!csb_v22_actor_contact_bounds(packet, bounds));
    assert(!csb_v22_actor_shadow_bounds(packet, bounds));
    packet->vertices[17] = NAN;
    assert(!csb_v22_actor_contact_bounds(packet, bounds));
    assert(!csb_v22_actor_shadow_bounds(packet, bounds));
    free(packet);
    puts("CSB actor contact bounds passed");
    return 0;
}
