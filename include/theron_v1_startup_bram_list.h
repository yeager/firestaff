#ifndef THERON_V1_STARTUP_BRAM_LIST_H
#define THERON_V1_STARTUP_BRAM_LIST_H
#include "theron_v1_scene_cold_host.h"
/* The post-BM_FILES list builder. Each successful step owns one original
 * instruction. $4340 is left to the BM service caller. */
bool theron_v1_startup_bram_list_owns(uint16_t pc);
bool theron_v1_startup_bram_list_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
