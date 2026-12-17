#ifndef THERON_V1_SYSCARD_CD_FINISH_H
#define THERON_V1_SYSCARD_CD_FINISH_H
#include "theron_v1_scene_cold_host.h"
typedef enum {
    THERON_CD_FINISH_INVALID=-1,
    THERON_CD_FINISH_STEP,
    THERON_CD_FINISH_BOUNDARY,
    THERON_CD_FINISH_RETURN
} TheronV1CdFinishResult;
/* Execute the successful $EC5F status path and live $E9DC completion
 * handshake. RETURN executes the source RTS to the game or CD_EXEC.
 * BOUNDARY stops before data-out, error recovery, or a further read.
 * Caller owns clock, IRQ arbitration and device progression. */
TheronV1CdFinishResult theron_v1_syscard_cd_finish_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
