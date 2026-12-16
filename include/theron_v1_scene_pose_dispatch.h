#ifndef THERON_V1_SCENE_POSE_DISPATCH_H
#define THERON_V1_SCENE_POSE_DISPATCH_H

#include "theron_v1_scene_pose_postcopy.h"
#include "theron_v1_scene_pose_continue.h"
#include "theron_v1_scene_ground_chain.h"

typedef struct {
    TheronV1ScenePosePostcopySource postcopy;
    TheronV1ScenePoseContinueSource continuation;
    uint32_t tag;
} TheronV1ScenePoseDispatchSource;

bool theron_v1_scene_pose_dispatch_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePoseDispatchSource *);

typedef struct {
    /* Live at $C2C4, after $C70C if it was called. */
    uint16_t pointer_3a;
    uint8_t mpr3, active_count_da, base_0000;
    bool decimal_mode;
    TheronV1ScenePoseDirections directions;
} TheronV1ScenePoseDirectionLive;

typedef enum {
    THERON_POSE_DISPATCH_INVALID=-1,
    THERON_POSE_DISPATCH_SKIP_C2DC,
    THERON_POSE_DISPATCH_CALL_C70C,
    THERON_POSE_DISPATCH_DRAW
} TheronV1ScenePoseDispatchRoute;

typedef struct {
    /* Post-copy fields are valid on CALL and DRAW. */
    TheronV1ScenePosePostcopyResult postcopy;
    /* Valid only for DRAW. Apply directions before the far call. */
    TheronV1ScenePoseDirections directions;
    uint16_t draw_target;
} TheronV1ScenePoseDispatchResult;

/* Enter after $C72F/$539D. Compose the copy gate and MPR3 remap with
 * $C2C4 direction preparation when no $C70C call is requested. The
 * direction input supplies live $3A, $DA and direction state. Its mpr3
 * is ignored on this path because the source remaps MPR3 first. CALL
 * requests $C70C with postcopy.call_argument. Apply the copy and remap,
 * execute the external call, then use resume with fresh live inputs.
 * DRAW requests the far call in bank $6A at draw_target. No stores or
 * calls are performed. INVALID leaves out unchanged. */
TheronV1ScenePoseDispatchRoute theron_v1_scene_pose_dispatch(
    const TheronV1ScenePoseDispatchSource *,
    const TheronV1ScenePosePostcopyLive *,
    const TheronV1ScenePoseDirectionLive *,
    TheronV1SceneGroundBankView,void *,TheronV1ScenePoseDispatchResult *out);

/* Enter at $C2C4 only after the caller has executed $C70C. All inputs,
 * including MPR3 and $3A, are live after that call. Only the direction
 * fields of out are returned. The callback exposes the mapped bank.
 * Invalid pointers, missing banks and unsupported direction states are
 * rejected without changing out. */
bool theron_v1_scene_pose_dispatch_resume(
    const TheronV1ScenePoseDispatchSource *,
    const TheronV1ScenePoseDirectionLive *,
    TheronV1SceneGroundBankView,void *,TheronV1ScenePoseDispatchResult *out);

#endif
