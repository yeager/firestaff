#ifndef THERON_V1_SCENE_VISIBILITY_TARGET_H
#define THERON_V1_SCENE_VISIBILITY_TARGET_H

#include "theron_v1_rng_source.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct { uint32_t tag; } TheronV1SceneVisibilityTargetSource;
typedef struct {
    uint8_t scratch_32, scratch_33, scratch_c4, direction_2877;
    uint8_t returned_a;
    bool wrote_32_33, wrote_c4;
} TheronV1SceneVisibilityTarget;

bool theron_v1_scene_visibility_target_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityTargetSource *out);

/* Project the $6C:CC2B call from $C7FF. Coordinates are the live $45/$46
 * and incoming X/Y. Supply the previous $32/$33/$C4 and source RNG state.
 * Decimal mode and an unsuccessful four-direction search are unsupported.
 * On failure neither rng nor out changes. This does not execute rendering. */
bool theron_v1_scene_visibility_target(
    const TheronV1SceneVisibilityTargetSource *source,
    uint8_t view_x,uint8_t view_y,uint8_t x,uint8_t y,
    uint8_t scratch_32,uint8_t scratch_33,uint8_t scratch_c4,
    bool decimal_mode,Theron_V1_RngState *rng,
    TheronV1SceneVisibilityTarget *out);

#endif
