#ifndef THERON_V1_SCENE_POSE_H
#define THERON_V1_SCENE_POSE_H

#include "theron_v1_world.h"
#include <stdbool.h>

typedef struct {
    uint8_t stage, x, y, direction, back_direction;
    bool has_back_direction;
    uint16_t ground_ref, ground_ordinal;
} TheronV1ScenePoseProbe;

/* Project the current party pose into the bounded JP $CBC4/$CC1D
 * coordinate lookup. The caller owns stage selection and must bind the
 * world to the supplied authenticated media identity. Only stages 0 and 1
 * are covered. No scene dispatch, raster or palette ownership is implied. */
bool theron_v1_scene_pose_probe_jp(const Theron_V1_World *world,
    const char *authenticated_md5, uint8_t stage, TheronV1ScenePoseProbe *out);

#endif
