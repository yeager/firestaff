#ifndef THERON_V1_LIFT_INDEX_CHILD_H
#define THERON_V1_LIFT_INDEX_CHILD_H
#include "theron_v1_scene_cold_host.h"

/* One source-checked JP movement-index instruction. The caller owns clock
 * and IRQ boundaries. The builder JSR leaves its real stack frame live. */
bool theron_v1_lift_index_child_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
