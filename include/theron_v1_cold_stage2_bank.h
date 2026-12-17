#ifndef THERON_V1_COLD_STAGE2_BANK_H
#define THERON_V1_COLD_STAGE2_BANK_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_BANK_INVALID=-1,
    THERON_STAGE2_BANK_STEP,
    THERON_STAGE2_BANK_BOUNDARY
} TheronStage2BankResult;

/* System Card 3 startup bank setup after $4050. Stops at the $E009
 * CD_READ call with live parameters and return frames. No CD result
 * is synthesized. The caller owns clock, IRQs and mapped memory. */
TheronStage2BankResult theron_v1_cold_stage2_bank_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
#endif
