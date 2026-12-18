#ifndef THERON_V1_SYSCARD_CD_RECOVERY_H
#define THERON_V1_SYSCARD_CD_RECOVERY_H
#include "theron_v1_scene_cold_host.h"
typedef enum {
    THERON_CD_RECOVERY_INVALID=-1,
    THERON_CD_RECOVERY_STEP,
    THERON_CD_RECOVERY_RESUME,
    THERON_CD_RECOVERY_BOUNDARY
} TheronV1CdRecoveryResult;
/* Check a REQUEST SENSE caller frame and its complete recovery context. */
bool theron_v1_syscard_cd_sense_frame(TheronV1SceneColdMappedBus *,uint8_t,
    unsigned,uint16_t);
/* Continue $E9CA reset, $EC66 error dispatch and $EC73 restart.
 * RESUME stops before $EC62/$EC69/$EC6B for the finish owner.
 * BOUNDARY stops before $E900, $E221, or $EC0B. The caller routes
 * the REQUEST SENSE exchange at $E900 and owns clock and IRQs. */
TheronV1CdRecoveryResult theron_v1_syscard_cd_recovery_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
