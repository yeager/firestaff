#ifndef THERON_V1_NATIVE_IRQ_DISPATCH_H
#define THERON_V1_NATIVE_IRQ_DISPATCH_H
#include "theron_v1_scene_cold_host.h"
/* Step live IRQ command handlers $53CD..$555D and their
 * $55FF/$5617/$562A callees. $535D/$5376 and $53A8 use separate owners. */
bool theron_v1_native_irq_dispatch_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
