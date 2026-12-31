/* What an item is worth to a creature.
 *
 * Port of DM2_query_48ae_05ae (SKULLWIN/c_querydb.cpp:2801) and its adapter
 * for the mounted GDAT. It lives apart from dm2_v1_querydb_pc34_compat.c
 * because the live creature code uses it, while the rest of that module is
 * an audit-only transcription that must stay out of the production archive.
 */
#include "dm2_v1_querydb_pc34_compat.h"

#include <string.h>

int16_t dm2_v1_get_itemdb_of_itemspec_actuator(uint16_t itemspec);
int16_t dm2_v1_get_itemtype_of_itemspec_actuator(uint16_t itemspec);
int16_t dm2_v1_get_max_charge(uint16_t record_word);
int dm2_v1_asset_load_word_value(
    const struct DM2_V1_AssetLoader *loader, int category, int index,
    int field, uint16_t *out_value);
int dm2_v1_query_creatures_item_mask_bytes(
    const struct DM2_V1_AssetLoader *loader, int creature_index,
    int text_field_base, int is_creature, uint8_t out_mask[64]);

/* SKULLWIN/c_querydb.cpp:2801 DM2_query_48ae_05ae — item-versus-creature
   value calculation. Arithmetic narrows at the same U16 destinations as the
   source; GDAT and mask data come only from source-owned callbacks. */
int32_t dm2_v1_query_48ae_05ae_variant(
    int32_t itemspec, int32_t creature_type, int32_t slot,
    int32_t adjust_percent, int32_t increase, int32_t charges,
    DM2_V1_Query48ae05aeVariant variant,
    const DM2_V1_QueryDbCallbacks *cb, void *ctx)
{
    uint8_t item_mask[64];
    uint16_t item_word = (uint16_t)itemspec;
    uint16_t item_type;
    uint16_t value;
    int item_db;
    int item_cls;
    int item_index;
    uint16_t slot_word;
    uint8_t slot_byte;
    uint8_t first_word_index;
    uint8_t second_word_index;
    uint8_t adjust_word_index;
    int32_t first_mask_index;
    int32_t second_mask_index;
    int32_t second_mask_creature;
    int32_t field;

    if (!cb || !cb->query_gdat_entry_data_index ||
        !cb->query_cls1_from_record || slot < 0 || slot > 0xffff ||
        creature_type < 0 || creature_type > 0xff ||
        (variant != DM2_V1_QUERY_48AE_05AE_DOS &&
         variant != DM2_V1_QUERY_48AE_05AE_SPX_V4 &&
         variant != DM2_V1_QUERY_48AE_05AE_SPX_V5))
        return 0;

    item_type = (uint16_t)dm2_v1_get_itemtype_of_itemspec_actuator(item_word);
    item_db = dm2_v1_get_itemdb_of_itemspec_actuator(item_word);
    if (item_db < 0 || item_db > 0x0f) return 0;
    item_cls = cb->query_cls1_from_record(ctx, (int32_t)((uint16_t)item_db << 10));
    if (item_cls == 0xff) return 0;
    item_index = (int)(item_word >> 3);
    if (item_index >= (int)sizeof(item_mask)) return 0;
    slot_word = (uint16_t)slot;
    slot_byte = (uint8_t)slot_word;
    second_mask_creature = creature_type;
    if (variant == DM2_V1_QUERY_48AE_05AE_SPX_V4) {
        uint16_t v4_first_mask_word = (uint16_t)(slot_word * 3u + 18u);
        first_word_index = (uint8_t)(v4_first_mask_word * 3u + 0xa2u);
        first_mask_index = (uint8_t)v4_first_mask_word;
        second_word_index = (uint8_t)(slot_word * 3u + 0xa1u);
        second_mask_index = (uint8_t)(slot_word * 3u + 17u);
        adjust_word_index = (uint8_t)((uint8_t)(slot_word * 3u) + 0xa0u);
    } else if (variant == DM2_V1_QUERY_48AE_05AE_SPX_V5) {
        first_word_index = (uint8_t)(slot_byte * 3u + 0xa2u);
        first_mask_index = (int16_t)(uint16_t)(slot_word * 3u + 0x12u);
        second_word_index = (uint8_t)(slot_byte * 3u + 0xa1u);
        second_mask_index = (int16_t)(uint16_t)(slot_word * 3u + 0x11u);
        /* The source has an unresolved TODO for this literal mask owner. */
        second_mask_creature = 0x64;
        adjust_word_index = (uint8_t)(slot_byte * 3u + 0xa0u);
    } else {
        first_word_index = (uint8_t)(slot_byte * 3u + 0xa2u);
        first_mask_index = (uint8_t)(slot_word * 3u + 0x12u);
        second_word_index = (uint8_t)(slot_byte * 3u + 0xa1u);
        second_mask_index = (uint8_t)(slot_word * 3u + 0x11u);
        adjust_word_index = (uint8_t)(slot_byte * 3u + 0xa0u);
    }

    value = (uint16_t)cb->query_gdat_entry_data_index(
        ctx, (int8_t)item_cls, (int8_t)item_type, 11, 2);

    /* Source fields and mask identifiers are narrowed to bytes. */
    field = first_word_index;
    {
        uint16_t percent = (uint16_t)cb->query_gdat_entry_data_index(
            ctx, 0x0f, (int8_t)creature_type, 11, (int8_t)field);
        if (percent != 0u) {
            if (!cb->query_creatures_item_mask) return 0;
            memset(item_mask, 0, sizeof(item_mask));
            if (cb->query_creatures_item_mask(ctx, creature_type,
                                               first_mask_index,
                                               item_mask, 0) != 0 &&
                (item_mask[item_index] & (uint8_t)(1u << (item_word & 7u))) != 0u)
                value = (uint16_t)(((uint32_t)value * percent) / 100u);
        }
    }

    field = second_word_index;
    {
        uint16_t percent = (uint16_t)cb->query_gdat_entry_data_index(
            ctx, 0x0f, (int8_t)creature_type, 11, (int8_t)field);
        if (percent != 0u) {
            if (!cb->query_creatures_item_mask) return 0;
            memset(item_mask, 0, sizeof(item_mask));
            if (cb->query_creatures_item_mask(ctx, second_mask_creature,
                                               second_mask_index,
                                               item_mask, 0) != 0 &&
                (item_mask[item_index] & (uint8_t)(1u << (item_word & 7u))) != 0u)
                value = (uint16_t)(((uint32_t)value * percent) / 100u);
        }
    }

    if (charges < 0) {
        int max_charge;
        if (!cb->get_max_charge) return 0;
        max_charge = cb->get_max_charge(
            ctx, (int16_t)(((uint16_t)item_db << 10) & 0xffffu));
        charges = (uint16_t)max_charge;
    }
    value = (uint16_t)(value + (uint16_t)(
        (uint16_t)cb->query_gdat_entry_data_index(
            ctx, (int8_t)item_cls, (int8_t)item_type, 11, 0x35) *
        (uint16_t)charges));

    if (adjust_percent != 0) {
        uint16_t percent = (uint16_t)cb->query_gdat_entry_data_index(
            ctx, 0x0f, (int8_t)creature_type, 11,
            (int8_t)adjust_word_index);
        uint16_t delta;
        if (percent == 0u) percent = 10u;
        delta = (uint16_t)(((uint32_t)value * percent) / 100u);
        if (increase != 0) {
            value = (uint16_t)(value + delta);
        } else if (variant == DM2_V1_QUERY_48AE_05AE_SPX_V4) {
            /* SPX v4 subtracts the U16 delta without the DOS floor/minimum. */
            value = (uint16_t)(value - delta);
        } else if (value > 1u) {
            if (delta < 1u) delta = 1u;
            value = (uint16_t)(value - delta);
        }
    }
    return (int32_t)value;
}

int32_t dm2_v1_query_48ae_05ae(
    int32_t itemspec, int32_t creature_type, int32_t slot,
    int32_t adjust_percent, int32_t increase, int32_t charges,
    const DM2_V1_QueryDbCallbacks *cb, void *ctx)
{
    return dm2_v1_query_48ae_05ae_variant(
        itemspec, creature_type, slot, adjust_percent, increase, charges,
        DM2_V1_QUERY_48AE_05AE_DOS, cb, ctx);
}

typedef struct {
    const struct DM2_V1_AssetLoader *loader;
    int missing_data;
} DM2_V1_Query48ae05aeLoaderContext;

static uint8_t dm2_query48ae05ae_cls1(void *ctx, int32_t record)
{
    DM2_V1_Query48ae05aeLoaderContext *loader_ctx =
        (DM2_V1_Query48ae05aeLoaderContext *)ctx;
    /* SKULLWIN/dm2data.cpp table1d3298: GDAT class of each record type. */
    static const uint8_t table1d3298[16] = {
        0x0e, 0x18, 0xff, 0xff, 0x0f, 0x10, 0x11, 0x12,
        0x13, 0x14, 0x15, 0xff, 0xff, 0xff, 0xff, 0x0d
    };
    const uint8_t cls1 = table1d3298[((uint32_t)record >> 10) & 0x0fu];
    if (cls1 == 0xffu && loader_ctx) loader_ctx->missing_data = 1;
    return cls1;
}

static int16_t dm2_query48ae05ae_data_index(
    void *userdata, int8_t cls1, int8_t cls2, int8_t entry_type, int8_t field)
{
    DM2_V1_Query48ae05aeLoaderContext *ctx =
        (DM2_V1_Query48ae05aeLoaderContext *)userdata;
    uint16_t value = 0u;
    if (!ctx || entry_type != 11 || !ctx->loader) {
        if (ctx) ctx->missing_data = 1;
        return 0;
    }
    /* QUERY_GDAT_ENTRY_DATA_INDEX answers 0 for an entry that is not there;
     * many items leave out values that are 0. */
    if (!dm2_v1_asset_load_word_value(ctx->loader, (uint8_t)cls1,
                                      (uint8_t)cls2, (uint8_t)field, &value))
        value = 0u;
    return (int16_t)value;
}

static int32_t dm2_query48ae05ae_item_mask(
    void *userdata, int32_t creature_type, int32_t mask_idx,
    uint8_t mask_out[64], int32_t flag)
{
    DM2_V1_Query48ae05aeLoaderContext *ctx =
        (DM2_V1_Query48ae05aeLoaderContext *)userdata;
    if (!ctx || !mask_out || creature_type < 0 || creature_type > 0xff ||
        mask_idx < -0x8000 || mask_idx > 0x7fff || flag < 0 || flag > 1 ||
        !dm2_v1_query_creatures_item_mask_bytes(
            ctx->loader, creature_type, mask_idx, flag, mask_out)) {
        if (ctx) ctx->missing_data = 1;
        return 0;
    }
    return 1;
}

static int16_t dm2_query48ae05ae_max_charge(void *ctx, int16_t item_class)
{
    (void)ctx;
    return dm2_v1_get_max_charge((uint16_t)item_class);
}

int dm2_v1_query_48ae_05ae_asset_loader_variant(
    DM2_V1_Query48ae05aeVariant variant,
    uint16_t itemspec, uint8_t creature_type, uint16_t creature_word8,
    int32_t argl0, int32_t argl1, int32_t charges, int32_t *out_value,
    const struct DM2_V1_AssetLoader *loader)
{
    DM2_V1_Query48ae05aeLoaderContext ctx;
    DM2_V1_QueryDbCallbacks cb;
    int item_db;
    if (out_value) *out_value = 0;
    if (!out_value || !loader) return 0;
    if (variant != DM2_V1_QUERY_48AE_05AE_DOS &&
        variant != DM2_V1_QUERY_48AE_05AE_SPX_V4 &&
        variant != DM2_V1_QUERY_48AE_05AE_SPX_V5)
        return 0;
    item_db = dm2_v1_get_itemdb_of_itemspec_actuator(itemspec);
    if (item_db < 0 || item_db > 0x0f || (itemspec >> 3) >= 64u) return 0;
    memset(&ctx, 0, sizeof(ctx));
    ctx.loader = loader;
    memset(&cb, 0, sizeof(cb));
    cb.query_gdat_entry_data_index = dm2_query48ae05ae_data_index;
    cb.query_cls1_from_record = dm2_query48ae05ae_cls1;
    cb.query_creatures_item_mask = dm2_query48ae05ae_item_mask;
    cb.get_max_charge = dm2_query48ae05ae_max_charge;
    *out_value = dm2_v1_query_48ae_05ae_variant(
        itemspec, creature_type, creature_word8, argl0, argl1, charges,
        variant, &cb, &ctx);
    return ctx.missing_data == 0;
}

int dm2_v1_query_48ae_05ae_asset_loader(
    uint16_t itemspec, uint8_t creature_type, uint16_t creature_word8,
    int32_t argl0, int32_t argl1, int32_t charges, int32_t *out_value,
    const struct DM2_V1_AssetLoader *loader)
{
    return dm2_v1_query_48ae_05ae_asset_loader_variant(
        DM2_V1_QUERY_48AE_05AE_DOS, itemspec, creature_type, creature_word8,
        argl0, argl1, charges, out_value, loader);
}

int32_t dm2_v1_query_48ae_05ae_skproject_callback(
    uint16_t distinctive_type, uint8_t creature_type, uint16_t creature_word8,
    int32_t argl0, int32_t argl1, int32_t charges, int32_t *out_value,
    void *loader)
{
    return dm2_v1_query_48ae_05ae_asset_loader(
        distinctive_type, creature_type, creature_word8, argl0, argl1,
        charges, out_value, (const struct DM2_V1_AssetLoader *)loader);
}
