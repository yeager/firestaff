#ifndef THERON_V1_NATIVE_STAGE_DISPLAY_WAIT_H
#define THERON_V1_NATIVE_STAGE_DISPLAY_WAIT_H
#include "theron_v1_scene_cold_host.h"
typedef struct { bool jp; uint32_t tag; } TheronV1NativeStageDisplayWaitSource;
bool theron_v1_native_stage_display_wait_read(const uint8_t *,size_t,
    const char *,TheronV1NativeStageDisplayWaitSource *);
typedef enum {
    THERON_STAGE_DISPLAY_WAIT_INVALID=-1,
    THERON_STAGE_DISPLAY_WAIT_STEP,
    THERON_STAGE_DISPLAY_WAIT_CALL
} TheronV1NativeStageDisplayWaitResult;
/* Execute $5D0E/$5C8C and the countdown/toggle helper. CALL has entered
 * the next service with its real JSR frame. The caller owns clock and IRQ. */
TheronV1NativeStageDisplayWaitResult theron_v1_native_stage_display_wait_step(
    const TheronV1NativeStageDisplayWaitSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_display_wait_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
TheronV1NativeStageDisplayWaitResult theron_v1_native_stage_display_wait_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
