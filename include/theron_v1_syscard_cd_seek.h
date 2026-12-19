#ifndef THERON_V1_SYSCARD_CD_SEEK_H
#define THERON_V1_SYSCARD_CD_SEEK_H
#include "theron_v1_scene_cold_host.h"

/* Source-owned CD_SEEK prefix. Caller owns clocks and IRQ arbitration.
 * HANDOFF has executed JSR $E900; the transport remains caller owned. */
typedef enum {
    THERON_CD_SEEK_INVALID=-1,
    THERON_CD_SEEK_STEP,
    THERON_CD_SEEK_HANDOFF
} TheronV1CdSeekResult;
TheronV1CdSeekResult theron_v1_syscard_cd_seek_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Check an actual $EDDB/$EDE2 child frame and its complete live caller. */
bool theron_v1_syscard_cd_seek_context(TheronV1SceneColdMappedBus *,
    uint8_t sp,unsigned off,uint16_t raw);
#endif
