#ifndef THERON_V1_COLD_STARTUP_COLORS_H
#define THERON_V1_COLD_STARTUP_COLORS_H
#include "theron_v1_cold_stage2_entry.h"
/* Execute $40F7 and the regional color initializer. Stop at the live
 * System Card $E07B wait or the next game instruction at $40FA.
 * The caller owns hardware timing, IRQs and execution of the wait. */
TheronStage2EntryResult theron_v1_cold_startup_colors_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* Accept the actual CPU state after the caller executes the wait and RTS. */
bool theron_v1_cold_startup_colors_resume(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,const TheronV1ColdCpu *);
#endif
