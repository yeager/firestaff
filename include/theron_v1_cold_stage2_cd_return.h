#ifndef THERON_V1_COLD_STAGE2_CD_RETURN_H
#define THERON_V1_COLD_STAGE2_CD_RETURN_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_CD_RETURN_INVALID=-1,
    THERON_STAGE2_CD_RETURN_STEP,
    THERON_STAGE2_CD_RETURN_SERVICE
} TheronStage2CdReturnResult;

/* Continue after an independently completed CD_READ at $40D0. The caller
 * supplies live A/P/SP, with the service return already applied. On success
 * the caller continues at the next CD_EXEC service boundary; no service
 * result or time progression is fabricated. */
TheronStage2CdReturnResult theron_v1_cold_stage2_cd_return_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
/* Validate the actual service RTS and its source-owned stack frame. The
 * caller must apply all service effects before supplying the returned CPU. */
bool theron_v1_cold_stage2_cd_resume(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,const TheronV1ColdCpu *returned);
#endif
