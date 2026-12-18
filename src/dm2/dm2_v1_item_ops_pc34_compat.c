/* DM2 V1 item operations — skproject c_item.cpp. */

#include "dm2_v1_item_ops_pc34_compat.h"

#include "dm2_v1_champion_hud_helpers.h"
#include "dm2_v1_skproject_core.h"
#include <stddef.h>
#include <string.h>

#define OBJECT_NULL_WORD 0xFFFFu
#define OBJECT_END_WORD  0xFFFEu

/* ---- DM2_RETRIEVE_ITEM_BONUS (c_item.cpp:22) ---- */
int16_t dm2_v1_retrieve_item_bonus(
    uint16_t record_word, uint8_t bonus_idx,
    int16_t equipped, int16_t context,
    const DM2_V1_ItemBonusCallbacks *cb, void *ctx)
{
    if (!cb) return 0;
    int16_t val = cb->query_gdat_dbspec_word(ctx, record_word, bonus_idx);
    if (val == 0) return 0;
    if ((val & 0x4000) == 0) {
        /* Non-conditional bonus.  SKProject bitem.cpp:31-44 copies the
         * queried word to RG4, clears RG4's low byte by XORing it with
         * RG1Blo, then retains only RG4Bhi's sign bit when the item is not
         * equipped.  The resulting admission test is therefore bit 15 of
         * the original DB/GDAT word; shifting a signed int16 (the former
         * implementation) tests unrelated bits for values such as 0x0100. */
        if (equipped == 0 && (((uint16_t)val & 0x8000u) == 0u))
            return 0;
    } else {
        /* Conditional bonus: only applies in context 0xFFFE, 2, or 3 */
        if (context != (int16_t)0xFFFE && context != 2 && context != 3)
            return 0;
    }
    int16_t result = dm2_v1_skproject_cutlx8((int32_t)val);
    return (context >= 0) ? result : -result;
}

/* SPX v4 skitem.cpp:56 keeps the entire signed GDAT word. DOS and SPX v5
 * use CUTLX8, so those edition paths continue through the function above. */
int16_t dm2_v1_retrieve_item_bonus_spx_v4(
    uint16_t record_word, uint8_t bonus_idx,
    int16_t equipped, int16_t context,
    const DM2_V1_ItemBonusCallbacks *cb, void *ctx)
{
    if (!cb || !cb->query_gdat_dbspec_word) return 0;
    int16_t value = cb->query_gdat_dbspec_word(ctx, record_word, bonus_idx);
    if (value == 0) return 0;
    if ((value & 0x4000) != 0) {
        if (context != (int16_t)0xfffe && context != 2 && context != 3)
            return 0;
    } else if (equipped == 0 && (((uint16_t)value & 0x8000u) == 0u)) {
        return 0;
    }
    if (context >= 0) return value;
    uint16_t negated = (uint16_t)(0u - (uint16_t)value);
    return negated < 0x8000u
        ? (int16_t)negated
        : (int16_t)((int32_t)negated - 0x10000);
}

/* DOS dm2byg.cpp:1536 has a distinct conditional-bonus context gate. */
int16_t dm2_v1_retrieve_item_bonus_dos(
    uint16_t record_word, uint8_t bonus_idx,
    int16_t equipped, int16_t context,
    const DM2_V1_ItemBonusCallbacks *cb, void *ctx)
{
    if (!cb || !cb->query_gdat_dbspec_word) return 0;
    int16_t value = cb->query_gdat_dbspec_word(ctx, record_word, bonus_idx);
    if (value == 0) return 0;
    if ((value & 0x4000) != 0) {
        if (context == 3) return 0;
    } else if (equipped == 0 && (((uint16_t)value & 0x8000u) == 0u)) {
        return 0;
    }
    int16_t result = dm2_v1_skproject_cutlx8((int32_t)value);
    return context < 0 ? (int16_t)-result : result;
}

/* ---- DM2_IS_MISCITEM_DRINK_WATER (c_item.cpp:528) ---- */
int dm2_v1_is_miscitem_drink_water(
    uint16_t record_word,
    const DM2_V1_DrinkWaterCallbacks *cb, void *ctx)
{
    if (!cb || !cb->query_gdat_dbspec_word || !cb->add_item_charge)
        return 0;
    int16_t drinkable = cb->query_gdat_dbspec_word(ctx, record_word, 0);
    if ((drinkable & 1) == 0)
        return 0;
    int16_t charges = cb->add_item_charge(ctx, record_word, 0);
    if (charges == 0)
        return 0;
    cb->add_item_charge(ctx, record_word, -1);
    if (record_word == cb->item_in_hand && cb->retake_object)
        cb->retake_object(ctx, record_word);
    return 1;
}

/* ---- DM2_F958 (c_item.cpp:1034) ---- */
int16_t dm2_v1_f958(uint16_t record_word,
                     const DM2_V1_ItemValueCallbacks *cb, void *ctx)
{
    if (!cb || !cb->query_item_value) return -1;
    int16_t value = cb->query_item_value(ctx, record_word, 2);
    return (value <= -1) ? value : -1;
}

/* ---- DM2_GET_MAX_CHARGE (c_item.cpp:344) ---- */
int16_t dm2_v1_get_max_charge(uint16_t record_word)
{
    if (record_word == OBJECT_NULL_WORD) return 0;
    uint16_t db_type = (record_word >> 10) & 0xF;
    if (db_type < 6) return (db_type == 5) ? 0x0F : 0;
    if (db_type == 6) return 0x0F;
    return (db_type == 0x0A) ? 3 : 0;
}

/* ---- DM2_ADD_ITEM_CHARGE (c_item.cpp:251) ---- */
int16_t dm2_v1_add_item_charge(
    uint16_t record_word, int16_t delta,
    const DM2_V1_ChargeCallbacks *cb, void *ctx)
{
    if (!cb || record_word == OBJECT_NULL_WORD) return 0;
    uint8_t *rec = cb->get_record_address(ctx, record_word);
    if (!rec) return 0;
    uint16_t db_type = (record_word >> 10) & 0xF;
    uint16_t w2 = (uint16_t)(rec[2] | (rec[3] << 8));
    int16_t current = 0;
    int16_t max_val = 0;

    if (db_type == 5) {
        current = (int16_t)((w2 * 4) >> 12);
        max_val = 0x0F;
    } else if (db_type == 6) {
        current = (int16_t)((w2 * 8) >> 12);
        max_val = 0x0F;
    } else if (db_type == 0x0A) {
        current = (int16_t)(w2 >> 14);
        max_val = 3;
    } else {
        return 0;
    }

    int16_t new_val = current + delta;
    if (new_val < 0) new_val = 0;
    if (new_val > max_val) new_val = max_val;
    int16_t result = new_val;
    uint16_t masked = (uint16_t)(new_val & 0x0F);

    if (db_type == 5) {
        rec[3] = (rec[3] & 0xC3) | (uint8_t)0;
        uint16_t nw = (uint16_t)(rec[2] | (rec[3] << 8));
        nw = (nw & ~0x3C00) | (masked << 10);
        rec[2] = (uint8_t)(nw & 0xFF);
        rec[3] = (uint8_t)((nw >> 8) & 0xFF);
    } else if (db_type == 6) {
        rec[3] = (rec[3] & 0xE1) | (uint8_t)0;
        uint16_t nw = (uint16_t)(rec[2] | (rec[3] << 8));
        nw = (nw & ~0x1E00) | (masked << 9);
        rec[2] = (uint8_t)(nw & 0xFF);
        rec[3] = (uint8_t)((nw >> 8) & 0xFF);
    } else { /* 0x0A */
        uint16_t val3 = (uint16_t)(new_val & 0x03);
        rec[3] &= 0x3F;
        uint16_t nw = (uint16_t)(rec[2] | (rec[3] << 8));
        nw |= (val3 << 14);
        rec[2] = (uint8_t)(nw & 0xFF);
        rec[3] = (uint8_t)((nw >> 8) & 0xFF);
    }
    return result;
}

/* ---- DM2_QUERY_ITEM_WEIGHT (c_item.cpp:496) ---- */
int16_t dm2_v1_query_item_weight(
    uint16_t record_word,
    const DM2_V1_ItemValueCallbacks *cb, void *ctx)
{
    if (!cb) return 0;
    return cb->query_item_value(ctx, record_word, 1);
}

/* ---- DM2_GET_ITEM_NAME (c_item.cpp:502) ---- */
DM2_V1_ItemNameReceipt dm2_v1_get_item_name(
    uint16_t record_word,
    const DM2_V1_ItemNameCallbacks *cb, void *ctx)
{
    DM2_V1_ItemNameReceipt receipt;
    receipt.name = NULL;
    receipt.hero_index = -1;
    if (!cb) return receipt;

    uint8_t cls1 = cb->query_cls1(ctx, record_word);
    uint8_t cls2 = cb->query_cls2(ctx, record_word);

    /* Check if this is a hero bones item (cls1=0x15, cls2=0) */
    if (cls1 == 0x15 && cls2 == 0) {
        const uint8_t *rec = cb->get_record_address(ctx, record_word);
        if (rec) {
            uint16_t w2 = (uint16_t)(rec[2] | (rec[3] << 8));
            int16_t hero_idx = (int16_t)(w2 >> 14);
            if (hero_idx >= 0 && (uint16_t)hero_idx < cb->heros_in_party)
                receipt.hero_index = hero_idx;
        }
    }
    receipt.name = cb->query_gdat_item_name(ctx, cls1, cls2);
    return receipt;
}

/* Source: SKULLWIN/c_record.cpp:454, c_record.cpp:203 and
 * c_item.cpp:502; SkWinCore.cpp QUERY_GDAT_ITEM_NAME.  Keep the complete
 * owner chain in one receipt.  In particular, a caller cannot turn a
 * category/index fixture into a name without first proving that the DB5..10
 * record exists in the validated source pool. */
int dm2_v1_query_source_item_name_receipt(
    uint16_t record_word,
    const DM2_V1_RecordPoolSet *pools,
    const DM2_V1_AssetLoader *loader,
    DM2_V1_SourceItemNameReceipt *out_receipt)
{
    DM2_V1_SourceItemNameReceipt receipt;
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    uint8_t cls1 = 0xffu;
    uint8_t cls2 = 0xffu;

    memset(&receipt, 0, sizeof(receipt));
    receipt.record_word = record_word;
    receipt.record_type = (uint8_t)((record_word >> 10) & 0x0fu);
    if (receipt.record_type < 5u || receipt.record_type > 10u) {
        receipt.blocked_not_item = 1u;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    if (!pools || !loader ||
        !dm2_v1_record_pool_address(pools, (int16_t)record_word)) {
        receipt.blocked_record_owner = 1u;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    if (!dm2_v1_skproject_query_cls1_from_record_ex(
            record_word, pools, &cls1, &cls1_receipt) ||
        !dm2_v1_skproject_query_cls2_from_record(
            record_word, pools, &cls2, &cls2_receipt) ||
        !cls1_receipt.valid || !cls2_receipt.valid ||
        cls1 == 0xffu || cls2 == 0xffu) {
        receipt.blocked_classification = 1u;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    receipt.cls1 = cls1;
    receipt.cls2 = cls2;
    if (!dm2_v1_query_gdat_item_name_receipt(
            loader, (int)cls1, (int)cls2, &receipt.gdat)) {
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    receipt.accepted = 1u;
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

typedef struct {
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    int invalid;
} DM2_V1_SksaveItemBonusContext;

static uint32_t dm2_v1_sksave_item_bonus_hash_word(uint32_t hash,
                                                    uint16_t word)
{
    hash ^= (uint8_t)(word & 0xffu);
    hash *= 16777619u;
    hash ^= (uint8_t)(word >> 8);
    return hash * 16777619u;
}

static int dm2_v1_sksave_item_bonus_classify(
    DM2_V1_SksaveItemBonusContext *context, uint16_t record_word,
    uint8_t *out_cls1, uint8_t *out_cls2)
{
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    uint8_t cls1 = 0xffu;
    uint8_t cls2 = 0xffu;

    if (!context || !context->pools || !context->loader ||
        !dm2_v1_record_pool_address(context->pools, (int16_t)record_word) ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            record_word, context->pools, &cls1, &cls1_receipt) ||
        !dm2_v1_skproject_query_cls2_from_record(
            record_word, context->pools, &cls2, &cls2_receipt) ||
        !cls1_receipt.valid || !cls2_receipt.valid ||
        cls1 == 0xffu || cls2 == 0xffu) {
        if (context) context->invalid = 1;
        return 0;
    }
    if (out_cls1) *out_cls1 = cls1;
    if (out_cls2) *out_cls2 = cls2;
    return 1;
}

static uint16_t dm2_v1_sksave_item_bonus_query_dbspec(
    void *ctx, uint16_t record_word, int16_t data_index)
{
    DM2_V1_SksaveItemBonusContext *context =
        (DM2_V1_SksaveItemBonusContext *)ctx;
    uint8_t cls1 = 0xffu;
    uint8_t cls2 = 0xffu;
    uint16_t value = 0u;

    if (record_word == OBJECT_NULL_WORD) return 0u;
    if (!context || !context->pools ||
        !dm2_v1_record_pool_address(context->pools,
                                     (int16_t)record_word)) {
        if (context) context->invalid = 1;
        return 0u;
    }
    /* c_item.cpp::PROCESS_ITEM_BONUS is a void source walk. A restored
     * non-item object can reach it through an inventory root; the original
     * DBSPEC query returns zero and the bonus walk becomes a no-op. Keep
     * strict DB5..DB10 ownership for actual item queries, but do not turn a
     * valid DB0..DB4/DB14/DB15 record into a synthetic item. */
    {
        const int record_type = dm2_v1_record_handle_pool(
            (int16_t)record_word);
        if (record_type < 5 || record_type > 10) return 0u;
    }
    if (!dm2_v1_sksave_item_bonus_classify(context, record_word,
                                            &cls1, &cls2)) {
        return 0u;
    }
    /* c_record.cpp::DM2_QUERY_GDAT_DBSPEC_WORD_VALUE asks dtWordValue
     * (11).  A missing source entry is the original query's zero result,
     * not a host-supplied replacement. */
    (void)dm2_v1_query_gdat_entry_data_index(
        context->loader, (int)cls1, (int)cls2, 11, (int)data_index, &value);
    return value;
}

/* c_item.cpp::DM2_QUERY_ITEM_VALUE follows DB9::w2 directly through the
 * source record graph.  Keep that traversal beside the existing source
 * classifier: a separate host item tree would lose the ownership link to
 * c_record/GDAT and could silently invent container contents. */
#define DM2_V1_SOURCE_ITEM_WEIGHT_MAX_DEPTH 32u

static uint16_t dm2_v1_source_item_weight_read_word(
    const DM2_V1_SksaveItemBonusContext *context,
    const uint8_t *record, size_t offset)
{
    if (!context || !context->pools || !record) return 0u;
    if (context->pools->source_words_big_endian)
        return (uint16_t)(((uint16_t)record[offset] << 8) | record[offset + 1u]);
    return (uint16_t)(record[offset] |
                      ((uint16_t)record[offset + 1u] << 8));
}

static int dm2_v1_source_item_weight_add_charge(
    DM2_V1_SksaveItemBonusContext *context, uint16_t record_word,
    uint16_t *out_charge)
{
    const uint8_t *record;
    DM2_V1_SkprojectItemChargeReceipt receipt;
    uint16_t record_w2;
    uint16_t charge;
    int db_type;

    if (!context || !out_charge) return 0;
    db_type = dm2_v1_record_handle_pool((int16_t)record_word);
    if (db_type < 0 || db_type >= DM2_V1_RECORD_POOL_COUNT ||
        context->pools->pools[db_type].record_size < 4 ||
        !(record = dm2_v1_record_pool_address(
              context->pools, (int16_t)record_word))) return 0;
    /* QUERY_ITEM_WEIGHT calls ADD_ITEM_CHARGE(record, 0), which writes back
     * the same logical charge while also clearing reserved bits in live W2.
     * Its result is read-only here: run the source charge operation on a
     * local W2 copy instead. */
    record_w2 = dm2_v1_source_item_weight_read_word(context, record, 2u);
    charge = dm2_v1_skproject_add_item_charge(
        record_word, &record_w2, 0, &receipt);
    if (!receipt.valid || context->invalid) return 0;
    *out_charge = charge;
    return 1;
}

static int dm2_v1_source_item_weight_value(
    DM2_V1_SksaveItemBonusContext *context, uint16_t record_word,
    unsigned depth, DM2_V1_SourceItemWeightReceipt *receipt,
    int32_t *out_weight)
{
    const uint8_t *record;
    uint8_t cls1 = 0xffu;
    uint8_t cls2 = 0xffu;
    uint16_t base_weight;
    uint16_t charge_multiplier;
    int32_t value;
    int db_type;

    if (!context || !receipt || !out_weight ||
        record_word == OBJECT_NULL_WORD || record_word == OBJECT_END_WORD) {
        return 0;
    }
    if (depth >= DM2_V1_SOURCE_ITEM_WEIGHT_MAX_DEPTH) {
        receipt->blocked_recursion_limit = 1;
        return 0;
    }
    if (!dm2_v1_sksave_item_bonus_classify(context, record_word,
                                            &cls1, &cls2) ||
        !(record = dm2_v1_record_pool_address(context->pools,
                                               (int16_t)record_word))) {
        receipt->blocked_record_owner = 1;
        return 0;
    }
    db_type = dm2_v1_record_handle_pool((int16_t)record_word);
    if (db_type < 5 || db_type > 10) {
        receipt->blocked_record_owner = 1;
        return 0;
    }
    base_weight = dm2_v1_sksave_item_bonus_query_dbspec(
        context, record_word, 1);
    value = (int32_t)base_weight;
    receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
        receipt->source_hash, record_word);
    receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
        receipt->source_hash,
        dm2_v1_source_item_weight_read_word(context, record, 0u));
    receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
        receipt->source_hash,
        dm2_v1_source_item_weight_read_word(context, record, 2u));
    receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
        receipt->source_hash, base_weight);
    ++receipt->visited_object_count;

    /* c_item.cpp:373-383: only a nonzero dtWordValue(0x34) makes the
     * current source charge part of an item's weight. */
    charge_multiplier = dm2_v1_sksave_item_bonus_query_dbspec(
        context, record_word, 0x34);
    if (charge_multiplier != 0u) {
        uint16_t charge;
        if (!dm2_v1_source_item_weight_add_charge(context, record_word,
                                                   &charge)) {
            receipt->blocked_record_owner = 1;
            return 0;
        }
        value += (int32_t)charge * (int32_t)charge_multiplier;
        receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
            receipt->source_hash, charge_multiplier);
        receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
            receipt->source_hash, charge);
    }

    if (db_type == 9 && (record[4] & 0x06u) == 0u) {
        uint16_t child = dm2_v1_source_item_weight_read_word(
            context, record, 2u);
        uint16_t moneybox_marker = 0xffffu;
        int is_moneybox = dm2_v1_query_gdat_entry_data_index(
            context->loader, 0x14, cls2, 5, 0x40, &moneybox_marker) &&
            moneybox_marker != 0xffffu;
        int32_t moneybox_weight = 0;
        unsigned chain_guard = 0u;

        while (child != OBJECT_END_WORD) {
            int child_type;
            int16_t next;

            if (child == OBJECT_NULL_WORD || ++chain_guard >
                DM2_V1_SOURCE_ITEM_WEIGHT_MAX_DEPTH ||
                !dm2_v1_record_pool_address(context->pools, (int16_t)child) ||
                !dm2_v1_record_pool_next_link(context->pools,
                                              (int16_t)child, &next)) {
                receipt->blocked_chain = 1;
                return 0;
            }
            child_type = dm2_v1_record_handle_pool((int16_t)child);
            ++receipt->contained_object_count;
            if (is_moneybox && child_type == 10) {
                uint16_t child_weight;
                uint16_t child_w2;
                uint16_t child_charge;
                const uint8_t *child_record;

                if (!dm2_v1_sksave_item_bonus_classify(
                        context, child, NULL, NULL) ||
                    !(child_record = dm2_v1_record_pool_address(
                          context->pools, (int16_t)child)) ||
                    context->pools->pools[10].record_size < 4) {
                    receipt->blocked_record_owner = 1;
                    return 0;
                }
                child_weight = dm2_v1_sksave_item_bonus_query_dbspec(
                    context, child, 1);
                child_w2 = dm2_v1_source_item_weight_read_word(
                    context, child_record, 2u);
                /* Moneybox currency stacks use their six-bit count in W2
                 * bits 8..13, unlike ADD_ITEM_CHARGE's DB10 bits 14..15. */
                child_charge = (uint16_t)((child_w2 >> 8) & 0x3fu);
                moneybox_weight += (int32_t)child_weight *
                                   (int32_t)(child_charge + 1u);
                receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
                    receipt->source_hash, child);
                receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
                    receipt->source_hash, child_weight);
                receipt->source_hash = dm2_v1_sksave_item_bonus_hash_word(
                    receipt->source_hash, child_charge);
                ++receipt->visited_object_count;
                ++receipt->moneybox_currency_count;
            } else {
                int32_t child_value;

                if (!dm2_v1_source_item_weight_value(
                        context, child, depth + 1u, receipt, &child_value)) {
                    return 0;
                }
                value += child_value;
            }
            child = (uint16_t)next;
        }
        if (is_moneybox) value += (moneybox_weight + 4) / 5;
    }
    if (context->invalid) {
        receipt->blocked_record_owner = 1;
        return 0;
    }
    *out_weight = value;
    return 1;
}

int dm2_v1_query_source_item_weight(
    uint16_t record_word, const DM2_V1_RecordPoolSet *pools,
    const DM2_V1_AssetLoader *loader,
    DM2_V1_SourceItemWeightReceipt *out_receipt)
{
    DM2_V1_SourceItemWeightReceipt receipt;
    DM2_V1_SksaveItemBonusContext context;
    int32_t weight;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&receipt, 0, sizeof(receipt));
    memset(&context, 0, sizeof(context));
    receipt.root_object_id = record_word;
    receipt.source_hash = 2166136261u;
    if (!out_receipt || !pools || !pools->valid || !loader || !loader->loaded) {
        receipt.blocked = 1;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    if (record_word == OBJECT_NULL_WORD) {
        receipt.valid = 1;
        *out_receipt = receipt;
        return 1;
    }
    context.pools = pools;
    context.loader = loader;
    if (!dm2_v1_source_item_weight_value(&context, record_word, 0u,
                                         &receipt, &weight)) {
        receipt.blocked = 1;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    receipt.final_weight = weight;
    receipt.valid = 1;
    *out_receipt = receipt;
    return 1;
}

static int32_t dm2_v1_sksave_item_bonus_fit(void *ctx,
                                             uint16_t record_word,
                                             int16_t slot)
{
    DM2_V1_SksaveItemBonusContext *context =
        (DM2_V1_SksaveItemBonusContext *)ctx;
    DM2_V1_ItemFitForEquipReceipt fit;
    uint8_t cls1 = 0xffu;
    uint8_t cls2 = 0xffu;

    if (!dm2_v1_sksave_item_bonus_classify(context, record_word,
                                            &cls1, &cls2) ||
        !dm2_v1_is_item_fit_for_equip_receipt(
            context->loader, (int)cls1, (int)cls2, (int)slot, 1, -1, &fit) ||
        !fit.accepted) {
        if (context) context->invalid = 1;
        return 0;
    }
    return (int32_t)fit.result;
}

static int16_t dm2_v1_sksave_item_bonus_query_dbspec_u8(
    void *ctx, uint16_t record_word, uint8_t data_index)
{
    return (int16_t)dm2_v1_sksave_item_bonus_query_dbspec(
        ctx, record_word, (int16_t)data_index);
}

static int16_t dm2_v1_sksave_item_bonus_retrieve(void *ctx,
                                                   uint16_t record_word,
                                                   uint8_t bonus_index,
                                                   int32_t equipped,
                                                   int16_t mode)
{
    DM2_V1_ItemBonusCallbacks callbacks;

    callbacks.query_gdat_dbspec_word =
        dm2_v1_sksave_item_bonus_query_dbspec_u8;
    return dm2_v1_retrieve_item_bonus(record_word, bonus_index,
                                      (int16_t)equipped, mode,
                                      &callbacks, ctx);
}

static uint8_t dm2_v1_sksave_item_bonus_query_cls2(void *ctx,
                                                    uint16_t record_word)
{
    uint8_t cls2 = 0xffu;
    if (!dm2_v1_sksave_item_bonus_classify(
            (DM2_V1_SksaveItemBonusContext *)ctx, record_word, NULL, &cls2)) {
        return 0u;
    }
    return cls2;
}

static void dm2_v1_new_game_apply_item_bonus_receipt(DM2_V1_Hero *hero,
    const DM2_V1_ProcessItemBonusReceipt *bonus);

static int dm2_v1_sksave_process_one_item_bonus_root(
    DM2_V1_SksaveItemBonusContext *context, DM2_V1_Hero *hero,
    uint16_t *root,
    int16_t hero_index, int16_t slot, DM2_V1_SksaveItemBonusReceipt *receipt,
    int leader_hand)
{
    DM2_V1_ProcessItemBonusCallbacks callbacks;
    DM2_V1_ProcessItemBonusInput input;
    DM2_V1_ProcessItemBonusReceipt bonus;

    if (!root || *root == OBJECT_NULL_WORD) return 1;
    if (*root == OBJECT_END_WORD) {
        *root = OBJECT_NULL_WORD;
        if (leader_hand) ++receipt->empty_leader_hand;
        else ++receipt->empty_item_roots;
        return 1;
    }
    memset(&callbacks, 0, sizeof(callbacks));
    memset(&input, 0, sizeof(input));
    memset(&bonus, 0, sizeof(bonus));
    callbacks.query_dbspec_word = dm2_v1_sksave_item_bonus_query_dbspec;
    callbacks.is_item_fit_for_equip = dm2_v1_sksave_item_bonus_fit;
    callbacks.retrieve_item_bonus = dm2_v1_sksave_item_bonus_retrieve;
    callbacks.query_cls2_from_record = dm2_v1_sksave_item_bonus_query_cls2;
    callbacks.ctx = context;
    input.hero_index = hero_index;
    input.item_ref = *root;
    input.slot = slot;
    input.mode = 0;
    dm2_v1_PROCESS_ITEM_BONUS(&input, &callbacks, &bonus);
    if (context->invalid || !bonus.valid || bonus.blocked) return 0;
    /* DM2_READ_SKSAVE_DUNGEON invokes PROCESS_ITEM_BONUS in mode 0 after
     * restoring each hero item.  This mode rebuilds skill and walk-speed
     * bonuses from source records; its MP/ability deltas are zero. */
    dm2_v1_new_game_apply_item_bonus_receipt(hero, &bonus);
    receipt->light_w00_delta = (int16_t)(receipt->light_w00_delta +
        bonus.light_w00_delta);
    if (leader_hand) ++receipt->processed_leader_hand;
    else ++receipt->processed_item_roots;
    return 1;
}

static void dm2_v1_new_game_apply_item_bonus_receipt(DM2_V1_Hero *hero,
    const DM2_V1_ProcessItemBonusReceipt *bonus)
{
    int i;
    if (!hero || !bonus) return;
    hero->maxMP = (int16_t)(hero->maxMP + bonus->max_mp_delta);
    for (i = 0; i < DM2_V1_NUM_ABILITIES; ++i) {
        hero->eability[i] = (int8_t)(hero->eability[i] +
            bonus->eability_delta[i]);
    }
    for (i = 0; i < DM2_V1_NUM_SKILL_SLOTS; ++i) {
        hero->sbonus[i / 4][i % 4] = (int8_t)(hero->sbonus[i / 4][i % 4] +
            bonus->sbonus_delta[i]);
    }
    hero->walkspeed = (int8_t)(hero->walkspeed + bonus->walkspeed_delta);
    hero->heroflag = (int16_t)((uint16_t)hero->heroflag |
        (uint16_t)bonus->heroflag_or);
}

int dm2_v1_new_game_apply_source_item_bonuses(
    DM2_V1_Party *party, const DM2_V1_RecordPoolSet *pools,
    const DM2_V1_AssetLoader *loader,
    DM2_V1_SksaveItemBonusReceipt *out_receipt)
{
    DM2_V1_SksaveItemBonusReceipt receipt;
    DM2_V1_SksaveItemBonusContext context;
    int hero_index;

    memset(&receipt, 0, sizeof(receipt));
    memset(&context, 0, sizeof(context));
    receipt.failed_hero_index = -2;
    receipt.failed_item_slot = -2;
    receipt.failed_record_word = OBJECT_NULL_WORD;
    receipt.source_hash = 2166136261u;
    if (!party || !pools || !pools->valid || !loader ||
        party->heros_in_party <= 0 || party->heros_in_party > DM2_MAX_HEROES) {
        receipt.blocked = 1;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    context.pools = pools;
    context.loader = loader;
    for (hero_index = 0; hero_index < party->heros_in_party; ++hero_index) {
        DM2_V1_Hero *hero = &party->hero[hero_index];
        int slot;
        int32_t total_weight = 0;
        for (slot = 0; slot < DM2_NUM_ITEMS; ++slot) {
            DM2_V1_ProcessItemBonusCallbacks callbacks;
            DM2_V1_ProcessItemBonusInput input;
            DM2_V1_ProcessItemBonusReceipt bonus;
            DM2_V1_SourceItemWeightReceipt weight_receipt;
            const uint16_t item = (uint16_t)hero->item[slot];
            receipt.source_hash = dm2_v1_sksave_item_bonus_hash_word(
                receipt.source_hash, item);
            if (item == OBJECT_NULL_WORD) continue;
            if (item == OBJECT_END_WORD ||
                !dm2_v1_sksave_item_bonus_classify(&context, item, NULL, NULL)) {
                receipt.blocked = 1;
                receipt.failed_hero_index = (int16_t)hero_index;
                receipt.failed_item_slot = (int16_t)slot;
                receipt.failed_record_word = item;
                if (out_receipt) *out_receipt = receipt;
                return 0;
            }
            memset(&callbacks, 0, sizeof(callbacks));
            memset(&input, 0, sizeof(input));
            memset(&bonus, 0, sizeof(bonus));
            callbacks.query_dbspec_word = dm2_v1_sksave_item_bonus_query_dbspec;
            callbacks.is_item_fit_for_equip = dm2_v1_sksave_item_bonus_fit;
            callbacks.retrieve_item_bonus = dm2_v1_sksave_item_bonus_retrieve;
            callbacks.query_cls2_from_record = dm2_v1_sksave_item_bonus_query_cls2;
            callbacks.ctx = &context;
            input.hero_index = (int16_t)hero_index;
            input.item_ref = item;
            input.slot = (int16_t)slot;
            input.mode = 1;
            dm2_v1_PROCESS_ITEM_BONUS(&input, &callbacks, &bonus);
            if (context.invalid || !bonus.valid || bonus.blocked) {
                receipt.blocked = 1;
                receipt.failed_hero_index = (int16_t)hero_index;
                receipt.failed_item_slot = (int16_t)slot;
                receipt.failed_record_word = item;
                if (out_receipt) *out_receipt = receipt;
                return 0;
            }
            dm2_v1_new_game_apply_item_bonus_receipt(hero, &bonus);
            receipt.light_w00_delta = (int16_t)(receipt.light_w00_delta +
                bonus.light_w00_delta);
            if (!dm2_v1_query_source_item_weight(item, pools, loader,
                                                 &weight_receipt) ||
                !weight_receipt.valid || weight_receipt.blocked) {
                receipt.blocked = 1;
                receipt.failed_hero_index = (int16_t)hero_index;
                receipt.failed_item_slot = (int16_t)slot;
                receipt.failed_record_word = item;
                if (out_receipt) *out_receipt = receipt;
                return 0;
            }
            total_weight += weight_receipt.final_weight;
            ++receipt.processed_item_roots;
        }
        hero->weight = (int16_t)total_weight;
        hero->heroflag = (int16_t)((uint16_t)hero->heroflag | 0x1000u);
    }
    receipt.valid = 1;
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

static int dm2_v1_process_source_item_bonus_for_timer_impl(
    DM2_V1_Hero *hero, int16_t hero_index, uint16_t item_ref, int16_t slot,
    int16_t mode, const DM2_V1_RecordPoolSet *pools,
    const DM2_V1_AssetLoader *loader,
    DM2_V1_ProcessItemBonusReceipt *out_receipt,
    int allow_deferred_light_recalc)
{
    DM2_V1_SksaveItemBonusContext context;
    DM2_V1_ProcessItemBonusCallbacks callbacks;
    DM2_V1_ProcessItemBonusInput input;
    DM2_V1_ProcessItemBonusReceipt bonus;
    DM2_V1_Hero backup;
    int slot_index;
    int32_t total_weight = 0;

    memset(&context, 0, sizeof(context));
    memset(&callbacks, 0, sizeof(callbacks));
    memset(&input, 0, sizeof(input));
    memset(&bonus, 0, sizeof(bonus));
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!hero || hero_index < 0 || item_ref == OBJECT_NULL_WORD ||
        item_ref == OBJECT_END_WORD || !pools || !pools->valid || !loader) {
        if (out_receipt) out_receipt->blocked = 1;
        return 0;
    }

    context.pools = pools;
    context.loader = loader;
    if (!dm2_v1_sksave_item_bonus_classify(&context, item_ref, NULL, NULL)) {
        if (out_receipt) out_receipt->blocked = 1;
        return 0;
    }
    callbacks.query_dbspec_word = dm2_v1_sksave_item_bonus_query_dbspec;
    callbacks.is_item_fit_for_equip = dm2_v1_sksave_item_bonus_fit;
    callbacks.retrieve_item_bonus = dm2_v1_sksave_item_bonus_retrieve;
    callbacks.query_cls2_from_record = dm2_v1_sksave_item_bonus_query_cls2;
    callbacks.ctx = &context;
    input.hero_index = hero_index;
    input.item_ref = item_ref;
    input.slot = slot;
    input.mode = mode;
    dm2_v1_PROCESS_ITEM_BONUS(&input, &callbacks, &bonus);
    if (context.invalid || !bonus.valid || bonus.blocked ||
        (bonus.light_bonus_dirty && !allow_deferred_light_recalc)) {
        if (out_receipt) *out_receipt = bonus;
        return 0;
    }

    backup = *hero;
    hero->maxMP = (int16_t)(hero->maxMP + bonus.max_mp_delta);
    if (bonus.cur_mp_set) {
        int cur_mp = hero->curMP + bonus.cur_mp_value;
        if (cur_mp < 0) cur_mp = 0;
        if (cur_mp > 999) cur_mp = 999;
        hero->curMP = (int16_t)cur_mp;
    }
    for (slot_index = 0; slot_index < DM2_V1_NUM_ABILITIES; ++slot_index) {
        hero->eability[slot_index] = (int8_t)(hero->eability[slot_index] +
            bonus.eability_delta[slot_index]);
        if (bonus.ability_use_adjust[slot_index])
            dm2_v1_hero_2c1d_0300(hero, (int16_t)slot_index,
                                   bonus.ability_adjust[slot_index]);
    }
    for (slot_index = 0; slot_index < DM2_V1_NUM_SKILL_SLOTS; ++slot_index)
        hero->sbonus[slot_index / 4][slot_index % 4] =
            (int8_t)(hero->sbonus[slot_index / 4][slot_index % 4] +
                     bonus.sbonus_delta[slot_index]);
    hero->walkspeed = (int8_t)(hero->walkspeed + bonus.walkspeed_delta);
    hero->heroflag = (int16_t)((uint16_t)hero->heroflag |
                               (uint16_t)bonus.heroflag_or);

    if (bonus.weight_recalc) {
        for (slot_index = 0; slot_index < DM2_NUM_ITEMS; ++slot_index) {
            DM2_V1_SourceItemWeightReceipt weight;
            uint16_t root = (uint16_t)hero->item[slot_index];
            int root_type;
            if (root == OBJECT_NULL_WORD) continue;
            if (root == OBJECT_END_WORD ||
                !dm2_v1_record_pool_address(pools, (int16_t)root)) {
                *hero = backup;
                if (out_receipt) {
                    *out_receipt = bonus;
                    out_receipt->blocked = 1;
                }
                return 0;
            }
            root_type = dm2_v1_record_handle_pool((int16_t)root);
            /* The source inventory can retain authenticated non-item roots.
             * Only DB5..DB10 carry item weights; the SKSAVE weight pass uses
             * the same range. */
            if (root_type < 5 || root_type > 10) continue;
            if (!dm2_v1_query_source_item_weight(root, pools, loader,
                                                  &weight) ||
                !weight.valid || weight.blocked) {
                *hero = backup;
                if (out_receipt) {
                    *out_receipt = bonus;
                    out_receipt->blocked = 1;
                }
                return 0;
            }
            total_weight += weight.final_weight;
        }
        hero->weight = (int16_t)total_weight;
    }
    if (out_receipt) *out_receipt = bonus;
    return 1;
}

int dm2_v1_process_source_item_bonus_for_timer(
    DM2_V1_Hero *hero, int16_t hero_index, uint16_t item_ref, int16_t slot,
    int16_t mode, const DM2_V1_RecordPoolSet *pools,
    const DM2_V1_AssetLoader *loader,
    DM2_V1_ProcessItemBonusReceipt *out_receipt)
{
    return dm2_v1_process_source_item_bonus_for_timer_impl(
        hero, hero_index, item_ref, slot, mode, pools, loader, out_receipt, 0);
}

int dm2_v1_process_source_item_bonus_for_timer_deferred_light(
    DM2_V1_Hero *hero, int16_t hero_index, uint16_t item_ref, int16_t slot,
    int16_t mode, const DM2_V1_RecordPoolSet *pools,
    const DM2_V1_AssetLoader *loader,
    DM2_V1_ProcessItemBonusReceipt *out_receipt)
{
    /* Inventory clicks apply the same source stat deltas but defer the global
     * light walk until the complete ownership swap has committed in memory. */
    return dm2_v1_process_source_item_bonus_for_timer_impl(
        hero, hero_index, item_ref, slot, mode, pools, loader, out_receipt, 1);
}

int dm2_v1_sksave_process_source_item_bonus_roots(
    DM2_V1_Hero *heroes, size_t hero_capacity, uint16_t hero_count,
    int16_t leader_hero_index,
    uint16_t *leader_hand_root, const DM2_V1_RecordPoolSet *pools,
    const DM2_V1_AssetLoader *loader,
    DM2_V1_SksaveItemBonusReceipt *out_receipt)
{
    DM2_V1_SksaveItemBonusReceipt receipt;
    DM2_V1_SksaveItemBonusContext context;
    uint16_t hero_index;
    uint16_t slot;

    memset(&receipt, 0, sizeof(receipt));
    memset(&context, 0, sizeof(context));
    receipt.failed_hero_index = -2;
    receipt.failed_item_slot = -2;
    receipt.failed_record_word = OBJECT_NULL_WORD;
    context.pools = pools;
    context.loader = loader;
    receipt.source_hash = 2166136261u;
    if (!heroes || !leader_hand_root || !pools || !pools->valid || !loader ||
        hero_count > hero_capacity || hero_count > DM2_MAX_HEROES ||
        leader_hero_index < 0 || leader_hero_index >= (int16_t)hero_count) {
        receipt.blocked = 1;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }

    /* SKProject c_savegame.cpp::DM2_READ_SKSAVE_DUNGEON:1206-1224.
     * Retain the c_hero item-major order followed by the leader hand. */
    for (hero_index = 0u; hero_index < hero_count; ++hero_index) {
        for (slot = 0u; slot < DM2_NUM_ITEMS; ++slot) {
            receipt.source_hash = dm2_v1_sksave_item_bonus_hash_word(
                receipt.source_hash, (uint16_t)heroes[hero_index].item[slot]);
            if (!dm2_v1_sksave_process_one_item_bonus_root(
                    &context, &heroes[hero_index],
                    (uint16_t *)&heroes[hero_index].item[slot],
                    (int16_t)hero_index, (int16_t)slot, &receipt, 0)) {
                receipt.blocked = 1;
                receipt.failed_hero_index = (int16_t)hero_index;
                receipt.failed_item_slot = (int16_t)slot;
                receipt.failed_record_word =
                    (uint16_t)heroes[hero_index].item[slot];
                if (out_receipt) *out_receipt = receipt;
                return 0;
            }
        }
    }
    receipt.source_hash = dm2_v1_sksave_item_bonus_hash_word(
        receipt.source_hash, *leader_hand_root);
    if (!dm2_v1_sksave_process_one_item_bonus_root(
            &context, &heroes[leader_hero_index], leader_hand_root,
            leader_hero_index, -1, &receipt, 1)) {
        receipt.blocked = 1;
        receipt.failed_hero_index = leader_hero_index;
        receipt.failed_item_slot = -1;
        receipt.failed_record_word = *leader_hand_root;
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    receipt.valid = 1;
    if (out_receipt) *out_receipt = receipt;
    return 1;
}


/* ---- DM2_TAKE_OBJECT (c_item.cpp:1185) ---- */
void dm2_v1_take_object(
    uint16_t record_word, int deferred,
    const DM2_V1_TakeObjectCallbacks *cb, void *ctx)
{
    if (!cb || record_word == 0xFFFFu)
        return;

    int16_t gdat_word = cb->query_gdat_dbspec_word
                             ? cb->query_gdat_dbspec_word(ctx, record_word, 0)
                             : 0;
    int16_t weight = cb->query_item_weight
                          ? cb->query_item_weight(ctx, record_word)
                          : 0;
    if (cb->set_hand_item)
        cb->set_hand_item(ctx, record_word, gdat_word, weight);
    if (cb->draw_item_in_hand)
        cb->draw_item_in_hand(ctx);
    if (cb->display_item_name)
        cb->display_item_name(ctx, record_word);

    if (deferred == 0) {
        if (cb->process_events)
            cb->process_events(ctx);
    } else {
        if (cb->set_deferred_flag)
            cb->set_deferred_flag(ctx);
    }

    if (cb->process_item_bonus)
        cb->process_item_bonus(ctx, record_word);
    if (cb->moverec_update)
        cb->moverec_update(ctx);
}
