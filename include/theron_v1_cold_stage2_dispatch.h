#ifndef THERON_V1_COLD_STAGE2_DISPATCH_H
#define THERON_V1_COLD_STAGE2_DISPATCH_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_DISPATCH_INVALID=-1,
    THERON_STAGE2_DISPATCH_STEP,
    THERON_STAGE2_DISPATCH_SERVICE,
    THERON_STAGE2_DISPATCH_UNSUPPORTED
} TheronStage2DispatchResult;

/* Route one source-owned instruction from the $4002 entry through the
 * initialized PSG, video and startup argument setup. The caller advances cycles and arbitrates IRQs.
 * SERVICE stops at an external save or CD service boundary. UNSUPPORTED stops at the PSG init boundary.
 * A failed device access can leave partial bus effects. */
TheronStage2DispatchResult theron_v1_cold_stage2_dispatch_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
