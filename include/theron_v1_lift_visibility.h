#ifndef THERON_V1_LIFT_VISIBILITY_H
#define THERON_V1_LIFT_VISIBILITY_H

#include "theron_v1_scene_cold_host.h"

/* One source-checked JP bank-$6D instruction. The caller owns clock and IRQ
 * boundaries. The $44E7 mapper remains owned by the native visibility helper. */
bool theron_v1_lift_visibility_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);

#endif
