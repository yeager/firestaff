#ifndef THERON_V1_SYSCARD_CD_INPUT_H
#define THERON_V1_SYSCARD_CD_INPUT_H
#include "theron_v1_scene_cold_host.h"
typedef enum {
    THERON_CD_INPUT_INVALID=-1,
    THERON_CD_INPUT_STEP,
    THERON_CD_INPUT_BOUNDARY
} TheronV1CdInputResult;
/* Continue $EC51 after $E900 returns. Execute the $EA79 data-in
 * transfer on the live bus. BOUNDARY stops before $EC5C (data-out)
 * or $EC5F (status handling). Caller owns clock, IRQs and device
 * progression. No data bytes are supplied by this helper. */
TheronV1CdInputResult theron_v1_syscard_cd_input_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
