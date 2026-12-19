#ifndef NEXUS_V1_INVENTORY_PAIR_TRANSACTION_H
#define NEXUS_V1_INVENTORY_PAIR_TRANSACTION_H

#include <stdint.h>

typedef struct {
    int16_t item;
    uint16_t data;
} Nexus_V1_InventoryPair;

typedef enum {
    NEXUS_PAIR_CLEAR_SLOT, /* call 0x0603705c */
    NEXUS_PAIR_WRITE_SLOT, /* call 0x060371ac */
    NEXUS_PAIR_STAGE_HELD, /* call 0x06036af0 */
    NEXUS_PAIR_REDRAW      /* context + 0x54 OR 0x1000 */
} Nexus_V1_InventoryPairEffect;

typedef struct {
    Nexus_V1_InventoryPair slot;
    Nexus_V1_InventoryPair staged;
    Nexus_V1_InventoryPairEffect effects[4];
    unsigned effect_count;
    int handled;
} Nexus_V1_InventoryPairResult;

/* Model the ordinary-slot branch at 06036e58..06036f64 after
 * 06036a4c has produced the staged pair. Compatibility evidence is the
 * metadata byte at +2 and the word at 06048874 + 4*slot. For slots 0 and 1
 * the mask is bypassed. Effects identify native helper calls in order.
 * The caller owns their resource accounting and held-item state. Slot 7
 * has a separate handler. Invalid inputs leave output untouched. */
int nexus_v1_inventory_pair_transaction(unsigned slot,
    Nexus_V1_InventoryPair staged, Nexus_V1_InventoryPair target,
    uint8_t item_compatibility, uint32_t slot_mask,
    Nexus_V1_InventoryPairResult *output);

/* Project the context flag stores from helpers 0603705c and 060371ac.
 * Pass the slot index for clear and the release mode for write. Resource
 * accounting and notification calls remain separate caller-owned effects. */
uint32_t nexus_v1_inventory_slot_dirty_flags(uint32_t flags, int16_t item,
                                              unsigned mode_or_slot);

#endif
