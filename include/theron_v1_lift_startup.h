#ifndef THERON_V1_LIFT_STARTUP_H
#define THERON_V1_LIFT_STARTUP_H

#include "theron_v1_scene_cold_host.h"

/* A bounded generated owner for the qualified JP $40FA startup window.
 * False means the existing cold owner should handle the instruction. */
bool theron_v1_lift_startup_matches(TheronV1SceneColdHost *host);
TheronV1ColdHostResult theron_v1_lift_startup_step(TheronV1SceneColdHost *host,
    unsigned *cycles);

#endif
