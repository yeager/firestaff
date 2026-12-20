#ifndef THERON_V1_STARTUP_BRAM_SELECT_H
#define THERON_V1_STARTUP_BRAM_SELECT_H
#include "theron_v1_scene_cold_host.h"
bool theron_v1_startup_bram_select_owns(TheronV1SceneColdMappedBus *,uint16_t);
bool theron_v1_startup_bram_select_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_bram_space_owns(TheronV1SceneColdMappedBus *,uint16_t);
bool theron_v1_startup_bram_space_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_startup_bram_message_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
bool theron_v1_startup_bram_message_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
