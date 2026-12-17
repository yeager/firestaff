#ifndef THERON_V1_SYSCARD_CD_SELECT_H
#define THERON_V1_SYSCARD_CD_SELECT_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_CD_SELECT_INVALID=-1,
    THERON_CD_SELECT_STEP,
    THERON_CD_SELECT_BOUNDARY
} TheronV1CdSelectResult;
/* Execute System Card 3 command selection from $E913/$E94F/$E95A,
 * including its delay loops and live CD register accesses. BOUNDARY
 * leaves $E908, $E933, $E985 or $E98A unexecuted. Caller owns clocks,
 * interrupts, device progression, and continuation at those boundaries. */
TheronV1CdSelectResult theron_v1_syscard_cd_select_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
