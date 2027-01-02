/*
 * dm2_v1_runtime_wall_click.inc - clicking a wall next to the party.
 *
 * Included once by dm2_v1_runtime.c.  Follows SKWINSPX/src/v4/
 * skgame.cpp:886-1470 MOVE_RECORD_AT_WALL (DOS: SKULLWIN/c_moverec.cpp), as
 * called by skuievnt.cpp:413 CLICK_WALL.  Every record on the clicked side
 * gets its turn in chain order.
 */

/* After the item recycler ran, records anywhere may have changed. */
static void dm2_runtime_pools_to_image(DM2_V1_RuntimeState *rt,
                                       DM2_V1_DungeonData *dungeon)
{
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &rt->record_pools.pools[db];
        for (int n = 0; n < pool->record_count + pool->extension_count; ++n) {
            const uint16_t handle = (uint16_t)((db << 10) | n);
            const uint8_t *live = dm2_v1_record_pool_address(
                &rt->record_pools, (int16_t)handle);
            uint8_t *raw = dm2_runtime_tile_raw_record(dungeon, handle);
            if (live && raw && pool->record_size > 0)
                memcpy(raw, live, (size_t)pool->record_size);
        }
    }
}

static uint16_t dm2_runtime_find_item_on_side(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int map, int x, int y, int side,
    int type)
{
    int16_t cursor =
        (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (int steps = 0; steps < 256 && cursor != DM2_V1_RECORD_HANDLE_END &&
             cursor != DM2_V1_RECORD_HANDLE_NULL; ++steps) {
        uint16_t found;
        if ((int)((uint16_t)cursor >> 14) == side &&
            dm2_runtime_wall_item_type(rt, (uint16_t)cursor, &found) &&
            (type < 0 || (int)found == type))
            return (uint16_t)cursor;
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            break;
    }
    return 0xffffu;
}

static int dm2_runtime_wall_move_item(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int map, int x, int y, uint16_t item,
    int place)
{
    DM2_V1_MoveRecordToReceipt move;
    return dm2_v1_move_record_to(&rt->record_pools, dungeon, &rt->timer_queue,
        (int16_t)item, (int16_t)(place ? -1 : x), (int16_t)(place ? 0 : y),
        (int16_t)(place ? x : -1), (int16_t)(place ? y : 0),
        (int16_t)(item >> 14), map, rt->tick_count, &move) &&
        !move.fail_closed;
}

/* Take what a holder, gem setting or key hole gives: the item lying there,
 * or a new one of that type. */
static uint16_t dm2_runtime_wall_take_or_make(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int map, int x, int y, int side, int type)
{
    uint16_t item = dm2_runtime_find_item_on_side(rt, dungeon, map, x, y,
                                                  side, type);
    uint8_t *live;
    if (type < 0) return 0xffffu;
    if (item == 0xffffu) {
        DM2_V1_MoveRecordToReceipt move;
        int16_t fresh = dm2_v1_alloc_new_dbitem(&rt->record_pools,
                                                (uint16_t)type);
        int linked;
        dm2_runtime_pools_to_image(rt, dungeon);
        if (fresh == DM2_V1_RECORD_HANDLE_NULL) return 0xffffu;
        item = (uint16_t)(((uint16_t)fresh & 0x3fffu) | (side << 14));
        g_dm2_move_trigger_off = 1;
        linked = dm2_v1_move_record_to(&rt->record_pools, dungeon,
            &rt->timer_queue, (int16_t)item, -1, 0, (int16_t)x, (int16_t)y,
            (int16_t)side, map, rt->tick_count, &move) && !move.fail_closed;
        g_dm2_move_trigger_off = 0;
        if (!linked) return 0xffffu;
    }
    live = dm2_v1_record_pool_address_mut(&rt->record_pools, (int16_t)item);
    if (live && dm2_v1_record_pool_record_size(
                    dm2_v1_record_handle_pool((int16_t)item)) >= 4) {
        uint16_t word = dm2_runtime_record_rd16(rt, live + 2);
        DM2_V1_SkprojectItemChargeReceipt charge;
        memset(&charge, 0, sizeof(charge));
        (void)dm2_v1_skproject_add_item_charge(item, &word, 15, &charge);
        if (charge.valid)
            dm2_runtime_tile_write_word(rt, dungeon, item, 2, word);
    }
    return dm2_runtime_wall_move_item(rt, dungeon, map, x, y, item, 0)
        ? item : 0xffffu;
}

/* TRANSFER_PLAYER: put the party somewhere else, facing `dir`. */
static void dm2_runtime_transfer_party(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int map, int x, int y, int dir)
{
    DM2_V1_GameState *gs = (DM2_V1_GameState *)rt->boot->dm2_state;
    const int old_map = gs->current_level, old_x = gs->party_x;
    const int old_y = gs->party_y, turns = (dir - gs->party_dir) & 3;
    /* A missile on the square that is left strikes first
     * (c_moverec.cpp:482). */
    dm2_runtime_party_meets_missiles(rt, old_map, old_x, old_y,
                                     map == old_map ? x : -1, y);
    dm2_runtime_party_tile_event(rt, old_map, old_x, old_y, 0, 0);
    if (map != old_map) dm2_runtime_cancel_pending_on_party_map_change(rt, map);
    for (int i = 0; i < rt->source_party.heros_in_party; ++i) {
        DM2_V1_Hero *hero = &rt->source_party.hero[i];
        hero->partypos = (int8_t)((hero->partypos + turns) & 3);
        hero->absdir = (int8_t)((hero->absdir + turns) & 3);
    }
    gs->current_level = map;
    gs->party_x = x;
    gs->party_y = y;
    gs->party_dir = dir & 3;
    gs->outdoor = dm2_v1_dungeon_is_outdoor(dungeon, map);
    rt->dungeon_level = map;
    rt->outdoor = gs->outdoor;
    rt->view_dir = gs->party_dir;
    dm2_runtime_refresh_map_transition_context(rt);
    dm2_runtime_refresh_source_weather_zone(rt);
    if (map != old_map && rt->stairs_callback)
        rt->stairs_callback(old_x, old_y, x, y, (float)(map - old_map));
    dm2_runtime_party_tile_event(rt, map, x, y, 1, 0);
    /* The tile reached may itself be a pit or a teleporter. */
    dm2_runtime_party_tile_opened(rt, dungeon);
}

/* LOCATE_OTHER_LEVEL one storey up (-1) or down (1). */
static int dm2_runtime_locate_storey(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int map, int delta, int *x, int *y)
{
    DM2_V1_SkprojectMapDescriptor maps[DM2_V1_MAX_LEVELS];
    uint8_t cursor[DM2_V1_MAX_LEVELS + 1];
    uint16_t count = 0;
    int16_t tx = (int16_t)*x, ty = (int16_t)*y;
    const int storey = (int)dungeon->map_level_number[map] + delta;
    int target;
    if (storey < 0 || storey >= 64 || !dm2_runtime_build_locate_map_descriptors(
            rt, dungeon, map, *x, *y, maps))
        return -1;
    for (int m = 0; m < dungeon->level_count; ++m)
        if ((int)dungeon->map_level_number[m] == storey)
            cursor[count++] = (uint8_t)m;
    cursor[count] = 0xffu;
    if (count == 0u) return -1;
    target = dm2_v1_skproject_locate_other_level(maps,
        (uint16_t)dungeon->level_count, (int16_t)map, (int16_t)delta, &tx, &ty,
        cursor, (uint16_t)(count + 1u), 0, NULL, NULL);
    if (target < 0 || tx < 0 || ty < 0 || tx >= dungeon->level_widths[target] ||
        ty >= dungeon->level_heights[target])
        return -1;
    *x = tx;
    *y = ty;
    return target;
}

static void dm2_runtime_wall_invoke(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, const DM2_V1_GameState *game,
    uint16_t handle, int action, int delay, int action_first)
{
    const uint8_t *live =
        dm2_v1_record_pool_address(&rt->record_pools, (int16_t)handle);
    if (!live) return;
    if (action_first)
        dm2_runtime_queue_wall_switch_sound(rt, dungeon, game, live, handle);
    (void)dm2_v1_invoke_actuator(&rt->timer_queue, &rt->record_pools, live,
        action, delay, rt->dungeon_level, rt->tick_count);
}

static int dm2_runtime_wall_text_can_click(int usage)
{
    return usage == 4 || usage == 8 || usage == 6 || usage == 7 || usage == 13;
}

/* Returns 1 when some record on the wall reacted. */
static int dm2_runtime_click_wall(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int x, int y, int side)
{
    const DM2_V1_GameState *game =
        (const DM2_V1_GameState *)rt->boot->dm2_state;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(rt->boot);
    const int map = rt->dungeon_level;
    const int leader = rt->source_event_hero_index;
    const int has_leader = leader >= 0 &&
        leader < rt->source_party.heros_in_party &&
        rt->source_party.hero[leader].curHP > 0;
    uint16_t held = (uint16_t)rt->leader_hand_object; /* si */
    uint16_t taken = 0xffffu;                         /* bp34 */
    int give = 0, stop = 0, reacted = 0;              /* bp2a, bp28 */
    /* Type of an item one record used up.  skgame.cpp:1059-1066 keeps
     * comparing the freed record, so the records after it match as well. */
    int spent = -1;
    int16_t cursor =
        (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);

    if (held == 0u) held = 0xffffu;
    for (int steps = 0; !stop && steps < 256 &&
             cursor != DM2_V1_RECORD_HANDLE_END &&
             cursor != DM2_V1_RECORD_HANDLE_NULL; ++steps) {
        const uint16_t handle = (uint16_t)cursor;
        const uint8_t *rec =
            dm2_v1_record_pool_address(&rt->record_pools, cursor);
        const int db = dm2_v1_record_handle_pool(cursor);
        if (!rec || db > 3) break;
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            break;
        if ((int)(handle >> 14) != side) continue;

        if (dm2_runtime_wall_is_alcove(rt, rec, handle)) {
            if (held == 0xffffu) {
                /* The last item laid there comes first. */
                int16_t walk = (int16_t)dm2_v1_dungeon_get_first_thing(
                    dungeon, map, x, y);
                uint16_t last = 0xffffu;
                for (int n = 0; n < 256 && walk != DM2_V1_RECORD_HANDLE_END &&
                         walk != DM2_V1_RECORD_HANDLE_NULL; ++n) {
                    const int kind = dm2_v1_record_handle_pool(walk);
                    if (kind >= 5 && kind <= 10 &&
                        (int)((uint16_t)walk >> 14) == side)
                        last = (uint16_t)walk;
                    if (!dm2_v1_record_pool_next_link(&rt->record_pools, walk,
                                                      &walk)) break;
                }
                if (last != 0xffffu && dm2_runtime_wall_move_item(
                        rt, dungeon, map, x, y, last, 0)) {
                    taken = last;
                    reacted = 1;
                }
            } else if (spent < 0 &&
                       dm2_runtime_wall_move_item(rt, dungeon, map, x, y,
                    (uint16_t)((held & 0x3fffu) | (side << 14)), 1)) {
                give = reacted = 1;
            }
            break;
        }
        if (dm2_runtime_wall_is_water_spring(rt, rec, handle)) {
            if (has_leader && dm2_runtime_use_water_spring(rt, dungeon))
                reacted = 1;
            break;
        }
        if (db == 3) {
            uint16_t w4 = dm2_runtime_record_rd16(rt, rec + 4);
            const uint16_t w2 = dm2_runtime_record_rd16(rt, rec + 2);
            const int type = w2 & 0x7f, once = (w4 >> 2) & 1;
            const int revert = (w4 >> 5) & 1;
            int data = w2 >> 7, action = (w4 >> 3) & 3, idle = 1; /* di */
            int late = 0;
            uint16_t held_type = 0xffffu;
            int required, matches;
            if (type == 0 || (!has_leader && type != 0x7e)) continue;
            if (spent >= 0)
                held_type = (uint16_t)spent;
            else if (held != 0xffffu)
                (void)dm2_runtime_wall_item_type(rt, held, &held_type);
            switch (type) {
            case 0x3f: /* the shop's picture: an empty hand turns the page */
                if (held == 0xffffu) {
                    dm2_runtime_tile_write_word(rt, dungeon, handle, 4,
                                                (uint16_t)(w4 & ~1u));
                    reacted = 1;
                }
                break;
            case 0x02:
                idle = revert != (held == 0xffffu);
                break;
            case 0x15: {
                const uint8_t *item = held == 0xffffu || spent >= 0 ? NULL
                    : dm2_v1_record_pool_address(&rt->record_pools,
                                                 (int16_t)held);
                uint16_t word;
                DM2_V1_SkprojectItemChargeReceipt charge;
                if (!item) break;
                word = dm2_runtime_record_rd16(rt, item + 2);
                if (dm2_v1_skproject_add_item_charge(held, &word, 0,
                                                     &charge) == 0u)
                    break;
            }
                /* fall through */
            case 0x03:
                matches = held_type == (uint16_t)data;
                idle = revert == matches;
                if (matches && once && spent < 0) {
                    uint8_t *raw;
                    const uint8_t *gone;
                    (void)dm2_runtime_set_cursor_hand_object(rt, 0xffffu);
                    (void)dm2_v1_record_pool_dealloc_record(
                        &rt->record_pools, (int16_t)(held & 0x3fffu));
                    raw = dm2_runtime_tile_raw_record(dungeon, held);
                    gone = dm2_v1_record_pool_address(&rt->record_pools,
                                                      (int16_t)held);
                    if (raw && gone) memcpy(raw, gone, 2u);
                    spent = data;
                    reacted = 1;
                }
                break;
            case 0x46: {
                const int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
                    dungeon, map,
                    dm2_actu_xcoord_for_pool(rec, &rt->record_pools),
                    dm2_actu_ycoord_for_pool(rec, &rt->record_pools));
                const uint8_t *door =
                    dm2_v1_record_pool_address(&rt->record_pools, link);
                if (!door || dm2_v1_record_handle_pool(link) != DM2_DB_DOOR ||
                    !(dm2_runtime_record_rd16(rt, door + 2) & 0x2000u))
                    continue;
            }
                /* fall through */
            case 0x18: {
                DM2_V1_SourceTimer release;
                if (held != 0xffffu || (w4 & 1u) != 0u) continue;
                memset(&release, 0, sizeof(release));
                release.ticks_and_map = ((uint32_t)map << 24) |
                    ((rt->tick_count + (uint32_t)data + 2u) &
                     DM2_V1_SOURCE_TIMER_TICK_MASK);
                release.type = DM2_V1_TIMER_RELEASE_WALL_BUTTON;
                release.value_a = (int16_t)handle;
                if (dm2_v1_source_timer_enqueue_allocated(&rt->timer_queue,
                        &release, NULL, NULL) != DM2_V1_SOURCE_TIMER_OK)
                    continue;
                dm2_runtime_tile_write_word(rt, dungeon, handle, 4,
                                            (uint16_t)(w4 | 1u));
                reacted = 1;
                idle = 0;
                /* c_events.cpp:3680 vw_40: a push button with the revert
                 * bit works sixteen ticks later. */
                if (revert) late = 16;
                if (action != 3) break;
                dm2_runtime_wall_invoke(rt, dungeon, game, handle, 0, late, 1);
                dm2_runtime_wall_invoke(rt, dungeon, game, handle, 1,
                                        data + 1 + late, 0);
                continue;
            }
            case 0x17:
                if (held != 0xffffu) continue;
                dm2_runtime_tile_write_word(rt, dungeon, handle, 4,
                                            (uint16_t)(w4 ^ 4u));
                idle = (once ^ 1) == revert;
                reacted = 1;
                break;
            case 0x7e:
                if (!once || ((game->party_dir + 2) & 3) != side) break;
                /* c_events.cpp:3637-3652: the cell sends its message whether
                 * or not somebody steps out. */
                (void)dm2_runtime_select_champion(rt, dungeon, game, data);
                stop = 1;
                idle = 0;
                break;
            case 0x1a:
                required = dm2_runtime_wall_key_type(rt, rec, &held_type)
                    ? held_type : -1;
                if (once) {
                    if (held == 0xffffu) {
                        taken = dm2_runtime_wall_take_or_make(
                            rt, dungeon, map, x, y, side, required);
                        if (taken == 0xffffu) continue;
                        reacted = 1;
                        rt->light_check_pending |= 1;
                    }
                } else {
                    uint16_t own = 0xffffu;
                    if (held == 0xffffu || spent >= 0 ||
                        !dm2_runtime_wall_item_type(rt, held, &own) ||
                        (int)own != required ||
                        !dm2_runtime_wall_move_item(rt, dungeon, map, x, y,
                            (uint16_t)((held & 0x3fffu) | (side << 14)), 1))
                        continue;
                    give = reacted = 1;
                    held = 0xffffu;
                    rt->light_check_pending |= 1;
                }
                stop = 1;
                continue;
            case 0x1b: {
                uint16_t wanted;
                if (data == 0 ||
                    !dm2_runtime_wall_key_type(rt, rec, &wanted) ||
                    wanted != held_type)
                    continue;
                give = reacted = 1;
                held = 0xffffu;
                if (--data == 0) {
                    idle = 0;
                    w4 |= 1u;
                    dm2_runtime_tile_write_word(rt, dungeon, handle, 4, w4);
                }
                dm2_runtime_tile_write_word(rt, dungeon, handle, 2,
                    (uint16_t)((w2 & 0x7fu) | (data << 7)));
                break;
            }
            case 0x1c:
                if (held != 0xffffu || once) continue;
                dm2_runtime_transfer_party(rt, dungeon, data & 0x3f,
                    dm2_actu_xcoord_for_pool(rec, &rt->record_pools),
                    dm2_actu_ycoord_for_pool(rec, &rt->record_pools),
                    revert ? action : (action + game->party_dir) & 3);
                return 1;
            default:
                continue;
            }
            if (action == 3) {
                action = idle ? 1 : 0;
                idle = 0;
            }
            if (idle) continue;
            dm2_runtime_wall_invoke(rt, dungeon, game, handle, action, late, 1);
            reacted = 1;
        } else if (db == 2) {
            const uint16_t word = dm2_runtime_record_rd16(rt, rec + 2);
            const int usage = (word >> 11) & 0x1f, index = (word >> 3) & 0xff;
            const int visible = word & 1;
            const int wanted = dm2_runtime_wall_required_item(rt, index);
            uint16_t value;
            if ((word & 6u) != 2u || !has_leader ||
                !dm2_runtime_wall_text_can_click(usage))
                continue;
            if (usage == 4 || usage == 8) {
                if (visible) {
                    if (held == 0xffffu) {
                        taken = dm2_runtime_wall_take_or_make(
                            rt, dungeon, map, x, y, side, wanted);
                        if (taken == 0xffffu) continue;
                        reacted = 1;
                        rt->light_check_pending |= 1;
                        if (usage == 8) {
                            /* The gem grows back after a while. */
                            DM2_V1_SourceTimer regrow;
                            value = 0u;
                            (void)dm2_v1_query_gdat_entry_data_index(loader,
                                DM2_GDAT_CATEGORY_WALL_GFX, (uint8_t)index,
                                DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x12, &value);
                            memset(&regrow, 0, sizeof(regrow));
                            regrow.ticks_and_map = ((uint32_t)map << 24) |
                                ((rt->tick_count + value + 2u) &
                                 DM2_V1_SOURCE_TIMER_TICK_MASK);
                            regrow.type = DM2_V1_TIMER_5C_RECORD_SET;
                            regrow.value_a = (int16_t)handle;
                            (void)dm2_v1_source_timer_enqueue_allocated(
                                &rt->timer_queue, &regrow, NULL, NULL);
                        }
                    }
                } else if (usage == 4) {
                    uint16_t own;
                    if (held == 0xffffu || spent >= 0 ||
                        !dm2_runtime_wall_item_type(rt, held, &own) ||
                        (int)own != wanted ||
                        !dm2_runtime_wall_move_item(rt, dungeon, map, x, y,
                            (uint16_t)((held & 0x3fffu) | (side << 14)), 1))
                        continue;
                    give = reacted = 1;
                    held = 0xffffu;
                    rt->light_check_pending |= 1;
                }
                stop = 1;
            } else if (held != 0xffffu) {
                continue;
            } else if (usage == 13) {
                dm2_runtime_tile_write_word(rt, dungeon, handle, 2,
                                            (uint16_t)(word ^ 1u));
                reacted = 1;
            } else if (usage == 6 || !visible) {
                int tx = game->party_x, ty = game->party_y, target;
                value = 0u;
                (void)dm2_v1_query_gdat_entry_data_index(loader,
                    DM2_GDAT_CATEGORY_WALL_GFX, (uint8_t)index,
                    DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x11, &value);
                target = dm2_runtime_locate_storey(rt, dungeon, map,
                                                   value ? -1 : 1, &tx, &ty);
                if (target < 0) continue;
                dm2_runtime_transfer_party(rt, dungeon, target, tx, ty,
                                           game->party_dir);
                return 1;
            }
        }
    }
    if (give) (void)dm2_runtime_set_cursor_hand_object(rt, 0xffffu);
    if (taken != 0xffffu)
        (void)dm2_runtime_set_cursor_hand_object(rt, taken & 0x3fffu);
    if (reacted) {
        rt->source_click_target_count = 0u;
        rt->source_floor_click_target_count = 0u;
        rt->source_floor_click_selection_valid = 0;
    }
    return reacted;
}

static int dm2_runtime_dos_wall_clicks(const DM2_V1_RuntimeState *rt)
{
    return rt->boot && (dm2_v1_boot_uses_pc_interface(rt->boot));
}

/* First record on this wall side that a click can reach, or 0xffff. */
static uint16_t dm2_runtime_wall_click_record(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int x, int y, int side)
{
    int16_t cursor = (int16_t)dm2_v1_dungeon_get_first_thing(
        dungeon, rt->dungeon_level, x, y);
    for (int steps = 0; steps < 256 && cursor != DM2_V1_RECORD_HANDLE_END &&
             cursor != DM2_V1_RECORD_HANDLE_NULL; ++steps) {
        const uint8_t *rec =
            dm2_v1_record_pool_address(&rt->record_pools, cursor);
        const int db = dm2_v1_record_handle_pool(cursor);
        if (!rec || db > 3) break;
        if ((int)((uint16_t)cursor >> 14) == side) {
            const uint16_t word = dm2_runtime_record_rd16(rt, rec + 2);
            const int type = word & 0x7f;
            if (dm2_runtime_wall_is_alcove(rt, rec, (uint16_t)cursor) ||
                dm2_runtime_wall_is_water_spring(rt, rec, (uint16_t)cursor))
                return (uint16_t)cursor;
            if (db == 3 && (type == 2 || type == 3 || type == 0x15 ||
                            type == 0x17 || type == 0x18 || type == 0x1a ||
                            type == 0x1b || type == 0x1c || type == 0x3f ||
                            type == 0x46 || type == 0x7e))
                return (uint16_t)cursor;
            if (db == 2 && (word & 6u) == 2u &&
                dm2_runtime_wall_text_can_click((word >> 11) & 0x1f))
                return (uint16_t)cursor;
        }
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            break;
    }
    return 0xffffu;
}
