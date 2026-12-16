#ifndef THERON_V1_SCENE_A000_WORLD_H
#define THERON_V1_SCENE_A000_WORLD_H

#include "theron_v1_scene_a097_tail.h"
#include "theron_v1_world.h"

typedef struct {
    TheronV1SceneA097CallsSource calls;
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneA000WorldSource;

/* Authenticate the source call sites and retain their media identity. */
bool theron_v1_scene_a000_world_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA000WorldSource *out);

/* Project the pending $A000 call of $A097 against the current party and
 * the current loaded map, including supported runtime tile mutations.
 * world_md5 is the identity of the media used to load this world and must
 * be supplied by its owner. This only projects target/tile/return X.
 * The caller still owns $A000 scratch writes, IRQs and the $A097 return.
 * Failure leaves out unchanged. */
bool theron_v1_scene_a000_world_project(
    const TheronV1SceneA000WorldSource *source,
    const TheronV1SceneA097Calls *calls, const Theron_V1_World *world,
    const char *world_md5, TheronV1SceneA000Result *out);

/* Project the pending sixth, seventh or eighth $A000 call after the
 * $A097 tail owner has applied the preceding stores and branches.
 * As above, the caller owns return handling and IRQ timing. */
bool theron_v1_scene_a000_world_tail_project(
    const TheronV1SceneA000WorldSource *source,
    const TheronV1SceneA097Tail *tail, const Theron_V1_World *world,
    const char *world_md5, TheronV1SceneA000Result *out);

#endif
