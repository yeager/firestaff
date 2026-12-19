#include "nexus_v1_inventory_resource_counts.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    Nexus_V1_InventoryResourceCounts counts = {{{0}}, 0}, before;
    /* Retail stat-bars capture item 164 has metadata 88 00. */
    const uint8_t observed[] = {0x88, 0x00};
    const uint8_t external[] = {0x88, 0x98};
    const uint8_t negative_quantity[] = {0x10, 0x00};
    assert(nexus_v1_inventory_resource_counts_apply(164, observed, 1, &counts));
    assert(counts.category7 == 3);
    assert(nexus_v1_inventory_resource_counts_apply(164, observed, -1, &counts));
    assert(counts.category7 == 0);
    assert(nexus_v1_inventory_resource_counts_apply(1, negative_quantity, 1, &counts));
    assert(counts.bytes[0][0] == 251 && counts.bytes[0][1] == 251 &&
           counts.bytes[0][2] == 251);
    before = counts;
    assert(!nexus_v1_inventory_resource_counts_apply(1, external, 1, &counts));
    assert(!memcmp(&before, &counts, sizeof(counts)));
    assert(nexus_v1_inventory_resource_counts_apply(-1, 0, 1, &counts));
    assert(!memcmp(&before, &counts, sizeof(counts)));
    assert(!nexus_v1_inventory_resource_counts_apply(-2, observed, 1, &counts));
    return 0;
}
