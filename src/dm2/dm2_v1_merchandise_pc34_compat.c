/* Source callback algorithm for the DM2 merchant creature handlers. */
#include "dm2_v1_merchandise_pc34_compat.h"

int32_t dm2_v1_place_merchandise(
    int creature_idx, const DM2_V1_PlaceMerchandiseCallbacks *cb, void *ctx)
{
    if (!cb)
        return 1;
    if (!cb->is_merchant || !cb->is_merchant(ctx, creature_idx))
        return 1;

    int placed_any = 0;
    for (;;) {
        int32_t item = cb->next_inventory_item ? cb->next_inventory_item(ctx, creature_idx) : -1;
        if (item < 0)
            break;
        if (cb->is_container_moneybox && cb->is_container_moneybox(ctx, item)) {
            if (cb->mark_moneybox_opened)
                cb->mark_moneybox_opened(ctx, item);
        }
        if (cb->place_item_on_shop_tile)
            cb->place_item_on_shop_tile(ctx, creature_idx, item);
        if (!placed_any && cb->queue_shop_noise)
            cb->queue_shop_noise(ctx, creature_idx, item);
        placed_any = 1;
        if (!cb->bulk_transfer_active || !cb->bulk_transfer_active(ctx, creature_idx))
            break;
    }
    return placed_any ? 0 : 1;
}

int32_t dm2_v1_take_merchandise(
    int creature_idx, const DM2_V1_TakeMerchandiseCallbacks *cb, void *ctx)
{
    if (!cb)
        return 1;
    if (!cb->is_merchant || !cb->is_merchant(ctx, creature_idx))
        return 1;

    int taken_any = 0;
    for (;;) {
        int32_t item = cb->next_shop_item ? cb->next_shop_item(ctx, creature_idx) : -1;
        if (item < 0)
            break;
        if (cb->take_item_into_inventory)
            cb->take_item_into_inventory(ctx, creature_idx, item);
        taken_any = 1;
        if (!cb->bulk_transfer_active || !cb->bulk_transfer_active(ctx, creature_idx))
            break;
    }
    return taken_any ? 0 : 1;
}
