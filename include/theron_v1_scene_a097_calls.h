#ifndef THERON_V1_SCENE_A097_CALLS_H
#define THERON_V1_SCENE_A097_CALLS_H

#include "theron_v1_scene_a097.h"
#include "theron_v1_scene_a000.h"

typedef struct {
    TheronV1SceneA097Source prelude;
    TheronV1SceneA000Source calls;
    uint8_t offsets[5];
    uint32_t tag;
} TheronV1SceneA097CallsSource;

typedef struct {
    TheronV1SceneA097 prelude;
    unsigned next;
    bool active;
} TheronV1SceneA097Calls;

bool theron_v1_scene_a097_calls_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA097CallsSource *out);

/* Enter at $A097. The caller supplies live RAM and owns IRQs and the
 * $A000 call itself. On success next identifies the pending call. */
bool theron_v1_scene_a097_calls_begin(TheronV1SceneA097Calls *state,
    const TheronV1SceneA097CallsSource *source, TheronV1SceneA097Ram *ram,
    uint8_t base, bool decimal);

/* At each balanced $A000 return, store the returned X in source order.
 * After the fifth store the caller owns the $A0EE continuation. */
bool theron_v1_scene_a097_calls_resume(TheronV1SceneA097Calls *state,
    const TheronV1SceneA097CallsSource *source, TheronV1SceneA097Ram *ram,
    uint8_t returned_x);
#endif
