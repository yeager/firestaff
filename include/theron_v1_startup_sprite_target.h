#ifndef THERON_V1_STARTUP_SPRITE_TARGET_H
#define THERON_V1_STARTUP_SPRITE_TARGET_H
#include "theron_v1_scene_cold_host.h"
/* Bounded startup $4505/$450B mapper and $C1DF caller.
 * Execute one source instruction. The $5981/$5983 and $C39E callees
 * remain caller-owned; resume only after their actual return. */
bool theron_v1_startup_sprite_target_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* After the sprite far return with inline extent $05, execute the live
 * VDC setup and TAI through the next $45DD/$45E3 caller. */
bool theron_v1_startup_sprite_suffix_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);

#endif
