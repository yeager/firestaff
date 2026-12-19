#ifndef THERON_V1_STARTUP_46F9_CALLER_H
#define THERON_V1_STARTUP_46F9_CALLER_H
#include "theron_v1_scene_cold_host.h"
/* After $46F9/$46FF RTS, execute the caller through the next real JSR.
 * Also accepts the caller's post-$5B60/$5B62 and post-$4C3C/$4C42
 * continuations once those owners have returned. Stops at $5DD3/$5DD5
 * entry or the other called owner; the IRQ scheduler clocks each step. */
bool theron_v1_startup_46f9_caller_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
