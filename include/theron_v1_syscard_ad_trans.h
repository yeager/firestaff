#ifndef THERON_V1_SYSCARD_AD_TRANS_H
#define THERON_V1_SYSCARD_AD_TRANS_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_AD_TRANS_INVALID=-1,
    THERON_AD_TRANS_STEP,
    THERON_AD_TRANS_RETURN
} TheronV1AdTransResult;
/* Source-derived System Card $E033 success path for the stage $36BC call.
 * The caller owns clocking, live CD/ADPCM hardware and interrupt arbitration.
 * Error recovery is an explicit unsupported boundary. */
TheronV1AdTransResult theron_v1_syscard_ad_trans_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
