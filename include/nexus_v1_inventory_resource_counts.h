#ifndef NEXUS_V1_INVENTORY_RESOURCE_COUNTS_H
#define NEXUS_V1_INVENTORY_RESOURCE_COUNTS_H

#include <stdint.h>

typedef struct {
    uint8_t bytes[7][3];
    uint32_t category7;
} Nexus_V1_InventoryResourceCounts;

/* Bounded projection of 06036f70. The caller supplies the two metadata
 * bytes at 0604abc8 + 2*item and the signed multiplier in R7. Categories
 * above 7 require external resource operations and are rejected atomically.
 * The empty item sentinel (-1) is a no-op. */
int nexus_v1_inventory_resource_counts_apply(int16_t item,
    const uint8_t metadata[2], int32_t multiplier,
    Nexus_V1_InventoryResourceCounts *counts);

#endif
