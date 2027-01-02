/* Taking a record back from the world when a pool is full.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * RECYCLE_A_RECORD_FROM_THE_WORLD, SKULLWIN/c_record.cpp:544-1074 (readable
 * form SKWINSPX/src/v4/skcore.cpp:12729-12990).  The search goes on from the
 * level where the last record of that kind was found and leaves the party's
 * level for last.  There it spares everything within five squares on a first
 * pass, and on a second pass takes from shops all but the shop's own goods. */

/* v1e0426: one cursor per pool, 0 when the program starts. */
static uint8_t g_dm2_recycle_map[DM2_V1_RECORD_POOL_COUNT];

typedef struct {
    int map, x, y;
    int16_t owner;    /* the fixture that holds it, or none */
    int16_t previous; /* the record before it in the fixture's list */
} DM2_RuntimeRecyclePlace;

/* Unlink the chosen record.  Creatures and missiles go away properly. */
static void dm2_runtime_recycle_take(DM2_V1_RuntimeState *rt,
                                     DM2_V1_DungeonData *dungeon,
                                     const DM2_RuntimeRecyclePlace *at,
                                     int16_t handle, int pool)
{
    if (pool == 4) {
        uint16_t drops[DM2_DROP_SLOT_COUNT];
        DM2_V1_DeleteCreatureFullReceipt gone;
        memset(drops, 0, sizeof(drops));
        memset(&gone, 0, sizeof(gone));
        (void)dm2_v1_delete_creature_record_full(
            &rt->record_pools, dungeon, &rt->caii, &rt->timer_queue,
            &rt->session_rng, at->map, (unsigned long)rt->tick_count, at->x,
            at->y, 1, -1, dm2_v1_runtime_get_party_x(),
            dm2_v1_runtime_get_party_y(), rt->view_dir, drops, &gone);
        dm2_runtime_dropped_goods_fall(rt, dungeon, at->map, at->x, at->y);
    } else if (pool == 14) {
        const uint8_t *missile =
            dm2_v1_record_pool_address(&rt->record_pools, handle);
        const uint16_t timer = dm2_runtime_record_rd16(rt, missile + 6);
        const int cell = ((uint16_t)handle >> 14) & 3;
        int flight = cell;
        for (size_t i = 0; i < rt->timer_queue.count; ++i)
            if (rt->timer_queue.source_indices[i] == timer)
                flight = ((uint16_t)rt->timer_queue.timers[i].value_b >> 10) &
                    3;
        if (timer != 0xffffu)
            (void)dm2_v1_source_timer_cancel_source_index(&rt->timer_queue,
                                                          timer);
        (void)dm2_runtime_missile_finish(
            rt, dungeon, at->map, at->x, at->y, handle, cell, at->x, at->y,
            cell, DM2_V1_RECORD_HANDLE_NULL, 0, flight);
    } else if (!DM2_V1_RECORD_HANDLE_IS_NONE(at->owner)) {
        const int first = DM2_V1_RECORD_HANDLE_IS_NONE(at->previous);
        const int16_t from = first ? at->owner : at->previous;
        uint8_t *link = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                       from);
        uint8_t *image = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)from & 0x3fffu, NULL, NULL, NULL);
        const uint16_t next = dm2_runtime_record_rd16(
            rt, dm2_v1_record_pool_address(&rt->record_pools, handle));
        dm2_runtime_record_wr16(rt, link + (first ? 2 : 0), next);
        if (image)
            memcpy(image + (first ? 2 : 0), link + (first ? 2 : 0), 2u);
    } else {
        DM2_V1_MoveRecordToReceipt move;
        memset(&move, 0, sizeof(move));
        (void)dm2_v1_move_record_to(
            &rt->record_pools, dungeon, &rt->timer_queue, handle,
            (int16_t)at->x, (int16_t)at->y, -1, -1, -1, at->map,
            (uint32_t)rt->tick_count, &move);
    }
    dm2_runtime_copy_tile_chain_to_image(rt, dungeon, at->map, at->x, at->y);
}

/* Whether the record may be taken.  shop is the item type that the shop on
 * this square sells, or -1. */
static int dm2_runtime_recycle_fits(DM2_V1_RuntimeState *rt,
                                    const uint8_t *record, int pool, int type,
                                    int shop)
{
    const uint16_t word = dm2_runtime_record_rd16(rt, record + 2);
    int own;
    if (pool == 4) {
        /* It holds nothing and bit 10 of word 14 is clear. */
        return (dm2_runtime_record_rd16(rt, record + 14) & 0x0400u) == 0u &&
            word == (uint16_t)DM2_V1_RECORD_HANDLE_END &&
            (type == 0xff || type == record[4]);
    }
    if (pool == 14 || pool == 7 || pool == 9) return 1;
    if ((word & (pool == 8 ? 0x8000u : 0x0080u)) != 0u) return 0;
    own = (pool == 8 ? word >> 8 : word) & 0x7f;
    return own != shop && (type == 0xff || type == own);
}

static int16_t dm2_runtime_recycle_on_tile(DM2_V1_RuntimeState *rt,
                                           DM2_V1_DungeonData *dungeon,
                                           int map, int x, int y, int pool,
                                           int type, int second_pass)
{
    DM2_RuntimeRecyclePlace at = {map, x, y, DM2_V1_RECORD_HANDLE_NULL,
                                  DM2_V1_RECORD_HANDLE_NULL};
    int16_t cursor = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x,
                                                             y);
    int16_t after_owner = DM2_V1_RECORD_HANDLE_END;
    int shop = -1;
    int near_party = map == rt->dungeon_level &&
        abs(x - dm2_v1_runtime_get_party_x()) <= 5 &&
        abs(y - dm2_v1_runtime_get_party_y()) <= 5;
    for (int step = 0; step < DM2_V1_SKSAVE_RECYCLE_MAX_STEPS; ++step) {
        const uint8_t *record;
        const int kind = dm2_v1_record_handle_pool(cursor);
        uint16_t word, ai_flags = 0u;
        int16_t next = DM2_V1_RECORD_HANDLE_END;
        if (!DM2_V1_RECORD_HANDLE_IS_NONE(cursor) &&
            (record = dm2_v1_record_pool_address(&rt->record_pools, cursor))) {
            int stop = 0;
            next = (int16_t)dm2_runtime_record_rd16(rt, record);
            word = dm2_runtime_record_rd16(rt, record + 2);
            if (kind == 3) {
                const unsigned sensor = word & 0x7fu;
                if (sensor < 0x2cu && dm2_v1_table_1d324c[sensor] != 0) {
                    stop = 1;
                } else if (second_pass && near_party && sensor == 0x30u) {
                    near_party = 0;
                    if (dm2_v1_get_itemdb_of_itemspec_actuator(
                            (uint16_t)(word >> 7)) == pool)
                        shop = dm2_v1_get_itemtype_of_itemspec_actuator(
                            (uint16_t)(word >> 7));
                }
            } else if (kind == 2) {
                stop = (word & 6u) == 2u && (word >> 11) == 4u;
            } else if (kind > 3 && near_party) {
                /* spared */
            } else if (kind == pool) {
                if (dm2_runtime_recycle_fits(rt, record, pool, type, shop)) {
                    /* Scrolls and containers are cleared where they are. */
                    if (pool != 7 && pool != 9)
                        dm2_runtime_recycle_take(rt, dungeon, &at, cursor,
                                                 pool);
                    return (int16_t)(cursor & 0x3fff);
                }
            } else if (kind == 4 && pool != 14 &&
                       DM2_V1_RECORD_HANDLE_IS_NONE(at.owner) &&
                       word != (uint16_t)DM2_V1_RECORD_HANDLE_END &&
                       dm2_v1_creature_ai_spec_flags((int)record[4],
                                                     &ai_flags) &&
                       (ai_flags & 1u) != 0u) {
                /* What lies in or on a fixture counts as well. */
                at.owner = cursor;
                at.previous = DM2_V1_RECORD_HANDLE_NULL;
                after_owner = next;
                cursor = (int16_t)word;
                continue;
            }
            at.previous = cursor;
            if (stop) next = DM2_V1_RECORD_HANDLE_END;
        }
        cursor = next;
        if (DM2_V1_RECORD_HANDLE_IS_NONE(cursor)) {
            if (DM2_V1_RECORD_HANDLE_IS_NONE(at.owner)) break;
            cursor = after_owner;
            at.owner = DM2_V1_RECORD_HANDLE_NULL;
            if (DM2_V1_RECORD_HANDLE_IS_NONE(cursor)) break;
        }
    }
    return DM2_V1_RECORD_HANDLE_NULL;
}

static int dm2_runtime_recycle_next_map(const DM2_V1_RuntimeState *rt,
                                        const DM2_V1_DungeonData *dungeon,
                                        int map)
{
    do {
        if (++map >= dungeon->level_count) map = 0;
    } while (map == rt->dungeon_level && dungeon->level_count > 1);
    return map;
}

static int16_t dm2_runtime_recycle(DM2_V1_RecordPoolSet *set, int pool,
                                   int type)
{
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    DM2_V1_DungeonData *dungeon = rt->boot
        ? (DM2_V1_DungeonData *)rt->boot->dungeon_data : NULL;
    const int home = rt->dungeon_level;
    int map, first, second_pass = 0;
    if (set != &rt->record_pools || !rt->record_pools_valid || !dungeon ||
        !dungeon->raw_data || pool < 4 || pool == 15 ||
        pool >= DM2_V1_RECORD_POOL_COUNT || (pool == 4 && !rt->caii_ready))
        return DM2_V1_RECORD_HANDLE_NULL;
    map = g_dm2_recycle_map[pool];
    if (map >= dungeon->level_count) map = 0;
    if (map == home) {
        first = map;
        map = dm2_runtime_recycle_next_map(rt, dungeon, map);
        if (map == first) map = home;
    }
    first = map;
    for (;;) {
        for (int x = 0; x < dungeon->level_widths[map]; ++x)
            for (int y = 0; y < dungeon->level_heights[map]; ++y) {
                const int16_t taken = dm2_runtime_recycle_on_tile(
                    rt, dungeon, map, x, y, pool, type, second_pass);
                if (taken == DM2_V1_RECORD_HANDLE_NULL) continue;
                g_dm2_recycle_map[pool] = (uint8_t)map;
                return taken;
            }
        if (map == home || dungeon->level_count <= 1) {
            if (second_pass) {
                g_dm2_recycle_map[pool] = (uint8_t)map;
                return DM2_V1_RECORD_HANDLE_NULL;
            }
            second_pass = 1;
            continue;
        }
        map = dm2_runtime_recycle_next_map(rt, dungeon, map);
        if (map == first) map = home;
    }
}
