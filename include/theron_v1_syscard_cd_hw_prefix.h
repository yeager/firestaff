#ifndef THERON_V1_SYSCARD_CD_HW_PREFIX_H
#define THERON_V1_SYSCARD_CD_HW_PREFIX_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_CD_HW_PREFIX_INVALID=-1,
    THERON_CD_HW_PREFIX_STEP,
    THERON_CD_HW_PREFIX_BOUNDARY
} TheronV1CdHwPrefixResult;
/* Execute System Card 3's cold $E900 command-selection prefix one
 * instruction at a time. The mapped bus must own the real CD ports.
 * BOUNDARY stops before $E913, $E94F or $E95A. The caller advances
 * cycles and arbitrates IRQs between steps. No device status is inferred. */
TheronV1CdHwPrefixResult theron_v1_syscard_cd_hw_prefix_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
