#ifndef THERON_V1_SCENE_DISPATCH_H
#define THERON_V1_SCENE_DISPATCH_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    THERON_SCENE_DISPATCH_RETURN,
    THERON_SCENE_DISPATCH_5B97,
    THERON_SCENE_DISPATCH_CASE1,
    THERON_SCENE_DISPATCH_CASE2,
    THERON_SCENE_DISPATCH_DA5B,
    THERON_SCENE_DISPATCH_DA44
} TheronV1SceneDispatchAction;

typedef struct {
    uint8_t stage;
    uint8_t flags; /* $B9 */
    uint8_t selector; /* $BA */
    uint8_t bound_low, bound_high;
    TheronV1SceneDispatchAction action;
} TheronV1SceneDispatch;

/* Model only $DA01 through the transfer to $DA5B or $DA44.
 * Entry X and $BB must identify the same stage. Bounds bytes are the
 * $2977,X/$297B,X values for that stage. The caller owns the source
 * routines and must supply their actual return values at each resume.
 * stage_count is a host storage bound. No source flag array is mutated. */
bool theron_v1_scene_dispatch_begin(TheronV1SceneDispatch *dispatch,
    uint8_t stage, uint8_t stage_count, uint8_t flags,
    uint8_t bound_low, uint8_t bound_high);
bool theron_v1_scene_dispatch_after_5b97(TheronV1SceneDispatch *dispatch,
    uint8_t selector);
bool theron_v1_scene_dispatch_after_case1(TheronV1SceneDispatch *dispatch,
    uint8_t post_selector, uint8_t post_flags);
bool theron_v1_scene_dispatch_after_case2(TheronV1SceneDispatch *dispatch,
    uint8_t post_flags);

#endif
