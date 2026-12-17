#ifndef THERON_V1_SCENE_COLLISION_PROBE_H
#define THERON_V1_SCENE_COLLISION_PROBE_H
#include "theron_v1_scene_pose_owner.h"

typedef struct {
    TheronV1ScenePoseOwnerSource owner;
    uint32_t tag;
} TheronV1SceneCollisionProbeSource;

typedef struct {
    uint16_t handle_0036, pointer_003a;
    uint8_t mpr3;
} TheronV1SceneCollisionProbeLive;

typedef struct {
    TheronV1SceneCollisionProbeLive live;
    unsigned followed;
    uint8_t returned_a;
} TheronV1SceneCollisionProbeResult;

bool theron_v1_scene_collision_probe_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCollisionProbeSource *);
/* $5D5C/$5D5E -> banked $EACC after the caller-owned $5034 return.
 * Walk the live $5179/$5142 links until type 4 or $FFFE. Returns the
 * source A and partial scratch/mapping state. Cycles, missing banks,
 * out-of-window records and more than 64 links are unsupported.
 * Views must remain stable during the call. Failure leaves out unchanged.
 * The caller owns $5034, other scratch effects, mapping application and
 * the continuation's returned A. */
bool theron_v1_scene_collision_probe(const TheronV1SceneCollisionProbeSource *,
    uint8_t base_0000,const TheronV1SceneCollisionProbeLive *,
    TheronV1SceneGroundBankView,void *,TheronV1SceneCollisionProbeResult *);
#endif
