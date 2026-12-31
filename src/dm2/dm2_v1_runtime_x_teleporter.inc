/* The X marks on the floor and the command that uses them (action 54).
 *
 * SKULLWIN/c_gdatfile.cpp:2008 (LOAD_GDAT_INTERFACE_00_0A) and 2108 (3D93B),
 * SKWINSPX v4 skgame.cpp ENGAGE_X_TELEPORTER.  A text record of usage 15 is a
 * mark out in the world and usage 16 the one in the village.  A mark takes the
 * party to the village and is the only one left lit; the village mark brings
 * the party back to the lit one.  The marks are lit by bit 0. */
enum { DM2_X_MARK = 15, DM2_X_HOME = 16 };

/* The X record of a tile, or NULL. */
static const uint8_t *dm2_runtime_x_mark_at(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int map, int x, int y,
    uint16_t *handle, int *usage, int *graphic)
{
    int16_t cursor =
        (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (int n = 0; n < 256 && cursor != DM2_V1_RECORD_HANDLE_END &&
             cursor != DM2_V1_RECORD_HANDLE_NULL; ++n) {
        const uint8_t *record =
            dm2_v1_record_pool_address(&rt->record_pools, cursor);
        const int db = dm2_v1_record_handle_pool(cursor);
        uint16_t word;
        if (!record || db > 3) return NULL;
        word = dm2_runtime_record_rd16(rt, record + 2);
        if (db == 2 && (word & 6u) == 2u &&
            ((word >> 11) == DM2_X_MARK || (word >> 11) == DM2_X_HOME)) {
            *handle = (uint16_t)cursor;
            *usage = word >> 11;
            *graphic = (word >> 3) & 0xff;
            return record;
        }
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            return NULL;
    }
    return NULL;
}

/* Returns 1 if the party stood on an X that led somewhere. */
static int dm2_runtime_x_teleport(void *context)
{
    DM2_V1_RuntimeState *rt = (DM2_V1_RuntimeState *)context;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_GameState *gs;
    const uint8_t *own;
    uint16_t own_handle, own_word;
    int usage, graphic, to_map = -1, to_x = 0, to_y = 0;
    if (!rt || !rt->boot || !rt->boot->dungeon_data || !rt->boot->dm2_state ||
        !rt->record_pools_valid)
        return 0;
    dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    gs = (DM2_V1_GameState *)rt->boot->dm2_state;
    own = dm2_runtime_x_mark_at(rt, dungeon, gs->current_level, gs->party_x,
                                gs->party_y, &own_handle, &usage, &graphic);
    if (!own) return 0;
    /* The transfer may rebuild the record pools, so keep the value. */
    own_word = dm2_runtime_record_rd16(rt, own + 2);
    for (int map = 0; map < dungeon->level_count; ++map)
        for (int x = 0; x < dungeon->level_widths[map]; ++x)
            for (int y = 0; y < dungeon->level_heights[map]; ++y) {
                uint16_t handle;
                int other_usage, other_graphic;
                const uint8_t *other = dm2_runtime_x_mark_at(
                    rt, dungeon, map, x, y, &handle, &other_usage,
                    &other_graphic);
                if (!other) continue;
                if (usage == DM2_X_HOME) {
                    if (other_usage != DM2_X_MARK || (other[2] & 1u) == 0u ||
                        to_map >= 0)
                        continue;
                } else if (other_usage == DM2_X_MARK) {
                    dm2_runtime_tile_write_word(rt, dungeon, handle, 2,
                        (uint16_t)(dm2_runtime_record_rd16(rt, other + 2) &
                                   ~1u));
                    continue;
                } else if (other_graphic != graphic) {
                    continue;
                }
                to_map = map;
                to_x = x;
                to_y = y;
            }
    if (to_map < 0) return 0;
    dm2_runtime_transfer_party(rt, dungeon, to_map, to_x, to_y, gs->party_dir);
    {
        DM2_V1_SoundQueueEnv env = rt->sound_env;
        DM2_V1_SoundQueueReceipt sound;
        env.current_map = (int16_t)gs->current_level;
        env.facing = (uint16_t)(gs->party_dir & 3);
        env.party_x = (int16_t)gs->party_x;
        env.party_y = (int16_t)gs->party_y;
        env.gametick = (int32_t)rt->tick_count;
        memset(&sound, 0, sizeof(sound));
        (void)dm2_v1_sound_queue_noise_gen2(&rt->sound_queue, 0x0a,
            (int8_t)0x88, (int8_t)0xfe, (int8_t)graphic, env.party_x,
            env.party_y, 1, 0x8c, 0x80, &env, &sound);
    }
    if (usage == DM2_X_MARK)
        dm2_runtime_tile_write_word(rt, dungeon, own_handle, 2,
            (uint16_t)(own_word | 1u));
    return 1;
}
