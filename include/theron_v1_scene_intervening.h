#ifndef THERON_V1_SCENE_INTERVENING_H
#define THERON_V1_SCENE_INTERVENING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    THERON_SCENE_COMMAND_JP,
    THERON_SCENE_COMMAND_US
} TheronV1SceneCommandRegion;

typedef enum {
    THERON_SCENE_COMMAND_5E3A,
    THERON_SCENE_COMMAND_B920
} TheronV1SceneCommandKind;

typedef struct {
    TheronV1SceneCommandKind kind;
    uint8_t inline_bytes[5];
    uint8_t length;
    uint8_t pointed_value; /* byte at the inline $5E3A pointer */
} TheronV1SceneInterveningCommand;

#define THERON_SCENE_INTERVENING_MAX 11u

/* Plan the ordered calls made by $C81E and $C85D after $C710.
 * direction is live $2957,X in 0..3. row_bytes is the live $2CFB
 * table, indexed as stage + 4*row. The first zero ends the rows.
 * The caller executes the rendering calls. This only describes their
 * inline arguments and the pointed-to byte at the time of each call.
 * Invalid input leaves output and count unchanged. */
bool theron_v1_scene_intervening_plan(TheronV1SceneCommandRegion region,
    uint8_t stage, uint8_t direction, const uint8_t row_bytes[16],
    TheronV1SceneInterveningCommand out[THERON_SCENE_INTERVENING_MAX],
    size_t *count);

#endif
