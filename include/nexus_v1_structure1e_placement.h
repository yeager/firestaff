#ifndef NEXUS_V1_STRUCTURE1E_PLACEMENT_H
#define NEXUS_V1_STRUCTURE1E_PLACEMENT_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t record_index, structure3_index;
    int32_t position[3];
    uint16_t angles[3];
} Nexus_V1_Structure1EPlacement;

/* Decode the supported zero-offset, two-part Structure1E placement at a grid
 * cell. The caller authenticates the DGN. Outputs are unchanged on failure. */
int nexus_v1_structure1e_placement(const uint8_t *dgn, size_t size,
                                   unsigned x, unsigned z,
                                   Nexus_V1_Structure1EPlacement output[2]);

/* Use live cell flags and heights with the DGN's Structure1E records. */
int nexus_v1_structure1e_placement_live(const uint8_t *dgn, size_t size,
    const uint8_t *grid, size_t grid_size, unsigned x, unsigned z,
    Nexus_V1_Structure1EPlacement output[2]);
#endif
