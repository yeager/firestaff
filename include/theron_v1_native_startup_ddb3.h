#ifndef THERON_V1_NATIVE_STARTUP_DDB3_H
#define THERON_V1_NATIVE_STARTUP_DDB3_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_DDB3_INVALID=-1,
    THERON_DDB3_STEP,
    THERON_DDB3_RETURN
} TheronV1StartupDdb3Result;
/* One instruction of $6E:$DDB3, entered through the $5D97/$5D99
 * trampoline. RETURN consumes the target JSR frame and reaches $4622/$4628.
 * The caller owns instruction timing and interrupt arbitration. */
TheronV1StartupDdb3Result theron_v1_startup_ddb3_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
