#ifndef THERON_V1_SCENE_POSE_US_H
#define THERON_V1_SCENE_POSE_US_H

#include "theron_v1_scene_pose.h"

/* US $CBD7/$CC30 projection. The caller owns stage selection and binds
 * the world to the supplied authenticated US identity. Stages 0 and 1
 * return initial ground references without resolving their object chains. */
bool theron_v1_scene_pose_probe_us(const Theron_V1_World *world,
    const char *authenticated_md5, uint8_t stage, TheronV1ScenePoseProbe *out);

#endif
