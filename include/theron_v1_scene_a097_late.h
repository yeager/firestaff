#ifndef THERON_V1_SCENE_A097_LATE_H
#define THERON_V1_SCENE_A097_LATE_H

#include "theron_v1_scene_a097_tail.h"
#include "theron_v1_world.h"

typedef struct {
    TheronV1SceneCameraSource camera;
    uint8_t args[5][5];
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneA097LateSource;

typedef struct {
    /* Source call number, zero-based. 13 denotes the $A1A9 boundary. */
    unsigned next;
    bool active;
} TheronV1SceneA097Late;

bool theron_v1_scene_a097_late_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA097LateSource *out);

/* Consume the eighth return after the existing tail reaches its boundary. */
bool theron_v1_scene_a097_late_begin(TheronV1SceneA097Late *state,
    const TheronV1SceneA097LateSource *source, const TheronV1SceneA097Tail *tail,
    TheronV1SceneA097Ram *ram, uint8_t returned_x);

/* Project the pending ninth through thirteenth call against the live world.
 * The world owner supplies the identity of the media used to load it.
 * Only target, tile and returned X are projected. */
bool theron_v1_scene_a097_late_project(const TheronV1SceneA097Late *state,
    const TheronV1SceneA097LateSource *source, const Theron_V1_World *world,
    const char *world_md5, TheronV1SceneA000Result *out);

/* Consume a balanced return and apply the source store and conditional
 * writes. After the thirteenth return the caller owns $A1A9 onward. */
bool theron_v1_scene_a097_late_resume(TheronV1SceneA097Late *state,
    const TheronV1SceneA097LateSource *source, TheronV1SceneA097Ram *ram,
    uint8_t returned_x);

#endif
