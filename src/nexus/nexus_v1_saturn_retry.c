#include "nexus_v1_saturn_position.h"

static uint16_t retry_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

int nexus_v1_saturn_collision_retry_call(uint32_t response,
    const uint8_t *actor, size_t actor_size, int32_t scale,
    Nexus_V1_SaturnCollisionRetryCall *output)
{
    Nexus_V1_SaturnCollisionRetryCall call;
    if (!actor || actor_size < 20 || !output ||
        !nexus_v1_saturn_collision_retry_parameters(response, actor[1],
            retry_word(actor + 16), retry_word(actor + 18), scale,
            &call.angle, &call.scale)) return 0;
    /* 06018dbc..06018dd8 loads the unsigned actor word into r7
     * and shifts it ten places for the collision probe scale. */
    call.probe_scale = (int32_t)((uint32_t)retry_word(actor + 14) << 10);
    *output = call;
    return 1;
}
