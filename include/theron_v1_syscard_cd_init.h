#ifndef THERON_V1_SYSCARD_CD_INIT_H
#define THERON_V1_SYSCARD_CD_INIT_H
#include "theron_v1_scene_cold_host.h"
typedef enum {
    THERON_CD_INIT_INVALID=-1,
    THERON_CD_INIT_STEP,
    THERON_CD_INIT_READY
} TheronV1CdInitResult;
/* Execute cold CD_READ entry at $E009/$EC05 through $EC13. READY
 * leaves $F104 unexecuted with the source call frame. The caller
 * owns timing, IRQ arbitration and live bus progression. */
TheronV1CdInitResult theron_v1_syscard_cd_init_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
