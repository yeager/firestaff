#ifndef CSB_V22_CREATURE_MOTION_H
#define CSB_V22_CREATURE_MOTION_H
#include <stddef.h>
#include <stdint.h>
/* Expanded world-space vertices: xyz, uv, normal xyz. The origin is the
 * actor's ground anchor. direction_delta follows F0115. State 0 is idle,
 * 1 walking, 2 attacking. Locomotion is in [0,1] and scales walking.
 * Tick is a monotonic simulation tick. Motion is a procedural approximation. */
/* Returns 1 for procedural profiles, 0 for rigid or separately rigged types. */
int csb_v22_creature_motion_supported(int creature_type);
int csb_v22_creature_motion(float *vertices, size_t vertex_count,
    const float origin[3], int creature_type, int direction_delta,
    int state, float locomotion, uint32_t tick);
/* Copies the bind packet before deformation. Returns 1 for a supported
 * profile, 0 for a rigid fallback, and -1 for invalid arguments. */
int csb_v22_creature_motion_copy(float *output, const float *input, size_t vertex_count,
    const float origin[3], int creature_type, int direction_delta,
    int state, float locomotion, uint32_t tick);
#endif
