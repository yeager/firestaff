#ifndef THERON_V1_STARTUP_BRAM_MENU_H
#define THERON_V1_STARTUP_BRAM_MENU_H
#include "theron_v1_scene_cold_host.h"
bool theron_v1_startup_bram_menu_owns(TheronV1SceneColdMappedBus *,uint16_t);
bool theron_v1_startup_bram_menu_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
