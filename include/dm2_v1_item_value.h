#ifndef FIRESTAFF_DM2_V1_ITEM_VALUE_H
#define FIRESTAFF_DM2_V1_ITEM_VALUE_H

/* DM2_query_48ae_05ae (SKULLWIN/c_querydb.cpp:2801): what an item is worth
 * to a creature, read from the mounted GDAT. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DM2_V1_QUERY_48AE_05AE_DOS = 0,
    DM2_V1_QUERY_48AE_05AE_SPX_V4 = 4,
    DM2_V1_QUERY_48AE_05AE_SPX_V5 = 5
} DM2_V1_Query48ae05aeVariant;

struct DM2_V1_AssetLoader;
/* Source-ready adapter for DM2_14cd_2807. Returns zero if any required GDAT
   word or item-mask lookup is unavailable. */
int dm2_v1_query_48ae_05ae_asset_loader(
    uint16_t itemspec, uint8_t creature_type, uint16_t creature_word8,
    int32_t argl0, int32_t argl1, int32_t charges, int32_t *out_value,
    const struct DM2_V1_AssetLoader *loader);
int dm2_v1_query_48ae_05ae_asset_loader_variant(
    DM2_V1_Query48ae05aeVariant variant, uint16_t itemspec,
    uint8_t creature_type, uint16_t creature_word8, int32_t argl0,
    int32_t argl1, int32_t charges, int32_t *out_value,
    const struct DM2_V1_AssetLoader *loader);
int32_t dm2_v1_query_48ae_05ae_skproject_callback(
    uint16_t distinctive_type, uint8_t creature_type, uint16_t creature_word8,
    int32_t argl0, int32_t argl1, int32_t charges, int32_t *out_value,
    void *loader);

#ifdef __cplusplus
}
#endif

#endif
