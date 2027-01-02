/*
 * dm2_v1_runtime_champion_cells.inc - waking champions in the Hall.
 *
 * Included once by dm2_v1_runtime.c.  Readable source: SKWINSPX/src/v4/
 * skchamp.cpp:1755 SELECT_CHAMPION, :1534 REVIVE_PLAYER, :665
 * REVIVE_CHAMPION; DOS program: SKULLWIN/c_hero.cpp.
 */

/* CUT_RECORD_FROM: unlink a record from a tile without setting off anything. */
static int dm2_runtime_tile_unlink(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int map, int x, int y, uint16_t record)
{
    DM2_V1_MoveRecordToReceipt move;
    int16_t cursor =
        (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    int steps = 0, done;
    /* The caller may hold the handle without its direction bits. */
    while (cursor != DM2_V1_RECORD_HANDLE_END &&
           cursor != DM2_V1_RECORD_HANDLE_NULL &&
           (((uint16_t)cursor ^ record) & 0x3fffu) != 0u) {
        if (++steps > 255 ||
            !dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            return 0;
    }
    if (cursor == DM2_V1_RECORD_HANDLE_END ||
        cursor == DM2_V1_RECORD_HANDLE_NULL)
        return 0;
    g_dm2_move_trigger_off = 1;
    done = dm2_v1_move_record_to(&rt->record_pools, dungeon, &rt->timer_queue,
        cursor, (int16_t)x, (int16_t)y, -1, 0, -1, map, rt->tick_count,
        &move) && move.record_cut && !move.fail_closed;
    g_dm2_move_trigger_off = 0;
    return done;
}

static int dm2_runtime_give_item_to_hero(DM2_V1_RuntimeState *rt, int hero,
                                         uint16_t item)
{
    DM2_RuntimeClickItemSlotContext click;
    DM2_V1_BootNewGamePossession where;
    DM2_V1_Hero trial = rt->source_party.hero[hero];
    item &= 0x3fffu;
    if (!dm2_v1_boot_project_source_possession(
            dm2_v1_boot_asset_loader(rt->boot), &rt->record_pools, &trial,
            hero, item, 0xfffeu,
            (uint8_t)dm2_v1_record_handle_pool((int16_t)item),
            (uint16_t)(item & DM2_V1_RECORD_INDEX_MASK), &where))
        return 0;
    memset(&click, 0, sizeof(click));
    click.runtime = rt;
    dm2_runtime_click_slot_equip_item(&click, hero, (int16_t)item,
                                      where.inventory_slot);
    if (click.light_delta != 0)
        dm2_runtime_set_source_light(rt, (int16_t)(rt->source_light_level +
                                                   click.light_delta));
    if (click.light_recalc_pending) rt->light_check_pending |= 2;
    return !click.failed;
}

/* The party faces an occupied cell; its champion comes along on trial. */
static int dm2_runtime_select_champion(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, const DM2_V1_GameState *game, int hero_type)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    const int index = rt->source_party.heros_in_party;
    const int dir = game->party_dir & 3, side = (dir + 2) & 3;
    const int x = game->party_x + dx[dir], y = game->party_y + dy[dir];
    DM2_V1_Hero *hero;
    int16_t cursor;
    int steps = 0;
    if (index < 0 || index >= DM2_MAX_HEROES ||
        rt->source_next_champion_number != 0 ||
        (rt->leader_hand_object != 0u && rt->leader_hand_object != 0xffffu))
        return 0;
    hero = &rt->source_party.hero[index];
    if (!dm2_v1_boot_revive_session_hero(rt->boot, hero_type,
                                         &rt->source_party, dir, hero))
        return 0;
    hero->food = (int16_t)(1500 +
        (dm2_v1_drops_rand24(&rt->session_rng) & 0xffu));
    hero->water = (int16_t)(1500 +
        (dm2_v1_drops_rand24(&rt->session_rng) & 0xffu));
    for (int hand = 0; hand < 2; ++hand) {
        rt->source_hand_command[index][hand].item_handle = 0xffffu;
        rt->source_hand_command[index][hand].command_slot = -1;
        rt->source_hand_command[index][hand].action_id = -1;
    }
    for (int slot = 0; slot < 30; ++slot)
        rt->champion_inventory_objects[index][slot] = 0u;
    rt->source_party.heros_in_party = (int16_t)(index + 1);
    rt->session_snapshot.champion_count = (uint8_t)(index + 1);
    rt->source_next_champion_number = (int16_t)(index + 1);
    dm2_runtime_copy_source_hero_to_snapshot(&rt->session_snapshot, index,
                                             hero);
    /* The possessions stay on the tile until the champion is accepted. */
    cursor = (int16_t)dm2_v1_dungeon_get_first_thing(
        dungeon, game->current_level, x, y);
    while (cursor != DM2_V1_RECORD_HANDLE_END &&
           cursor != DM2_V1_RECORD_HANDLE_NULL && steps++ < 256) {
        const int db = dm2_v1_record_handle_pool(cursor);
        if (db > 3 && (int)((uint16_t)cursor >> 14) == side)
            (void)dm2_runtime_give_item_to_hero(rt, index, (uint16_t)cursor);
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            break;
    }
    (void)dm2_runtime_consume_weight(rt, hero,
                                     dm2_v1_boot_asset_loader(rt->boot));
    dm2_runtime_copy_source_hero_to_snapshot(&rt->session_snapshot, index,
                                             hero);
    if (rt->source_v1e0976 != index + 1)
        (void)dm2_v1_runtime_select_status_champion(index);
    return 1;
}

int dm2_v1_runtime_pending_champion(void)
{
    const DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    return rt->source_party_valid && rt->session_snapshot_valid
        ? rt->source_next_champion_number - 1 : -1;
}

static void dm2_runtime_command_noise(DM2_V1_RuntimeState *rt, int at_creature,
    int cls1, int cls2, int sound, int x, int y, int delay, int volume);

int dm2_v1_runtime_finish_champion(int revive)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    const int index = dm2_v1_runtime_pending_champion();
    const uint16_t held = (uint16_t)rt->leader_hand_object;
    DM2_V1_DungeonData *dungeon;
    const DM2_V1_GameState *game;
    DM2_V1_Hero *hero;
    int x, y, steps = 0;
    int16_t cursor;
    if (index < 0 || index >= rt->source_party.heros_in_party || !rt->boot ||
        !rt->boot->dungeon_data || !rt->boot->dm2_state)
        return 0;
    dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    game = (const DM2_V1_GameState *)rt->boot->dm2_state;
    hero = &rt->source_party.hero[index];
    (void)dm2_runtime_set_cursor_hand_object(rt, 0xffffu);
    if (!revive) {
        if (rt->source_v1e0976 != 0)
            (void)dm2_v1_runtime_select_status_champion(-1);
        rt->source_party.heros_in_party = (int16_t)index;
        rt->session_snapshot.champion_count = (uint8_t)index;
        rt->source_next_champion_number = 0;
        dm2_v1_party_hero_init(hero);
        hero->curHP = 0;
        for (int slot = 0; slot < 30; ++slot)
            rt->champion_inventory_objects[index][slot] = 0u;
        dm2_runtime_copy_source_hero_to_snapshot(&rt->session_snapshot, index,
                                                 hero);
        rt->light_check_pending |= 2;
        return 1;
    }
    /* DM2_DRAW_CRYOCELL_LEVER(1), SKULLWIN c_gui_draw.cpp:414-437, called
     * from c_events.cpp:2027: the lever of the cell is heard. */
    dm2_runtime_command_noise(rt, 1, 9, 0x5b, 0xfb, game->party_x,
                              game->party_y, 0, 0xff);
    if (held != 0u && held != 0xffffu)
        (void)dm2_runtime_give_item_to_hero(rt, index, held);
    rt->source_next_champion_number = 0;
    x = game->party_x + dx[game->party_dir & 3];
    y = game->party_y + dy[game->party_dir & 3];
    for (int slot = 0; slot < DM2_NUM_ITEMS; ++slot) {
        const uint16_t item = (uint16_t)hero->item[slot];
        if (item < 0xff80u)
            (void)dm2_runtime_tile_unlink(rt, dungeon, game->current_level, x,
                                          y, item);
    }
    cursor = (int16_t)dm2_v1_dungeon_get_first_thing(
        dungeon, game->current_level, x, y);
    while (cursor != DM2_V1_RECORD_HANDLE_END &&
           cursor != DM2_V1_RECORD_HANDLE_NULL && steps++ < 256) {
        const uint8_t *rec =
            dm2_v1_record_pool_address(&rt->record_pools, cursor);
        if (rec && dm2_v1_record_handle_pool(cursor) == 3 &&
            (dm2_runtime_record_rd16(rt, rec + 2) & 0x7fu) == 0x7eu) {
            /* The cell is empty from now on. */
            dm2_runtime_tile_write_word(rt, dungeon, (uint16_t)cursor, 4,
                (uint16_t)(dm2_runtime_record_rd16(rt, rec + 4) & ~4u));
            break;
        }
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            break;
    }
    (void)dm2_runtime_consume_weight(rt, hero,
                                     dm2_v1_boot_asset_loader(rt->boot));
    dm2_runtime_copy_source_hero_to_snapshot(&rt->session_snapshot, index,
                                             hero);
    /* INTERFACE_GENERAL text 0x0e, "awakened". */
    dm2_runtime_hint_gdat_text(rt, index, -1, 0x0e);
    if (rt->source_v1e0976 != 0)
        (void)dm2_v1_runtime_select_status_champion(-1);
    return 1;
}
