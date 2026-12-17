#ifndef THERON_V1_SYSCARD_CD_READ_PREFIX_H
#define THERON_V1_SYSCARD_CD_READ_PREFIX_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_CD_READ_PREFIX_INVALID=-1,
    THERON_CD_READ_PREFIX_STEP,
    THERON_CD_READ_PREFIX_HARDWARE
} TheronV1CdReadPrefixResult;
/* Continue the cold local-memory CD_READ path from $EC1D, after the
 * command builder. Supports mode 1 and 1..31 sectors. HARDWARE
 * leaves $E900 unexecuted with the source JSR frame on the stack.
 * The caller owns hardware status, timing, IRQs and subsequent execution. */
TheronV1CdReadPrefixResult theron_v1_syscard_cd_read_prefix_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
