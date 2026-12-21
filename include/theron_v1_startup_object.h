#ifndef THERON_V1_STARTUP_OBJECT_H
#define THERON_V1_STARTUP_OBJECT_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_START_OBJECT_INVALID=-1,
    THERON_START_OBJECT_STEP,
    THERON_START_OBJECT_CALL,
    THERON_START_OBJECT_RETURN,
    THERON_START_OBJECT_BOUNDARY
} TheronV1StartupObjectResult;
/* Bounded bank-$6C object geometry and direction-return prefixes.
 * CALL leaves the actual child PC and stack live. RETURN consumes the
 * object's RTS. The caller clocks each instruction and samples interrupts.
 * Dispatch the inline-copy helper at $453A/$4540 using its own owner. */
TheronV1StartupObjectResult theron_v1_startup_object_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Validate the low-JP direction frame while the inline helper executes. */
bool theron_v1_startup_object_low_jp_frame(TheronV1SceneColdMappedBus *);
/* Validate the $D2ED inline-copy trampoline frame after its JSR. */
bool theron_v1_startup_object_direction_helper_frame(
    TheronV1SceneColdMappedBus *,uint8_t sp,bool jp);
#endif
