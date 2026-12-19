#include "nexus_v1_inventory_pair_transaction.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    Nexus_V1_InventoryPair empty = {-1, 0}, incoming = {4, 0x1234},
        old = {9, 0xabcd};
    Nexus_V1_InventoryPairResult r, saved;
    assert(nexus_v1_inventory_pair_transaction(2, empty, empty, 0, 0, &r));
    assert(!r.handled && r.effect_count == 1 && r.effects[0] == NEXUS_PAIR_CLEAR_SLOT);
    assert(nexus_v1_inventory_pair_transaction(2, empty, old, 0, 0, &r));
    assert(r.handled && r.slot.item == -1 && r.slot.data == old.data && r.staged.item == -1);
    assert(r.effect_count == 3 && r.effects[1] == NEXUS_PAIR_STAGE_HELD &&
           r.effects[2] == NEXUS_PAIR_REDRAW);
    assert(nexus_v1_inventory_pair_transaction(2, incoming, old, 2, 1, &r));
    assert(!r.handled && r.slot.item == old.item && r.staged.item == -1 &&
           r.effect_count == 1 && r.effects[0] == NEXUS_PAIR_STAGE_HELD);
    assert(nexus_v1_inventory_pair_transaction(2, incoming, old, 2, 2, &r));
    assert(r.handled && r.slot.item == incoming.item && r.slot.data == incoming.data &&
           r.staged.item == -1 && r.effect_count == 4);
    assert(r.effects[0] == NEXUS_PAIR_CLEAR_SLOT && r.effects[1] == NEXUS_PAIR_WRITE_SLOT &&
           r.effects[2] == NEXUS_PAIR_STAGE_HELD && r.effects[3] == NEXUS_PAIR_REDRAW);
    assert(nexus_v1_inventory_pair_transaction(0, incoming, empty, 0, 0, &r));
    assert(r.handled && r.slot.item == 4 && r.effect_count == 3);
    assert(nexus_v1_inventory_pair_transaction(1, incoming, empty, 0, 0, &r));
    saved = r;
    assert(!nexus_v1_inventory_pair_transaction(7, incoming, old, 1, 1, &r));
    assert(!memcmp(&r, &saved, sizeof(r)));
    assert(!nexus_v1_inventory_pair_transaction(8, incoming, old, 1, 1, &r));
    assert(!nexus_v1_inventory_pair_transaction(0, (Nexus_V1_InventoryPair){-2, 0},
                                               old, 1, 1, &r));
    /* Observed pairs and masks from Ymir stat-bars-20261218 WRAM.
     * The transactions are hypothetical, using the captured values. */
    assert(nexus_v1_inventory_pair_transaction(3, (Nexus_V1_InventoryPair){94, 0},
               (Nexus_V1_InventoryPair){115, 0}, 0x08, 0x08, &r));
    assert(r.handled && r.slot.item == 94);
    assert(nexus_v1_inventory_pair_transaction(4, (Nexus_V1_InventoryPair){94, 0},
               (Nexus_V1_InventoryPair){115, 0}, 0x08, 0x10, &r));
    assert(!r.handled && r.slot.item == 115);
    assert(nexus_v1_inventory_slot_dirty_flags(0x80000001u, -1, 0) == 0x80000001u);
    assert(nexus_v1_inventory_slot_dirty_flags(0x80000001u, 94, 0) == 0x80100201u);
    assert(nexus_v1_inventory_slot_dirty_flags(0x80000001u, 94, 1) == 0x80100201u);
    assert(nexus_v1_inventory_slot_dirty_flags(0x80000001u, 94, 2) == 0x80000201u);
    return 0;
}
