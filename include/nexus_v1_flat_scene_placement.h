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

/* Read the full source resource key for a referenced Structure1A record.
 * The SH-2 resource cache uses the complete word at 06012fca..06012fcc.
 * The low byte selects the Structure3 directory entry. */
int nexus_v1_flat_scene_model_key(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, uint16_t *key);

/* Decode a placement and retain its full resource-cache key. Both outputs
 * change only on success. */
int nexus_v1_flat_scene_placement_keyed(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, Nexus_V1_FlatScenePlacement *output, uint16_t *key);

/* Read cell flags and heights from a complete live grid. Model records remain
 * in the authenticated DGN. Outputs are unchanged on failure. */
int nexus_v1_flat_scene_placement_live(const uint8_t *dgn, size_t size,
    const uint8_t *grid, size_t grid_size, unsigned x, unsigned z,
    Nexus_V1_FlatScenePlacement *output, uint16_t *key);

/* Decode the canonical cell selected by a Structure1B reference. The SH-2
 * reference path reads its model index without requiring the flat flag. */
int nexus_v1_flat_scene_referenced_live(const uint8_t *dgn, size_t size,
    const uint8_t *grid, size_t grid_size, unsigned x, unsigned z,
    Nexus_V1_FlatScenePlacement *output, uint16_t *key);

/* Decode a flat-ground Structure1A placement referenced by a Structure1B
 * cell. The caller authenticates the DGN. Angles retain source words.
 * This does not construct a scene graph or establish draw ownership.
 * Output is unchanged on failure. */
int nexus_v1_flat_scene_placement(const uint8_t *dgn, size_t size,
                                   unsigned x, unsigned z,
                                   Nexus_V1_FlatScenePlacement *output);

#endif
