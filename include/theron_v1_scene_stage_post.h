#ifndef THERON_V1_SCENE_STAGE_POST_H
#define THERON_V1_SCENE_STAGE_POST_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t timers[28], values_a[28], values_b[28];
    uint8_t planes[4][80];
} TheronV1SceneStagePost;

/* Model $D5DD..$D6A9 in binary mode. tail starts at the unread $27F3,X
 * byte after the three bounds. Its 32 bytes follow the source's wrapping
 * X index, including the two skipped separators. stage is $BB (0..3).
 * Arrays represent the source regions at $29D7, $2A0F, $29F3 and the
 * four planes $2ACB/$2B1B/$2B6B/$2BBB in JP. US addresses are +1.
 * Existing plane bytes matter. final_sum is the final $B6..$B9 value.
 * Invalid inputs leave state and final_sum unchanged. */
bool theron_v1_scene_stage_post(TheronV1SceneStagePost *state,
    uint8_t stage, const uint8_t tail[32], bool decimal_mode,
    uint32_t *final_sum);
#endif
