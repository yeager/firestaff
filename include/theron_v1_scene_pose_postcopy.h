#ifndef THERON_V1_SCENE_POSE_POSTCOPY_H
#define THERON_V1_SCENE_POSE_POSTCOPY_H

#include "theron_v1_scene_record_pose.h"

typedef struct {
    TheronV1SceneRecordPoseSource record;
    uint32_t tag;
} TheronV1ScenePosePostcopySource;

/* Authenticate the regional copy gate and $C2B6..$C2C5 dispatch. */
bool theron_v1_scene_pose_postcopy_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePosePostcopySource *out);

typedef struct {
    TheronV1SceneRecordPoseAfterCalls copy;
    /* Live after the caller has executed $C72F/$539D. */
    uint8_t bank_ae, status_a5, base_0000;
    bool decimal_mode;
} TheronV1ScenePosePostcopyLive;

typedef enum {
    THERON_POSE_POSTCOPY_INVALID=-1,
    THERON_POSE_POSTCOPY_SKIP_C2DC,
    THERON_POSE_POSTCOPY_CALL_C70C,
    THERON_POSE_POSTCOPY_CONTINUE_C2C4
} TheronV1ScenePosePostcopyRoute;

typedef struct {
    /* Valid only on the two copied routes. */
    TheronV1SceneRecordPoseXY xy;
    uint8_t mpr3;
    /* Valid only for CALL_C70C. */
    uint8_t call_argument;
} TheronV1ScenePosePostcopyResult;

/* Enter after $C72F/$539D. $C2A3 tests live $BA/$BB, then $C2AF
 * copies live $B4/$B5 to $2040/$2041. $C2B6 remaps MPR3 using
 * $AE+$00, and $C2BB tests $A5. CALL_C70C requests the external
 * call with A=$11. The caller owns the call, actual stores and mapping,
 * and all subsequent work. On SKIP the source branches to $C2DC.
 * Inputs on the copied path require $00=$68 and binary arithmetic.
 * INVALID leaves out unchanged. */
TheronV1ScenePosePostcopyRoute theron_v1_scene_pose_postcopy(
    const TheronV1ScenePosePostcopySource *source,
    const TheronV1ScenePosePostcopyLive *live,
    TheronV1ScenePosePostcopyResult *out);

#endif
