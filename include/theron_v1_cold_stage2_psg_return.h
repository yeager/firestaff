#ifndef THERON_V1_COLD_STAGE2_PSG_RETURN_H
#define THERON_V1_COLD_STAGE2_PSG_RETURN_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_PSG_RETURN_INVALID=-1,
    THERON_STAGE2_PSG_RETURN_STEP,
    THERON_STAGE2_PSG_RETURN_BOUNDARY
} TheronStage2PsgReturnResult;

/* Continue the $C019 PSG command with the live System Card state left
 * by the stage-two dispatcher. The initialized ($E7 bit 7 set) path
 * returns through the dispatcher to $401B. $C01D is an unsupported
 * initialization boundary. The caller owns clock, IRQs and device I/O. */
TheronStage2PsgReturnResult theron_v1_cold_stage2_psg_return_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
#endif
