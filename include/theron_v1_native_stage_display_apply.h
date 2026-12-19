#ifndef THERON_V1_NATIVE_STAGE_DISPLAY_APPLY_H
#define THERON_V1_NATIVE_STAGE_DISPLAY_APPLY_H
#include "theron_v1_scene_cold_host.h"

typedef struct { bool jp; uint32_t tag; } TheronV1NativeStageDisplayApplySource;
bool theron_v1_native_stage_display_apply_read(const uint8_t *,size_t,
    const char *,TheronV1NativeStageDisplayApplySource *);
typedef enum {
    THERON_STAGE_DISPLAY_APPLY_INVALID=-1,
    THERON_STAGE_DISPLAY_APPLY_STEP,
    THERON_STAGE_DISPLAY_APPLY_CALL
} TheronV1NativeStageDisplayApplyResult;
/* Execute $51B3/$517D and the first bounded copy. CALL enters
 * $5D0E/$5C8C with the next JSR frame pushed. Caller owns clocks/IRQ. */
TheronV1NativeStageDisplayApplyResult theron_v1_native_stage_display_apply_step(
    const TheronV1NativeStageDisplayApplySource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_display_apply_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
TheronV1NativeStageDisplayApplyResult theron_v1_native_stage_display_apply_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
