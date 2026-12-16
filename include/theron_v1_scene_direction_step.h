#ifndef THERON_V1_SCENE_DIRECTION_STEP_H
#define THERON_V1_SCENE_DIRECTION_STEP_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t direction[4]; /* JP $2957 */
    uint8_t flags[4];     /* JP $296F */
    uint8_t rows[20];     /* JP $2CFB through $2D0E */
    uint8_t scratch_8a;
} TheronV1SceneDirectionState;

typedef enum {
    THERON_SCENE_DIRECTION_INCREMENT,
    THERON_SCENE_DIRECTION_DECREMENT
} TheronV1SceneDirectionStep;

/* Project the bounded JP $490D..$495C / US $491B..$496A state writes.
 * stage is the live X (or $2E39 on the decrement path), ba is $BA.
 * draw reports whether the source calls the scene drawing routines.
 * The caller executes those calls and the increment path's later $5D50.
 * Invalid inputs leave both outputs unchanged. */
bool theron_v1_scene_direction_step(TheronV1SceneDirectionState *state,
    uint8_t stage, uint8_t ba, TheronV1SceneDirectionStep step,
    bool decimal_mode, bool *draw);

/* $4450 tests the result of $C47F. Unless it is 3, clear the
 * selected stage's first row and direction, then call the scene draws.
 * stage is the live X after $C47F. The caller retains its A result. */
bool theron_v1_scene_direction_reset(TheronV1SceneDirectionState *state,
    uint8_t stage, uint8_t selector_result, bool *draw);

#endif
