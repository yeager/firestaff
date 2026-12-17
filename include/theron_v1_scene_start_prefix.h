#ifndef THERON_V1_SCENE_START_PREFIX_H
#define THERON_V1_SCENE_START_PREFIX_H

#include "theron_v1_scene_seed_entry.h"
#include "theron_v1_host_cpu_irq.h"

typedef enum {
    THERON_START_PREFIX_INVALID=-1,
    THERON_START_PREFIX_STEP,
    THERON_START_PREFIX_BAT_CALL
} TheronV1SceneStartPrefixResult;

/* Execute one instruction of the authenticated $4190 prefix. The caller
 * owns the mapped bus, CPU cycles and IRQ arbitration between instructions.
 * Call at instruction commit for stores. Stops before the $41A7 JSR and its
 * inline descriptor. No stack, bank switch or VBlank is synthesized. */
TheronV1SceneStartPrefixResult theron_v1_scene_start_prefix_step(
    const TheronV1SceneStartupSource *,const TheronV1SceneStartupWait *,
    TheronV1SceneSeedCpu *,const TheronV1HostCpuIrqBus *);
#endif
