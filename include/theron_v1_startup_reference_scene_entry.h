#ifndef THERON_V1_STARTUP_REFERENCE_SCENE_ENTRY_H
#define THERON_V1_STARTUP_REFERENCE_SCENE_ENTRY_H
#include "theron_v1_scene_cold_host.h"

/* Resume the selected scene after the inline-bank gateway. The caller owns
 * the next scene call and the gateway's reverse transfer. */
bool theron_v1_startup_reference_scene_entry_pc(uint16_t pc,bool jp);
bool theron_v1_startup_reference_scene_entry_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Selected scene draw call and its inline-copy gateway. */
bool theron_v1_startup_scene_draw_owns(TheronV1SceneColdMappedBus *,uint16_t pc,bool jp);
bool theron_v1_startup_scene_draw_frame(TheronV1SceneColdMappedBus *,bool jp);
bool theron_v1_startup_scene_draw_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
