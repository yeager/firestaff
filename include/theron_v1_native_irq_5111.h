#ifndef THERON_V1_NATIVE_IRQ_5111_H
#define THERON_V1_NATIVE_IRQ_5111_H
#include "theron_v1_scene_cold_host.h"
/* The $49CC IRQ call to $5111 clears its live buffer, tests $4DDA
 * and returns to $49CF on the zero path. Nonzero continues at $5120.
 * The caller owns clocking and interrupt arbitration. */
bool theron_v1_native_irq_5111_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
