#include "nexus_v1_inventory_resource_counts.h"

int nexus_v1_inventory_resource_counts_apply(int16_t item,
    const uint8_t metadata[2], int32_t multiplier,
    Nexus_V1_InventoryResourceCounts *counts)
{
    Nexus_V1_InventoryResourceCounts next;
    unsigned i;
    if (!counts || item < -1 || (multiplier != -1 && multiplier != 1))
        return 0;
    if (item == -1) return 1;
    if (!metadata) return 0;
    next = *counts;
    for (i = 0; i < 2; ++i) {
        unsigned category = metadata[i] >> 4;
        int quantity = (metadata[i] & 15) - 5;
        int delta;
        unsigned j;
        if (!category || !quantity) continue;
        --category;
        if (category > 7) return 0;
        delta = quantity * multiplier;
        if (category < 7) {
            for (j = 0; j < 3; ++j)
                next.bytes[category][j] =
                    (uint8_t)(next.bytes[category][j] + delta);
        } else {
            next.category7 += (uint32_t)delta;
        }
    }
    *counts = next;
    return 1;
}
