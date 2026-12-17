#ifndef THERON_V1_COLD_STARTUP_CALL_H
#define THERON_V1_COLD_STARTUP_CALL_H
#include "theron_v1_scene_cold_service.h"
/* Take ownership of the live $42D1 JSR frame from the startup prefix.
 * Execute with the existing cold host step/timed API. At EXTERNAL, use the
 * cold service begin/poll API with this same host. Copy the host bus and CPU
 * back to their owner when handing execution to another dispatcher. */
bool theron_v1_cold_startup_call_bind(TheronV1SceneColdHost *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
#endif
