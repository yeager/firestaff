#ifndef THERON_V1_NATIVE_IRQ_53A8_H
#define THERON_V1_NATIVE_IRQ_53A8_H
#include "theron_v1_scene_cold_host.h"
/* Step the $53A8 command and its $5617/$562A callees. Ends at
 * $535D, where the $533D owner continues the command loop.
 * The caller owns clock advancement and IRQ arbitration. */
bool theron_v1_native_irq_53a8_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
