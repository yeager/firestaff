/*
 * dm2_v1_move_record_to_pc34_compat.c — DM2 record relocation primitive.
 *
 * Source: skproject/SKULLWIN/c_moverec.cpp:392-1100
 *
 * DM2_MOVE_RECORD_TO cuts a record from one tile's linked-list chain
 * and appends it to another tile's chain.  The full function handles:
 *
 *   - Party move (handle == 0xFFFF): updates party position globals
 *   - Creature move: validates level restriction, drops possessions
 *     if creature not allowed on destination level
 *   - Cross-map: CHANGE_CURRENT_MAP_TO destination, re-resolve tile
 *   - Same-tile: early return (no cut/append needed)
 *   - From-nowhere (from_x == -1): append only, no cut
 *   - To-nowhere (dest_x < 0): cut only, no append
 *   - Arrival/departure actuator triggers via ACTUATE_FLOOR_MECHA
 *   - Sound effect on creature arrival (type 0x5d timer)
 *
 * The record chain manipulation itself uses:
 *   DM2_2fcf_0234: departure-side tile link update
 *   DM2_move_2fcf_0434: arrival-side tile link insertion
 *   DM2_CUT_RECORD_FROM: unlinks record from source chain
 *   DM2_APPEND_RECORD_TO: links record into destination chain
 *
 * The cut and append happen here.  Floor plates, key holes and other
 * actuators that react to the move belong to the runtime, which registers a
 * trigger and is told about each cut and append.
 */

#include "dm2_v1_move_record_to_pc34_compat.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_think_creature_pc34_compat.h"

#include <string.h>

#define MOVE_DB_CREATURE 4

/* The record pool is the live runtime view while DungeonData holds the
 * ground-stack structure. SKProject's link word is shared between those
 * views, so every record-link write made by the raw dungeon helpers must be
 * reflected in the live pool before another runtime walk. */
static int move_sync_record_link(DM2_V1_RecordPoolSet *pool_set,
                                 DM2_V1_DungeonData *dungeon,
                                 uint16_t object_id)
{
    uint16_t record_id = (uint16_t)(object_id & 0x3fffu);
    uint8_t *dungeon_record = (uint8_t *)dm2_v1_dungeon_get_thing_record(
        dungeon, record_id, NULL, NULL, NULL);
    uint8_t *pool_record = dm2_v1_record_pool_address_mut(
        pool_set, (int16_t)object_id);
    if (!dungeon_record || !pool_record) return 0;
    memcpy(pool_record, dungeon_record, 2u);
    return 1;
}

/* The pool is the live side: bring the links of a tile's chain into the
 * dungeon image before the image is walked. A missile or an item that was
 * appended to the pool alone would otherwise be cut off. */
static void move_publish_tile_links(DM2_V1_RecordPoolSet *pool_set,
                                    DM2_V1_DungeonData *dungeon,
                                    int map, int x, int y)
{
    int16_t cursor, next;
    int budget = 4096;
    if (map < 0 || map >= dungeon->level_count || x < 0 || y < 0 ||
        x >= dungeon->level_widths[map] || y >= dungeon->level_heights[map])
        return;
    cursor = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    while (cursor != DM2_V1_RECORD_HANDLE_END &&
           cursor != DM2_V1_RECORD_HANDLE_NULL && budget-- > 0) {
        const uint8_t *live = dm2_v1_record_pool_address(pool_set, cursor);
        uint8_t *image = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)cursor & 0x3fffu, NULL, NULL, NULL);
        if (!live) return;
        if (image) memcpy(image, live, 2u);
        if (!dm2_v1_record_pool_next_link(pool_set, cursor, &next)) return;
        cursor = next;
    }
}

static DM2_V1_MoveRecordTrigger move_trigger;
static void *move_trigger_context;

void dm2_v1_move_record_set_trigger(DM2_V1_MoveRecordTrigger trigger,
                                    void *context)
{
    move_trigger = trigger;
    move_trigger_context = context;
}

void dm2_v1_move_record_notify(DM2_V1_RecordPoolSet *pool_set,
                               DM2_V1_DungeonData *dungeon,
                               DM2_V1_SourceTimerQueue *queue, int stage,
                               uint16_t record, int map, int x, int y,
                               uint32_t game_tick)
{
    if (move_trigger)
        move_trigger(move_trigger_context, pool_set, dungeon, queue, stage,
                     record, map, x, y, game_tick);
}

static DM2_V1_MoveRecordListener move_listener;

void dm2_v1_move_record_set_listener(DM2_V1_MoveRecordListener listener)
{
    move_listener = listener;
}

int dm2_v1_move_record_to(
    DM2_V1_RecordPoolSet *pool_set,
    DM2_V1_DungeonData *dungeon,
    DM2_V1_SourceTimerQueue *queue,
    int16_t record_handle,
    int16_t from_x,
    int16_t from_y,
    int16_t dest_x,
    int16_t dest_y,
    int16_t dest_direction,
    int current_map,
    uint32_t game_tick,
    DM2_V1_MoveRecordToReceipt *receipt)
{
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));

    if (!pool_set || !dungeon) {
        receipt->fail_closed = 1;
        return 0;
    }

    receipt->valid = 1;
    receipt->record_handle = record_handle;
    receipt->from_x = from_x;
    receipt->from_y = from_y;
    receipt->dest_x = dest_x;
    receipt->dest_y = dest_y;
    receipt->dest_direction = dest_direction;

    receipt->is_party_move = (record_handle == (int16_t)0xFFFF);
    receipt->is_from_nowhere = (from_x < 0);
    receipt->is_to_nowhere = (dest_x < 0);

    if (record_handle != (int16_t)0xFFFF) {
        int db_type = (int)((record_handle >> 10) & 0xF);
        receipt->is_creature_move = (db_type == MOVE_DB_CREATURE);
    }

    if (!receipt->is_from_nowhere && !receipt->is_to_nowhere &&
        from_x == dest_x && from_y == dest_y) {
        receipt->is_same_tile = 1;
        return 1;
    }

    /* c_moverec.cpp:392-1100: CUT from source, APPEND to destination.
     * Party moves (0xFFFF) don't touch the record chain. */
    if (receipt->is_party_move) {
        receipt->valid = 1;
        return 1;
    }

    if (dest_x >= 0 && move_listener) move_listener(record_handle, current_map);
    move_publish_tile_links(pool_set, dungeon, current_map, from_x, from_y);
    move_publish_tile_links(pool_set, dungeon, current_map, dest_x, dest_y);

    /* CUT from source tile (unless from-nowhere). */
    if (!receipt->is_from_nowhere) {
        DM2_V1_SkprojectCutRecordReceipt cut_rc;
        memset(&cut_rc, 0, sizeof(cut_rc));
        if (dm2_v1_skproject_cut_record_from(
                dungeon, (uint16_t)record_handle, NULL,
                current_map, from_x, from_y, &cut_rc)) {
            receipt->record_cut = 1;
            if (!move_sync_record_link(pool_set, dungeon,
                                       (uint16_t)record_handle) ||
                (cut_rc.tile_chain_unlink_route &&
                 !move_sync_record_link(pool_set, dungeon,
                                        cut_rc.preceding_object_id))) {
                receipt->fail_closed = 1;
            } else {
                dm2_v1_move_record_notify(pool_set, dungeon, queue,
                    receipt->is_to_nowhere ? DM2_V1_MOVE_TRIGGER_GONE
                                           : DM2_V1_MOVE_TRIGGER_REMOVED,
                    (uint16_t)record_handle,
                    current_map, from_x, from_y, game_tick);
            }
        } else {
            receipt->fail_closed = 1;
        }
    }

    /* APPEND to destination tile (unless to-nowhere). */
    if (!receipt->is_to_nowhere && !receipt->fail_closed) {
        DM2_V1_SkprojectAppendRecordReceipt app_rc;
        uint16_t destination_handle = (uint16_t)record_handle;

        /* SKULLWIN/c_move.cpp:2152 and c_moverec.cpp:392 preserve the
         * destination ObjectID's direction bits when inserting the record.
         * A negative direction means the caller did not request a change;
         * otherwise the low two direction bits replace the packed ObjectID
         * orientation before APPEND_RECORD_TO links it into the tile chain. */
        if (dest_direction >= 0) {
            destination_handle = (uint16_t)(
                ((uint16_t)record_handle & 0x3fffu) |
                (((uint16_t)dest_direction & 0x3u) << 14));
        }
        dm2_v1_move_record_notify(pool_set, dungeon, queue,
            DM2_V1_MOVE_TRIGGER_ADDING, destination_handle, current_map,
            dest_x, dest_y, game_tick);
        memset(&app_rc, 0, sizeof(app_rc));
        if (dm2_v1_skproject_append_record_to(
                dungeon, destination_handle, NULL,
                current_map, dest_x, dest_y, &app_rc)) {
            receipt->record_appended = 1;
            if (!move_sync_record_link(pool_set, dungeon,
                                       destination_handle) ||
                (app_rc.existing_tile_chain_route &&
                 !move_sync_record_link(pool_set, dungeon,
                                        app_rc.tail_object_id))) {
                receipt->fail_closed = 1;
            } else {
                dm2_v1_move_record_notify(pool_set, dungeon, queue,
                    DM2_V1_MOVE_TRIGGER_ADDED, destination_handle,
                    current_map, dest_x, dest_y, game_tick);
            }
        } else {
            receipt->fail_closed = 1;
        }
    }

    receipt->valid = 1;
    return 1;
}

/* The creature on the tile when it never moves and its AI row holds things
 * (SKULLWIN/c_moverec.cpp:1208-1219: flag bit 0 and word 0x1e bit 0x0800). */
static int16_t move_holder_at(const DM2_V1_RecordPoolSet *pool_set,
                              const DM2_V1_DungeonData *dungeon, int map,
                              int x, int y)
{
    const DM2_AIDefinition *ai;
    const uint8_t *record;
    int16_t owner;
    if (!pool_set || !dungeon || x < 0 || y < 0)
        return DM2_V1_RECORD_HANDLE_NULL;
    owner = dm2_v1_get_creature_at(pool_set, dungeon, map, x, y);
    if (DM2_V1_RECORD_HANDLE_IS_NONE(owner) ||
        !(record = dm2_v1_record_pool_address(pool_set, owner)) ||
        !(ai = dm2_v1_creature_ai_spec(record[4])) ||
        (ai->w0AIFlags & DM2_AIFLAG_STATIC) == 0u || (ai->w30 & 0x0800u) == 0u)
        return DM2_V1_RECORD_HANDLE_NULL;
    return owner;
}

int dm2_v1_move_record_into_holder(
    DM2_V1_RecordPoolSet *pool_set,
    DM2_V1_DungeonData *dungeon,
    DM2_V1_SourceTimerQueue *queue,
    int16_t record_handle,
    int16_t from_x,
    int16_t from_y,
    int16_t dest_x,
    int16_t dest_y,
    int16_t dest_direction,
    int current_map,
    uint32_t game_tick,
    DM2_V1_MoveRecordToReceipt *receipt)
{
    const int16_t owner = record_handle == -1 || from_x >= 0 || !receipt
        ? DM2_V1_RECORD_HANDLE_NULL
        : move_holder_at(pool_set, dungeon, current_map, dest_x, dest_y);
    DM2_V1_SkprojectAppendRecordReceipt added;
    uint8_t *live = NULL, *image = NULL;
    uint16_t handle = (uint16_t)record_handle, head;

    if (!DM2_V1_RECORD_HANDLE_IS_NONE(owner)) {
        live = dm2_v1_record_pool_address_mut(pool_set, owner);
        image = (uint8_t *)dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)owner & 0x3fffu, NULL, NULL, NULL);
    }
    if (!live || !image)
        return dm2_v1_move_record_to(pool_set, dungeon, queue, record_handle,
                                     from_x, from_y, dest_x, dest_y,
                                     dest_direction, current_map, game_tick,
                                     receipt);

    memset(receipt, 0, sizeof(*receipt));
    receipt->record_handle = record_handle;
    receipt->from_x = from_x;
    receipt->from_y = from_y;
    receipt->dest_x = dest_x;
    receipt->dest_y = dest_y;
    receipt->dest_direction = dest_direction;
    receipt->is_from_nowhere = 1;
    receipt->valid = 1;
    if (dest_direction >= 0)
        handle = (uint16_t)((handle & 0x3fffu) |
                            (((uint16_t)dest_direction & 3u) << 14));
    dm2_v1_move_record_notify(pool_set, dungeon, queue,
        DM2_V1_MOVE_TRIGGER_ADDING, handle, current_map, dest_x, dest_y,
        game_tick);
    /* The dungeon image and the live pool both hold the chain. */
    memcpy(image + 2, live + 2, 2u);
    head = dm2_v1_dungeon_read_record_u16(dungeon, image + 2);
    memset(&added, 0, sizeof(added));
    if (!dm2_v1_skproject_append_record_to(dungeon, handle, &head,
                                           current_map, -1, 0, &added) ||
        !move_sync_record_link(pool_set, dungeon, handle) ||
        (added.tail_object_id != 0u &&
         !move_sync_record_link(pool_set, dungeon, added.tail_object_id))) {
        receipt->fail_closed = 1;
        return 1;
    }
    image[dungeon->words_big_endian ? 3 : 2] = (uint8_t)head;
    image[dungeon->words_big_endian ? 2 : 3] = (uint8_t)(head >> 8);
    memcpy(live + 2, image + 2, 2u);
    receipt->record_appended = 1;
    dm2_v1_move_record_notify(pool_set, dungeon, queue,
        DM2_V1_MOVE_TRIGGER_ADDED, handle, current_map, dest_x, dest_y,
        game_tick);
    return 1;
}
