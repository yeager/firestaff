#ifndef THERON_V1_SCENE_VISIBILITY_ADJACENT_H
#define THERON_V1_SCENE_VISIBILITY_ADJACENT_H

#include "theron_v1_scene_visibility.h"

typedef struct {
    uint32_t tag;
    TheronV1SceneVisibilitySource visibility;
    uint8_t defaults[2];
} TheronV1SceneVisibilityAdjacentSource;

typedef struct {
    uint8_t view_x_45, view_y_46, a, x, y;
    uint16_t logical_target;
} TheronV1SceneVisibilityAdjacentCall;

typedef struct {
    uint8_t ab, ac, aa, b2[4], ae[4];
} TheronV1SceneVisibilityAdjacentMasks;

bool theron_v1_scene_visibility_adjacent_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityAdjacentSource *out);

/* Enter through the existing $C7D4 neighbor gate. On success describes
 * $C7F4's stores and arguments immediately before the $45DD/$45E3 call.
 * The target owns its effects and return value. Failure leaves out unchanged. */
bool theron_v1_scene_visibility_adjacent_call(
    const TheronV1SceneVisibilityAdjacentSource *source,uint8_t ba,uint8_t b8,
    uint8_t b6,uint8_t b7,TheronV1SceneVisibilityAdjacentCall *out);

/* Enter at $C802 after the external target returns. Supply live post-call
 * $AA and $AE..$B1. Only return values 0..3 are supported because $C814
 * indexes $AE directly with the unmasked return value. Stops at $C852.
 * Failure leaves out unchanged. */
bool theron_v1_scene_visibility_adjacent_masks(
    const TheronV1SceneVisibilityAdjacentSource *source,uint8_t returned_a,
    uint8_t aa,const uint8_t ae[4],TheronV1SceneVisibilityAdjacentMasks *out);
#endif
