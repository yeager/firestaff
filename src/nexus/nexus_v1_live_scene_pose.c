#include "nexus_v1_live_scene_pose.h"
#include <limits.h>

static int32_t signed_word(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(4294967296));
}

int nexus_v1_live_scene_pose(const Nexus_V1_SceneCamera *previous,
                             const int32_t entity_position[3],
                             const uint16_t entity_angles[3],
                             int32_t height_offset, int16_t vertical_step,
                             Nexus_V1_SceneCamera *output)
{
    Nexus_V1_SceneCamera result;
    unsigned i;
    if (!previous || !entity_position || !entity_angles || !output) return 0;
    result = *previous;
    for (i = 0; i < 3; ++i) {
        result.origin_translation[i] = entity_position[i];
        result.angles[i] = entity_angles[i];
    }
    /* SH-2 long additions wrap; the signed word is shifted left three. */
    result.origin_translation[1] = signed_word(
        (uint32_t)entity_position[1] + (uint32_t)height_offset +
        (uint32_t)((int32_t)vertical_step * 8));
    result.order = 0;
    *output = result;
    return 1;
}
