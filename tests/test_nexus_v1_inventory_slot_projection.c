#include "nexus_v1_inventory_slot_projection.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    Nexus_V1_InventoryResourceCounts counts = {{{0}}, 0};
    Nexus_V1_InventorySlotProjection out, saved;
    Nexus_V1_InventoryPair empty = {-1, 123}, old = {164, 0}, incoming = {94, 0};
    /* Captured item 164 metadata 88 00, item 94 metadata 00 00. */
    const uint8_t old_meta[] = {0x88, 0}, incoming_meta[] = {0, 0};
    const uint8_t external[] = {0x98, 0};
    counts.category7 = 9;
    assert(nexus_v1_inventory_slot_project(0, incoming, old, 0, 0,
        old_meta, incoming_meta, &counts, 0, &out));
    assert(out.counts.category7 == 6 && out.flags == 0x100200);
    assert(out.transaction.slot.item == 94 && out.transaction.handled);
    assert(counts.category7 == 9);
    assert(nexus_v1_inventory_slot_project(2, empty, old, 0, 0,
        old_meta, 0, &counts, 0, &out));
    assert(out.counts.category7 == 6 && out.flags == 0x200);
    assert(out.transaction.slot.item == -1);
    assert(nexus_v1_inventory_slot_project(2, incoming, old, 0, 1,
        0, 0, &counts, 0, &out));
    assert(out.counts.category7 == 9 && out.flags == 0 && !out.transaction.handled);
    saved = out;
    assert(!nexus_v1_inventory_slot_project(0, incoming, old, 0, 0,
        old_meta, external, &counts, 0, &out));
    assert(!memcmp(&out, &saved, sizeof(out)));
    assert(!nexus_v1_inventory_slot_project(7, incoming, old, 0, 0,
        old_meta, incoming_meta, &counts, 0, &out));
    assert(!memcmp(&out, &saved, sizeof(out)));
    assert(!nexus_v1_inventory_slot_project(0, empty, (Nexus_V1_InventoryPair){28, 0},
        0, 0, old_meta, 0, &counts, 0, &out));
    assert(!memcmp(&out, &saved, sizeof(out)));
    assert(!nexus_v1_inventory_slot_project(6, (Nexus_V1_InventoryPair){161, 0}, empty,
        1, 1, 0, incoming_meta, &counts, 0, &out));
    assert(!memcmp(&out, &saved, sizeof(out)));
    assert(nexus_v1_inventory_slot_project(1, empty, empty, 0, 0,
        0, 0, &counts, 0, &out));
    assert(out.flags == 0 && out.counts.category7 == 9);
    return 0;
}
