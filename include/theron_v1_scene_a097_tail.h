#ifndef THERON_V1_SCENE_A097_TAIL_H
#define THERON_V1_SCENE_A097_TAIL_H

#include "theron_v1_scene_a097_calls.h"

typedef struct {
    unsigned next;
    bool active;
} TheronV1SceneA097Tail;

/* After the fifth $A000 return and its $2705 store, branch on returned X.
 * On success the sixth call is pending. The source must have been read by
 * theron_v1_scene_a097_calls_read. Caller owns the live map and IRQ timing. */
bool theron_v1_scene_a097_tail_begin(TheronV1SceneA097Tail *tail,
    const TheronV1SceneA097CallsSource *source,
    const TheronV1SceneA097Calls *calls, TheronV1SceneA097Ram *ram,
    uint8_t returned_x);

/* Store the sixth or seventh return, apply its conditional writes, and
 * advance to the next call. After the seventh, the eighth call is pending
 * and the caller owns its return and all later work. */
bool theron_v1_scene_a097_tail_resume(TheronV1SceneA097Tail *tail,
    TheronV1SceneA097Ram *ram, uint8_t returned_x);
#endif
