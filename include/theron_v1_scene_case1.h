#ifndef THERON_V1_SCENE_CASE1_H
#define THERON_V1_SCENE_CASE1_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t surface_index;
    uint8_t rectangle[5]; /* color, x, y, width, height */
    uint8_t outline_color[2];
    uint8_t outline[2][4]; /* x1, x2, y1, y2 */
} TheronV1SceneCase1Plan;

/* Plan only the $DA22 -> $4E2C case 1 path. Bounds is the OR-test
 * of the two bytes at $2977,X and $297B,X. A false result leaves
 * the output untouched. Other cases require their own source handlers. */
bool theron_v1_scene_case1_plan(uint8_t flags, uint16_t bounds,
                                uint8_t stage, uint8_t stage_capacity,
                                uint8_t selected_champion,
                                TheronV1SceneCase1Plan *plan);

#endif
