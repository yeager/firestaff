#ifndef THERON_V1_SCENE_VISIBILITY_WALK_H
#define THERON_V1_SCENE_VISIBILITY_WALK_H

#include "theron_v1_scene_visibility_descriptor.h"
#include "theron_v1_scene_visibility_follow.h"

typedef struct {
    uint32_t tag;
    TheronV1SceneVisibilityDescriptorSource descriptor;
    TheronV1SceneVisibilityFollowSource follow;
} TheronV1SceneVisibilityWalkSource;

typedef struct {
    uint16_t handle, saved_handle;
    unsigned steps;
    uint8_t mpr3;
    bool saved_valid, mapping_valid, descriptor_valid, follow_valid;
    TheronV1SceneVisibilityResolved descriptor;
    TheronV1SceneVisibilityFollow follow;
} TheronV1SceneVisibilityWalk;

typedef enum {
    THERON_VIS_WALK_INVALID = -1,
    THERON_VIS_WALK_FINISH,
    THERON_VIS_WALK_TRAMPOLINE,
    THERON_VIS_WALK_YIELD
} TheronV1SceneVisibilityWalkRoute;

bool theron_v1_scene_visibility_walk_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityWalkSource *out);

/* Walk $C861, $C87B and $C8C0 using stable caller-owned live bank views.
 * A trampoline result stops before $45DD. FINISH stops at $C8CC.
 * YIELD supplies the next handle after max_steps decisions. The caller
 * retains CPU scratch, interrupt timing and any earlier mapping on resume.
 * Failure leaves out unchanged. */
TheronV1SceneVisibilityWalkRoute theron_v1_scene_visibility_walk(
    const TheronV1SceneVisibilityWalkSource *source,uint16_t handle,uint8_t base,
    const uint8_t masks[4],uint8_t ad,uint8_t bb,uint8_t b9,uint8_t ba,uint8_t b8,
    TheronV1SceneGroundBankView view,void *context,unsigned max_steps,
    TheronV1SceneVisibilityWalk *out);
#endif
