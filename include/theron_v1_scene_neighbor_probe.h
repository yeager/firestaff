#ifndef THERON_V1_SCENE_NEIGHBOR_PROBE_H
#define THERON_V1_SCENE_NEIGHBOR_PROBE_H

#include "theron_v1_world.h"
#include <stdbool.h>

typedef struct {
    uint8_t x, y, opposite_direction;
    uint16_t ground_ref, ground_ordinal;
} TheronV1SceneNeighborProbe;

/* JP $CC1D/$50AF/$5034 projection for caller-supplied $3F/$40/$41.
 * Coordinates wrap as source bytes. The opposite direction is $B8.
 * This reads the initial directory only and does not select a live stage. */
bool theron_v1_scene_neighbor_probe_jp(const Theron_V1_World *world,
    int dungeon_id, int level, uint8_t x, uint8_t y, uint8_t direction,
    TheronV1SceneNeighborProbe *out);

#endif
