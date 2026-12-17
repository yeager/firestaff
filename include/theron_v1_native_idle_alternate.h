#ifndef THERON_V1_NATIVE_IDLE_ALTERNATE_H
#define THERON_V1_NATIVE_IDLE_ALTERNATE_H
#include "theron_v1_scene_cold_host.h"
/* Bank $80's $42BE cursor-preserving wrapper and its $41B9 call.
 * The nested dispatcher owns $40CC until it returns to $42CA.
 * Route $41B9 here only for the live $42C6 return frame. */
bool theron_v1_native_idle_alternate_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
