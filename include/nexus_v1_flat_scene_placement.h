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
 * A key does not establish a resolved Structure3 mesh or draw permission. */
int nexus_v1_flat_scene_model_key(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, uint16_t *key);

/* Decode a placement and retain its full resource key. For a nonzero
 * high byte, structure3_index is UINT32_MAX until resource binding resolves
 * the key. Both outputs change only on success. */
int nexus_v1_flat_scene_placement_keyed(const uint8_t *dgn, size_t size,
    unsigned x, unsigned z, Nexus_V1_FlatScenePlacement *output, uint16_t *key);

/* Decode a flat-ground Structure1A placement referenced by a Structure1B
 * cell. The caller authenticates the DGN. Angles retain source words.
 * This does not construct a scene graph or establish draw ownership.
 * Output is unchanged on failure. */
int nexus_v1_flat_scene_placement(const uint8_t *dgn, size_t size,
                                   unsigned x, unsigned z,
                                   Nexus_V1_FlatScenePlacement *output);

#endif
