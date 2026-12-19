#ifndef THERON_V1_STARTUP_49B4_H
#define THERON_V1_STARTUP_49B4_H
#include "theron_v1_scene_cold_host.h"
/* The $68:$49B4/$49BA target of the $5DD3/$5DD5 far wrapper.
 * Executes one source instruction, including the $44E7/$44ED mapper.
 * Calls to $4505/$450B and $C1DF are handed to the scheduler. */
bool theron_v1_startup_49b4_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* First far callee after the $49E8/$49EE sprite read. On RTS,
 * the caller receives $4622/$4628 with the saved $69 mapping live. */
bool theron_v1_startup_sprite_child_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Second sprite far callee, $6D:D70C. The VDC transfer is one
 * interrupt-atomic instruction. Returns to $4622/$4628. */
bool theron_v1_startup_sprite_vdc_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* $4A00/$4A0C PLX and $4A06/$4A12 PLA/TAM/RTS around
 * the second sprite far call. The caller routes the intervening JSR. */
bool theron_v1_startup_sprite_tail_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
