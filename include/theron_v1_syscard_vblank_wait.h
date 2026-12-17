#ifndef THERON_V1_SYSCARD_VBLANK_WAIT_H
#define THERON_V1_SYSCARD_VBLANK_WAIT_H
#include "theron_v1_scene_cold_host.h"
/* Execute one source-checked System Card instruction from $E07B.
 * The caller advances hardware by the returned CPU cycles and arbitrates
 * interrupts at every instruction boundary. The polling loop reads live
 * $2241. RTS pulls the actual stack and returns to the caller's address.
 * MPR7 must select the source bank and the live I/O bus must be bound.
 * The native translation requires no firmware image.
 * False leaves CPU and cycles unchanged; bus write failures are fatal. */
bool theron_v1_syscard_vblank_wait_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
