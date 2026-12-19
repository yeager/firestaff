#ifndef THERON_V1_NATIVE_STARTUP_DIGITS_H
#define THERON_V1_NATIVE_STARTUP_DIGITS_H
#include "theron_v1_scene_cold_host.h"

/* Execute one instruction of the bank-$6C $D4BA digit accumulator.
 * RTS consumes the source JSR frame. The caller clocks each instruction. */
bool theron_v1_native_startup_digits_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
