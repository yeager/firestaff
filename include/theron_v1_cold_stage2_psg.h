#ifndef THERON_V1_COLD_STAGE2_PSG_H
#define THERON_V1_COLD_STAGE2_PSG_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_PSG_INVALID=-1,
    THERON_STAGE2_PSG_STEP,
    THERON_STAGE2_PSG_BOUNDARY
} TheronStage2PsgResult;

/* Source-bounded $4018 JSR $E0D8 through the System Card 3 PSG
 * dispatcher. Only the live $FF=1 branch is supported. Stops at
 * $C019 with the source stack and MPR6 still owned by the callee.
 * The caller owns clock advancement, IRQ arbitration and subsequent
 * execution. No System Card ROM is required. */
TheronStage2PsgResult theron_v1_cold_stage2_psg_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
#endif
