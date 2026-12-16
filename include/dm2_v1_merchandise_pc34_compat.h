#ifndef FIRESTAFF_DM2_V1_MERCHANDISE_PC34_COMPAT_H
#define FIRESTAFF_DM2_V1_MERCHANDISE_PC34_COMPAT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SKULLWIN c_creature.cpp PLACE_MERCHANDISE (2411): move accepted items
 * from a merchant's possession chain to its tile. Returns 0 if anything
 * moved, 1 otherwise. */
typedef struct {
    int (*is_merchant)(void *ctx, int creature_idx);
    int32_t (*next_inventory_item)(void *ctx, int creature_idx);
    int (*bulk_transfer_active)(void *ctx, int creature_idx);
    int (*is_container_moneybox)(void *ctx, int32_t item);
    void (*mark_moneybox_opened)(void *ctx, int32_t item);
    void (*place_item_on_shop_tile)(void *ctx, int creature_idx,
                                    int32_t item);
    void (*queue_shop_noise)(void *ctx, int creature_idx, int32_t item);
} DM2_V1_PlaceMerchandiseCallbacks;

int32_t dm2_v1_place_merchandise(
    int creature_idx, const DM2_V1_PlaceMerchandiseCallbacks *cb, void *ctx);

/* SKULLWIN c_creature.cpp TAKE_MERCHANDISE (2509): reclaim accepted items
 * from the merchant's tile into its possession chain. Returns 0 if anything
 * moved, 1 otherwise. */
typedef struct {
    int (*is_merchant)(void *ctx, int creature_idx);
    int32_t (*next_shop_item)(void *ctx, int creature_idx);
    int (*bulk_transfer_active)(void *ctx, int creature_idx);
    void (*take_item_into_inventory)(void *ctx, int creature_idx,
                                     int32_t item);
} DM2_V1_TakeMerchandiseCallbacks;

int32_t dm2_v1_take_merchandise(
    int creature_idx, const DM2_V1_TakeMerchandiseCallbacks *cb, void *ctx);

#ifdef __cplusplus
}
#endif

#endif
