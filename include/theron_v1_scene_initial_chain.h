#ifndef THERON_V1_SCENE_INITIAL_CHAIN_H
#define THERON_V1_SCENE_INITIAL_CHAIN_H

#include "theron_v1_world.h"

typedef struct {
    uint16_t ground_ref, ground_ordinal;
    uint16_t handle, next_ref;
    uint8_t chain_depth, record_byte2;
} TheronV1SceneInitialType6;

/* Resolve a type-6 record in the initial source chain of a map square.
 * The $56ED loop skips leading types below 4. drawable_index counts
 * subsequent links from the first type >= 4. This is initial provenance
 * only and does not model runtime list or record mutations. */
bool theron_v1_scene_initial_type6(const Theron_V1_World *world,
    int dungeon_id, int level, int x, int y, unsigned drawable_index,
    TheronV1SceneInitialType6 *out);

#endif
