#ifndef THERON_V1_NATIVE_TRANSFER_37D8_H
#define THERON_V1_NATIVE_TRANSFER_37D8_H
#include "theron_v1_scene_cold_host.h"
/* Step the live $36D2 JSR $37D8 and nested $3806 index calculation.
 * Returns to $36D5. Caller owns clocks and IRQ arbitration. */
bool theron_v1_native_transfer_37d8_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
