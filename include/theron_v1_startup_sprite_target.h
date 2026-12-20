#ifndef THERON_V1_STARTUP_SPRITE_TARGET_H
#define THERON_V1_STARTUP_SPRITE_TARGET_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_native_loaded_entry.h"
/* Bounded startup $4505/$450B mapper and $C1DF caller.
 * Execute one source instruction. The $5981/$5983 and $C39E callees
 * remain caller-owned; resume only after their actual return. */
bool theron_v1_startup_sprite_target_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* After the sprite far return with inline extent $05, execute the live
 * VDC setup and TAI through the next $45DD/$45E3 caller. */
bool theron_v1_startup_sprite_suffix_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);

/* Start the selected-C7 sprite's live 32-byte TAI. */
bool theron_v1_startup_c7_sprite_transfer_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool,unsigned);
/* Start the C100 low-bank sprite's interrupt-atomic, clocked TAI. */
bool theron_v1_startup_c100_sprite_transfer_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool,unsigned);
bool theron_v1_startup_us_sprite_transfer_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
/* Return from the selected inline caller's RTS to its live far wrapper. */
bool theron_v1_startup_c7_sprite_return_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
