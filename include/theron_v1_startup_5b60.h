#ifndef THERON_V1_STARTUP_5B60_H
#define THERON_V1_STARTUP_5B60_H
#include "theron_v1_scene_cold_host.h"
/* One instruction of the $5B60/$5B62 caller and its $5B8D/$5B8F
 * index helper. Real calls to $5BE4/$5BE6, $53EF/$53F1 and
 * $5434/$5436 are exposed to the scheduler. Resume after their RTS. */
bool theron_v1_startup_5b60_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
