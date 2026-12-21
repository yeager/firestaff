#ifndef NEXUS_V1_FLOOR_TEXTURE_PROJECT_H
#define NEXUS_V1_FLOOR_TEXTURE_PROJECT_H

#include "nexus_v1_scene_project_node.h"

/* Project the type-two texture cache using its owning scene matrix. The
 * caller supplies the authenticated temporary record and matching projection
 * state. Scratch buffers may change on failure. Material and draw admission
 * remain the caller's responsibility. */
int nexus_v1_floor_texture_project(const uint8_t temporary[24],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *buffers);

#endif
