#ifndef THERON_V1_NATIVE_IRQ_533D_H
#define THERON_V1_NATIVE_IRQ_533D_H
#include "theron_v1_scene_cold_host.h"
/* Step the live $5163 JSR $533D helper. The zero/skip path returns
 * to $5166. A nonzero command dispatch returns to the selected handler
 * with the original JSR frame still on the stack. Caller owns timing. */
bool theron_v1_native_irq_533d_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
