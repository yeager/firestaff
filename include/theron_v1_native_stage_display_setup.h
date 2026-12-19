#ifndef THERON_V1_NATIVE_STAGE_DISPLAY_SETUP_H
#define THERON_V1_NATIVE_STAGE_DISPLAY_SETUP_H
#include "theron_v1_scene_cold_host.h"

typedef struct { bool jp; uint32_t tag; } TheronV1NativeStageDisplaySetupSource;
/* Authenticate Track 02 and verify the source windows for $51CE/$5198. */
bool theron_v1_native_stage_display_setup_read(const uint8_t *,size_t,
    const char *,TheronV1NativeStageDisplaySetupSource *);
typedef enum {
    THERON_STAGE_DISPLAY_SETUP_INVALID=-1,
    THERON_STAGE_DISPLAY_SETUP_STEP,
    THERON_STAGE_DISPLAY_SETUP_CALL
} TheronV1NativeStageDisplaySetupResult;
/* Executes the prefix and its two bounded helpers. CALL has pushed the
 * $51B3/$517D frame and entered the next service. Clock/IRQ remain caller owned. */
TheronV1NativeStageDisplaySetupResult theron_v1_native_stage_display_setup_step(
    const TheronV1NativeStageDisplaySetupSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* The boot bridge uses the mapped original CD code and its live call frames. */
bool theron_v1_native_stage_display_setup_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
TheronV1NativeStageDisplaySetupResult theron_v1_native_stage_display_setup_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
