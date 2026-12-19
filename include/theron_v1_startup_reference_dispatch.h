#ifndef THERON_V1_STARTUP_REFERENCE_DISPATCH_H
#define THERON_V1_STARTUP_REFERENCE_DISPATCH_H
#include "theron_v1_scene_cold_host.h"
/* The $CCxx equal-type jump enters a bounded slot-selection loop. Each
 * successful call executes one instruction. The occupancy JSR and selected
 * continuation are left to their respective owners. Clock/IRQ remain caller
 * owned. Code and stack must match the original mapped startup context. */
bool theron_v1_startup_reference_dispatch_pc(uint16_t pc,bool jp);
bool theron_v1_startup_reference_dispatch_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* $CC82/$CC95 rechecks the selected slot. A successful call enters
 * $D7D7/$D7EA and pushes the real gateway frame. The gateway consumes
 * the inline bank byte and resumes after it. */
bool theron_v1_startup_reference_selected_pc(uint16_t pc,bool jp);
bool theron_v1_startup_reference_selected_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
