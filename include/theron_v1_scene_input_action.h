#ifndef THERON_V1_SCENE_INPUT_ACTION_H
#define THERON_V1_SCENE_INPUT_ACTION_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { bool ready,jp; } TheronV1SceneInputActionSource;

/* Authenticate the regional $D26B/$D279, $D328/$D336 and banked $CC4D
 * instruction windows. This does not establish a live caller or state. */
bool theron_v1_scene_input_action_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneInputActionSource *out);

typedef struct {
    uint8_t input_28b8,last_directions_2912,repeat_2920;
    uint8_t mode_290d,aux_290e,saved_290f,saved_2910;
} TheronV1SceneDirectionGate;

typedef enum {
    THERON_DIRECTION_INVALID=-1,
    THERON_DIRECTION_OTHER_INPUT,
    THERON_DIRECTION_CONTINUE
} TheronV1SceneDirectionRoute;

/* Enter only after the caller has reached $D328 (US $D336).
 * OTHER_INPUT continues at $D343 (US $D351). CONTINUE resumes at
 * $D353 (US $D361). Only the source-visible memory writes are modeled. */
TheronV1SceneDirectionRoute theron_v1_scene_direction_gate(
    const TheronV1SceneInputActionSource *source,TheronV1SceneDirectionGate *state);

/* The $2E02..07 and $2E7A/$2E3A fields move one byte higher in US.
 * Fields are named by JP addresses and represent the regional bytes. */
typedef struct {
    uint8_t zp_cb,queue_a_2e02,count_a_2e03,queue_b_2e04,count_b_2e05;
    uint8_t pending_2e06,adjacent_2e07,count_2922,count_2923;
    uint8_t sprite_x_2e7a,sprite_y_2e3a;
} TheronV1ScenePendingInput;

typedef enum {
    THERON_PENDING_INVALID=-1,
    THERON_PENDING_RETURN,
    THERON_PENDING_CONTINUE_CC80
} TheronV1ScenePendingRoute;

/* Model only the pending branch at banked $CC4D. A zero pending byte
 * continues at $CC80, whose queue processing remains caller-owned. */
TheronV1ScenePendingRoute theron_v1_scene_pending_input(
    const TheronV1SceneInputActionSource *source,TheronV1ScenePendingInput *state);
#endif
