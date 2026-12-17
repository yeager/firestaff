#ifndef NEXUS_V1_FLAT_SCENE_PLACEMENT_H
#define NEXUS_V1_FLAT_SCENE_PLACEMENT_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t structure1a_index;
    uint32_t structure3_index;
    int32_t position[3];
    uint16_t angles[3];
    uint32_t grid_rotation;
} Nexus_V1_FlatScenePlacement;

/* Decode a flat-ground Structure1A placement referenced by a Structure1B
 * cell. The caller authenticates the DGN. Angles retain source words.
 * This does not construct a scene graph or establish draw ownership.
 * Output is unchanged on failure. */
int nexus_v1_flat_scene_placement(const uint8_t *dgn, size_t size,
                                   unsigned x, unsigned z,
                                   Nexus_V1_FlatScenePlacement *output);

#endif
