#ifndef THERON_V1_NATIVE_IDLE_CALL_H
#define THERON_V1_NATIVE_IDLE_CALL_H
#include "theron_v1_scene_cold_host.h"
/* The $4291 cursor-preserving wrapper and $42A6 nested dispatch.
 * At $40CC the caller owns the live nested dispatcher until its RTS
 * returns to $42BD. At $40F5 the normal dispatcher resumes. */
bool theron_v1_native_idle_call_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
