#ifndef THERON_V1_SYSCARD_PSG_DISPATCH_H
#define THERON_V1_SYSCARD_PSG_DISPATCH_H
#include "theron_v1_scene_cold_host.h"
typedef enum { THERON_PSG_DISPATCH_INVALID=-1, THERON_PSG_DISPATCH_STEP,
    THERON_PSG_DISPATCH_RETURN } TheronV1PsgDispatchResult;
/* System Card $E0D8 services $10/$01 called by the $403A/$4041
 * startup code. One instruction per step, caller owns timing and IRQs. */
TheronV1PsgDispatchResult theron_v1_syscard_psg_dispatch_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
