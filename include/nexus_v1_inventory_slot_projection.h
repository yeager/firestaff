#ifndef NEXUS_V1_INVENTORY_SLOT_PROJECTION_H
#define NEXUS_V1_INVENTORY_SLOT_PROJECTION_H

#include "nexus_v1_inventory_pair_transaction.h"
#include "nexus_v1_inventory_resource_counts.h"

typedef struct {
    Nexus_V1_InventoryResourceCounts counts;
    uint32_t flags;
    Nexus_V1_InventoryPairResult transaction;
} Nexus_V1_InventorySlotProjection;

/* Project the ordinary-slot transaction's clear/write helper calls only.
 * Metadata is the two-byte record for target/incoming at 0604abc8 + 2*item.
 * A null record is permitted for an empty item or an unused helper.
 * Flags exclude the caller's separate redraw and held-item effects.
 * No external resource operations or notifications are performed. Slots 0/1
 * with item 28 and slot 6 with item 161 have additional counter operations
 * and are rejected when invoked. Unsupported records also reject the entire
 * projection, leaving output unchanged. Slot 7 has a separate handler. */
int nexus_v1_inventory_slot_project(unsigned slot,
    Nexus_V1_InventoryPair incoming, Nexus_V1_InventoryPair target,
    uint8_t compatibility, uint32_t mask,
    const uint8_t target_metadata[2], const uint8_t incoming_metadata[2],
    const Nexus_V1_InventoryResourceCounts *counts, uint32_t flags,
    Nexus_V1_InventorySlotProjection *output);

#endif
