#ifndef THERON_V1_NATIVE_SCENE_CAMERA_H
#define THERON_V1_NATIVE_SCENE_CAMERA_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t transform[26], directions[8], adjacent[35];
    uint16_t transform_pc;
    uint32_t tag;
} TheronV1NativeSceneCameraSource;
bool theron_v1_native_scene_camera_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneCameraSource *);
typedef enum {
    THERON_NATIVE_SCENE_CAMERA_INVALID=-1,
    THERON_NATIVE_SCENE_CAMERA_STEP,
    THERON_NATIVE_SCENE_CAMERA_RETURN
} TheronV1NativeSceneCameraResult;
/* Execute one instruction of $506A/$506F and its two nested BSRs.
 * RETURN has consumed the caller's JSR frame. The caller owns clock and
 * IRQ sampling. Only facings 0..3 and binary arithmetic are supported. */
TheronV1NativeSceneCameraResult theron_v1_native_scene_camera_step(
    const TheronV1NativeSceneCameraSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Additional callers use the same camera body with a different live JSR
 * frame. Only the known $A00D and regional scene-wrapper calls are accepted. */
TheronV1NativeSceneCameraResult theron_v1_native_scene_camera_step_at(
    const TheronV1NativeSceneCameraSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,uint16_t return_pc);
#endif
