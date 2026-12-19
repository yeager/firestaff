#include "nexus_v1_inventory_slot_projection.h"

int nexus_v1_inventory_slot_project(unsigned slot,
    Nexus_V1_InventoryPair incoming, Nexus_V1_InventoryPair target,
    uint8_t compatibility, uint32_t mask,
    const uint8_t target_metadata[2], const uint8_t incoming_metadata[2],
    const Nexus_V1_InventoryResourceCounts *counts, uint32_t flags,
    Nexus_V1_InventorySlotProjection *output)
{
    Nexus_V1_InventorySlotProjection next;
    unsigned i;
    if (!counts || !output ||
        !nexus_v1_inventory_pair_transaction(slot, incoming, target,
            compatibility, mask, &next.transaction)) return 0;
    next.counts = *counts;
    next.flags = flags;
    for (i = 0; i < next.transaction.effect_count; ++i) {
        Nexus_V1_InventoryPair item;
        const uint8_t *metadata;
        int32_t multiplier;
        switch (next.transaction.effects[i]) {
        case NEXUS_PAIR_CLEAR_SLOT:
            /* 060370da calls 06036f70 with the displaced item and R7=-1.
             * The helper returns early for the empty sentinel. */
            item = target;
            metadata = target_metadata;
            multiplier = -1;
            break;
        case NEXUS_PAIR_WRITE_SLOT:
            /* 06037216 calls 06036f70 with the incoming item and R7=1. */
            item = incoming;
            metadata = incoming_metadata;
            multiplier = 1;
            break;
        case NEXUS_PAIR_STAGE_HELD:
        case NEXUS_PAIR_REDRAW:
            continue;
        default:
            return 0;
        }
        /* The clear/write helpers also update context +20 for these cases
         * using external state and 0603bb3c. That path is not projected. */
        if ((slot <= 1u && item.item == 28) || (slot == 6u && item.item == 161))
            return 0;
        if (!nexus_v1_inventory_resource_counts_apply(item.item, metadata,
                multiplier, &next.counts)) return 0;
        next.flags = nexus_v1_inventory_slot_dirty_flags(next.flags, item.item, slot);
    }
    *output = next;
    return 1;
}
