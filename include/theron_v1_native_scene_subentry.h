#ifndef THERON_V1_NATIVE_SCENE_SUBENTRY_H
#define THERON_V1_NATIVE_SCENE_SUBENTRY_H
#include "theron_v1_native_scene_far_call.h"
typedef struct {
    uint8_t caller[5], wrapper[12];
    uint16_t caller_pc, wrapper_pc;
    uint32_t tag;
} TheronV1NativeSceneSubentrySource;
bool theron_v1_native_scene_subentry_is_caller(
    const TheronV1NativeSceneSubentrySource *,uint16_t);
bool theron_v1_native_scene_subentry_is_target(
    const TheronV1NativeSceneSubentrySource *,uint16_t);
bool theron_v1_native_scene_subentry_is_cleanup(
    const TheronV1NativeSceneSubentrySource *,uint16_t);
bool theron_v1_native_scene_subentry_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneSubentrySource *);
typedef enum {
    THERON_NATIVE_SUBENTRY_INVALID=-1,
    THERON_NATIVE_SUBENTRY_STEP,
    THERON_NATIVE_SUBENTRY_CALL,
    THERON_NATIVE_SUBENTRY_RETURN,
    THERON_NATIVE_SUBENTRY_IRQ_RETURN,
    THERON_NATIVE_SUBENTRY_DISPLAY_RETURN
} TheronV1NativeSceneSubentryResult;
/* Start at $AFE8 (JP) / $B06B (US) after the caller's live JSR.
 * Executes the bank helper and self-modified JSR, stopping at $A01B
 * with the actual return frame pushed. Caller owns clocks and IRQs. */
TheronV1NativeSceneSubentryResult theron_v1_native_scene_subentry_step(
    const TheronV1NativeSceneSubentrySource *,const TheronV1NativeSceneFarCallSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
