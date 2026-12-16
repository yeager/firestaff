#ifndef THERON_V1_SCENE_CASE2_H
#define THERON_V1_SCENE_CASE2_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    THERON_SCENE2_REDISPATCH,
    THERON_SCENE2_CB65,
    THERON_SCENE2_CB73,
    THERON_SCENE2_D69C,
    THERON_SCENE2_43C5,
    THERON_SCENE2_437E,
    THERON_SCENE2_INC_2926,
    THERON_SCENE2_420A,
    THERON_SCENE2_DONE
} TheronV1SceneCase2Action;

typedef struct {
    uint8_t stage;
    uint8_t row;
    TheronV1SceneCase2Action action;
} TheronV1SceneCase2Cursor;

/* Begin only after the caller has selected case 2. JP $6A:C100 ORs $5B
 * into $296F,X before redispatching $D9FB. The host admits at most eight
 * stages. The cursor describes calls in source order. The caller must
 * complete each action before advancing, including recursive dispatch.
 * D69C receives the current row in A and the stage in X. No drawing or
 * nested dispatch is performed by this helper. */
bool theron_v1_scene_case2_begin(uint8_t *stage_flags, uint8_t stage,
    uint8_t stage_count, TheronV1SceneCase2Cursor *cursor);
bool theron_v1_scene_case2_advance(TheronV1SceneCase2Cursor *cursor);

#endif
