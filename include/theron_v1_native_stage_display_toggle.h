#ifndef THERON_V1_NATIVE_STAGE_DISPLAY_TOGGLE_H
#define THERON_V1_NATIVE_STAGE_DISPLAY_TOGGLE_H
#include "theron_v1_scene_cold_host.h"
typedef struct { bool jp; uint32_t tag; } TheronV1NativeStageDisplayToggleSource;
bool theron_v1_native_stage_display_toggle_read(const uint8_t *,size_t,
    const char *,TheronV1NativeStageDisplayToggleSource *);
typedef enum {
    THERON_STAGE_DISPLAY_TOGGLE_INVALID=-1,
    THERON_STAGE_DISPLAY_TOGGLE_STEP,
    THERON_STAGE_DISPLAY_TOGGLE_CALL,
    THERON_STAGE_DISPLAY_TOGGLE_RETURN
} TheronV1NativeStageDisplayToggleResult;
/* Execute the toggle and its graphics service. CALL enters the nested scale
 * service; RETURN has returned from graphics to $5CB6/$5C34. Clock/IRQ are external. */
TheronV1NativeStageDisplayToggleResult theron_v1_native_stage_display_toggle_step(
    const TheronV1NativeStageDisplayToggleSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_display_toggle_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
TheronV1NativeStageDisplayToggleResult theron_v1_native_stage_display_toggle_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
