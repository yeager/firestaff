#include "nexus_v1_scene_face_gather.h"

int nexus_v1_scene_face_gather(const Nexus_V1_DgnStructure3Face *face,
                               const uint16_t (*screen)[2], size_t vertex_count,
                               uint32_t output[4])
{
    uint32_t words[4];
    unsigned i;
    if (!face || !screen || !output) return 0;
    for (i = 0; i < 4; ++i) {
        size_t index = face->vertex_indexes[i];
        if (index >= vertex_count) return 0;
        words[i] = ((uint32_t)screen[index][0] << 16) | screen[index][1];
    }
    for (i = 0; i < 4; ++i) output[i] = words[i];
    return 1;
}
