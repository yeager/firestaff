/* Writes the running game as an original SKSAVE<n>.DAT file.
 *
 * SKULLWIN/c_savegame.cpp:2086-2287 DM2_GAME_SAVE_MENU stores a 42 byte
 * header, the dungeon as it is in memory, and one bit stream with the game
 * state, the champions, the timers and every record that can move. The
 * sections themselves are written by dm2_v1_save_orchestrate; this file
 * supplies the live state of the runtime. */

typedef struct {
    DM2_V1_RuntimeState *rt;
    const DM2_V1_DungeonData *dungeon;
    DM2_V1_RecordPoolSet pools;     /* copy with the saved timer numbers */
    DM2_V1_SaveTimerRecord timers[DM2_V1_SOURCE_TIMER_MAX];
    int timer_count;
    uint8_t globalw[128];
    const char *name;
    uint8_t *raw;                   /* sections in front of the bit stream */
    size_t raw_size, raw_capacity;
    int map;
} DM2_RuntimeSave;

static int dm2_runtime_save_write_raw(void *ctx, const uint8_t *data,
                                      size_t size)
{
    DM2_RuntimeSave *save = (DM2_RuntimeSave *)ctx;
    if (size > save->raw_capacity - save->raw_size) return -1;
    memcpy(save->raw + save->raw_size, data, size);
    save->raw_size += size;
    return 0;
}

static int dm2_runtime_save_header(void *ctx, uint8_t *out)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    memset(out, 0, DM2_SAVE_HEADER_SIZE);
    out[0] = 1u;
    for (int i = 0; i < 31 && save->name && save->name[i]; ++i)
        out[2 + i] = (uint8_t)save->name[i];
    return 0;
}

static int dm2_runtime_save_sgwords(void *ctx, uint8_t *out)
{
    memcpy(out, ((const DM2_RuntimeSave *)ctx)->dungeon->raw_data,
           DM2_SAVE_SGWORDS_SIZE);
    return 0;
}

static uint16_t dm2_runtime_save_sgword(void *ctx, int index)
{
    const uint8_t *raw = ((const DM2_RuntimeSave *)ctx)->dungeon->raw_data;
    return (uint16_t)(raw[index * 2] | (raw[index * 2 + 1] << 8));
}

/* The map descriptors, column numbers, ground stacks and texts follow each
 * other in memory exactly as in the file, so one block holds all four. */
static const uint8_t *dm2_runtime_save_block(void *ctx, int block, size_t *size)
{
    const DM2_V1_DungeonData *d = ((const DM2_RuntimeSave *)ctx)->dungeon;
    *size = 0u;
    if (block != 0) return NULL;
    *size = (size_t)(d->text_data_base + d->text_word_count * 2 -
                     DM2_SAVE_SGWORDS_SIZE);
    return d->raw_data + DM2_SAVE_SGWORDS_SIZE;
}

static const uint8_t *dm2_runtime_save_records(void *ctx, int type,
                                               size_t *count)
{
    const DM2_V1_RecordPool *pool = &((DM2_RuntimeSave *)ctx)->pools.pools[type];
    *count = pool->record_count > 0 ? (size_t)pool->record_count : 0u;
    return pool->bytes;
}

static const uint8_t *dm2_runtime_save_map_data(void *ctx, size_t *size)
{
    const DM2_V1_DungeonData *d = ((const DM2_RuntimeSave *)ctx)->dungeon;
    *size = d->raw_map_data_byte_count;
    return d->raw_data + d->raw_map_data_base;
}

/* c_savegame.cpp:2203-2231, s_savegamebuffer. */
static int dm2_runtime_save_buffer(void *ctx, DM2_SaveGameBuffer *out)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    const DM2_V1_RuntimeState *rt = save->rt;
    const DM2_V1_GameState *game =
        (const DM2_V1_GameState *)rt->boot->dm2_state;
    const DM2_V1_UpdateWeatherState *weather = &rt->weather_chain;
    out->gametick = (uint32_t)(rt->tick_count - rt->player_turn);
    out->random_seed = rt->session_rng.random;
    out->heros_in_party = (uint16_t)rt->source_party.heros_in_party;
    out->map_x = (uint16_t)game->party_x;
    out->map_y = (uint16_t)game->party_y;
    out->facing = (uint16_t)game->party_dir;
    out->current_map = (uint16_t)game->current_level;
    out->event_hero_idx = (uint16_t)(rt->source_event_hero_index >= 0
        ? rt->source_event_hero_index : 0);
    out->num_timers = (uint16_t)save->timer_count;
    out->field_16 = rt->source_experience_window_tick;
    out->field_1a = rt->source_last_champion_tick;
    out->field_1e = (uint16_t)rt->source_movement.move_clock;
    out->field_20 = (uint16_t)rt->source_movement.move_event;
    out->field_22 = (uint16_t)rt->source_movement.move_event_direction;
    out->map_packed = (uint16_t)((rt->source_option_mode_a & 0x0fu) |
                                 ((rt->source_option_mode_b & 0x0fu) << 4));
    out->field_2a = (uint8_t)weather->weather_allowed;
    out->field_2e = (uint8_t)weather->storm_active;
    out->field_2f = (uint8_t)weather->wind_dir;
    out->field_30 = (uint8_t)weather->lightning_flag;
    out->field_31 = (uint8_t)weather->cloud_state;
    out->field_32 = (uint8_t)weather->rain_counter;
    out->field_33 = (uint8_t)weather->step;
    out->field_34 = (uint16_t)weather->intensity;
    out->field_36 = (uint8_t)weather->retry;
    out->field_37 = (uint8_t)weather->pattern_row;
    out->field_38 = (uint32_t)weather->day_tick;
    return 0;
}

static const DM2_V1_GameState *dm2_runtime_save_game(void *ctx)
{
    return (const DM2_V1_GameState *)
        ((const DM2_RuntimeSave *)ctx)->rt->boot->dm2_state;
}

static const uint8_t *dm2_runtime_save_globalb(void *ctx)
{
    return dm2_runtime_save_game(ctx)->glob_vars.byte_vars;
}

static const uint8_t *dm2_runtime_save_global_bits(void *ctx)
{
    return dm2_runtime_save_game(ctx)->glob_vars.bit_vars;
}

static const uint8_t *dm2_runtime_save_globalw(void *ctx)
{
    return ((const DM2_RuntimeSave *)ctx)->globalw;
}

static int dm2_runtime_save_hero_count(void *ctx)
{
    return ((const DM2_RuntimeSave *)ctx)->rt->source_party.heros_in_party;
}

static const uint8_t *dm2_runtime_save_hero(void *ctx, int hero)
{
    return (const uint8_t *)
        &((const DM2_RuntimeSave *)ctx)->rt->source_party.hero[hero];
}

static const uint8_t *dm2_runtime_save_savegames1(void *ctx)
{
    return ((const DM2_RuntimeSave *)ctx)->rt->source_savegames1;
}

static const uint8_t *dm2_runtime_save_timers(void *ctx, int *count)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    *count = save->timer_count;
    return save->timers[0].bytes;
}

static size_t dm2_runtime_save_timer_size(void *ctx)
{
    (void)ctx;
    return DM2_V1_SAVE_TIMER_RECORD_SIZE;
}

/* dm2_runtime_save_prepare has already packed the timers. */
static int dm2_runtime_save_timers_ready(void *ctx)
{
    (void)ctx;
    return 0;
}

/* Only items (types 5 to 10) can be carried. */
static uint16_t dm2_runtime_save_item_link(const DM2_RuntimeSave *save,
                                           uint16_t link)
{
    const int type = (link >> 10) & 15;
    return link == DM2_RECORD_LINK_END || link == DM2_RECORD_LINK_NONE ||
            type < 5 || type > 10 ||
            (int)(link & 0x3ffu) >= save->pools.pools[type].record_count
        ? DM2_RECORD_LINK_END : link;
}

static uint16_t dm2_runtime_save_hero_item(void *ctx, int hero, int slot)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    return dm2_runtime_save_item_link(
        save, (uint16_t)save->rt->source_party.hero[hero].item[slot]);
}

static uint16_t dm2_runtime_save_hand(void *ctx)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    return dm2_runtime_save_item_link(
        save, (uint16_t)save->rt->leader_hand_object);
}

static int dm2_runtime_save_record(void *ctx, uint16_t link,
                                   DM2_WriteRecordData *out)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    const uint8_t *record =
        dm2_v1_record_pool_address(&save->pools, (int16_t)link);
    const int size = save->pools.pools[(link >> 10) & 15].record_size;
    memset(out, 0, sizeof(*out));
    if (!record || size < 4) return -1;
    out->data = record;
    out->size = (size_t)size;
    out->word_00 = (uint16_t)(record[0] | (record[1] << 8));
    out->word_02 = (uint16_t)(record[2] | (record[3] << 8));
    if (size >= 6) {
        out->byte_04 = record[4];
        out->word_04 = (uint16_t)(record[4] | (record[5] << 8));
    }
    return 0;
}

static uint16_t dm2_runtime_save_next(void *ctx, uint16_t link)
{
    int16_t next;
    return dm2_v1_record_pool_next_link(
               &((const DM2_RuntimeSave *)ctx)->pools, (int16_t)link, &next)
        ? (uint16_t)next : DM2_RECORD_LINK_NONE;
}

static int dm2_runtime_save_ai_flags(void *ctx, uint16_t link)
{
    DM2_WriteRecordData record;
    const DM2_AIDefinition *ai;
    if (dm2_runtime_save_record(ctx, link, &record) != 0) return 0;
    ai = dm2_v1_creature_ai_spec(record.byte_04);
    return ai ? ai->w0AIFlags : 0;
}

static int dm2_runtime_save_is_map(void *ctx, uint16_t link)
{
    DM2_WriteRecordData record;
    return dm2_runtime_save_record(ctx, link, &record) == 0 &&
        (record.byte_04 & 6u) == 2u;
}

static int dm2_runtime_save_is_moneybox(void *ctx, uint16_t link)
{
    return dm2_runtime_floor_moneybox(((DM2_RuntimeSave *)ctx)->rt, link);
}

/* The orchestrator collects the links itself. */
static void dm2_runtime_save_possession(void *ctx, uint16_t link)
{
    (void)ctx;
    (void)link;
}

static void dm2_runtime_save_set_map(void *ctx, int map)
{
    ((DM2_RuntimeSave *)ctx)->map = map;
}

static uint8_t dm2_runtime_save_tile(void *ctx, int x, int y)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    return (uint8_t)dm2_v1_dungeon_get_tile_raw(save->dungeon, save->map, x, y);
}

static uint16_t dm2_runtime_save_tile_link(void *ctx, int x, int y)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    const int link =
        dm2_v1_dungeon_get_first_thing(save->dungeon, save->map, x, y);
    return link < 0 ? DM2_RECORD_LINK_NONE : (uint16_t)link;
}

static int dm2_runtime_save_teleporter(void *ctx, DM2_TeleporterDetail *out,
                                       int x, int y)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    DM2_V1_SkprojectTeleporterDetail detail;
    DM2_V1_SkprojectGetTeleporterDetailReceipt receipt;
    memset(out, 0, sizeof(*out));
    if (!dm2_v1_skproject_get_teleporter_detail_dungeon(
            save->dungeon, &save->pools, save->map, x, y, &detail, &receipt))
        return 0;
    out->bytes[0] = detail.b_00;
    out->bytes[1] = detail.b_01;
    out->bytes[2] = detail.b_02;
    out->bytes[3] = detail.b_03;
    out->bytes[4] = detail.b_04;
    return 1;
}

static int dm2_runtime_save_map_count(void *ctx)
{
    return ((const DM2_RuntimeSave *)ctx)->dungeon->level_count;
}

static void dm2_runtime_save_map_size(void *ctx, int *width, int *height)
{
    const DM2_RuntimeSave *save = (const DM2_RuntimeSave *)ctx;
    *width = save->dungeon->level_widths[save->map];
    *height = save->dungeon->level_heights[save->map];
}

static int dm2_runtime_save_map(void *ctx)
{
    return ((const DM2_RuntimeSave *)ctx)->map;
}

/* c_savegame.cpp:2042-2050 DM2_1c9a_3bab frees every thinking slot first and
 * with it the timer of that creature (types 0x21 and 0x22); loading gives the creatures near the
 * party new ones. DM2_COMPACT_TIMERLIST then numbers the timers again, and
 * DM2_3a15_020f writes the number into missiles (types 0x1d and 0x1e). */
static int dm2_runtime_save_prepare(DM2_RuntimeSave *save)
{
    DM2_V1_RuntimeState *rt = save->rt;
    for (size_t i = 0u; i < rt->timer_queue.count; ++i) {
        const DM2_V1_SourceTimer *timer = &rt->timer_queue.timers[i];
        uint8_t *out;
        if (timer->type == 0u || timer->type == 0x21u ||
            timer->type == 0x22u) continue;
        out = save->timers[save->timer_count].bytes;
        out[0] = (uint8_t)timer->ticks_and_map;
        out[1] = (uint8_t)(timer->ticks_and_map >> 8);
        out[2] = (uint8_t)(timer->ticks_and_map >> 16);
        out[3] = (uint8_t)(timer->ticks_and_map >> 24);
        out[4] = timer->type;
        out[5] = timer->actor;
        out[6] = (uint8_t)timer->value_a;
        out[7] = (uint8_t)((uint16_t)timer->value_a >> 8);
        out[8] = (uint8_t)timer->value_b;
        out[9] = (uint8_t)((uint16_t)timer->value_b >> 8);
        if (timer->type == 0x1du || timer->type == 0x1eu) {
            uint8_t *record = dm2_v1_record_pool_address_mut(
                &save->pools, timer->value_a);
            if (record &&
                dm2_v1_record_handle_pool(timer->value_a) == 14) {
                record[6] = (uint8_t)save->timer_count;
                record[7] = 0u;
            }
        }
        ++save->timer_count;
    }
    return 1;
}

int dm2_v1_runtime_sksave_ready(void)
{
    const DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    return rt->boot && rt->boot->dungeon_data && rt->boot->dm2_state &&
        rt->boot->source_game_load_session_ready && rt->source_party_valid &&
        rt->source_party.heros_in_party > 0 && rt->record_pools_valid &&
        !rt->source_all_heroes_defeated &&
        dm2_v1_boot_uses_pc_interface(rt->boot);
}

int dm2_v1_runtime_encode_sksave(const char *name, uint8_t **out_bytes,
                                 size_t *out_size)
{
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    DM2_SaveOrchestratorCallbacks callbacks;
    DM2_SaveOrchestratorResult result;
    DM2_RuntimeSave *save;
    uint8_t *stream = NULL;
    size_t capacity;
    int ok = 0;

    if (out_bytes) *out_bytes = NULL;
    if (out_size) *out_size = 0u;
    if (!out_bytes || !out_size || !dm2_v1_runtime_sksave_ready()) return 0;
    /* GAME_SAVE_MENU first goes back to the party's hands, which puts the
     * things of an open chest or bag back into it
     * (SKULLWIN/c_savegame.cpp:2086-2096). */
    if (rt->open_chest_valid && !dm2_v1_runtime_close_open_chest()) return 0;
    save = (DM2_RuntimeSave *)calloc(1u, sizeof(*save));
    if (!save) return 0;
    save->rt = rt;
    save->name = name;
    save->dungeon = (const DM2_V1_DungeonData *)rt->boot->dungeon_data;
    save->map = ((const DM2_V1_GameState *)rt->boot->dm2_state)->current_level;
    if (!save->dungeon->raw_data || save->dungeon->words_big_endian ||
        rt->record_pools.words_big_endian ||
        !dm2_v1_record_pool_set_clone(&save->pools, &rt->record_pools))
        goto done;
    for (int type = 0; type < DM2_V1_RECORD_POOL_COUNT; ++type)
        if (save->pools.pools[type].record_count !=
                save->dungeon->thing_type_counts[type]) goto done;
    for (int i = 0; i < 64; ++i) {
        const uint16_t value = (uint16_t)
            dm2_runtime_save_game(save)->glob_vars.word_vars[i];
        save->globalw[i * 2] = (uint8_t)value;
        save->globalw[i * 2 + 1] = (uint8_t)(value >> 8);
    }
    if (!dm2_runtime_save_prepare(save)) goto done;

    memset(&callbacks, 0, sizeof(callbacks));
    callbacks.ctx = save;
    callbacks.write_raw = dm2_runtime_save_write_raw;
    callbacks.get_header = dm2_runtime_save_header;
    callbacks.get_sgwords = dm2_runtime_save_sgwords;
    callbacks.get_sgwords_field = dm2_runtime_save_sgword;
    callbacks.get_raw_block = dm2_runtime_save_block;
    callbacks.get_record_array = dm2_runtime_save_records;
    callbacks.get_map_data = dm2_runtime_save_map_data;
    callbacks.fill_savegame_buffer = dm2_runtime_save_buffer;
    callbacks.get_globalb = dm2_runtime_save_globalb;
    callbacks.get_v1e0104 = dm2_runtime_save_global_bits;
    callbacks.get_globalw = dm2_runtime_save_globalw;
    callbacks.get_hero_count = dm2_runtime_save_hero_count;
    callbacks.get_hero_data = dm2_runtime_save_hero;
    callbacks.get_save_state = dm2_runtime_save_savegames1;
    callbacks.get_timer_array = dm2_runtime_save_timers;
    callbacks.get_timer_entry_size = dm2_runtime_save_timer_size;
    callbacks.prepare_timer_list_for_save = dm2_runtime_save_timers_ready;
    callbacks.get_hero_item_link = dm2_runtime_save_hero_item;
    callbacks.get_wpc_link = dm2_runtime_save_hand;
    callbacks.write_record_cb.ctx = save;
    callbacks.write_record_cb.get_record = dm2_runtime_save_record;
    callbacks.write_record_cb.get_next_link = dm2_runtime_save_next;
    callbacks.write_record_cb.query_creature_ai_spec_flags =
        dm2_runtime_save_ai_flags;
    callbacks.write_record_cb.is_container_map = dm2_runtime_save_is_map;
    callbacks.write_record_cb.is_container_moneybox =
        dm2_runtime_save_is_moneybox;
    callbacks.write_record_cb.add_possession_index =
        dm2_runtime_save_possession;
    callbacks.dungeon_cb.ctx = save;
    callbacks.dungeon_cb.change_current_map = dm2_runtime_save_set_map;
    callbacks.dungeon_cb.get_tile = dm2_runtime_save_tile;
    callbacks.dungeon_cb.get_record_link = dm2_runtime_save_tile_link;
    callbacks.dungeon_cb.get_teleporter_detail = dm2_runtime_save_teleporter;
    callbacks.dungeon_cb.get_map_count = dm2_runtime_save_map_count;
    callbacks.dungeon_cb.get_map_dimensions = dm2_runtime_save_map_size;
    callbacks.dungeon_cb.get_current_map = dm2_runtime_save_map;

    capacity = 65536u;
    save->raw_capacity = (size_t)save->dungeon->raw_size +
        DM2_SAVE_HEADER_SIZE + capacity;
    save->raw = (uint8_t *)malloc(save->raw_capacity);
    stream = (uint8_t *)calloc(1u, capacity);
    if (!save->raw || !stream ||
        dm2_v1_save_orchestrate(&callbacks, stream, capacity, &result) != 0 ||
        dm2_runtime_save_write_raw(save, stream,
                                   result.suppress_bits_written) != 0)
        goto done;
    *out_bytes = save->raw;
    *out_size = save->raw_size;
    save->raw = NULL;
    ok = 1;
done:
    free(stream);
    free(save->raw);
    dm2_v1_record_pool_set_free(&save->pools);
    free(save);
    return ok;
}
