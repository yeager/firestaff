#ifndef THERON_V1_STARTUP_49B4_H
#define THERON_V1_STARTUP_49B4_H
#include "theron_v1_scene_cold_host.h"
/* The $68:$49B4/$49BA target of the $5DD3/$5DD5 far wrapper.
 * Executes one source instruction, including the $44E7/$44ED mapper.
 * Calls to $4505/$450B and $C1DF are handed to the scheduler. */
bool theron_v1_startup_49b4_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
