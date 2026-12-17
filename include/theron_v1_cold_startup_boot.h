#ifndef THERON_V1_COLD_STARTUP_BOOT_H
#define THERON_V1_COLD_STARTUP_BOOT_H
#include "theron_v1_scene_cold_host.h"
/* Continue the live $40FA startup stores and JSR $42D1. Uses the existing
 * source-checked cold host executor. At $42D1 the JSR frame is already on
 * the live stack. The caller advances hardware by the returned cycles. */
TheronV1ColdHostResult theron_v1_cold_startup_boot_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
