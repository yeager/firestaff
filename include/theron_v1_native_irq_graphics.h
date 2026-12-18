#ifndef THERON_V1_NATIVE_IRQ_GRAPHICS_H
#define THERON_V1_NATIVE_IRQ_GRAPHICS_H
#include "theron_v1_scene_cold_host.h"
/* Step the authenticated $4943 bank dispatcher. External JSR targets are
 * entered with their real stack frame and remain owned by their source
 * routines. The caller owns clock advancement and interrupt arbitration. */
bool theron_v1_native_irq_scene_owns(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *);
bool theron_v1_native_irq_graphics_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
