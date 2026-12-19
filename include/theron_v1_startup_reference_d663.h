#ifndef THERON_V1_STARTUP_REFERENCE_D663_H
#define THERON_V1_STARTUP_REFERENCE_D663_H
#include "theron_v1_scene_cold_host.h"

/* Selected-scene bank-$6A arithmetic routine and its bank-$68 predicate.
 * The far bridge owns $5D9D/$5D9F and $D695/$D6A8, including their
 * inline descriptors. The caller clocks each successful instruction. */
bool theron_v1_startup_reference_d663_pc(uint16_t pc,bool jp);
bool theron_v1_startup_reference_d663_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Frame immediately above a selected-scene callee, at sp+depth+1. */
bool theron_v1_startup_reference_d663_frame(TheronV1SceneColdMappedBus *,
    uint8_t sp,unsigned depth,bool jp);
#endif
