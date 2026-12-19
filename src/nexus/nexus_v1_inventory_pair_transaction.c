#include "nexus_v1_inventory_pair_transaction.h"

static void effect(Nexus_V1_InventoryPairResult *r, Nexus_V1_InventoryPairEffect e)
{
    r->effects[r->effect_count++] = e;
}

uint32_t nexus_v1_inventory_slot_dirty_flags(uint32_t flags, int16_t item,
                                              unsigned mode_or_slot)
{
    /* SH-2 0603709e and 060371c2 skip the helpers for the -1 sentinel.
     * The stores at 06037134/4e and 06037264/7e OR these masks. */
    if (item == -1) return flags;
    if (mode_or_slot <= 1) flags |= 0x00100000U;
    return flags | 0x0200U;
}

int nexus_v1_inventory_pair_transaction(unsigned slot,
    Nexus_V1_InventoryPair staged, Nexus_V1_InventoryPair target,
    uint8_t compatibility, uint32_t mask, Nexus_V1_InventoryPairResult *output)
{
    const Nexus_V1_InventoryPair empty = {-1, 0};
    Nexus_V1_InventoryPairResult r = {0};
    if (!output || slot > 6 || staged.item < -1 || target.item < -1) return 0;
    r.slot = target;
    r.staged = staged;
    /* 06036e94: empty hand removes the target through 0603705c.
     * The clear helper preserves the slot's second word. */
    if (staged.item < 0) {
        effect(&r, NEXUS_PAIR_CLEAR_SLOT);
        r.slot.item = -1;
        if (target.item != -1) {
            effect(&r, NEXUS_PAIR_STAGE_HELD);
            effect(&r, NEXUS_PAIR_REDRAW);
            r.handled = 1;
        }
    } else {
        /* 06036edc..06036f0a: slots 0 and 1 bypass the metadata mask.
         * Rejection returns the incoming pair through 06036af0. */
        if (slot > 1 && !(compatibility & mask)) {
            effect(&r, NEXUS_PAIR_STAGE_HELD);
            r.staged = empty;
        } else {
            /* 06036f30..06036f60: clear, write incoming, then stage
             * the displaced pair if nonempty. 060371ac clears its
             * input pair after writing it. */
            effect(&r, NEXUS_PAIR_CLEAR_SLOT);
            r.staged = target;
            effect(&r, NEXUS_PAIR_WRITE_SLOT);
            r.slot = staged;
            if (target.item >= 0) effect(&r, NEXUS_PAIR_STAGE_HELD);
            r.staged = empty;
            effect(&r, NEXUS_PAIR_REDRAW);
            r.handled = 1;
        }
    }
    *output = r;
    return 1;
}
