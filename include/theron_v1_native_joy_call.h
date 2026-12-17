#ifndef THERON_V1_NATIVE_JOY_CALL_H
#define THERON_V1_NATIVE_JOY_CALL_H
#include "theron_v1_scene_cold_host.h"
/* Execute System Card joy scan entered from $40CF. The caller pushes
 * $40D1 before entry and owns timing and IRQ arbitration. RTS resumes $40D2. */
bool theron_v1_native_joy_call_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
