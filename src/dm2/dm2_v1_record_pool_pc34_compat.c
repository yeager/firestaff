/*
 * dm2_v1_record_pool_pc34_compat.c — DM2 V1 source-ordered c_record pool
 * ownership layer.
 *
 * The DM2 world is owned by the source-ordered c_record model instead of a
 * reduced parallel structure: each of the 16 DB pools owns an exact copy of
 * its source span (plus the proven DB3/DB4 G1-extension continuations), and
 * all address, link, and relocation semantics follow skproject verbatim.
 *
 * Source: skproject/SKULLWIN/c_record.cpp:28-31   (table_recordsizes)
 *         skproject/SKULLWIN/c_record.cpp:44-52   (DM2_GET_ADDRESS_OF_RECORD)
 *         skproject/SKULLWIN/c_record.cpp:54-57   (DM2_GET_NEXT_RECORD_LINK)
 *         skproject/SKULLWIN/c_record.cpp:60-170  (APPEND/CUT list paths)
 *         skproject/SKULLWIN/c_moverec.cpp        (DM2_MOVE_RECORD_TO)
 *         skproject/SKULLWIN/c_dballoc.cpp        (pool ownership)
 *         skproject/SKWIN/SkWinCore.cpp           (READ_DUNGEON_STRUCTURE)
 */

#include "dm2_v1_record_access_internal.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_item_ops_pc34_compat.h"
#include "dm2_v1_data_tables_pc34_compat.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_skproject_core.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* skproject/SKULLWIN/c_record.cpp:28-31 — table_recordsizes[16], bytes per
 * record for DB0..DB15.  Zero entries (DB11..DB13) have no allocated pool in
 * the source and must never resolve an address. */
static const uint8_t s_table_recordsizes[DM2_V1_RECORD_POOL_COUNT] = {
    4, 6, 4, 8, 16, 4, 4, 4, 4, 8, 4, 0, 0, 0, 8, 4
};

/* skmap.cpp reads these fixed READ_DUNGEON_STRUCTURE spans.  They remain
 * local because the public raw-dungeon receipt deliberately exposes offsets,
 * not a second serialized-layout API. */
enum {
    DM2_V1_RAW_DUNGEON_HEADER_SIZE = 44,
    DM2_V1_RAW_MAP_DESC_SIZE = 16
};

static int16_t dm2_v1_rd16(const DM2_V1_RecordPoolSet *set,
                           const uint8_t *p)
{
    uint16_t value = set && set->words_big_endian
        ? (uint16_t)(((uint16_t)p[0] << 8) | p[1])
        : (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
    return (int16_t)value;
}

static void dm2_v1_wr16(const DM2_V1_RecordPoolSet *set, uint8_t *p, int16_t v)
{
    uint16_t u = (uint16_t)v;
    if (set && set->words_big_endian) {
        p[0] = (uint8_t)(u >> 8);
        p[1] = (uint8_t)(u & 0xffu);
    } else {
        p[0] = (uint8_t)(u & 0xffu);
        p[1] = (uint8_t)((u >> 8) & 0xffu);
    }
}

static int16_t dm2_v1_pool_rd16(const DM2_V1_RecordPoolSet *set,
                                const uint8_t *p)
{
    if (set && set->source_words_big_endian)
        return (int16_t)(((uint16_t)p[0] << 8) | p[1]);
    return dm2_v1_rd16(set, p);
}

static void dm2_v1_pool_wr16(const DM2_V1_RecordPoolSet *set,
                             uint8_t *p, int16_t v)
{
    uint16_t u = (uint16_t)v;
    if (set && set->source_words_big_endian) {
        p[0] = (uint8_t)(u >> 8);
        p[1] = (uint8_t)u;
    } else {
        dm2_v1_wr16(set, p, v);
    }
}

static uint16_t dm2_v1_raw_rd16(const uint8_t *p, int words_big_endian)
{
    return words_big_endian
        ? (uint16_t)(((uint16_t)p[0] << 8) | p[1])
        : (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void dm2_v1_sksave_normalize_timer_words(
    DM2_V1_SaveTimerRecord *timer, int words_big_endian)
{
    uint8_t t;
    if (!timer || !words_big_endian) return;
    t = timer->bytes[0]; timer->bytes[0] = timer->bytes[3];
    timer->bytes[3] = t;
    t = timer->bytes[1]; timer->bytes[1] = timer->bytes[2];
    timer->bytes[2] = t;
    t = timer->bytes[6]; timer->bytes[6] = timer->bytes[7];
    timer->bytes[7] = t;
    t = timer->bytes[8]; timer->bytes[8] = timer->bytes[9];
    timer->bytes[9] = t;
}

static int dm2_v1_sksave_map_owner_ground_index(
    const DM2_V1_SksaveMapOwner *owner, int map, int x, int y,
    size_t *out_index)
{
    const DM2_V1_OriginalRawDungeonReceipt *dungeon;
    size_t column_index_base;
    size_t column_base = 0u;
    size_t object_index;
    size_t i;
    uint8_t tile;

    if (!owner || !owner->valid || !owner->raw_body || !owner->dungeon ||
        !out_index) return 0;
    dungeon = owner->dungeon;
    if (map < 0 || map >= (int)dungeon->map_count || x < 0 || y < 0 ||
        x >= (int)dungeon->map_widths[map] ||
        y >= (int)dungeon->map_heights[map]) return 0;
    tile = owner->map_tiles[(size_t)owner->map_tile_offsets[map] +
        (size_t)x * dungeon->map_heights[map] + (size_t)y];
    if ((tile & 0x10u) == 0u) return -1;
    column_index_base = (size_t)DM2_V1_RAW_DUNGEON_HEADER_SIZE +
        (size_t)dungeon->map_count * DM2_V1_RAW_MAP_DESC_SIZE;
    for (i = 0u; i < (size_t)map; ++i) column_base += dungeon->map_widths[i];
    (void)column_index_base;
    if (!owner->column_indices ||
        column_base + (size_t)x >= owner->column_index_count) return 0;
    object_index = (size_t)owner->column_indices[column_base + (size_t)x];
    for (i = 0u; i < (size_t)y; ++i) {
        uint8_t prior = owner->map_tiles[(size_t)owner->map_tile_offsets[map] +
            (size_t)x * dungeon->map_heights[map] + i];
        if ((prior & 0x10u) != 0u) ++object_index;
    }
    if (object_index >= owner->ground_stack_count) return 0;
    *out_index = object_index;
    return 1;
}

/* c_record.cpp:76-108, DM2_APPEND_RECORD_TO's tile path.  The source adds
 * a c_map ground-stack slot when a dynamic record is restored on an
 * unmarked tile.  Keep the raw SKSAVE bytes immutable: only the temporary
 * c_map owner receives the inserted link and adjusted column starts. */
static int dm2_v1_sksave_map_owner_insert_tile_record_link(
    DM2_V1_SksaveMapOwner *owner, int map, int x, int y, uint16_t link)
{
    const DM2_V1_OriginalRawDungeonReceipt *dungeon;
    size_t column_base = 0u;
    size_t insert_index;
    size_t i;
    uint16_t *grown;
    uint8_t *tile;

    if (!owner || !owner->valid || !owner->dungeon || !owner->column_indices ||
        map < 0 || map >= (int)owner->dungeon->map_count || x < 0 || y < 0 ||
        x >= (int)owner->dungeon->map_widths[map] ||
        y >= (int)owner->dungeon->map_heights[map] ||
        link == 0xffffu || link == 0xfffeu) return 0;
    dungeon = owner->dungeon;
    tile = owner->map_tiles + (size_t)owner->map_tile_offsets[map] +
        (size_t)x * dungeon->map_heights[map] + (size_t)y;
    if ((*tile & 0x10u) != 0u) return 0;
    for (i = 0u; i < (size_t)map; ++i) column_base += dungeon->map_widths[i];
    if (column_base + (size_t)x >= owner->column_index_count) return 0;
    insert_index = (size_t)owner->column_indices[column_base + (size_t)x];
    for (i = 0u; i < (size_t)y; ++i) {
        const uint8_t prior = owner->map_tiles[
            (size_t)owner->map_tile_offsets[map] +
            (size_t)x * dungeon->map_heights[map] + i];
        if ((prior & 0x10u) != 0u) ++insert_index;
    }
    /* c_map has at most one ground-stack root per tile.  The source shifts
     * inside its map-owned array; a host-side unbounded vector would admit
     * links that no original dungeon allocation can represent. */
    if (insert_index > owner->ground_stack_count ||
        owner->ground_stack_count >= owner->map_tiles_size ||
        owner->ground_stack_count == SIZE_MAX / sizeof(*grown)) return 0;
    for (i = column_base + (size_t)x + 1u; i < owner->column_index_count; ++i) {
        if (owner->column_indices[i] == UINT16_MAX) return 0;
    }
    grown = (uint16_t *)realloc(owner->ground_stack_links,
        (owner->ground_stack_count + 1u) * sizeof(*grown));
    if (!grown) return 0;
    owner->ground_stack_links = grown;
    memmove(grown + insert_index + 1u, grown + insert_index,
            (owner->ground_stack_count - insert_index) * sizeof(*grown));
    grown[insert_index] = link;
    ++owner->ground_stack_count;
    for (i = column_base + (size_t)x + 1u; i < owner->column_index_count; ++i) {
        ++owner->column_indices[i];
    }
    *tile |= 0x10u;
    return 1;
}

int dm2_v1_sksave_map_owner_init(
    DM2_V1_SksaveMapOwner *owner, const uint8_t *raw_body,
    size_t raw_body_size,
    const DM2_V1_OriginalRawDungeonReceipt *dungeon_receipt)
{
    size_t column_index_base;
    size_t ground_stack_base;
    size_t bytes;
    size_t i;

    if (owner) memset(owner, 0, sizeof(*owner));
    if (!owner || !raw_body || !dungeon_receipt || !dungeon_receipt->valid)
        return 0;
    column_index_base = (size_t)DM2_V1_RAW_DUNGEON_HEADER_SIZE +
        (size_t)dungeon_receipt->map_count * DM2_V1_RAW_MAP_DESC_SIZE;
    ground_stack_base = column_index_base +
        (size_t)dungeon_receipt->column_index_count * 2u;
    bytes = (size_t)dungeon_receipt->ground_stack_count * 2u;
    if (dungeon_receipt->ground_stack_count >
            dungeon_receipt->map_data_byte_count ||
        column_index_base > raw_body_size ||
        (size_t)dungeon_receipt->column_index_count >
            (raw_body_size - column_index_base) / 2u ||
        ground_stack_base > raw_body_size || bytes > raw_body_size - ground_stack_base)
        return 0;
    owner->ground_stack_links = (uint16_t *)malloc(bytes ? bytes : 1u);
    if (!owner->ground_stack_links) return 0;
    owner->column_indices = (uint16_t *)malloc(
        (size_t)dungeon_receipt->column_index_count * sizeof(*owner->column_indices));
    if (!owner->column_indices) {
        free(owner->ground_stack_links);
        memset(owner, 0, sizeof(*owner));
        return 0;
    }
    owner->map_tiles = (uint8_t *)malloc(dungeon_receipt->map_data_byte_count);
    if (!owner->map_tiles) {
        free(owner->column_indices);
        free(owner->ground_stack_links);
        memset(owner, 0, sizeof(*owner));
        return 0;
    }
    if ((size_t)dungeon_receipt->map_data_base > raw_body_size ||
        (size_t)dungeon_receipt->map_data_byte_count >
            raw_body_size - (size_t)dungeon_receipt->map_data_base) {
        free(owner->map_tiles);
        free(owner->column_indices);
        free(owner->ground_stack_links);
        memset(owner, 0, sizeof(*owner));
        return 0;
    }
    memcpy(owner->map_tiles, raw_body + dungeon_receipt->map_data_base,
           dungeon_receipt->map_data_byte_count);
    for (i = 0u; i < (size_t)dungeon_receipt->column_index_count; ++i) {
        owner->column_indices[i] = dm2_v1_raw_rd16(raw_body +
            column_index_base + i * 2u, dungeon_receipt->words_big_endian);
    }
    owner->column_index_count = dungeon_receipt->column_index_count;
    owner->map_tiles_size = dungeon_receipt->map_data_byte_count;
    for (i = 0u; i < (size_t)dungeon_receipt->map_count; ++i) {
        const size_t offset = dungeon_receipt->map_data_relative_offsets[i];
        const size_t tile_count = (size_t)dungeon_receipt->map_widths[i] *
                                  dungeon_receipt->map_heights[i];
        if (offset > owner->map_tiles_size ||
            tile_count > (size_t)dungeon_receipt->map_data_byte_count - offset) {
            free(owner->map_tiles);
            free(owner->column_indices);
            free(owner->ground_stack_links);
            memset(owner, 0, sizeof(*owner));
            return 0;
        }
        owner->map_tile_offsets[i] = (uint16_t)offset;
    }
    for (i = 0u; i < (size_t)dungeon_receipt->ground_stack_count; ++i) {
        uint16_t link = dm2_v1_raw_rd16(raw_body + ground_stack_base + i * 2u,
            dungeon_receipt->words_big_endian);
        if (link != 0xfffeu && link != 0xffffu &&
            (dm2_v1_record_handle_pool((int16_t)link) >= DM2_V1_RECORD_POOL_COUNT ||
             dm2_v1_record_handle_index((int16_t)link) >=
                 dungeon_receipt->db_record_counts[dm2_v1_record_handle_pool((int16_t)link)])) {
            free(owner->map_tiles);
            free(owner->column_indices);
            free(owner->ground_stack_links);
            memset(owner, 0, sizeof(*owner));
            return 0;
        }
        owner->ground_stack_links[i] = link;
    }
    owner->raw_body = raw_body;
    owner->raw_body_size = raw_body_size;
    owner->dungeon = dungeon_receipt;
    owner->ground_stack_count = dungeon_receipt->ground_stack_count;
    owner->current_map = 0;
    owner->valid = 1;
    return 1;
}

void dm2_v1_sksave_map_owner_free(DM2_V1_SksaveMapOwner *owner)
{
    if (!owner) return;
    free(owner->ground_stack_links);
    free(owner->column_indices);
    free(owner->map_tiles);
    memset(owner, 0, sizeof(*owner));
}

int dm2_v1_sksave_map_owner_get_map_count(void *ctx)
{
    const DM2_V1_SksaveMapOwner *owner = (const DM2_V1_SksaveMapOwner *)ctx;
    return owner && owner->valid && owner->dungeon ? owner->dungeon->map_count : 0;
}

void dm2_v1_sksave_map_owner_get_map_dimensions(void *ctx, int *width, int *height)
{
    const DM2_V1_SksaveMapOwner *owner = (const DM2_V1_SksaveMapOwner *)ctx;
    if (width) *width = 0;
    if (height) *height = 0;
    if (!owner || !owner->valid || owner->current_map < 0 ||
        owner->current_map >= (int)owner->dungeon->map_count) return;
    if (width) *width = owner->dungeon->map_widths[owner->current_map];
    if (height) *height = owner->dungeon->map_heights[owner->current_map];
}

void dm2_v1_sksave_map_owner_change_current_map(void *ctx, int map)
{
    DM2_V1_SksaveMapOwner *owner = (DM2_V1_SksaveMapOwner *)ctx;
    if (!owner || !owner->valid || map < 0 || map >= (int)owner->dungeon->map_count)
        return;
    owner->current_map = map;
}

uint8_t dm2_v1_sksave_map_owner_get_tile(void *ctx, int x, int y)
{
    DM2_V1_SksaveMapOwner *owner = (DM2_V1_SksaveMapOwner *)ctx;
    int width = 0;
    int height = 0;
    dm2_v1_sksave_map_owner_get_map_dimensions(owner, &width, &height);
    if (!owner || x < 0 || y < 0 || x >= width || y >= height) return 0u;
    return owner->map_tiles[(size_t)owner->map_tile_offsets[owner->current_map] +
                            (size_t)x * (size_t)height + (size_t)y];
}

int dm2_v1_sksave_map_owner_set_tile(void *ctx, int x, int y, uint8_t tile)
{
    DM2_V1_SksaveMapOwner *owner = (DM2_V1_SksaveMapOwner *)ctx;
    int width = 0;
    int height = 0;
    dm2_v1_sksave_map_owner_get_map_dimensions(owner, &width, &height);
    if (!owner || x < 0 || y < 0 || x >= width || y >= height) return -1;
    owner->map_tiles[(size_t)owner->map_tile_offsets[owner->current_map] +
                     (size_t)x * (size_t)height + (size_t)y] = tile;
    return 0;
}

uint16_t dm2_v1_sksave_map_owner_get_tile_record_link_current(
    void *ctx, int x, int y)
{
    DM2_V1_SksaveMapOwner *owner = (DM2_V1_SksaveMapOwner *)ctx;
    uint16_t link = 0xfffeu;
    if (!owner || !dm2_v1_sksave_map_owner_tile_record_link(
            owner, owner->current_map, x, y, &link)) return 0xfffeu;
    return link;
}

int dm2_v1_sksave_map_restore_context_init(
    DM2_V1_SksaveMapRestoreContext *context,
    DM2_V1_SksaveMapOwner *map_owner,
    DM2_V1_RecordPoolSet *record_pools)
{
    if (context) memset(context, 0, sizeof(*context));
    if (!context || !map_owner || !map_owner->valid || !record_pools ||
        !record_pools->valid || record_pools->record_graph_complete != 0)
        return 0;
    context->map_owner = map_owner;
    context->record_pools = record_pools;
    return 1;
}

static DM2_V1_SksaveMapRestoreContext *dm2_v1_sksave_map_restore_ctx(void *ctx)
{
    DM2_V1_SksaveMapRestoreContext *context =
        (DM2_V1_SksaveMapRestoreContext *)ctx;
    if (!context || !context->map_owner || !context->map_owner->valid ||
        !context->record_pools || !context->record_pools->valid) return NULL;
    return context;
}

int dm2_v1_sksave_map_restore_get_map_count(void *ctx)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    return context ? dm2_v1_sksave_map_owner_get_map_count(context->map_owner) : 0;
}

void dm2_v1_sksave_map_restore_get_map_dimensions(void *ctx,
                                                   int *width, int *height)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    if (!context) {
        if (width) *width = 0;
        if (height) *height = 0;
        return;
    }
    dm2_v1_sksave_map_owner_get_map_dimensions(context->map_owner, width, height);
}

void dm2_v1_sksave_map_restore_change_current_map(void *ctx, int map)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    if (context) dm2_v1_sksave_map_owner_change_current_map(context->map_owner, map);
}

uint8_t dm2_v1_sksave_map_restore_get_tile(void *ctx, int x, int y)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    return context ? dm2_v1_sksave_map_owner_get_tile(context->map_owner, x, y) : 0u;
}

int dm2_v1_sksave_map_restore_set_tile(void *ctx, int x, int y, uint8_t tile)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    return context ? dm2_v1_sksave_map_owner_set_tile(context->map_owner, x, y, tile) : -1;
}

uint16_t dm2_v1_sksave_map_restore_get_tile_record_link(void *ctx, int x, int y)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    return context ? dm2_v1_sksave_map_owner_get_tile_record_link_current(
        context->map_owner, x, y) : 0xfffeu;
}

void dm2_v1_sksave_map_restore_set_tile_record_link(void *ctx,
                                                      int x, int y,
                                                      uint16_t link)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    size_t index;
    if (!context || link == 0xffffu ||
        dm2_v1_sksave_map_owner_ground_index(context->map_owner,
            context->map_owner->current_map, x, y, &index) != 1) return;
    context->map_owner->ground_stack_links[index] = link;
}

int dm2_v1_sksave_map_restore_existing_tile_record_chain(
    void *ctx, DM2_ReadRecordSession *session, uint16_t root_link,
    int x, int y)
{
    DM2_V1_SksaveMapRestoreContext *context = dm2_v1_sksave_map_restore_ctx(ctx);
    uint16_t actual_root;
    (void)x;
    (void)y;
    if (!context || root_link == 0xfffeu) return -1;
    actual_root = dm2_v1_sksave_map_owner_get_tile_record_link_current(
        context->map_owner, x, y);
    if (actual_root != root_link)
        return -1;
    return dm2_v1_record_pool_restore_raw_sksave_resident_chain(
        context->record_pools, session, root_link) ? 0 : -1;
}

/* c_querydb.cpp DM2_query_0cee_0897: a teleporter square whose first record
 * is followed by a 0x27 (cross scene) actuator. */
static const uint8_t *dm2_v1_sksave_map_restore_cross_scene(
    DM2_V1_SksaveMapRestoreContext *context, int map, int x, int y,
    uint8_t *out_direction)
{
    DM2_V1_SksaveMapOwner *owner = context->map_owner;
    const uint8_t *first;
    size_t ground_index;
    int16_t current;
    unsigned steps;
    if (dm2_v1_sksave_map_owner_ground_index(owner, map, x, y,
                                             &ground_index) != 1 ||
        (owner->map_tiles[(size_t)owner->map_tile_offsets[map] +
            (size_t)x * owner->dungeon->map_heights[map] + (size_t)y] >> 5) !=
            5u) return NULL;
    current = (int16_t)owner->ground_stack_links[ground_index];
    first = dm2_v1_record_pool_address(context->record_pools, current);
    for (steps = 0u; first && steps < 1024u; ++steps) {
        const uint8_t *record;
        int16_t next;
        if (!dm2_v1_record_pool_next_link(context->record_pools, current,
                                          &next) ||
            next == DM2_V1_RECORD_HANDLE_END ||
            next == DM2_V1_RECORD_HANDLE_NULL) return NULL;
        record = dm2_v1_record_pool_address(context->record_pools, next);
        if (!record) return NULL;
        if (dm2_v1_record_handle_pool(next) == 3 &&
            ((uint16_t)dm2_v1_rd16(context->record_pools, record + 2) &
             0x7fu) == 0x27u) {
            const uint16_t word2 = (uint16_t)dm2_v1_rd16(
                context->record_pools, first + 2);
            *out_direction = (uint8_t)(((word2 >> 10) + 2u) & 3u);
            return first;
        }
        current = next;
    }
    return NULL;
}

/* c_querydb.cpp:3111 DM2_GET_TELEPORTER_DETAIL: both ends must be cross
 * scene squares. */
int dm2_v1_sksave_map_restore_get_teleporter_detail(
    void *ctx, DM2_TeleporterDetail *out, int x, int y)
{
    DM2_V1_SksaveMapRestoreContext *context =
        dm2_v1_sksave_map_restore_ctx(ctx);
    const uint8_t *record;
    uint16_t word2, word4;
    uint8_t direction, other_direction;

    if (out) memset(out, 0, sizeof(*out));
    if (!context || !out || !context->map_owner ||
        !context->map_owner->valid || !context->record_pools ||
        !context->record_pools->valid) return 0;
    record = dm2_v1_sksave_map_restore_cross_scene(
        context, context->map_owner->current_map, x, y, &direction);
    if (!record) return 0;
    word2 = (uint16_t)dm2_v1_rd16(context->record_pools, record + 2);
    word4 = (uint16_t)dm2_v1_rd16(context->record_pools, record + 4);
    if (!dm2_v1_sksave_map_restore_cross_scene(
            context, word4 >> 8, word2 & 0x1f, (word2 >> 5) & 0x1f,
            &other_direction)) return 0;
    out->bytes[0] = direction;
    out->bytes[1] = other_direction;
    out->bytes[2] = (uint8_t)(word2 & 0x1fu);
    out->bytes[3] = (uint8_t)((word2 >> 5) & 0x1fu);
    out->bytes[4] = (uint8_t)(word4 >> 8);
    return 1;
}

int dm2_v1_sksave_map_owner_tile_record_link(
    const DM2_V1_SksaveMapOwner *owner, int map, int x, int y,
    uint16_t *out_link)
{
    size_t index;
    int rc;

    if (out_link) *out_link = 0xfffeu;
    if (!out_link) return 0;
    rc = dm2_v1_sksave_map_owner_ground_index(owner, map, x, y, &index);
    if (rc < 0) return 1;
    if (rc == 0) return 0;
    *out_link = owner->ground_stack_links[index];
    return 1;
}

int dm2_v1_sksave_map_owner_cut_tile_record(
    DM2_V1_SksaveMapOwner *owner,
    DM2_V1_RecordPoolSet *set,
    int map, int x, int y, uint16_t record_link)
{
    const DM2_V1_OriginalRawDungeonReceipt *dungeon;
    size_t column_base = 0u;
    size_t index;
    uint16_t head;
    int16_t current;
    int steps = 0;

    if (!owner || !owner->valid || !set || !set->valid ||
        record_link == 0xfffeu || record_link == 0xffffu ||
        dm2_v1_record_handle_pool((int16_t)record_link) < 0 ||
        dm2_v1_record_handle_pool((int16_t)record_link) >=
            DM2_V1_RECORD_POOL_COUNT ||
        dm2_v1_sksave_map_owner_ground_index(owner, map, x, y, &index) != 1) {
        return 0;
    }
    dungeon = owner->dungeon;
    if (index >= owner->ground_stack_count) return 0;
    head = owner->ground_stack_links[index];
    if ((head & 0x3fffu) == (record_link & 0x3fffu)) {
        int16_t successor;
        if (!dm2_v1_record_pool_next_link(set, (int16_t)record_link,
                                          &successor)) return 0;
        /* c_record.cpp:114-160: cutting the sole root clears the tile's
         * ground-stack bit and compacts c_map's ground-stack array. */
        if (successor == DM2_V1_RECORD_HANDLE_END ||
            successor == DM2_V1_RECORD_HANDLE_NULL) {
            uint8_t *tile = owner->map_tiles +
                (size_t)owner->map_tile_offsets[map] +
                (size_t)x * dungeon->map_heights[map] + (size_t)y;
            size_t i;
            for (i = 0u; i < (size_t)map; ++i)
                column_base += dungeon->map_widths[i];
            if (!tile || (*tile & 0x10u) == 0u ||
                column_base + (size_t)x >= owner->column_index_count)
                return 0;
            for (i = column_base + (size_t)x + 1u;
                 i < owner->column_index_count; ++i) {
                /* The DOS routine uses a 16-bit cumulative index directly;
                 * preserve that exact wrap behavior for malformed-but-
                 * authenticated map columns instead of adding a host-side
                 * range rejection. */
                --owner->column_indices[i];
            }
            memmove(owner->ground_stack_links + index,
                    owner->ground_stack_links + index + 1u,
                    (owner->ground_stack_count - index - 1u) *
                        sizeof(*owner->ground_stack_links));
            --owner->ground_stack_count;
            *tile &= (uint8_t)~0x10u;
        } else {
            owner->ground_stack_links[index] = (uint16_t)successor;
        }
        dm2_v1_pool_wr16(set, dm2_v1_record_pool_address_mut(
                              set, (int16_t)record_link),
                          DM2_V1_RECORD_HANDLE_END);
        return 1;
    }
    current = (int16_t)head;
    while (current != (int16_t)DM2_V1_RECORD_HANDLE_END &&
           current != (int16_t)DM2_V1_RECORD_HANDLE_NULL &&
           steps++ < DM2_V1_SKSAVE_RECYCLE_MAX_STEPS) {
        uint8_t *record = dm2_v1_record_pool_address_mut(set, current);
        int16_t next;
        int16_t successor;
        if (!record) return 0;
        next = dm2_v1_pool_rd16(set, record);
        if (((uint16_t)next & 0x3fffu) == (record_link & 0x3fffu)) {
            if (!dm2_v1_record_pool_next_link(set, next, &successor))
                return 0;
            dm2_v1_pool_wr16(set, record, successor);
            dm2_v1_pool_wr16(set, dm2_v1_record_pool_address_mut(set, next),
                              DM2_V1_RECORD_HANDLE_END);
            return 1;
        }
        current = next;
    }
    return 0;
}

/* c_record.cpp::DM2_RECYCLE_A_RECORD_FROM_THE_WORLD, map/tile traversal and
 * its DB2/Text chain barrier (source lines 577-1072).
 *
 * DM2_ALLOC_NEW_RECORD calls the recycler once a DB pool holds no
 * OBJECT_NULL slot (c_record.cpp:1117). On the retail PC-DOS corpus that is
 * the normal case at load: all 53 DB0 slots carry OBJECT_END_MARKER, so
 * without a recycler the first direct-root allocation fails and GAME_LOAD
 * aborts.
 *
 * This is the traversal half. The source walks maps in a ring starting at
 * the per-DB cursor v1e0426[db], skipping the current map (v1e0266) and the
 * second protected map (v1e027c when v1e0234 is set), and within each map
 * walks every tile's ground stack. The DB2 branch has no deletion, AI,
 * missile or MOVE_RECORD_TO tail, but it is still not a selection branch:
 * SKProject's DOS code evaluates the TextMode/extension barrier and then
 * advances the chain. It must not return the existing text link to
 * DM2_ALLOC_NEW_RECORD.
 *
 * DB0 returns a selected record to DM2_ALLOC_NEW_RECORD, which zeroes it only
 * after the recycler returns. DB4 and creature-bearing DB14 have
 * creature/missile deletion tails; other DBs may relocate a linked record.
 * DB0 nevertheless remains
 * blocked here because source selection has a second map pass and can descend
 * into static-creature possessions, neither of which this diagnostic walker
 * owns.
 *
 * Returns zero: the full mutating DB0/DB4/DB14 paths are not owned here;
 * the GAME_LOAD callback owns only the separately gated no-creature DB14 cut.
 * c_record.cpp:779/:1072 write the cursor only as part of that completed
 * recycler transaction. This diagnostic, fail-closed walker reports the
 * prospective cursor but must not mutate a retained GAME_LOAD owner. */
int dm2_v1_sksave_map_owner_recycle_scan(
    DM2_V1_SksaveMapOwner *owner,
    const DM2_V1_RecordPoolSet *set,
    int db,
    int protected_map_b,
    DM2_V1_SksaveRecycleScanReceipt *out_receipt,
    uint16_t *out_link)
{
    const DM2_V1_OriginalRawDungeonReceipt *dungeon;
    int map_count;
    int scanned_maps = 0;
    int visited;
    int map;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (out_link) *out_link = (uint16_t)DM2_V1_RECORD_HANDLE_END;
    /* Source: db 0x0f is rejected outright (c_record.cpp:577). */
    if (!owner || !owner->valid || !owner->dungeon || !set || !set->valid ||
        db < 0 || db >= 15) {
        return 0;
    }
    dungeon = owner->dungeon;
    map_count = (int)dungeon->map_count;
    if (map_count <= 0 || map_count > DM2_RAW_SKSAVE_MAX_MAPS) return 0;

    map = (int)owner->recycle_scan_map[db];
    if (map >= map_count) map = 0;

    for (visited = 0; visited < map_count; ++visited) {
        int skip = (map == owner->current_map) ||
                   (protected_map_b >= 0 && map == protected_map_b);
        if (!skip) {
            int x;
            ++scanned_maps;
            for (x = 0; x < (int)dungeon->map_widths[map]; ++x) {
                int y;
                for (y = 0; y < (int)dungeon->map_heights[map]; ++y) {
                    size_t ground_index;
                    int16_t current;
                    size_t steps = 0u;
                    int rc = dm2_v1_sksave_map_owner_ground_index(
                        owner, map, x, y, &ground_index);
                    if (rc < 0) continue;   /* tile carries no ground stack */
                    if (rc == 0) return 0;  /* malformed owner */
                    current = (int16_t)owner->ground_stack_links[ground_index];
                    if (current == DM2_V1_RECORD_HANDLE_NULL) return 0;
                    while (current != DM2_V1_RECORD_HANDLE_END &&
                           current != DM2_V1_RECORD_HANDLE_NULL) {
                        int16_t next;
                        int pool = dm2_v1_record_handle_pool(current);
                        const uint8_t *record;
                        /* The chain length can never exceed the pool set. */
                        if (++steps > (size_t)DM2_V1_SKSAVE_RECYCLE_MAX_STEPS ||
                            pool < 0 || pool >= DM2_V1_RECORD_POOL_COUNT ||
                            !dm2_v1_record_pool_next_link(set, current, &next)) {
                            return 0;
                        }
                        if (out_receipt) ++out_receipt->records_examined;
                        record = dm2_v1_record_pool_address(set, current);
                        if (!record) return 0;
                        if (next == DM2_V1_RECORD_HANDLE_NULL) return 0;
                        /* c_record.cpp:823-832: an actuator with a nonzero
                         * table1d324c subtype rejects this whole tile chain,
                         * including a following DB2 candidate. */
                        if (pool == 3) {
                            const uint8_t subtype = record[2] & 0x7fu;
                            if (subtype < 44u && dm2_v1_table_1d324c[subtype] != 0) {
                                break;
                            }
                        }
                        if (pool == 2) {
                            const uint16_t word2 = (uint16_t)record[2] |
                                ((uint16_t)record[3] << 8);
                            /* c_record.cpp:850-861: map-text ext 4 is
                             * protected from recycling. */
                            if ((word2 & 0x0006u) == 0x0002u &&
                                (((word2 >> 11) & 0x001fu) == 4u)) {
                                break;
                            }
                        }
                        current = next;
                    }
                }
            }
        }
        map = (map + 1 < map_count) ? map + 1 : 0;
    }

    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->maps_scanned = (uint16_t)scanned_maps;
        /* Prospective source cursor only; no completed recycler exists. */
        out_receipt->resume_map = (uint8_t)map;
        out_receipt->eligibility_ported = 0;
    }
    return 0;
}

/* Validate every retained ground chain before the mutating detach pass.  The
 * source's CUT_RECORD_FROM path is transactional at the caller boundary;
 * this private owner must not sever earlier dynamic records and only then
 * discover a malformed tail on another tile. */
static int dm2_v1_sksave_map_owner_validate_ground_chains(
    const DM2_V1_SksaveMapOwner *owner, const DM2_V1_RecordPoolSet *set)
{
    size_t budget = 1u;
    uint8_t *seen = NULL;
    uint16_t *path_stamp = NULL;
    uint16_t stamp = 0u;
    int map;
    int pool;

    if (!owner || !owner->valid || !set || !set->valid || !owner->dungeon)
        return 0;
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        if (set->pools[pool].record_count > 0)
            budget += (size_t)set->pools[pool].record_count;
        if (set->pools[pool].extension_count > 0)
            budget += (size_t)set->pools[pool].extension_count;
    }
    /* ObjectID indexes are 10-bit in the source handle.  Deduplicating the
     * read-only walk keeps large real maps linear even when several roots
     * expose the same malformed/shared tail. */
    seen = (uint8_t *)calloc((size_t)DM2_V1_RECORD_POOL_COUNT * 1024u, 1u);
    path_stamp = (uint16_t *)calloc(
        (size_t)DM2_V1_RECORD_POOL_COUNT * 1024u, sizeof(*path_stamp));
    if (!seen || !path_stamp) {
        free(seen);
        free(path_stamp);
        return 0;
    }
    for (map = 0; map < (int)owner->dungeon->map_count; ++map) {
        int x;
        for (x = 0; x < (int)owner->dungeon->map_widths[map]; ++x) {
            int y;
            for (y = 0; y < (int)owner->dungeon->map_heights[map]; ++y) {
                size_t ground_index;
                size_t steps = 0u;
                int rc = dm2_v1_sksave_map_owner_ground_index(
                    owner, map, x, y, &ground_index);
                int16_t current;
                if (++stamp == 0u) {
                    memset(path_stamp, 0,
                           (size_t)DM2_V1_RECORD_POOL_COUNT * 1024u *
                               sizeof(*path_stamp));
                    stamp = 1u;
                }
                if (rc < 0) continue;
                if (rc == 0) goto validate_fail;
                current = (int16_t)owner->ground_stack_links[ground_index];
                if (current == DM2_V1_RECORD_HANDLE_NULL) goto validate_fail;
                while (current != DM2_V1_RECORD_HANDLE_END) {
                    int16_t next;
                    int pool = dm2_v1_record_handle_pool(current);
                    size_t seen_index;
                    if (++steps > budget || pool < 0 ||
                        pool >= DM2_V1_RECORD_POOL_COUNT ||
                        dm2_v1_record_handle_index(current) < 0)
                        goto validate_fail;
                    seen_index = (size_t)pool * 1024u +
                        (size_t)dm2_v1_record_handle_index(current);
                    if (path_stamp[seen_index] == stamp)
                        goto validate_fail;
                    path_stamp[seen_index] = stamp;
                    /* A shared suffix is legal in the authenticated map
                     * representation once it has been validated in full.
                     * Only repetition within this path is a cycle. */
                    if (seen[seen_index]) break;
                    seen[seen_index] = 1u;
                    if (!dm2_v1_record_pool_address(set, current) ||
                        !dm2_v1_record_pool_next_link(set, current, &next) ||
                        next == DM2_V1_RECORD_HANDLE_NULL)
                        goto validate_fail;
                    current = next;
                }
            }
        }
    }
    free(path_stamp);
    free(seen);
    return 1;

validate_fail:
    free(path_stamp);
    free(seen);
    return 0;
}

int dm2_v1_sksave_map_owner_detach_dynamic_records(
    DM2_V1_SksaveMapOwner *owner, DM2_V1_RecordPoolSet *set,
    uint32_t *out_detached_count)
{
    size_t budget = 1u;
    uint32_t detached = 0u;
    int map;
    int pool;

    if (out_detached_count) *out_detached_count = 0u;
    if (!owner || !owner->valid || owner->dynamic_records_detached || !set ||
        !set->valid || set->record_graph_complete != 0) return 0;
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        if (set->pools[pool].record_count > 0)
            budget += (size_t)set->pools[pool].record_count;
        if (set->pools[pool].extension_count > 0)
            budget += (size_t)set->pools[pool].extension_count;
    }
    if (!dm2_v1_sksave_map_owner_validate_ground_chains(owner, set)) return 0;
    for (map = 0; map < (int)owner->dungeon->map_count; ++map) {
        int x;
        for (x = 0; x < (int)owner->dungeon->map_widths[map]; ++x) {
            int y;
            for (y = 0; y < (int)owner->dungeon->map_heights[map]; ++y) {
                size_t ground_index;
                int rc = dm2_v1_sksave_map_owner_ground_index(owner, map, x, y,
                                                               &ground_index);
                int16_t current;
                int16_t previous = DM2_V1_RECORD_HANDLE_NULL;
                size_t steps = 0u;
                if (rc < 0) continue;
                if (rc == 0) return 0;
                current = (int16_t)owner->ground_stack_links[ground_index];
                if (current == DM2_V1_RECORD_HANDLE_NULL) return 0;
                while (current != DM2_V1_RECORD_HANDLE_END &&
                       current != DM2_V1_RECORD_HANDLE_NULL) {
                    uint8_t *record;
                    int16_t next;
                    int current_pool = dm2_v1_record_handle_pool(current);
                    if (++steps > budget || current_pool < 0 ||
                        current_pool >= DM2_V1_RECORD_POOL_COUNT ||
                        !(record = dm2_v1_record_pool_address_mut(set, current)) ||
                        !dm2_v1_record_pool_next_link(set, current, &next) ||
                        next == DM2_V1_RECORD_HANDLE_NULL) return 0;
                    if (current_pool >= 4) {
                        /* sksvgame.cpp:1138-1150: sever the dynamic record
                         * before CUT_RECORD_FROM rewires its real tile owner. */
                        dm2_v1_wr16(set, record, DM2_V1_RECORD_HANDLE_END);
                        if (previous == DM2_V1_RECORD_HANDLE_NULL) {
                            owner->ground_stack_links[ground_index] = (uint16_t)next;
                        } else {
                            uint8_t *prev = dm2_v1_record_pool_address_mut(set, previous);
                            if (!prev) return 0;
                            dm2_v1_wr16(set, prev, next);
                        }
                        ++detached;
                    } else {
                        previous = current;
                    }
                    current = next;
                }
            }
        }
    }
    owner->dynamic_records_detached = 1;
    if (out_detached_count) *out_detached_count = detached;
    return 1;
}

static int dm2_v1_sksave_db3_has_extra_value(const uint8_t *record)
{
    const uint8_t subtype = (uint8_t)(record[2] & 0x7fu);

    /* sksvgame.cpp:1336-1345 — only these c_actuator subtypes carry the
     * nine-bit value ahead of table1d64db[3]'s normal record mask. */
    return subtype == 0x27u || subtype == 0x1bu || subtype == 0x1du ||
           subtype == 0x41u || subtype == 0x2cu || subtype == 0x32u ||
           subtype == 0x30u || subtype == 0x2du;
}

int dm2_v1_record_pool_restore_raw_sksave_resident_chain(
    DM2_V1_RecordPoolSet *set, DM2_ReadRecordSession *session,
    uint16_t root_link)
{
    const uint8_t *sizes = dm2_v1_save_record_sizes();
    int16_t current = (int16_t)root_link;
    size_t budget = 1u;
    size_t steps = 0u;
    int pool;

    if (!set || !set->valid || set->record_graph_complete != 0 || !session ||
        root_link == 0xfffeu || root_link == 0xffffu) return 0;
    for (pool = 0; pool < 4; ++pool) {
        if (set->pools[pool].record_count > 0)
            budget += (size_t)set->pools[pool].record_count;
    }
    while (current != DM2_V1_RECORD_HANDLE_END &&
           current != DM2_V1_RECORD_HANDLE_NULL) {
        const int type = dm2_v1_record_handle_pool(current);
        const uint8_t *mask;
        uint8_t *record;
        int16_t next;

        if (++steps > budget || type < 0 || type > 3 ||
            !(record = dm2_v1_record_pool_address_mut(set, current)) ||
            !dm2_v1_record_pool_next_link(set, current, &next)) return 0;
        mask = dm2_v1_save_record_mask_for_type(type);
        if (type == 3 && dm2_v1_sksave_db3_has_extra_value(record)) {
            uint8_t value_bytes[2] = { 0u, 0u };
            static const uint8_t nine_bit_mask[2] = { 0xffu, 0x01u };
            uint16_t value;
            if (dm2_suppress_reader_read(&session->reader, nine_bit_mask, 2u,
                                         value_bytes, 0u) != 0) return 0;
            value = (uint16_t)value_bytes[0] |
                    ((uint16_t)value_bytes[1] << 8);
            record[2] = (uint8_t)((record[2] & 0x7fu) |
                                  ((value & 0x01u) << 7));
            record[3] = (uint8_t)(value >> 1);
        }
        if (mask && dm2_suppress_reader_read_preserve(
                &session->reader, mask, sizes[type], record) != 0) return 0;
        current = next;
    }
    return current == DM2_V1_RECORD_HANDLE_END;
}

typedef struct {
    DM2_V1_RecordPoolSet *set;
    DM2_V1_SksaveMapOwner *map_owner;
    uint32_t record_hash;
    uint32_t record_count;
    uint16_t record_links[4096];
    uint32_t possession_link_count;
    uint16_t possession_links[DM2_V1_SKSAVE_POSSESSION_LINK_MAX];
    int possession_link_overflow;
    uint32_t possession_continuation_count;
    uint32_t continuation_hash;
    DM2_ReadRecordCreatureAiFlagsFn ai_fn;
    void *ai_ctx;
    const DM2_V1_AssetLoader *asset_loader;
    int party_map;
    int party_x;
    int party_y;
    int16_t recycle_required_db;
    uint16_t recycle_db2_count;
    uint16_t recycle_free_slot_count;
    uint8_t recycle_status;
    DM2_V1_SaveTimerRecord *timers;
    uint16_t timer_count;
} DM2_V1_SksavePoolRestoreContext;

/* DM2_READ_RECORD_CHECKCODE (SKULLWIN/c_savegame.cpp:949-968): the record a
 * missile (setA) or cloud (setB) gets while loading replaces the number its
 * saved timer still holds. */
static int dm2_v1_sksave_pool_bind_timer(
    void *ctx, uint16_t record_link, uint16_t timer_index, uint8_t slot)
{
    DM2_V1_SksavePoolRestoreContext *context =
        (DM2_V1_SksavePoolRestoreContext *)ctx;
    uint8_t *bytes, type;
    /* A record without its own timer keeps index 0xffff. */
    if (!context || !context->timers || timer_index >= context->timer_count)
        return 0;
    bytes = context->timers[timer_index].bytes;
    type = bytes[4];
    if (slot == 0u ? (type != 0x1du && type != 0x1eu) : type != 0x19u)
        return 0;
    bytes[slot == 0u ? 6 : 8] = (uint8_t)record_link;
    bytes[slot == 0u ? 7 : 9] = (uint8_t)(record_link >> 8);
    return 0;
}

/* The source clears DB4+ record w0 only after it has detached the dynamic
 * map records.  Preserve the AI owner while those source records are still
 * live; a boundary inspection must not try to reconstruct it from the
 * deliberately stale post-clear bytes. */
static void dm2_v1_sksave_retain_live_creature_ai(
    DM2_V1_SksaveGameLoadOwner *owner, const DM2_V1_RecordPool *pool,
    DM2_ReadRecordCreatureAiFlagsFn query, void *query_ctx)
{
    if (!owner || !pool || !pool->bytes || pool->record_size < 5 || !query)
        return;
    for (int i = 0; i < pool->record_count; ++i) {
        const uint8_t *record = pool->bytes +
            (size_t)i * (size_t)pool->record_size;
        uint16_t flags = 0u;
        if (query(query_ctx, (uint16_t)(0x1000u | (uint16_t)i), record[4],
                   &flags) == 0) {
            owner->retained_creature_ai_flags[record[4]] = flags;
            owner->retained_creature_ai_valid[record[4]] = 1u;
        }
    }
}

static uint32_t dm2_v1_sksave_hash_bytes(uint32_t hash,
                                         const uint8_t *bytes, size_t size)
{
    size_t i;
    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

int dm2_v1_sksave_apply_direct_roots_to_heroes(
    DM2_V1_Hero *heroes, size_t hero_capacity, uint16_t hero_count,
    const DM2_V1_SksaveDirectRootReceipt *roots,
    uint16_t *out_leader_hand_root, uint32_t *out_root_hash)
{
    const size_t expected_root_count = (size_t)hero_count * DM2_NUM_ITEMS + 1u;
    uint32_t hash = 2166136261u;
    size_t hero_index;

    if (out_leader_hand_root) *out_leader_hand_root = 0xfffeu;
    if (out_root_hash) *out_root_hash = 0u;
    /* SKProject SKULLWIN/c_savegame.cpp::DM2_READ_SKSAVE_DUNGEON
     * lines 1185-1200 reads the roots straight into c_hero::item[30] and
     * ddat.savegamewpc.w_00.  Require the exact cardinality before writing
     * even a single c_hero field: a short shared SUPPRESS stream must never
     * leave a partly owned inventory behind. */
    if (!heroes || !roots || !roots->valid || hero_count > hero_capacity ||
        hero_count > DM2_MAX_HEROES || roots->root_count != expected_root_count) {
        return 0;
    }

    for (hero_index = 0u; hero_index < (size_t)hero_count; ++hero_index) {
        size_t item_index;
        for (item_index = 0u; item_index < DM2_NUM_ITEMS; ++item_index) {
            const uint16_t root = roots->roots[
                hero_index * DM2_NUM_ITEMS + item_index];
            heroes[hero_index].item[item_index] = (int16_t)root;
            hash = dm2_v1_sksave_hash_bytes(hash,
                (const uint8_t *)&root, sizeof(root));
        }
    }
    {
        const uint16_t leader_hand = roots->roots[expected_root_count - 1u];
        hash = dm2_v1_sksave_hash_bytes(hash,
            (const uint8_t *)&leader_hand, sizeof(leader_hand));
        if (out_leader_hand_root) *out_leader_hand_root = leader_hand;
    }
    if (out_root_hash) *out_root_hash = hash;
    return 1;
}

/* Bridge the source recycler to READ_RECORD_CHECKCODE's allocator while the
 * complete private GAME_LOAD transaction is still local to this module. The
 * public owner walker supplies the source map-ring and Text-barrier rules.
 * Direct-return DB0/DB2/DB3/DB7/DB9 records retain their source link; the
 * DB5/6/8/10 relocation and admitted no-creature DB14 delete paths cut it. */
static uint16_t dm2_v1_sksave_pool_recycle_direct(
    DM2_V1_SksavePoolRestoreContext *ctx, uint8_t requested_db)
{
    DM2_V1_SksaveGameLoadOwner view;
    DM2_V1_SksaveRecyclerCandidate candidate;
    DM2_V1_RecordPool *pool;
    uint8_t *record;
    size_t i;

    if (ctx) ctx->recycle_status = 1u;
    if (!ctx || !ctx->set || !ctx->map_owner ||
        !ctx->map_owner->valid || !ctx->map_owner->dungeon ||
        !ctx->set->valid || !ctx->ai_fn ||
        ctx->map_owner->current_map < 0) return 0xfffeu;
    memset(&view, 0, sizeof(view));
    view.valid = 1;
    view.map_owner = *ctx->map_owner;
    view.record_pools = *ctx->set;
    view.recycler_context.valid = 1;
    view.recycler_context.map_count = view.map_owner.dungeon->map_count;
    view.recycler_context.current_map = (uint16_t)view.map_owner.current_map;
    /* The callback runs during DM2_READ_SKSAVE_DUNGEON, before the alternate
     * teleporter map is discovered, so the source has no protected map. */
    view.recycler_context.protected_map_active = 0;
    view.recycler_context.protected_map = -1;
    view.recycler_context.party_map = (uint16_t)ctx->party_map;
    view.recycler_context.party_x = (uint16_t)ctx->party_x;
    view.recycler_context.party_y = (uint16_t)ctx->party_y;
    for (i = 0u; i < sizeof(view.recycler_context.map_cursors); ++i)
        view.recycler_context.map_cursors[i] =
            ctx->map_owner->recycle_scan_map[i];
    pool = &view.record_pools.pools[4];
    for (i = 0u; i < (size_t)pool->record_count; ++i) {
        const uint8_t *creature = pool->bytes + i * pool->record_size;
        uint16_t flags = 0u;
        if (ctx->ai_fn(ctx->ai_ctx, (uint16_t)(0x1000u | i), creature[4],
                       &flags) != 0) {
            /* The source recycler queries CREATURE_AI only when its map walk
             * descends through this creature's static possession tail. An
             * unrelated DB4 row must not reject the candidate pre-scan;
             * recycler_scan_tile remains fail-closed if that row is visited. */
            continue;
        }
        view.retained_creature_ai_valid[creature[4]] = 1u;
        view.retained_creature_ai_flags[creature[4]] = flags;
    }
    memset(&candidate, 0, sizeof(candidate));
    if (!dm2_v1_sksave_game_load_owner_recycler_candidate(
            &view, requested_db, &candidate) || !candidate.valid ||
        !candidate.found || candidate.requested_db != requested_db) {
        ctx->recycle_status = 2u;
        return 0xfffeu;
    }
    ctx->recycle_status = 3u;
    record = dm2_v1_record_pool_address_mut(ctx->set,
                                             (int16_t)candidate.selected_link);
    if (!record || dm2_v1_record_handle_pool(
                       (int16_t)candidate.selected_link) != (int)requested_db ||
        ((requested_db == 5u || requested_db == 6u ||
          requested_db == 8u || requested_db == 10u || requested_db == 14u) &&
         !dm2_v1_sksave_map_owner_cut_tile_record(
             ctx->map_owner, ctx->set, candidate.selected_map,
             candidate.selected_x, candidate.selected_y,
             candidate.selected_link))) {
        ctx->recycle_status = 4u;
        return 0xfffeu;
    }
    pool = &ctx->set->pools[requested_db];
    memset(record, 0, (size_t)pool->record_size);
    dm2_v1_wr16(ctx->set, record, DM2_V1_RECORD_HANDLE_END);
    if (requested_db == 2u && ctx->recycle_db2_count != UINT16_MAX)
        ++ctx->recycle_db2_count;
    ctx->map_owner->recycle_scan_map[requested_db] = candidate.cursor_after;
    ctx->recycle_status = 5u;
    return candidate.selected_link;
}

static uint16_t dm2_v1_sksave_pool_alloc(void *context, int record_type)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;
    DM2_V1_RecordPool *pool;
    int index;

    /* SKProject c_record::ALLOC_NEW_RECORD is selected by the record link's
     * four-bit DB number.  READ_SKSAVE_DUNGEON can therefore restore a
     * mutable DB0..DB3 record into an existing OBJECT_NULL slot even though
     * the resident DB0..DB3 chains were not globally cleared beforehand.
     * Do not invent a side pool: allocate only an authenticated vacant
     * source slot. A full pool remains a load failure until its complete
     * source-owned deletion/relocation path is retained. DB2/Text records
     * behind the source barrier remain protected; an admissible direct DB2
     * record is returned only through the source recycler walk. */
    if (!ctx || !ctx->set || record_type < 0 || record_type >= 16) {
        return 0xfffeu;
    }
    ctx->recycle_status = 0u;
    ctx->recycle_required_db = (int16_t)record_type;
    pool = &ctx->set->pools[record_type];
    /* A zero-count DB14/DB15 pool is not an authenticated free list.  The
     * source dballoc path may create one, but its reserve/capacity owner is
     * not present in this SKSAVE baseline; distinguish that boundary from a
     * full, already-materialised pool so the caller cannot mistake it for a
     * recyclable DB0 slot. */
    if (pool->record_size <= 0 || !pool->bytes) {
        ctx->recycle_status = 6u; /* source dynamic-pool owner missing */
        return 0xfffeu;
    }
    {
        int first_free = -1;
        uint16_t free_count = 0u;
        for (index = 0; index < pool->record_count; ++index) {
            uint8_t *record = pool->bytes +
                (size_t)index * (size_t)pool->record_size;
            if (dm2_v1_rd16(ctx->set, record) == DM2_V1_RECORD_HANDLE_NULL) {
                if (first_free < 0) first_free = index;
                if (free_count != UINT16_MAX) ++free_count;
            }
        }
        ctx->recycle_free_slot_count = free_count;
        if (first_free >= 0) {
            return (uint16_t)(((uint16_t)record_type << 10) |
                              (uint16_t)first_free);
        }
    }
    if ((record_type == 0 || record_type == 2 || record_type == 3 ||
         record_type == 5 || record_type == 6 || record_type == 7 ||
         record_type == 8 || record_type == 9 || record_type == 10 ||
         record_type == 14) &&
        ctx->map_owner) {
        const uint16_t recycled = dm2_v1_sksave_pool_recycle_direct(
            ctx, (uint8_t)record_type);
        if (recycled != 0xfffeu) return recycled;
    }
    /* SKProject SKWINDOS/dm2byg.cpp::SKW_RECYCLE_A_RECORD_FROM_THE_WORLD
     * 0CEE:10EC-112A takes DB2 through its TextMode/SimpleTextExtUsage
     * barrier, then advances the chain. Never promote a text record to an
     * allocator fallback just because the full DB0/DB4/DB14 paths are not
     * retained. */
    return 0xfffeu;
}

static int dm2_v1_sksave_pool_set_data(void *context, uint16_t record_link,
                                       const uint8_t *data, size_t size)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;
    DM2_V1_RecordPool *pool;
    uint8_t *record;
    int type = dm2_v1_record_handle_pool((int16_t)record_link);
    int index = dm2_v1_record_handle_index((int16_t)record_link);

    if (!ctx || !ctx->set || !data || type < 0 || type >= 16) return -1;
    pool = &ctx->set->pools[type];
    if (index < 0 || index >= pool->record_count ||
        size != (size_t)pool->record_size) return -1;
    record = pool->bytes + (size_t)index * (size_t)pool->record_size;
    memcpy(record, data, size);
    if (ctx->record_count >= sizeof(ctx->record_links) /
        sizeof(ctx->record_links[0])) return -1;
    ctx->record_hash = dm2_v1_sksave_hash_bytes(
        ctx->record_hash, (const uint8_t *)&record_link, sizeof(record_link));
    ctx->record_hash = dm2_v1_sksave_hash_bytes(ctx->record_hash, data, size);
    ctx->record_links[ctx->record_count] = record_link;
    ++ctx->record_count;
    return 0;
}

static int dm2_v1_sksave_pool_append(void *context, uint16_t new_link,
                                     uint16_t *owner_link, int map_x, int map_y)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;
    uint16_t cursor;
    unsigned int guard = 0u;

    if (!ctx || !ctx->set) {
        return -1;
    }
    if (map_x >= 0) {
        size_t ground_index;
        const int ground_result = (!ctx->map_owner || !ctx->map_owner->valid ||
                                   owner_link) ? 0 :
            dm2_v1_sksave_map_owner_ground_index(ctx->map_owner,
                ctx->map_owner->current_map, map_x, map_y, &ground_index);
        if (ground_result == 1) {
            owner_link = &ctx->map_owner->ground_stack_links[ground_index];
        } else if (ground_result == -1) {
            if (!dm2_v1_sksave_map_owner_insert_tile_record_link(
                    ctx->map_owner, ctx->map_owner->current_map,
                    map_x, map_y, new_link)) return -1;
            return 0;
        } else return -1;
    } else if (!owner_link || map_y != 0) return -1;
    dm2_v1_wr16(ctx->set, (uint8_t *)dm2_v1_record_pool_address_mut(
                    ctx->set, (int16_t)new_link), DM2_V1_RECORD_HANDLE_END);
    cursor = *owner_link;
    if (cursor == (uint16_t)DM2_V1_RECORD_HANDLE_END) {
        *owner_link = new_link;
        return 0;
    }
    while (cursor != (uint16_t)DM2_V1_RECORD_HANDLE_END && guard++ < 1024u) {
        uint8_t *record = dm2_v1_record_pool_address_mut(
            ctx->set, (int16_t)cursor);
        uint16_t next;
        if (!record) return -1;
        next = (uint16_t)dm2_v1_rd16(ctx->set, record);
        if (next == (uint16_t)DM2_V1_RECORD_HANDLE_NULL) return -1;
        if (next == (uint16_t)DM2_V1_RECORD_HANDLE_END) {
            dm2_v1_wr16(ctx->set, record, (int16_t)new_link);
            return 0;
        }
        cursor = next;
    }
    return -1;
}

static int dm2_v1_sksave_pool_child_owner(void *context, uint16_t record_link,
                                          uint16_t **out_owner_link)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;
    uint8_t *record;
    int type = dm2_v1_record_handle_pool((int16_t)record_link);

    if (!ctx || !ctx->set || !out_owner_link || type < 0 || type >= 16) {
        return -1;
    }
    record = dm2_v1_record_pool_address_mut(ctx->set, (int16_t)record_link);
    if (!record || ctx->set->pools[type].record_size < 4) return -1;
    *out_owner_link = (uint16_t *)(void *)(record + 2);
    return 0;
}

static void dm2_v1_sksave_pool_add_possession(void *context,
                                              uint16_t record_link)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;

    if (!ctx) return;
    if (ctx->possession_link_count >=
        DM2_V1_SKSAVE_POSSESSION_LINK_MAX) {
        /* The callback has no error return, so retain the overflow fact and
         * make the enclosing record transaction fail atomically afterwards.
         * Do not silently truncate a source possession list. */
        ctx->possession_link_overflow = 1;
        return;
    }
    ctx->possession_links[ctx->possession_link_count++] = record_link;
}

static int dm2_v1_sksave_pool_set_possession_continuation(
    void *context, uint16_t record_link, uint16_t continuation)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;
    uint8_t *record;
    const int type = dm2_v1_record_handle_pool((int16_t)record_link);

    /* SKProject sksvgame.cpp::DM2_2066_062b writes the reconstructed ten-bit
     * value, including its source marker, to the owning record's uw_02.
     * This is reached only after direct roots, special timers and all map
     * chains have contributed their ordered savegamep3 links. */
    if (!ctx || !ctx->set || (type != 9 && type != 14) ||
        !(record = dm2_v1_record_pool_address_mut(
            ctx->set, (int16_t)record_link)) ||
        ctx->set->pools[type].record_size < 4) {
        return -1;
    }
    dm2_v1_wr16(ctx->set, record + 2, (int16_t)continuation);
    ctx->continuation_hash = dm2_v1_sksave_hash_bytes(
        ctx->continuation_hash, (const uint8_t *)&record_link,
        sizeof(record_link));
    ctx->continuation_hash = dm2_v1_sksave_hash_bytes(
        ctx->continuation_hash, (const uint8_t *)&continuation,
        sizeof(continuation));
    ++ctx->possession_continuation_count;
    return 0;
}

/* c_querydb.cpp:820-843 DM2_IS_CONTAINER_MONEYBOX: a plain container whose
 * graphics entry has a list of accepted coins (type 5, field 0x40). The coins
 * in it are stored with their count (c_savegame.cpp:923-929). */
static int dm2_v1_sksave_pool_is_moneybox(void *context, uint16_t record_link)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;
    const uint8_t *record;
    DM2_V1_SkprojectQueryCls2Receipt receipt;
    uint16_t data_index = 0xffffu;
    uint8_t cls2 = 0xffu;
    if (!ctx || !ctx->set || !ctx->asset_loader ||
        dm2_v1_record_handle_pool((int16_t)record_link) != 9 ||
        !(record = dm2_v1_record_pool_address(
              ctx->set, (int16_t)record_link)) ||
        (record[4] & 6u) != 0u ||
        !dm2_v1_skproject_query_cls2_from_record(
            record_link, ctx->set, &cls2, &receipt)) return 0;
    return dm2_v1_query_gdat_entry_data_index(
               ctx->asset_loader, DM2_GDAT_CATEGORY_CONTAINERS, cls2,
               DM2_GDAT_ENTRY_TYPE_TEXT, 0x40, &data_index) &&
           data_index != 0xffffu;
}

static int dm2_v1_sksave_pool_query_ai(void *context, uint16_t record_link,
                                       uint8_t creature_type,
                                       uint16_t *out_flags)
{
    DM2_V1_SksavePoolRestoreContext *ctx =
        (DM2_V1_SksavePoolRestoreContext *)context;
    if (!ctx || !ctx->ai_fn) return -1;
    return ctx->ai_fn(ctx->ai_ctx, record_link, creature_type, out_flags);
}

int dm2_v1_record_pool_record_size(int pool)
{
    if (pool < 0 || pool >= DM2_V1_RECORD_POOL_COUNT) {
        return 0;
    }
    return (int)s_table_recordsizes[pool];
}

int dm2_v1_record_handle_pool(int16_t handle)
{
    /* c_record.cpp:46 — idx = (r >> 10) & 0xf; direction bits 14-15 shift
     * out exactly like the source's unsigned narrowing. */
    return (int)(((uint16_t)handle >> 10) & 0xfu);
}

int dm2_v1_record_handle_index(int16_t handle)
{
    /* c_record.cpp:49 — factor = r & 0x3ff. */
    return (int)((uint16_t)handle & DM2_V1_RECORD_INDEX_MASK);
}

uint8_t *dm2_v1_record_pool_address_mut(DM2_V1_RecordPoolSet *set,
                                        int16_t handle)
{
    return dm2_v1_record_access_address(set, handle);
}

const uint8_t *dm2_v1_record_pool_address(const DM2_V1_RecordPoolSet *set,
                                          int16_t handle)
{
    return dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)set, handle);
}

int dm2_v1_record_pool_creature_direction(const DM2_V1_RecordPoolSet *set,
                                           int16_t handle)
{
    const uint8_t *record;
    uint16_t word;
    if (!set || dm2_v1_record_handle_pool(handle) != 4 ||
        set->pools[4].record_size < 16 ||
        !(record = dm2_v1_record_pool_address(set, handle))) return -1;
    /* SKWIN/SkWinCore.cpp:11090-11116 uses the creature's
     * word 0x0e, bits 8..9 for map orientation. */
    word = set->source_words_big_endian
        ? (uint16_t)(((uint16_t)record[14] << 8) | record[15])
        : (uint16_t)(record[14] | ((uint16_t)record[15] << 8));
    return (word >> 8) & 3;
}

int dm2_v1_record_pool_next_link(const DM2_V1_RecordPoolSet *set,
                                 int16_t handle,
                                 int16_t *out_next)
{
    return dm2_v1_record_access_next(set, handle, out_next);
}

int dm2_v1_record_pool_dealloc_record(DM2_V1_RecordPoolSet *set,
                                      int16_t handle)
{
    uint8_t *addr = dm2_v1_record_pool_address_mut(set, handle);
    if (!addr) return 0;
    /* skproject c_record.cpp::DM2_DEALLOC_RECORD (1205) writes only
     * OBJECT_NULL to the record's first word. It does not unlink the record. */
    dm2_v1_pool_wr16(set, addr, DM2_V1_RECORD_HANDLE_NULL);
    return 1;
}

int dm2_v1_record_pool_first_creature_receipt(
    const DM2_V1_RecordPoolSet *set, int16_t first_link,
    DM2_V1_FirstCreatureReceipt *out)
{
    int16_t link = first_link;
    unsigned scanned = 0u;
    int prefix_db3_only = 1;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!set || link == (int16_t)0xffff) return 0;
    while (link != (int16_t)0xfffe) {
        int16_t next;
        if (++scanned > 256u ||
            !dm2_v1_record_pool_address(set, link)) return 0;
        if ((((uint16_t)link >> 10) & 0x0fu) == 4u) break;
        if ((((uint16_t)link >> 10) & 0x0fu) != 3u)
            prefix_db3_only = 0;
        if (!dm2_v1_record_pool_next_link(set, link, &next) ||
            next == (int16_t)0xffff) return 0;
        link = next;
    }
    /* 19f0_050f caches precisely this handle; a DB4 farther down the
     * chain is not considered after the first creature. */
    out->first_link = first_link;
    out->creature_link = link;
    out->scanned_records = (uint16_t)scanned;
    out->prefix_db3_only = (uint8_t)prefix_db3_only;
    out->valid = 1;
    return 1;
}

int dm2_v1_record_pool_append_to_list(DM2_V1_RecordPoolSet *set,
                                      int16_t *list_head_io,
                                      int16_t record)
{
    uint8_t *record_addr;
    int16_t cursor;

    if (set == NULL || list_head_io == NULL) {
        return 0;
    }
    /* c_record.cpp:68-70 — null/end records are never appended. */
    if (record == DM2_V1_RECORD_HANDLE_NULL ||
        record == DM2_V1_RECORD_HANDLE_END) {
        return 0;
    }
    record_addr = dm2_v1_record_pool_address_mut(set, record);
    if (record_addr == NULL) {
        return 0;
    }
    /* c_record.cpp:71 — *dest = OBJECT_END_MARKER terminates the appended
     * record's own link before chaining. */
    dm2_v1_pool_wr16(set, record_addr, DM2_V1_RECORD_HANDLE_END);

    /* c_record.cpp:75-79 (x < 0 path) — walk to the last link slot and
     * store the appended record there. */
    cursor = *list_head_io;
    if (cursor == DM2_V1_RECORD_HANDLE_END ||
        cursor == DM2_V1_RECORD_HANDLE_NULL) {
        *list_head_io = record;
        return 1;
    }
    for (;;) {
        uint8_t *cursor_addr =
            dm2_v1_record_pool_address_mut(set, cursor);
        int16_t next;

        if (cursor_addr == NULL) {
            return 0; /* unresolvable chain: fail-closed, no mutation */
        }
        next = dm2_v1_pool_rd16(set, cursor_addr);
        if (next == DM2_V1_RECORD_HANDLE_END) {
            dm2_v1_pool_wr16(set, cursor_addr, record);
            return 1;
        }
        if (next == DM2_V1_RECORD_HANDLE_NULL) {
            return 0;
        }
        cursor = next;
    }
}

int dm2_v1_record_pool_cut_from_list(DM2_V1_RecordPoolSet *set,
                                     int16_t *list_head_io,
                                     int16_t record)
{
    int16_t cursor;
    int16_t previous;

    if (set == NULL || list_head_io == NULL ||
        record == DM2_V1_RECORD_HANDLE_NULL ||
        record == DM2_V1_RECORD_HANDLE_END) {
        return 0;
    }
    cursor = *list_head_io;
    previous = DM2_V1_RECORD_HANDLE_NULL;
    while (cursor != DM2_V1_RECORD_HANDLE_END &&
           cursor != DM2_V1_RECORD_HANDLE_NULL) {
        const uint8_t *cursor_addr =
            dm2_v1_record_pool_address(set, cursor);
        int16_t next;

        if (cursor_addr == NULL) {
            return 0;
        }
        next = dm2_v1_pool_rd16(set, cursor_addr);
        if (cursor == record) {
            /* c_record.cpp:122+ list path — splice the successor into the
             * predecessor's link slot (or the list head). */
            if (previous == DM2_V1_RECORD_HANDLE_NULL) {
                *list_head_io = next;
            } else {
                uint8_t *prev_addr =
                    dm2_v1_record_pool_address_mut(set, previous);
                if (prev_addr == NULL) {
                    return 0;
                }
                dm2_v1_pool_wr16(set, prev_addr, next);
            }
            /* CUT_RECORD_FROM ends with *sourcep = OBJECT_END_MARKER. */
            dm2_v1_pool_wr16(set, dm2_v1_record_pool_address_mut(set, record),
                             DM2_V1_RECORD_HANDLE_END);
            return 1;
        }
        previous = cursor;
        cursor = next;
    }
    return 0;
}

int dm2_v1_record_pool_cut_from_tile(DM2_V1_RecordPoolSet *set,
                                     DM2_V1_DungeonData *dungeon,
                                     int map, int x, int y,
                                     int16_t record)
{
    int first;
    int16_t head;

    if (set == NULL || dungeon == NULL ||
        record == DM2_V1_RECORD_HANDLE_NULL ||
        record == DM2_V1_RECORD_HANDLE_END) {
        return 0;
    }
    first = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    if (first < 0) {
        int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
        /* Big-endian byte-square media may expose the empty root sentinel as
         * a negative int16_t while retaining the tile's object flag.  A
         * dynamically allocated DB14 can nevertheless be the authenticated
         * root of that stack; remove that root transactionally instead of
         * rejecting the projectile merely because the sentinel is signed. */
        if (raw >= 0 && (raw & 0x10) != 0 &&
            dm2_v1_record_handle_pool(record) == 14 &&
            dm2_v1_record_pool_address(set, record) != NULL) {
            if (dm2_v1_dungeon_set_first_thing(
                    dungeon, map, x, y, DM2_THING_END_MARKER) != 0)
                return 0;
            return 1;
        }
        return 0;
    }
    head = (int16_t)first;
    if (!dm2_v1_record_pool_cut_from_list(set, &head, record)) {
        return 0;
    }
    return dm2_v1_dungeon_set_first_thing(
        dungeon, map, x, y, (uint16_t)head) == 0;
}

int dm2_v1_record_pool_relocate(DM2_V1_RecordPoolSet *set,
                                int16_t *from_head_io,
                                int16_t *to_head_io,
                                int16_t record)
{
    /* c_moverec.cpp DM2_MOVE_RECORD_TO is cut-then-append.  Only the list
     * paths are admitted here; tile-rooted relocation (c_map ground stacks)
     * stays rejected until that link state is proven. */
    if (!dm2_v1_record_pool_cut_from_list(set, from_head_io, record)) {
        return 0;
    }
    if (!dm2_v1_record_pool_append_to_list(set, to_head_io, record)) {
        return 0;
    }
    return 1;
}

int dm2_v1_record_pool_set_init_from_dungeon(DM2_V1_RecordPoolSet *set,
                                             const DM2_V1_DungeonData *d)
{
    DM2_V1_G1RecordPoolEvidence evidence;
    DM2_V1_FileHeaderRuntimeMapReceipt file_header;
    int source_bases[DM2_V1_RECORD_POOL_COUNT];
    int file_header_route = 0;
    int cursor_ok = 1;

    if (set == NULL) {
        return 0;
    }
    memset(set, 0, sizeof(*set));
    if (d == NULL || d->raw_data == NULL || !d->record_graph_complete) {
        return 0;
    }
    set->source_words_big_endian = d->words_big_endian != 0;

    /* The original PC retail member has a 44-map File_header and no G1
     * extension. Its DB spans are already proven by
     * dm2_v1_dungeon_validate_file_header_runtime_map(), which walks the
     * c_map ground-stack/GenericRecord::w0 ownership before this mutable
     * copy exists. Do not send it through the unrelated 28-map G1 receipt. */
    memset(source_bases, 0xff, sizeof(source_bases));
    if (d->g1_extension_base < 0) {
        memset(&file_header, 0, sizeof(file_header));
        if (!dm2_v1_dungeon_validate_file_header_runtime_map(d, 0,
                                                              &file_header) ||
            !file_header.committed || file_header.record_count <= 0) {
            return 0;
        }
        file_header_route = 1;
        for (int type = 0; type < DM2_V1_RECORD_POOL_COUNT; ++type) {
            source_bases[type] = d->thing_data_bases[type];
        }
    } else if (!dm2_v1_dungeon_collect_g1_record_pool_evidence(d, &evidence) ||
               !evidence.available) {
        return 0;
    } else {
        for (int type = 0; type < DM2_V1_RECORD_POOL_COUNT; ++type) {
            source_bases[type] = evidence.candidate_pool_bases[type];
        }
    }

    for (int type = 0; type < DM2_V1_RECORD_POOL_COUNT; ++type) {
        DM2_V1_RecordPool *p = &set->pools[type];
        int count = d->thing_type_counts[type];
        int size = (int)s_table_recordsizes[type];
        long bytes;

        p->record_size = size;
        p->source_base = source_bases[type];
        if (count <= 0 || size <= 0 || p->source_base < 0) {
            continue;
        }
        bytes = (long)count * size;
        if (p->source_base + bytes > d->raw_size) {
            cursor_ok = 0;
            break;
        }
        p->bytes = (uint8_t *)malloc((size_t)bytes);
        if (p->bytes == NULL) {
            dm2_v1_record_pool_set_free(set);
            return 0;
        }
        memcpy(p->bytes, d->raw_data + p->source_base, (size_t)bytes);
        p->record_count = count;

        /* Proven PC G1 continuation runs (DB3 at the ObjectID ceiling, then
         * DB4 at 300 rows) extend the same source pools; see
         * dm2_v1_dungeon_loader.c dm2_v1_configure_pc_g1_extension_records
         * and skproject c_record.cpp pool addressing. */
        if (!file_header_route && d->g1_extension_record_bases[type] >= 0 &&
            d->g1_extension_record_counts[type] > 0) {
            long ext_bytes = (long)d->g1_extension_record_counts[type] * size;
            if (d->g1_extension_record_bases[type] + ext_bytes > d->raw_size) {
                cursor_ok = 0;
                break;
            }
            p->extension_bytes = (uint8_t *)malloc((size_t)ext_bytes);
            if (p->extension_bytes == NULL) {
                dm2_v1_record_pool_set_free(set);
                return 0;
            }
            memcpy(p->extension_bytes,
                   d->raw_data + d->g1_extension_record_bases[type],
                   (size_t)ext_bytes);
            p->extension_count = d->g1_extension_record_counts[type];
            p->extension_base = d->g1_extension_record_bases[type];
        }
    }
    if (!cursor_ok) {
        dm2_v1_record_pool_set_free(set);
        return 0;
    }
    set->valid = 1;
    set->record_graph_complete = d->record_graph_complete;
    set->words_big_endian = d->words_big_endian;
    return 1;
}

int dm2_v1_record_pool_set_init_from_raw_sksave(
    DM2_V1_RecordPoolSet *set,
    const uint8_t *raw_body,
    size_t raw_body_size,
    const DM2_V1_OriginalRawDungeonReceipt *dungeon_receipt)
{
    int pool;

    if (set == NULL) {
        return 0;
    }
    memset(set, 0, sizeof(*set));
    if (raw_body == NULL || dungeon_receipt == NULL ||
        !dungeon_receipt->valid ||
        dungeon_receipt->suppress_state_offset == 0u ||
        dungeon_receipt->suppress_state_offset > raw_body_size) {
        return 0;
    }
    set->source_words_big_endian = 0;

    /* READ_DUNGEON_STRUCTURE has already laid out every DB pool before
     * DM2_GAME_LOAD starts the one shared SUPPRESS stream.  Do not derive
     * offsets from a convenient local cursor: the raw-dungeon receipt owns
     * each original pool boundary and its hash. */
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        DM2_V1_RecordPool *target = &set->pools[pool];
        const int record_size = (int)s_table_recordsizes[pool];
        const size_t count = dungeon_receipt->db_record_counts[pool];
        const size_t offset = dungeon_receipt->db_pool_offsets[pool];
        const size_t bytes = count * (size_t)record_size;

        target->record_size = record_size;
        target->source_base = -1;
        target->extension_base = -1;

        /* DB11..DB13 are unallocated by c_record.cpp.  A source receipt
         * naming records in one of those pools is contradictory, not an
         * invitation to invent a storage width. */
        if (record_size == 0) {
            if (count != 0u) {
                dm2_v1_record_pool_set_free(set);
                return 0;
            }
            continue;
        }
        if (count == 0u) {
            continue;
        }
        if (count > SIZE_MAX / (size_t)record_size ||
            offset > (size_t)INT_MAX ||
            offset > dungeon_receipt->suppress_state_offset ||
            bytes > dungeon_receipt->suppress_state_offset - offset ||
            offset > raw_body_size || bytes > raw_body_size - offset) {
            dm2_v1_record_pool_set_free(set);
            return 0;
        }
        /* The receipt's pool identity prevents a structurally plausible
         * truncated body from being materialized as a live DB baseline. */
        {
            uint32_t hash = 2166136261u;
            size_t i;
            for (i = 0u; i < bytes; ++i) {
                hash ^= raw_body[offset + i];
                hash *= 16777619u;
            }
            if (hash != dungeon_receipt->db_pool_hashes[pool]) {
                dm2_v1_record_pool_set_free(set);
                return 0;
            }
        }
        target->bytes = (uint8_t *)malloc(bytes);
        if (target->bytes == NULL) {
            dm2_v1_record_pool_set_free(set);
            return 0;
        }
        memcpy(target->bytes, raw_body + offset, bytes);
        target->record_count = (int)count;
        target->source_base = (int)offset;
    }

    set->valid = 1;
    set->words_big_endian = dungeon_receipt->words_big_endian;
    /* The raw prefix is only the exact DB baseline.  GAME_LOAD still calls
     * DM2_READ_SKSAVE_DUNGEON to clear/rebuild dynamic records and attach
     * every saved link, so this must never pass a complete-graph gate. */
    set->record_graph_complete = 0;
    return 1;
}

int dm2_v1_record_pool_clear_raw_sksave_dynamic_records(
    DM2_V1_RecordPoolSet *set,
    const DM2_V1_OriginalRawDungeonReceipt *dungeon_receipt)
{
    int pool;

    if (set == NULL || dungeon_receipt == NULL || !set->valid ||
        set->record_graph_complete != 0 || !dungeon_receipt->valid) {
        return 0;
    }

    /* Validate the full baseline first.  The source loop is destructive, so
     * a contradictory receipt must not partially clear a caller's pool set. */
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        const DM2_V1_RecordPool *source = &set->pools[pool];
        const int record_size = (int)s_table_recordsizes[pool];
        const uint16_t count = dungeon_receipt->db_record_counts[pool];

        if (source->record_size != record_size ||
            source->record_count != (int)count ||
            source->extension_bytes != NULL || source->extension_count != 0 ||
            source->extension_base != -1) {
            return 0;
        }
        if (record_size == 0) {
            if (count != 0u || source->bytes != NULL) return 0;
        } else if (count == 0u) {
            if (source->bytes != NULL) return 0;
        } else if (source->bytes == NULL) {
            return 0;
        }
    }

    /* c_savegame.cpp lays out the dynamic pools from the source reserve
     * table before sksvgame.cpp:1151-1164 clears their OBJECT_NULL heads.
     * The raw SKSAVE prefix contains only the static File_header counts, so
     * a zero-count DB14/DB15 must be expanded here from the authenticated
     * source reserve rather than treated as an absent pool.  This is the same
     * table_1d281c capacity calculation used by GAME_LOAD's candidate owner:
     * DB14 + 0x3c and DB15 + 0x32, bounded by the source 0x400/0x300 index
     * limits.  No capacity is inferred from DB0 free slots or save bytes.
     */
    for (pool = 14; pool <= 15; ++pool) {
        DM2_V1_RecordPool *target = &set->pools[pool];
        const int reserve = (int)dm2_v1_table_1d281c[pool];
        const int hard_limit = pool == 15 ? 0x300 : 0x400;
        int capacity = target->record_count + reserve;
        size_t old_bytes;
        size_t new_bytes;
        uint8_t *bytes;

        if (target->record_count < 0 || reserve <= 0 ||
            target->record_count > hard_limit || capacity < target->record_count ||
            capacity > hard_limit || target->extension_count != 0 ||
            target->extension_bytes != NULL || target->record_size <= 0) {
            return 0;
        }
        /* An original save already holds the reserved records. */
        if (target->record_count != 0 || target->record_count == capacity)
            continue;
        old_bytes = (size_t)target->record_count *
            (size_t)target->record_size;
        new_bytes = (size_t)capacity * (size_t)target->record_size;
        bytes = (uint8_t *)calloc(1u, new_bytes);
        if (!bytes) return 0;
        if (old_bytes != 0u) {
            if (!target->bytes) {
                free(bytes);
                return 0;
            }
            memcpy(bytes, target->bytes, old_bytes);
        }
        free(target->bytes);
        target->bytes = bytes;
        target->record_count = capacity;
    }

    /* SKProject sksvgame.cpp:1151-1164.  DB0..DB3 remain resident because
     * their tile-chain ownership was retained during the preceding map walk.
     * The dynamic pools are made available to c_record::ALLOC_NEW_RECORD by
     * writing only GenericRecord::w0 = OBJECT_NULL; the rest of each source
     * record is intentionally left alone until the source SUPPRESS masks
     * overwrite it during READ_RECORD_CHECKCODE. */
    for (pool = 4; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        DM2_V1_RecordPool *target = &set->pools[pool];
        int index;

        for (index = 0; index < target->record_count; ++index) {
            uint8_t *record = target->bytes +
                (size_t)index * (size_t)target->record_size;
            dm2_v1_wr16(set, record, DM2_V1_RECORD_HANDLE_NULL);
        }
    }
    return 1;
}

int dm2_v1_record_pool_restore_raw_sksave_direct_roots_with_map_owner(
    DM2_V1_RecordPoolSet *set,
    DM2_V1_SksaveMapOwner *map_owner,
    const uint8_t *raw_body,
    size_t raw_body_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state_receipt,
    const DM2_V1_AssetLoader *asset_loader,
    DM2_ReadRecordCreatureAiFlagsFn query_creature_ai_flags,
    void *query_creature_ai_flags_ctx,
    DM2_V1_SksaveDirectRootReceipt *out_receipt)
{
    DM2_V1_SksavePoolRestoreContext context;
    DM2_ReadRecordCallbacks callbacks;
    DM2_ReadRecordSession session;
    uint16_t roots[DM2_V1_SKSAVE_DIRECT_ROOT_MAX];
    size_t root_count;
    size_t root;

#define DM2_V1_SKSAVE_ROOT_ABORT() do { \
        /* The preceding map-detach phase cannot be replayed from this
         * direct-root helper, so a decode error must not leave a partly
         * restored pool available to a caller. */ \
        dm2_v1_record_pool_set_free(set); \
    } while (0)

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!set || !set->valid || set->record_graph_complete != 0 ||
        !raw_body || !state_receipt || !state_receipt->valid ||
        !query_creature_ai_flags ||
        state_receipt->record_link_bitstream_offset > raw_body_size ||
        state_receipt->record_link_bitstream_bits_remaining > 7u) {
        return 0;
    }
    root_count = (size_t)state_receipt->champion_count * 30u + 1u;
    if (root_count == 0u || root_count > DM2_V1_SKSAVE_DIRECT_ROOT_MAX) {
        return 0;
    }

    memset(&context, 0, sizeof(context));
    context.recycle_required_db = -1;
    context.set = set;
    context.record_hash = 2166136261u;
    context.ai_fn = query_creature_ai_flags;
    context.ai_ctx = query_creature_ai_flags_ctx;
    context.asset_loader = asset_loader;
    context.map_owner = map_owner;
    context.party_map = state_receipt->party_map;
    context.party_x = state_receipt->party_x;
    context.party_y = state_receipt->party_y;
    memset(&callbacks, 0, sizeof(callbacks));
    callbacks.alloc_record = dm2_v1_sksave_pool_alloc;
    callbacks.set_data = dm2_v1_sksave_pool_set_data;
    callbacks.append_record = dm2_v1_sksave_pool_append;
    callbacks.child_owner = dm2_v1_sksave_pool_child_owner;
    callbacks.add_possession_index = dm2_v1_sksave_pool_add_possession;
    callbacks.query_creature_ai_flags = dm2_v1_sksave_pool_query_ai;
    callbacks.is_container_moneybox = dm2_v1_sksave_pool_is_moneybox;
    callbacks.ctx = &context;
    memset(&session, 0, sizeof(session));
    dm2_v1_read_record_session_init(&session, raw_body, raw_body_size);
    session.reader.position = state_receipt->record_link_bitstream_offset;
    session.reader.bits_remaining =
        state_receipt->record_link_bitstream_bits_remaining;
    if (session.reader.bits_remaining != 0u) {
        if (session.reader.position == 0u) { DM2_V1_SKSAVE_ROOT_ABORT(); return 0; }
        session.reader.current_byte = (uint8_t)(
            raw_body[session.reader.position - 1u] <<
            (8u - session.reader.bits_remaining));
    }
    for (root = 0u; root < root_count; ++root) {
        roots[root] = (uint16_t)DM2_V1_RECORD_HANDLE_END;
        if (dm2_v1_read_record_checkcode(&session, &callbacks, &roots[root],
                                         -1, 0, 0, 0) != 0 || session.error ||
            context.possession_link_overflow) {
            DM2_V1_SKSAVE_ROOT_ABORT();
            return 0;
        }
    }

    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->root_count = (uint16_t)root_count;
        memcpy(out_receipt->roots, roots, root_count * sizeof(roots[0]));
        out_receipt->record_count = context.record_count;
        /* Source order: DM2_READ_SKSAVE_DUNGEON first restores the direct
         * hero/cursor roots, then special timer chains and every map chain.
         * DM2_2066_062b consumes possession continuations only afterwards
         * (SKProject sksvgame.cpp:1178-1400).  Reading them here used map
         * bits as fake continuations and corrupted the shared stream. */
        out_receipt->possession_link_count = context.possession_link_count;
        if (context.possession_link_count != 0u) {
            memcpy(out_receipt->possession_links, context.possession_links,
                   (size_t)context.possession_link_count *
                   sizeof(context.possession_links[0]));
            out_receipt->possession_link_hash = dm2_v1_sksave_hash_bytes(
                2166136261u,
                (const uint8_t *)context.possession_links,
                (size_t)context.possession_link_count *
                sizeof(context.possession_links[0]));
        }
        /* Values are deliberately not read here: the source consumes them
         * only after special-timer and map chains have appended their own
         * possession links to this ordered list. */
        out_receipt->possession_continuation_count = 0u;
        out_receipt->record_hash = context.record_hash;
        out_receipt->continuation_hash = 0u;
        out_receipt->next_stream_offset = session.reader.position;
        out_receipt->next_stream_bits_remaining = session.reader.bits_remaining;
        out_receipt->next_stream_current_byte = session.reader.current_byte;
    }
#undef DM2_V1_SKSAVE_ROOT_ABORT
    return 1;
}

int dm2_v1_record_pool_restore_raw_sksave_direct_roots(
    DM2_V1_RecordPoolSet *set,
    const uint8_t *raw_body,
    size_t raw_body_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state_receipt,
    const DM2_V1_AssetLoader *asset_loader,
    DM2_ReadRecordCreatureAiFlagsFn query_creature_ai_flags,
    void *query_creature_ai_flags_ctx,
    DM2_V1_SksaveDirectRootReceipt *out_receipt)
{
    return dm2_v1_record_pool_restore_raw_sksave_direct_roots_with_map_owner(
        set, NULL, raw_body, raw_body_size, state_receipt, asset_loader,
        query_creature_ai_flags, query_creature_ai_flags_ctx, out_receipt);
}

typedef struct {
    DM2_V1_Hero *heroes;
    uint16_t hero_count;
    DM2_V1_RecordPoolSet *pools;
    int invalid;
} DM2_V1_SksaveTimerRebuildContext;

static void dm2_v1_sksave_rebuild_set_hero_timeridx(
    void *ctx, int hero_index, int16_t timer_index)
{
    DM2_V1_SksaveTimerRebuildContext *context =
        (DM2_V1_SksaveTimerRebuildContext *)ctx;
    if (!context || !context->heroes || hero_index < 0 ||
        hero_index >= (int)context->hero_count) {
        if (context) context->invalid = 1;
        return;
    }
    context->heroes[hero_index].timeridx = timer_index;
}

static void dm2_v1_sksave_rebuild_set_record_timer_backlink(
    void *ctx, uint16_t link, int16_t timer_index)
{
    DM2_V1_SksaveTimerRebuildContext *context =
        (DM2_V1_SksaveTimerRebuildContext *)ctx;
    const int pool = dm2_v1_record_handle_pool((int16_t)link);
    uint8_t *record;

    if (!context || !context->pools || pool < 0 ||
        pool >= DM2_V1_RECORD_POOL_COUNT ||
        context->pools->pools[pool].record_size < 8) {
        if (context) context->invalid = 1;
        return;
    }
    record = dm2_v1_record_pool_address_mut(context->pools, (int16_t)link);
    if (!record) {
        context->invalid = 1;
        return;
    }
    /* SKProject sksvgame.cpp::DM2_3a15_020f stores the timer index in
     * the c_record word at offset 6 for tty1d/tty1e. */
    dm2_v1_wr16(context->pools, record + 6u, timer_index);
}

static int dm2_v1_record_pool_walk_raw_sksave_special_timer_chains(
    const uint8_t *raw_body,
    size_t raw_body_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state_receipt,
    uint16_t savegamew7,
    const DM2_V1_AssetLoader *asset_loader,
    DM2_ReadRecordCreatureAiFlagsFn query_creature_ai_flags,
    void *query_creature_ai_flags_ctx,
    DM2_V1_SksaveGameLoadOwner *retain_owner,
    DM2_V1_SksaveSpecialTimerReceipt *out_receipt)
{
    DM2_V1_RecordPoolSet pools;
    DM2_V1_SksaveMapOwner map_owner;
    DM2_V1_SksaveDirectRootReceipt roots;
    DM2_V1_Hero heroes[DM2_MAX_HEROES];
    DM2_V1_SaveTimerRecord timers[DM2_V1_SAVE_TIMER_MAX];
    int16_t timer_indices[DM2_V1_SAVE_TIMER_MAX];
    DM2_V1_SksaveTimerRebuildContext rebuild_context;
    DM2_V1_TimerRebuildCallbacks rebuild_callbacks;
    DM2_V1_TimerRebuildReceipt rebuild_receipt;
    DM2_V1_OriginalRawTimerStreamReceipt timer_stream;
    DM2_V1_SksavePoolRestoreContext context;
    DM2_V1_SksaveMapRestoreContext map_context;
    DM2_ReadRecordCallbacks callbacks;
    DM2_LoadExtraDungeonCallbacks dungeon_callbacks;
    DM2_ReadPossessionContinuationCallbacks possession_callbacks;
    DM2_ReadRecordSession session;
    DM2_V1_LoadExtraDungeonReceipt dungeon_receipt;
    uint16_t chains_read = 0u;
    uint16_t leader_hand_root = 0xfffeu;
    int16_t timer_queue_count = -1;
    int16_t timer_free_head = -1;
    uint32_t timer_queue_hash = 2166136261u;
    uint32_t direct_root_hash = 0u;
    DM2_V1_SksaveItemBonusReceipt item_bonus;
    DM2_V1_SksavePreflightFailureStage failure_stage =
        DM2_V1_SKSAVE_PREFLIGHT_FAILURE_PREPARE;
    int16_t item_bonus_failure_hero_index = -2;
    int16_t item_bonus_failure_slot = -2;
    uint16_t item_bonus_failure_record_word = (uint16_t)DM2_V1_RECORD_HANDLE_NULL;
    int ok = 0;

    if (out_receipt) {
        memset(out_receipt, 0, sizeof(*out_receipt));
        out_receipt->map_failure_map = -1;
        out_receipt->map_failure_x = -1;
        out_receipt->map_failure_y = -1;
        out_receipt->map_failure_record_type = -1;
        /* c_record.cpp::DM2_ALLOC_NEW_RECORD reaches the recycler only after
         * its linear OBJECT_NULL scan exhausts a specific DB.  Zero is a
         * real DB number, so it must never double as the unset receipt
         * value. */
        out_receipt->recycle_required_db = -1;
    }
    memset(&pools, 0, sizeof(pools));
    memset(&map_owner, 0, sizeof(map_owner));
    memset(&roots, 0, sizeof(roots));
    memset(&item_bonus, 0, sizeof(item_bonus));
    memset(heroes, 0, sizeof(heroes));
    /* c_savegame.cpp clears the tail [num_timers, vsgame[120]) before
     * sorting/rearranging.  The local transaction must do the same; leaving
     * the tail indeterminate can manufacture active timer slots and a false
     * full free-list at the owner handoff. */
    memset(timers, 0, sizeof(timers));
    memset(timer_indices, 0xff, sizeof(timer_indices));
    memset(&timer_stream, 0, sizeof(timer_stream));
    memset(&rebuild_context, 0, sizeof(rebuild_context));
    memset(&rebuild_callbacks, 0, sizeof(rebuild_callbacks));
    memset(&rebuild_receipt, 0, sizeof(rebuild_receipt));
    memset(&context, 0, sizeof(context));
    context.recycle_required_db = -1;
    memset(&map_context, 0, sizeof(map_context));
    memset(&callbacks, 0, sizeof(callbacks));
    memset(&dungeon_callbacks, 0, sizeof(dungeon_callbacks));
    memset(&possession_callbacks, 0, sizeof(possession_callbacks));
    memset(&dungeon_receipt, 0, sizeof(dungeon_receipt));
    memset(&session, 0, sizeof(session));

    /* SKProject sksvgame.cpp:1108-1183 and DM2_2066_197c.  These checks
     * deliberately establish every earlier owner before advancing the one
     * shared SUPPRESS reader; a malformed source body cannot consume a later
     * map/possession bit as a special-timer record. */
    if (!raw_body || !state_receipt || !state_receipt->valid || !savegamew7 ||
        !asset_loader || !query_creature_ai_flags ||
        state_receipt->timer_count > DM2_V1_SAVE_TIMER_MAX) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_INPUT;
        goto done;
    }
    if (!dm2_v1_original_raw_sksave_materialize_heroes(
            raw_body, raw_body_size, state_receipt, heroes, DM2_MAX_HEROES)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_HEROES;
        goto done;
    }
    if (!dm2_v1_record_pool_set_init_from_raw_sksave(
            &pools, raw_body, raw_body_size, &state_receipt->dungeon)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_POOLS;
        goto done;
    }
    if (!dm2_v1_sksave_map_owner_init(
            &map_owner, raw_body, raw_body_size, &state_receipt->dungeon)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_MAP_OWNER;
        goto done;
    }
    if (state_receipt->party_map >= state_receipt->dungeon.map_count ||
        state_receipt->party_x >=
            state_receipt->dungeon.map_widths[state_receipt->party_map] ||
        state_receipt->party_y >=
            state_receipt->dungeon.map_heights[state_receipt->party_map]) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_PARTY_POSITION;
        goto done;
    }
    dm2_v1_sksave_retain_live_creature_ai(
        retain_owner, &pools.pools[4], query_creature_ai_flags,
        query_creature_ai_flags_ctx);
    if (!dm2_v1_sksave_map_owner_detach_dynamic_records(
            &map_owner, &pools, NULL)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_DETACH_DYNAMIC;
        goto done;
    }
    if (!dm2_v1_record_pool_clear_raw_sksave_dynamic_records(
            &pools, &state_receipt->dungeon)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_CLEAR_DYNAMIC;
        goto done;
    }
    if (!dm2_v1_record_pool_restore_raw_sksave_direct_roots_with_map_owner(
            &pools, &map_owner, raw_body, raw_body_size, state_receipt,
            asset_loader, query_creature_ai_flags, query_creature_ai_flags_ctx, &roots)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_DIRECT_ROOTS;
        goto done;
    }
    if (!dm2_v1_sksave_apply_direct_roots_to_heroes(
            heroes, DM2_MAX_HEROES, state_receipt->champion_count, &roots,
            &leader_hand_root, &direct_root_hash)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_APPLY_ROOTS;
        goto done;
    }
    if (!dm2_v1_original_raw_sksave_decode_timer_stream(
            raw_body, raw_body_size, state_receipt, (uint8_t *)timers,
            DM2_V1_SAVE_TIMER_MAX, &timer_stream)) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_TIMER_STREAM;
        goto done;
    }
    if (!timer_stream.valid) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_TIMER_RECEIPT;
        goto done;
    }
    if (timer_stream.raw_hash != state_receipt->timers_hash) {
        if (out_receipt) out_receipt->prepare_failure =
            DM2_V1_SKSAVE_PREPARE_FAILURE_TIMER_HASH;
        goto done;
    }
    if (state_receipt->dungeon.words_big_endian) {
        uint16_t i;
        for (i = 0u; i < state_receipt->champion_count; ++i)
            dm2_v1_hero_normalize_original_words(&heroes[i], 1);
        for (i = 0u; i < state_receipt->timer_count; ++i)
            dm2_v1_sksave_normalize_timer_words(&timers[i], 1);
    }
    /* DM2_GAME_LOAD assigns ddat.v1e0266 from the authenticated
     * s_savegamebuffer before it enters DM2_READ_SKSAVE_DUNGEON.  The latter
     * saves and restores that map around its full-map walks.  Beginning this
     * temporary c_map owner at map zero loses that source state whenever the
     * saved party is elsewhere. */
    dm2_v1_sksave_map_owner_change_current_map(
        &map_owner, (int)state_receipt->party_map);
    if (!dm2_v1_sksave_process_source_item_bonus_roots(
            heroes, DM2_MAX_HEROES, state_receipt->champion_count,
            (int16_t)state_receipt->leader_index,
            &leader_hand_root, &pools, asset_loader, &item_bonus)) {
        item_bonus_failure_hero_index = item_bonus.failed_hero_index;
        item_bonus_failure_slot = item_bonus.failed_item_slot;
        item_bonus_failure_record_word = item_bonus.failed_record_word;
        failure_stage = DM2_V1_SKSAVE_PREFLIGHT_FAILURE_ITEM_BONUSES;
        goto done;
    }

    context.set = &pools;
    context.map_owner = &map_owner;
    context.record_hash = roots.record_hash;
    context.ai_fn = query_creature_ai_flags;
    context.ai_ctx = query_creature_ai_flags_ctx;
    context.asset_loader = asset_loader;
    context.party_map = state_receipt->party_map;
    context.party_x = state_receipt->party_x;
    context.party_y = state_receipt->party_y;
    context.possession_link_count = roots.possession_link_count;
    if (roots.possession_link_count != 0u) {
        memcpy(context.possession_links, roots.possession_links,
               (size_t)roots.possession_link_count *
               sizeof(roots.possession_links[0]));
    }
    callbacks.alloc_record = dm2_v1_sksave_pool_alloc;
    callbacks.set_data = dm2_v1_sksave_pool_set_data;
    callbacks.append_record = dm2_v1_sksave_pool_append;
    callbacks.child_owner = dm2_v1_sksave_pool_child_owner;
    callbacks.add_possession_index = dm2_v1_sksave_pool_add_possession;
    callbacks.query_creature_ai_flags = dm2_v1_sksave_pool_query_ai;
    callbacks.is_container_moneybox = dm2_v1_sksave_pool_is_moneybox;
    callbacks.bind_timer_record = dm2_v1_sksave_pool_bind_timer;
    context.timers = timers;
    context.timer_count = state_receipt->timer_count;
    callbacks.ctx = &context;
    /* SKProject sksvgame.cpp:1178-1202 enters READ_SKSAVE_DUNGEON only
     * after DM2_2066_197c has consumed its special timer chains.  Give that
     * walker the same mutable c_map and c_record owners as the preceding
     * phases.  This remains a temporary transaction: a successful traversal
     * is evidence for the later all-or-nothing GAME_LOAD owner, not Resume. */
    if (!dm2_v1_sksave_map_restore_context_init(
            &map_context, &map_owner, &pools)) {
        goto done;
    }
    dungeon_callbacks.get_map_count = dm2_v1_sksave_map_restore_get_map_count;
    dungeon_callbacks.get_map_dimensions =
        dm2_v1_sksave_map_restore_get_map_dimensions;
    dungeon_callbacks.change_current_map =
        dm2_v1_sksave_map_restore_change_current_map;
    dungeon_callbacks.get_tile = dm2_v1_sksave_map_restore_get_tile;
    dungeon_callbacks.set_tile = dm2_v1_sksave_map_restore_set_tile;
    dungeon_callbacks.get_tile_record_link =
        dm2_v1_sksave_map_restore_get_tile_record_link;
    dungeon_callbacks.restore_existing_tile_record_chain =
        dm2_v1_sksave_map_restore_existing_tile_record_chain;
    dungeon_callbacks.set_tile_record_link =
        dm2_v1_sksave_map_restore_set_tile_record_link;
    dungeon_callbacks.get_teleporter_detail =
        dm2_v1_sksave_map_restore_get_teleporter_detail;
    dungeon_callbacks.ctx = &map_context;
    dm2_v1_read_record_session_init(&session, raw_body, raw_body_size);
    session.reader.position = roots.next_stream_offset;
    session.reader.bits_remaining = roots.next_stream_bits_remaining;
    session.reader.current_byte = roots.next_stream_current_byte;
    if (dm2_v1_read_special_timer_record_chains(
            &session, &callbacks, timers, state_receipt->timer_count,
            savegamew7, &chains_read) != 0 || session.error ||
        context.possession_link_overflow) {
        failure_stage = DM2_V1_SKSAVE_PREFLIGHT_FAILURE_SPECIAL_TIMERS;
        goto done;
    }
    if (dm2_v1_load_extra_dungeon_data(
            &session, &callbacks, &dungeon_callbacks, map_owner.current_map,
            &dungeon_receipt) != 0 || !dungeon_receipt.valid ||
        session.error || context.possession_link_overflow) {
        if (out_receipt) {
            out_receipt->map_failure_map = (int16_t)dungeon_receipt.failed_map;
            out_receipt->map_failure_x = (int16_t)dungeon_receipt.failed_x;
            out_receipt->map_failure_y = (int16_t)dungeon_receipt.failed_y;
            out_receipt->map_failure_root_link = dungeon_receipt.failed_root_link;
            out_receipt->map_failure_record_type =
                (int16_t)dungeon_receipt.failed_record_type;
        out_receipt->map_failure_record_reason =
                (int16_t)dungeon_receipt.failed_record_reason;
        out_receipt->map_failure_stream_offset =
            dungeon_receipt.failed_stream_offset;
        out_receipt->map_failure_stream_bits_remaining =
            dungeon_receipt.failed_stream_bits_remaining;
        out_receipt->recycle_required_db = context.recycle_required_db;
        out_receipt->recycle_free_slot_count = context.recycle_free_slot_count;
        out_receipt->recycle_db2_count = context.recycle_db2_count;
        out_receipt->recycle_status = context.recycle_status;
        }
        failure_stage = DM2_V1_SKSAVE_PREFLIGHT_FAILURE_MAPS;
        goto done;
    }
    possession_callbacks.set_continuation =
        dm2_v1_sksave_pool_set_possession_continuation;
    possession_callbacks.ctx = &context;
    if (dm2_v1_read_possession_continuations(
            &session.reader, context.possession_links,
            context.possession_link_count, &possession_callbacks) != 0 ||
        context.possession_link_overflow) {
        failure_stage = DM2_V1_SKSAVE_PREFLIGHT_FAILURE_POSSESSIONS;
        goto done;
    }
    /* sksvgame.cpp::DM2_GAME_LOAD calls DM2_SORT_TIMERS only after every
     * record, map and possession stream owner has been restored. Rebuild the
     * exact temporary c_tim heap/free chain here; it is not exposed to M11. */
    dm2_v1_save_timer_sort(timers, state_receipt->timer_count, timer_indices);
    dm2_v1_save_timer_rearrange(timers, DM2_V1_SAVE_TIMER_MAX,
                                &timer_queue_count, &timer_free_head);
    /* c_savegame.cpp:1525-1528 orders the actual 3a15_020f mutation after
     * DM2_PROCEED_GLOBAL_EFFECT_TIMERS.  A preflight has no such retained
     * owner, so it may validate the final links here; the real private owner
     * defers its mutation to dm2_v1_sksave_game_load_owner_init(). */
    if (retain_owner == NULL) {
        rebuild_context.heroes = heroes;
        rebuild_context.hero_count = state_receipt->champion_count;
        rebuild_context.pools = &pools;
        rebuild_callbacks.ctx = &rebuild_context;
        rebuild_callbacks.set_hero_timeridx =
            dm2_v1_sksave_rebuild_set_hero_timeridx;
        rebuild_callbacks.set_record_timer_backlink =
            dm2_v1_sksave_rebuild_set_record_timer_backlink;
        if (dm2_v1_post_load_timer_rebuild(
                (const uint8_t *)timers, state_receipt->timer_count,
                state_receipt->champion_count, &rebuild_callbacks,
                &rebuild_receipt) != 0 || !rebuild_receipt.valid ||
            rebuild_context.invalid) {
            failure_stage = DM2_V1_SKSAVE_PREFLIGHT_FAILURE_TIMER_REBUILD;
            goto done;
        }
    }
    timer_queue_hash = dm2_v1_sksave_hash_bytes(
        timer_queue_hash, (const uint8_t *)timer_indices,
        (size_t)state_receipt->timer_count * sizeof(timer_indices[0]));
    timer_queue_hash = dm2_v1_sksave_hash_bytes(
        timer_queue_hash, (const uint8_t *)&timer_queue_count,
        sizeof(timer_queue_count));
    timer_queue_hash = dm2_v1_sksave_hash_bytes(
        timer_queue_hash, (const uint8_t *)&timer_free_head,
        sizeof(timer_free_head));
    if (out_receipt) {
        out_receipt->valid = 1;
        out_receipt->hero_count = state_receipt->champion_count;
        out_receipt->direct_root_count = roots.root_count;
        out_receipt->leader_hand_root_link = leader_hand_root;
        out_receipt->direct_root_hash = direct_root_hash;
        out_receipt->item_bonus_roots_processed = item_bonus.processed_item_roots;
        out_receipt->item_bonus_roots_empty = item_bonus.empty_item_roots;
        out_receipt->item_bonus_failure_hero_index = -2;
        out_receipt->item_bonus_failure_slot = -2;
        out_receipt->item_bonus_failure_record_word =
            (uint16_t)DM2_V1_RECORD_HANDLE_NULL;
        out_receipt->item_bonus_hash = item_bonus.source_hash;
        out_receipt->timer_count = state_receipt->timer_count;
        out_receipt->special_chain_count = chains_read;
        out_receipt->maps_loaded = (uint16_t)dungeon_receipt.maps_loaded;
        out_receipt->tiles_loaded = (uint32_t)dungeon_receipt.tiles_loaded;
        out_receipt->map_record_chains_loaded =
            (uint32_t)dungeon_receipt.record_chains_loaded;
        out_receipt->teleporter_forward_refs_skipped =
            (uint32_t)dungeon_receipt.teleporter_forward_refs_skipped;
        out_receipt->map_failure_map = (int16_t)dungeon_receipt.failed_map;
        out_receipt->map_failure_x = (int16_t)dungeon_receipt.failed_x;
        out_receipt->map_failure_y = (int16_t)dungeon_receipt.failed_y;
        out_receipt->map_failure_root_link = dungeon_receipt.failed_root_link;
        out_receipt->map_failure_record_type =
            (int16_t)dungeon_receipt.failed_record_type;
        out_receipt->map_failure_record_reason =
            (int16_t)dungeon_receipt.failed_record_reason;
        out_receipt->map_failure_stream_offset =
            dungeon_receipt.failed_stream_offset;
        out_receipt->map_failure_stream_bits_remaining =
            dungeon_receipt.failed_stream_bits_remaining;
        out_receipt->recycle_required_db = context.recycle_required_db;
        out_receipt->recycle_free_slot_count = context.recycle_free_slot_count;
        out_receipt->recycle_status = context.recycle_status;
        out_receipt->recycle_db2_count = context.recycle_db2_count;
        out_receipt->possession_link_count = context.possession_link_count;
        out_receipt->possession_continuation_count =
            context.possession_continuation_count;
        out_receipt->timer_queue_count = timer_queue_count;
        out_receipt->timer_free_head = timer_free_head;
        out_receipt->hero_timeridx_cleared =
            (uint16_t)rebuild_receipt.hero_timeridx_cleared;
        out_receipt->hero_timeridx_set =
            (uint16_t)rebuild_receipt.hero_timeridx_set;
        out_receipt->ornate_timer_backlinks_set =
            (uint16_t)rebuild_receipt.ornate_backlinks_set;
        out_receipt->continuation_hash = context.continuation_hash;
        out_receipt->timer_hash = timer_stream.raw_hash;
        out_receipt->heroes_hash = state_receipt->heroes_hash;
        out_receipt->timer_queue_hash = timer_queue_hash;
        out_receipt->record_hash = context.record_hash;
        out_receipt->next_stream_offset = session.reader.position;
        out_receipt->next_stream_bits_remaining = session.reader.bits_remaining;
        out_receipt->next_stream_current_byte = session.reader.current_byte;
    }
    ok = 1;
done:
    /* A full transaction may be retained for the private GAME_LOAD owner.
     * There are two narrower, source-observable non-success boundaries: DB0
     * and DB2 exhaustion enter DM2_RECYCLE_A_RECORD_FROM_THE_WORLD before
     * the allocator clears or appends anything (c_record.cpp:DB88). Preserve
     * that pre-mutation c_map/c_record snapshot only for the private
     * read-only recycler inspection constructor. Every other failed phase
     * still discards all mutable objects. */
    if ((ok || (retain_owner && failure_stage ==
            DM2_V1_SKSAVE_PREFLIGHT_FAILURE_MAPS &&
            (context.recycle_required_db == 0 ||
             context.recycle_required_db == 2) &&
            dungeon_receipt.failed_record_reason ==
                DM2_READ_RECORD_FAILURE_ALLOC)) && retain_owner) {
        retain_owner->map_owner = map_owner;
        retain_owner->record_pools = pools;
        /* The raw SKSAVE baseline intentionally carries an incomplete graph.
         * Once the source-ordered special timers, all 44 map chains and
         * possession continuations have completed, this transferred owner
         * is the other side of that boundary and may advertise the graph.
         * Recycler-boundary retention remains explicitly incomplete. */
        retain_owner->record_pools.record_graph_complete = ok ? 1 : 0;
        memcpy(retain_owner->heroes, heroes, sizeof(heroes));
        memcpy(retain_owner->timers, timers, sizeof(timers));
        memcpy(retain_owner->timer_indices, timer_indices,
               sizeof(timer_indices));
        retain_owner->timer_queue_count = timer_queue_count;
        retain_owner->timer_free_head = timer_free_head;
        retain_owner->leader_hand_root = leader_hand_root;
        memset(&map_owner, 0, sizeof(map_owner));
        memset(&pools, 0, sizeof(pools));
    }
    dm2_v1_sksave_map_owner_free(&map_owner);
    dm2_v1_record_pool_set_free(&pools);
    if (!ok && out_receipt) {
        const DM2_V1_SksavePrepareFailure prepare_failure =
            out_receipt->prepare_failure;
        const int16_t failed_map = out_receipt->map_failure_map;
        const int16_t failed_x = out_receipt->map_failure_x;
        const int16_t failed_y = out_receipt->map_failure_y;
        const uint16_t failed_root_link = out_receipt->map_failure_root_link;
        const int16_t failed_record_type = out_receipt->map_failure_record_type;
        const int16_t failed_record_reason = out_receipt->map_failure_record_reason;
        const size_t failed_stream_offset =
            out_receipt->map_failure_stream_offset;
        const uint8_t failed_stream_bits_remaining =
            out_receipt->map_failure_stream_bits_remaining;
        const int16_t recycle_required_db = context.recycle_required_db;
        const uint16_t recycle_free_slot_count = context.recycle_free_slot_count;
        const uint8_t recycle_status = context.recycle_status;
        const uint16_t recycle_db2_count = context.recycle_db2_count;
        const int16_t retained_item_bonus_failure_hero_index =
            item_bonus_failure_hero_index;
        const int16_t retained_item_bonus_failure_slot = item_bonus_failure_slot;
        const uint16_t retained_item_bonus_failure_record_word =
            item_bonus_failure_record_word;
        const uint16_t direct_root_count = roots.root_count;
        const uint16_t leader_hand_root_link = leader_hand_root;
        const uint32_t retained_direct_root_hash = direct_root_hash;
        memset(out_receipt, 0, sizeof(*out_receipt));
        out_receipt->failure_stage = failure_stage;
        out_receipt->prepare_failure = prepare_failure;
        out_receipt->map_failure_map = failed_map;
        out_receipt->map_failure_x = failed_x;
        out_receipt->map_failure_y = failed_y;
        out_receipt->map_failure_root_link = failed_root_link;
        out_receipt->map_failure_record_type = failed_record_type;
        out_receipt->map_failure_record_reason = failed_record_reason;
        out_receipt->map_failure_stream_offset = failed_stream_offset;
        out_receipt->map_failure_stream_bits_remaining =
            failed_stream_bits_remaining;
        out_receipt->recycle_required_db = recycle_required_db;
        out_receipt->recycle_free_slot_count = recycle_free_slot_count;
        out_receipt->recycle_status = recycle_status;
        out_receipt->recycle_db2_count = recycle_db2_count;
        out_receipt->item_bonus_failure_hero_index =
            retained_item_bonus_failure_hero_index;
        out_receipt->item_bonus_failure_slot = retained_item_bonus_failure_slot;
        out_receipt->item_bonus_failure_record_word =
            retained_item_bonus_failure_record_word;
        out_receipt->direct_root_count = direct_root_count;
        out_receipt->leader_hand_root_link = leader_hand_root_link;
        out_receipt->direct_root_hash = retained_direct_root_hash;
    }
    return ok;
}

int dm2_v1_record_pool_preflight_raw_sksave_special_timer_chains(
    const uint8_t *raw_body, size_t raw_body_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state_receipt,
    uint16_t savegamew7, const DM2_V1_AssetLoader *asset_loader,
    DM2_ReadRecordCreatureAiFlagsFn query_creature_ai_flags,
    void *query_creature_ai_flags_ctx,
    DM2_V1_SksaveSpecialTimerReceipt *out_receipt)
{
    return dm2_v1_record_pool_walk_raw_sksave_special_timer_chains(
        raw_body, raw_body_size, state_receipt, savegamew7, asset_loader,
        query_creature_ai_flags, query_creature_ai_flags_ctx, NULL,
        out_receipt);
}

int dm2_v1_record_pool_materialize_raw_sksave_game_load_owner(
    DM2_V1_SksaveGameLoadOwner *owner,
    const uint8_t *raw_body, size_t raw_body_size,
    uint16_t savegamew7, const DM2_V1_AssetLoader *asset_loader,
    DM2_ReadRecordCreatureAiFlagsFn query_creature_ai_flags,
    void *query_creature_ai_flags_ctx,
    DM2_V1_SksaveSpecialTimerReceipt *out_receipt)
{
    if (!owner) return 0;
    return dm2_v1_record_pool_walk_raw_sksave_special_timer_chains(
        raw_body, raw_body_size, &owner->state, savegamew7, asset_loader,
        query_creature_ai_flags, query_creature_ai_flags_ctx, owner,
        out_receipt);
}

/* SKULLWIN/c_savegame.cpp:355-520 READ_DUNGEON_STRUCTURE(1): a fresh game
 * gets 300 free ground stack entries and table1d281c free records of each
 * type on top of what DUNGEON.DAT holds. The records themselves come from
 * the pools, which already carry what LOAD_NEW_DUNGEON changed. */
int dm2_v1_record_pool_expand_new_game_world(
    DM2_V1_DungeonData *out, const DM2_V1_DungeonData *source,
    DM2_V1_RecordPoolSet *set)
{
    enum { FREE_GROUND = 300 };
    int counts[DM2_V1_RECORD_POOL_COUNT];
    uint8_t *pool_bytes[DM2_V1_RECORD_POOL_COUNT] = {0};
    const uint8_t *raw;
    uint8_t *bytes = NULL;
    size_t size, at, prefix, map_bytes, trailer;
    int pool, i, ok = 0;

    if (!out || !source || !set || !set->valid || !source->raw_data ||
        source->square_bytes != 1 ||
        source->words_big_endian != set->words_big_endian ||
        source->g1_extension_size != 0 ||
        source->square_first_thing_base < DM2_V1_RAW_DUNGEON_HEADER_SIZE ||
        source->text_data_base != source->square_first_thing_base +
            source->square_first_thing_count * 2) return 0;
    memset(out, 0, sizeof(*out));
    raw = source->raw_data;
    prefix = (size_t)source->square_first_thing_base;
    map_bytes = source->raw_map_data_byte_count;
    if (source->raw_map_data_base < 0 ||
        (size_t)source->raw_map_data_base + map_bytes >
            (size_t)source->raw_size) return 0;
    /* The Macintosh and Amiga file has a two-byte trailer after the maps. */
    trailer = source->words_big_endian ? 2u : 0u;
    if ((size_t)source->raw_map_data_base + map_bytes + trailer >
        (size_t)source->raw_size) return 0;
    size = prefix + ((size_t)source->square_first_thing_count + FREE_GROUND +
                     (size_t)source->text_word_count) * 2u + map_bytes +
        trailer;
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        const int limit = pool == 15 ? 0x300 : 0x400;
        const DM2_V1_RecordPool *from = &set->pools[pool];
        if (from->extension_count != 0 ||
            source->thing_type_counts[pool] < 0) return 0;
        counts[pool] = from->record_size <= 0 ? 0
            : source->thing_type_counts[pool] +
                (int)dm2_v1_table_1d281c[pool];
        if (counts[pool] > limit) counts[pool] = limit;
        if (counts[pool] < from->record_count) counts[pool] = from->record_count;
        size += (size_t)counts[pool] * (size_t)(from->record_size > 0
                                                    ? from->record_size : 0);
    }
    if (size > INT32_MAX || !(bytes = (uint8_t *)calloc(1u, size))) return 0;
    memcpy(bytes, raw, prefix);
    i = source->square_first_thing_count + FREE_GROUND;
    dm2_v1_wr16(set, bytes + 0x0a, (int16_t)i);
    at = prefix;
    memcpy(bytes + at, raw + source->square_first_thing_base,
           (size_t)source->square_first_thing_count * 2u);
    at += (size_t)source->square_first_thing_count * 2u;
    memset(bytes + at, 0xff, FREE_GROUND * 2u);
    at += FREE_GROUND * 2u;
    memcpy(bytes + at, raw + source->text_data_base,
           (size_t)source->text_word_count * 2u);
    at += (size_t)source->text_word_count * 2u;
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        const DM2_V1_RecordPool *from = &set->pools[pool];
        const size_t record_size = from->record_size > 0
            ? (size_t)from->record_size : 0u;
        const size_t total = (size_t)counts[pool] * record_size;
        dm2_v1_wr16(set, bytes + 0x0c + pool * 2, (int16_t)counts[pool]);
        if (total == 0u) continue;
        pool_bytes[pool] = (uint8_t *)calloc(1u, total);
        if (!pool_bytes[pool]) goto done;
        if (from->record_count > 0)
            memcpy(pool_bytes[pool], from->bytes,
                   (size_t)from->record_count * record_size);
        for (i = from->record_count; i < counts[pool]; ++i)
            memset(pool_bytes[pool] + (size_t)i * record_size, 0xff, 2u);
        memcpy(bytes + at, pool_bytes[pool], total);
        at += total;
    }
    memcpy(bytes + at, raw + source->raw_map_data_base, map_bytes + trailer);
    at += map_bytes + trailer;
    if (at != size || dm2_v1_dungeon_load(out, bytes, (int)size) != 0 ||
        !out->record_graph_complete) {
        dm2_v1_dungeon_free(out);
        goto done;
    }
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool) {
        if (!pool_bytes[pool]) continue;
        free(set->pools[pool].bytes);
        set->pools[pool].bytes = pool_bytes[pool];
        set->pools[pool].record_count = counts[pool];
        pool_bytes[pool] = NULL;
    }
    ok = 1;
done:
    for (pool = 0; pool < DM2_V1_RECORD_POOL_COUNT; ++pool)
        free(pool_bytes[pool]);
    free(bytes);
    return ok;
}

void dm2_v1_record_pool_set_free(DM2_V1_RecordPoolSet *set)
{
    if (set == NULL) {
        return;
    }
    for (int i = 0; i < DM2_V1_RECORD_POOL_COUNT; ++i) {
        free(set->pools[i].bytes);
        free(set->pools[i].extension_bytes);
        set->pools[i].bytes = NULL;
        set->pools[i].extension_bytes = NULL;
        set->pools[i].record_count = 0;
        set->pools[i].extension_count = 0;
        set->pools[i].source_base = -1;
        set->pools[i].extension_base = -1;
    }
    set->valid = 0;
    set->record_graph_complete = 0;
}

int dm2_v1_record_pool_set_clone(DM2_V1_RecordPoolSet *out,
                                 const DM2_V1_RecordPoolSet *source)
{
    DM2_V1_RecordPoolSet candidate;
    int db;

    if (out == NULL || source == NULL || !source->valid ||
        !source->record_graph_complete) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    memset(&candidate, 0, sizeof(candidate));
    for (db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *in = &source->pools[db];
        DM2_V1_RecordPool *copy = &candidate.pools[db];
        size_t main_size;
        size_t extension_size;

        if (in->record_count < 0 || in->extension_count < 0 ||
            in->record_size < 0 ||
            (in->record_size == 0 &&
             (in->record_count != 0 || in->extension_count != 0)) ||
            (in->record_size > 0 &&
             ((size_t)in->record_count > SIZE_MAX / (size_t)in->record_size ||
              (size_t)in->extension_count > SIZE_MAX / (size_t)in->record_size))) {
            goto fail;
        }
        main_size = (size_t)in->record_count * (size_t)in->record_size;
        extension_size = (size_t)in->extension_count * (size_t)in->record_size;
        if ((main_size != 0u && in->bytes == NULL) ||
            (extension_size != 0u && in->extension_bytes == NULL)) {
            goto fail;
        }
        copy->record_count = in->record_count;
        copy->record_size = in->record_size;
        copy->source_base = in->source_base;
        copy->extension_count = in->extension_count;
        copy->extension_base = in->extension_base;
        if (main_size != 0u) {
            copy->bytes = (uint8_t *)malloc(main_size);
            if (copy->bytes == NULL) goto fail;
            memcpy(copy->bytes, in->bytes, main_size);
        }
        if (extension_size != 0u) {
            copy->extension_bytes = (uint8_t *)malloc(extension_size);
            if (copy->extension_bytes == NULL) goto fail;
            memcpy(copy->extension_bytes, in->extension_bytes, extension_size);
        }
    }
    candidate.valid = 1;
    candidate.record_graph_complete = 1;
    candidate.words_big_endian = source->words_big_endian;
    candidate.source_words_big_endian = source->source_words_big_endian;
    *out = candidate;
    return 1;

fail:
    dm2_v1_record_pool_set_free(&candidate);
    return 0;
}

const char *dm2_v1_record_pool_source_evidence(void)
{
    return
        "DM2 V1 c_record pool ownership — skproject source-lock\n"
        "Source: skproject/SKULLWIN/c_record.cpp:28-31 (table_recordsizes)\n"
        "Source: skproject/SKULLWIN/c_record.cpp:44-52 (GET_ADDRESS_OF_RECORD)\n"
        "Source: skproject/SKULLWIN/c_record.cpp:54-57 (GET_NEXT_RECORD_LINK)\n"
        "Source: skproject/SKULLWIN/c_record.cpp:60-170 (APPEND/CUT list paths)\n"
        "Source: skproject/SKULLWIN/c_moverec.cpp (DM2_MOVE_RECORD_TO)\n"
        "Source: skproject/SKULLWIN/c_dballoc.cpp (pool ownership)\n"
        "Source: skproject/SKWIN/SkWinCore.cpp (READ_DUNGEON_STRUCTURE)\n";
}
