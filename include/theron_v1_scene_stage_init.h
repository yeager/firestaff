#ifndef THERON_V1_SCENE_STAGE_INIT_H
#define THERON_V1_SCENE_STAGE_INIT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* One logical stage, with bytes from $2947,X, $295B,X, $296F,X,
 * $2977,X and $297B,X respectively. X is the source array index. */
typedef struct {
    uint8_t direction, initial_direction, flags, bound_2977, bound_297b;
} TheronV1SceneStageSlot;

/* Model only $D507..$D528 and $5B40. active_count is live $DA,
 * stage is the caller's X, and direction is $3F. This does not execute
 * $4661 or initialize the remaining stage arrays. */
bool theron_v1_scene_stage_init_direction(TheronV1SceneStageSlot *slots,
    size_t capacity, uint8_t active_count, uint8_t stage, uint8_t direction);
#endif
