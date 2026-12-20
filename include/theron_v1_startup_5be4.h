#ifndef THERON_V1_STARTUP_5BE4_H
#define THERON_V1_STARTUP_5BE4_H
#include "theron_v1_scene_cold_host.h"
/* Source-owned $5BE4/$5BE6 and $5BC6/$5BC8 startup lookup. Exposes
 * $53EF/$53F1 and $5434/$5436 calls; the caller schedules each step and
 * resumes at the source return PC. $5C70/$5C72 and $5C1F/$5C21 are
 * explicit tail handoffs. */
bool theron_v1_startup_5be4_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
/* Validate the distinct pose-draw caller before routing the same lookup. */
bool theron_v1_startup_5be4_pose_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
/* Validate the selected-scene decode/project entry and its full caller chain. */
bool theron_v1_startup_5be4_child_frame(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
/* Pose-specific decode and its nested type leaf. Other branches stop at
 * the next comparison; project and downstream type cases remain boundaries. */
bool theron_v1_startup_5be4_pose_child_owns(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp);
bool theron_v1_startup_5be4_pose_child_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);
#endif
