#ifndef THERON_V1_SCENE_COLLISION_GATE_H
#define THERON_V1_SCENE_COLLISION_GATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1SceneCollisionGateSource;

typedef struct {
    uint8_t target_class, flag_b6;
    uint16_t continuation;
} TheronV1SceneCollisionGateResult;

bool theron_v1_scene_collision_gate_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneCollisionGateSource *out);

/* $CE15..$CE4E and $CE9A. Supply the live $B5 tile and $DA byte after
 * $CDF7 has excluded class $60. The returned $B6 is provisional. The
 * continuation owns all further reads, writes and collision decisions.
 * Invalid input leaves out unchanged. */
bool theron_v1_scene_collision_gate(
    const TheronV1SceneCollisionGateSource *source, uint8_t tile, uint8_t da,
    TheronV1SceneCollisionGateResult *out);
#endif
