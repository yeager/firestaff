#ifndef THERON_V1_COLD_STARTUP_TILES_H
#define THERON_V1_COLD_STARTUP_TILES_H
#include "theron_v1_cold_stage2_entry.h"
/* Execute the source $40F4 call and $4438 tile upload. The caller owns
 * hardware timing and IRQs. Stops at $40F7 after RTS. */
TheronStage2EntryResult theron_v1_cold_startup_tiles_step(
    TheronV1SceneColdMappedBus *, TheronV1ColdCpu *, unsigned *);
#endif
