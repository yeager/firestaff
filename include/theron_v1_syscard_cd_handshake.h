#ifndef THERON_V1_SYSCARD_CD_HANDSHAKE_H
#define THERON_V1_SYSCARD_CD_HANDSHAKE_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_CD_HANDSHAKE_INVALID=-1,
    THERON_CD_HANDSHAKE_STEP,
    THERON_CD_HANDSHAKE_BOUNDARY
} TheronV1CdHandshakeResult;
/* Continue $E933/$E985 calls to $EA27 or $E98A status handling.
 * BOUNDARY leaves $E936/$E988 (selection continuation), $E908
 * (selection restart), or $EC51 (returned from $E900) unexecuted.
 * Caller owns clock, IRQ arbitration and live CD device progression. */
TheronV1CdHandshakeResult theron_v1_syscard_cd_handshake_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
