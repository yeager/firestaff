/*
 * dm2_v1_runtime_tile_triggers.inc - what happens when the party, a creature
 * or an item enters or leaves a tile.
 *
 * Included once by dm2_v1_runtime.c.  Follows the PC DOS program in skproject
 * SKULLWIN/c_moverec.cpp:1147 DM2_moverec_3CE7D, readable as
 * PLACE_OR_REMOVE_OBJECT_IN_ROOM in SKWINSPX/src/v4/skdungn.cpp:1714-2405.
 * The record itself has to be off the tile during the first pass (removed
 * already, or not yet added), so callers use _scan before adding and
 * _dispatch after it.
 */

typedef struct {
    DM2_V1_DungeonData *dungeon;
    DM2_V1_SourceTimerQueue *queue;
    DM2_V1_SoundQueueState *sounds;
    uint32_t tick;
    int map, x, y;
    int place;      /* 1 arriving, 0 leaving */
    int same;       /* the caller's ss: turning in place, or party's own tile */
    uint16_t record; /* 0xffff is the party */
    int wall_dir;   /* side of a wall, -1 on any open tile */
    int db;         /* record's database, -1 for the party */
    int item_type;  /* distinctive item type, -1 when it is not an item */
    int has_item;      /* vl_f4 */
    int has_same_item; /* vl_ec */
    int has_other_item;/* vl_e4 */
    int has_creature;  /* vl_fc */
    uint8_t wall_gfx[16], floor_gfx[16];
    int wall_gfx_count, floor_gfx_count;
    int active;
} DM2_RuntimeTileTrigger;

static void dm2_runtime_hint_text(DM2_V1_RuntimeState *rt, int color,
                                  const char *text)
{
    char plain[512];
    size_t length, n = 0u;
    if (!text) return;
    /* skcore.cpp:8109 FORMAT_SKSTR: byte 1 starts a code; code 7 is the
     * champion the sentence is about. */
    for (; *text && n + 1u < sizeof(plain); ++text) {
        if (*text != 1) {
            plain[n++] = *text;
            continue;
        }
        if (!*++text) break;
        if (*text - 32 == 7 && rt->hint_champion >= 0 &&
            rt->hint_champion < rt->source_party.heros_in_party) {
            const char *name =
                rt->source_party.hero[rt->hint_champion].name1;
            for (int i = 0; i < 8 && name[i] && n + 1u < sizeof(plain); ++i)
                plain[n++] = name[i];
        }
    }
    plain[n] = '\0';
    text = plain;
    length = strlen(text) + 1u;
    if (rt->hint_used + length + 1u > sizeof(rt->hint_text))
        rt->hint_used = 0u;
    rt->hint_text[rt->hint_used] = (char)color;
    memcpy(rt->hint_text + rt->hint_used + 1u, text, length);
    rt->hint_used += length + 1u;
    rt->hint_serial++;
}

/* A sentence from INTERFACE_GENERAL about one champion, in that champion's
 * colour when color is negative (glbChampionColor). */
static void dm2_runtime_hint_gdat_text(DM2_V1_RuntimeState *rt, int champion,
                                       int color, int entry)
{
    static const int colors[4] = { 7, 11, 8, 14 };
    DM2_V1_GdatTextReceipt line;
    char text[256] = "\n";
    memset(&line, 0, sizeof(line));
    if (!rt->boot || !dm2_v1_query_gdat_text_receipt(
            dm2_v1_boot_asset_loader(rt->boot), 1, 0, entry, &line) ||
        !line.accepted || (size_t)line.byte_count + 2u > sizeof(text)) return;
    memcpy(text + 1, line.text, (size_t)line.byte_count);
    rt->hint_champion = champion;
    dm2_runtime_hint_text(rt, color >= 0 ? color : colors[champion & 3], text);
}

/* sktext.cpp:206 DISPLAY_TAKEN_ITEM_NAME; skitem.cpp:219 lets bones carry
 * the name of their champion. */
static void dm2_runtime_hint_item_name(DM2_V1_RuntimeState *rt,
                                       uint16_t object)
{
    DM2_V1_SourceItemNameReceipt name;
    char text[DM2_V1_CMDSTR_TEXT_CAP + 2] = "\n";
    memset(&name, 0, sizeof(name));
    if (!rt->boot || !rt->record_pools_valid ||
        !dm2_v1_query_source_item_name_receipt(object, &rt->record_pools,
            dm2_v1_boot_asset_loader(rt->boot), &name) || !name.accepted)
        return;
    rt->hint_champion = -1;
    if (name.cls1 == 0x15u && name.cls2 == 0u) {
        const uint8_t *rec = dm2_v1_record_pool_address(&rt->record_pools,
                                                        (int16_t)object);
        if (rec)
            rt->hint_champion = dm2_runtime_record_rd16(rt, rec + 2) >> 14;
    }
    snprintf(text + 1, sizeof(text) - 1u, "%s", name.gdat.text);
    dm2_runtime_hint_text(rt, 13, text);
}

int dm2_v1_runtime_take_hint_text(char *out_text, size_t capacity,
                                  int *out_color)
{
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    size_t length;
    if (!out_text || capacity == 0u || rt->hint_used == 0u) return 0;
    snprintf(out_text, capacity, "%s", rt->hint_text + 1);
    if (out_color) *out_color = rt->hint_text[0];
    length = strlen(rt->hint_text + 1) + 2u;
    rt->hint_used -= length;
    memmove(rt->hint_text, rt->hint_text + length, rt->hint_used);
    return 1;
}

static int dm2_runtime_hero_max_load(DM2_V1_RuntimeState *rt,
                                     DM2_V1_Hero *hero)
{
    int16_t roll = 0;
    /* get_max_load adds a strength aura roll, as in use_dexterity above. */
    if (hero->ench_power != 0 && hero->ench_aura == 3) {
        const int power = hero->ench_power > 100 ? 100 : hero->ench_power;
        const int32_t range = ((int32_t)power *
            hero->ability[DM2_ABILITY_STRENGTH][DM2_CUR] >> 7) + 1;
        if (range > 0 && range <= UINT16_MAX)
            roll = (int16_t)dm2_v1_drops_rand16(&rt->session_rng,
                                                (uint16_t)range);
    }
    return dm2_v1_hero_get_max_load_raw(hero, roll);
}

static void dm2_runtime_tile_noise(DM2_V1_RuntimeState *rt,
    const DM2_RuntimeTileTrigger *t, int category, int index, int field,
    int gen2, int delay_mode, int volume, int distance)
{
    DM2_V1_SoundQueueEnv env = rt->sound_env;
    DM2_V1_SoundQueueReceipt sound;
    if (index < 0 || index > 0xfe) return;
    env.current_map = (int16_t)t->map;
    env.gametick = t->tick;
    memset(&sound, 0, sizeof(sound));
    if (gen2)
        (void)dm2_runtime_noise_gen2(t->sounds,
            (int8_t)category, (int8_t)field, (int8_t)0xfe, (int8_t)index,
            (int16_t)t->x, (int16_t)t->y, (int16_t)delay_mode,
            (int16_t)volume, (int16_t)distance, &env, &sound);
    else
        (void)dm2_runtime_noise_gen1(t->sounds,
            (int8_t)category, (int8_t)index, (int8_t)field,
            (int16_t)volume, (int16_t)distance, (int16_t)t->x, (int16_t)t->y,
            (int16_t)delay_mode, &env, &sound);
}

static uint8_t *dm2_runtime_tile_raw_record(DM2_V1_DungeonData *dungeon,
                                            uint16_t handle)
{
    return (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        dungeon, (uint16_t)(handle & 0x3fffu), NULL, NULL, NULL);
}

/* Write one record word to the pool and to the dungeon image. */
static void dm2_runtime_tile_write_word(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, uint16_t handle, int offset, uint16_t value)
{
    uint8_t *live = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                   (int16_t)handle);
    uint8_t *raw = dm2_runtime_tile_raw_record(dungeon, handle);
    if (live) dm2_runtime_record_wr16(rt, live + offset, value);
    if (raw) dm2_runtime_record_wr16(rt, raw + offset, value);
}

static int dm2_runtime_wall_required_item(DM2_V1_RuntimeState *rt,
                                          int wall_index)
{
    uint16_t required;
    if (wall_index < 0 || wall_index > 0xfe ||
        !dm2_v1_query_gdat_entry_data_index(
            dm2_v1_boot_asset_loader(rt->boot), DM2_GDAT_CATEGORY_WALL_GFX,
            (uint8_t)wall_index, DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0e,
            &required))
        return 0;
    return required;
}

static int dm2_runtime_tile_decoration(const DM2_V1_RuntimeState *rt,
    const DM2_RuntimeTileTrigger *t, const uint8_t *actuator)
{
    const int ordinal =
        (dm2_runtime_record_rd16(rt, actuator + 4) >> 12) & 15;
    if (ordinal == 0) return 0xff;
    if (t->wall_dir >= 0)
        return ordinal <= t->wall_gfx_count
            ? t->wall_gfx[ordinal - 1] : 0xff;
    return ordinal <= t->floor_gfx_count ? t->floor_gfx[ordinal - 1] : 0xff;
}

static void dm2_runtime_tile_message_text(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, const uint8_t *record,
    char *out, size_t capacity)
{
    const uint16_t word = dm2_runtime_record_rd16(rt, record + 2);
    out[0] = '\0';
    /* QUERY_MESSAGE_TEXT(.., 1) starts the text on a new line. */
    if (capacity < 3u) return;
    out[0] = '\n';
    if (!dm2_v1_dungeon_decode_text(dungeon, (uint16_t)(word >> 3),
                                    out + 1, capacity - 1u))
        out[0] = '\0';
}

/* IS_OBJECT_FLOATING (c_querydb.cpp:2698-2735): missiles, clouds, flying
 * creatures and a creature in the middle of a jump. */
static int dm2_runtime_record_floats(const DM2_V1_RuntimeState *rt,
                                     uint16_t handle)
{
    const int db = dm2_v1_record_handle_pool((int16_t)handle);
    const uint8_t *record, *slot;
    const DM2_AIDefinition *ai = NULL;
    if (db == 14 || db == 15) return 1;
    if (db != 4 || !(record = dm2_v1_record_pool_address(
                         &rt->record_pools, (int16_t)handle)))
        return 0;
    if (dm2_v1_creature_ai_spec_def((int)record[4], &ai) && ai &&
        (ai->w10 & 4u) != 0u)
        return 1;
    if (!rt->caii_ready || !rt->caii.slots || record[5] == 0xffu ||
        (int)record[5] >= rt->caii.capacity)
        return 0;
    slot = rt->caii.slots + (size_t)record[5] * DM2_V1_CAII_SLOT_SIZE;
    return slot[0x1a] == 5u && (slot[0x1f] == 1u || slot[0x1f] == 2u);
}

/* First pass over the tile: which items and creatures are already there. */
static void dm2_runtime_tile_trigger_scan(DM2_V1_RuntimeState *rt,
    DM2_RuntimeTileTrigger *t, DM2_V1_DungeonData *dungeon,
    DM2_V1_SourceTimerQueue *queue, uint32_t tick, int map, int x, int y,
    uint16_t record, int place, int same)
{
    int raw, steps = 0;
    int16_t cursor;

    memset(t, 0, sizeof(*t));
    if (!rt || !dungeon || !rt->record_pools_valid || !rt->boot ||
        map < 0 || map >= dungeon->level_count || x < 0 || y < 0 ||
        x >= dungeon->level_widths[map] || y >= dungeon->level_heights[map] ||
        (raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y)) < 0)
        return;
    t->dungeon = dungeon;
    t->queue = queue;
    t->sounds = &rt->sound_queue;
    t->tick = tick;
    t->map = map;
    t->x = x;
    t->y = y;
    t->place = place ? 1 : 0;
    t->same = same;
    t->record = record;
    t->db = record == 0xffffu
        ? -1 : dm2_v1_record_handle_pool((int16_t)record);
    t->wall_dir = (raw >> 5) == 0 && record != 0xffffu
        ? (int)(record >> 14) : -1;
    t->item_type = -1;
    if (t->db > 4) {
        uint16_t type;
        if (dm2_runtime_wall_item_type(rt, record, &type)) t->item_type = type;
    }
    t->wall_gfx_count = dm2_v1_dungeon_get_map_wall_gfx_list(
        dungeon, map, t->wall_gfx, (int)sizeof(t->wall_gfx));
    t->floor_gfx_count = dm2_v1_dungeon_get_map_floor_gfx_list(
        dungeon, map, t->floor_gfx, (int)sizeof(t->floor_gfx));
    t->active = 1;

    cursor = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    while (cursor != DM2_V1_RECORD_HANDLE_END &&
           cursor != DM2_V1_RECORD_HANDLE_NULL && steps++ < 256) {
        const uint8_t *rec =
            dm2_v1_record_pool_address(&rt->record_pools, cursor);
        const int db = dm2_v1_record_handle_pool(cursor);
        int16_t next;
        if (!rec) break;
        if (db > 4 && db < 14) {
            uint16_t type = 0xffffu;
            if (t->wall_dir < 0 ||
                (int)((uint16_t)cursor >> 14) == t->wall_dir) {
                (void)dm2_runtime_wall_item_type(rt, (uint16_t)cursor, &type);
                t->has_item = 1;
                if ((int)type == t->item_type) t->has_same_item = 1;
                else t->has_other_item = 1;
            }
        } else if (t->wall_dir < 0 && db == 4) {
            uint16_t flags = 0u;
            if (dm2_v1_creature_ai_spec_flags((int)rec[4], &flags) &&
                !dm2_runtime_record_floats(rt, (uint16_t)cursor)) {
                if ((flags & 1u) != 0u) {
                    int16_t held = (int16_t)dm2_runtime_record_rd16(rt, rec + 2);
                    for (int n = 0; n < 256 && held != DM2_V1_RECORD_HANDLE_END &&
                             held != DM2_V1_RECORD_HANDLE_NULL; ++n) {
                        uint16_t type;
                        if (dm2_runtime_wall_item_type(rt, (uint16_t)held, &type)
                            && (int)type == t->item_type)
                            t->has_same_item = 1;
                        if (!dm2_v1_record_pool_next_link(&rt->record_pools,
                                                          held, &held)) break;
                    }
                }
                t->has_creature = 1;
            }
        } else if (t->wall_dir < 0 && db == 2 && t->db < 0 && t->place &&
                   !t->same) {
            const uint16_t word = dm2_runtime_record_rd16(rt, rec + 2);
            if ((word & 6u) == 0u && (word & 1u) != 0u) {
                char text[256];
                dm2_runtime_tile_message_text(rt, dungeon, rec, text,
                                              sizeof(text));
                dm2_runtime_hint_text(rt, 0x0f, text);
            }
        }
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &next))
            break;
        cursor = next;
    }
}

/* Usage 0x0a: a marsh that can hold a heavily loaded party. */
static void dm2_runtime_tile_marsh(DM2_V1_RuntimeState *rt,
    const DM2_RuntimeTileTrigger *t, uint16_t word)
{
    const DM2_V1_GameState *gs =
        (const DM2_V1_GameState *)rt->boot->dm2_state;
    int chance = 0;
    for (int i = 0; i < rt->source_party.heros_in_party; ++i) {
        DM2_V1_Hero *hero = &rt->source_party.hero[i];
        int load;
        if (hero->curHP == 0) continue;
        load = dm2_runtime_hero_max_load(rt, hero) / 2;
        if (load > 0) chance += hero->weight / load;
    }
    /* v4 divides by the whole load; the DOS program halves it first and
     * keeps the quotient only (c_moverec.cpp:1560-1600). */
    chance = chance * 10 + ((word & 1u) != 0u ? 50 : 25);
    if (chance > 90) chance = 90;
    if (!t->same &&
        dm2_v1_drops_rand16(&rt->session_rng, 100u) < (uint16_t)chance) {
        DM2_V1_SourceTimer timer;
        int who;
        memset(&timer, 0, sizeof(timer));
        timer.ticks_and_map = ((uint32_t)t->map << 24) |
            (t->tick & DM2_V1_SOURCE_TIMER_TICK_MASK);
        timer.type = 0x5du;
        timer.value_a = (int16_t)((t->x & 0x1f) | ((t->y & 0x1f) << 5) |
                                  ((gs->party_dir & 3) << 10));
        timer.value_b = (int16_t)(gs->current_level & 0xff);
        (void)dm2_v1_source_timer_enqueue_allocated(t->queue, &timer, NULL,
                                                    NULL);
        who = (int)(dm2_v1_drops_rand24(&rt->session_rng) & 3u);
        if (who >= rt->source_party.heros_in_party ||
            rt->source_party.hero[who].curHP == 0)
            who = rt->source_event_hero_index;
        if (who >= 0 && who < rt->source_party.heros_in_party)
            dm2_runtime_tile_noise(rt, t, 0x16,
                (int)(uint8_t)rt->source_party.hero[who].herotype, 0x82, 1, 1,
                0x69, 0xc8);
        return;
    }
    dm2_runtime_tile_noise(rt, t, 0x0a, (word >> 3) & 0xff, 0x88, 0, 1,
                           0x8c, 0x80);
}

static void dm2_runtime_tile_text_record(DM2_V1_RuntimeState *rt,
    const DM2_RuntimeTileTrigger *t, uint16_t handle, const uint8_t *rec)
{
    const uint16_t word = dm2_runtime_record_rd16(rt, rec + 2);
    const int usage = (word >> 11) & 0x1f, index = (word >> 3) & 0xff;
    if ((word & 6u) != 2u) return;
    if (t->wall_dir >= 0) {
        if ((int)(handle >> 14) != t->wall_dir || (usage != 4 && usage != 8) ||
            t->has_same_item || (int)(word & 1u) == t->place ||
            dm2_runtime_wall_required_item(rt, index) != t->item_type)
            return;
        dm2_runtime_tile_write_word(rt, t->dungeon, handle, 2,
            (uint16_t)((word & ~1u) | (unsigned)t->place));
        return;
    }
    if (t->db >= 0 || rt->source_party.heros_in_party <= 0) return;
    if (usage == 9) {
        if (!t->same &&
            dm2_v1_drops_rand16(&rt->session_rng, 100u) < (uint16_t)index &&
            (int)(word & 1u) != t->place) {
            (void)dm2_v1_invoke_message(t->queue, t->map, t->x, t->y, 0, 0,
                                        (int32_t)t->tick + 1, NULL);
            (void)dm2_v1_invoke_message(t->queue, t->map, t->x, t->y, 0, 1,
                                        (int32_t)t->tick + 5, NULL);
        }
    } else if (usage == 0x0a && !t->place) {
        dm2_runtime_tile_marsh(rt, t, word);
    }
}

/* Decide if one actuator reacts.  Returns 1 and the on/off value to use. */
static int dm2_runtime_tile_actuator_reacts(DM2_V1_RuntimeState *rt,
    const DM2_RuntimeTileTrigger *t, uint16_t handle, const uint8_t *rec,
    int *value)
{
    const uint16_t w2 = dm2_runtime_record_rd16(rt, rec + 2);
    const uint16_t w4 = dm2_runtime_record_rd16(rt, rec + 4);
    const int type = w2 & 0x7f, data = w2 >> 7;
    *value = t->place;
    if (type == 0) return 0;
    if (t->wall_dir >= 0) {
        if ((int)(handle >> 14) != t->wall_dir) return 0;
        switch (type) {
        case 0x1a: /* key hole */
            if (t->has_same_item || ((w4 >> 2) & 1) == t->place ||
                dm2_runtime_wall_required_item(
                    rt, dm2_runtime_tile_decoration(rt, t, rec)) !=
                    t->item_type)
                return 0;
            dm2_runtime_tile_write_word(rt, t->dungeon, handle, 4,
                (uint16_t)((w4 & ~4u) | ((unsigned)t->place << 2)));
            return 1;
        case 0x29: return !t->has_item;
        case 0x2a: return !t->has_same_item && data == t->item_type;
        case 0x2b: return !t->has_other_item && data != t->item_type;
        default: return 0;
        }
    }
    switch (type) {
    case 1: return !t->same && !t->has_item && !t->has_creature;
    case 2: return t->db <= 4 && !t->same && !t->has_creature;
    case 3:
        if (t->db >= 0 || rt->source_party.heros_in_party <= 0) return 0;
        if (data == 0) return !t->same;
        if (t->place)
            *value = data == ((const DM2_V1_GameState *)
                              rt->boot->dm2_state)->party_dir + 1;
        return 1;
    case 4: return data == t->item_type && !t->has_same_item;
    case 7: return t->db >= 0 && t->db <= 4 && !t->has_creature;
    case 8:
        if (t->db >= 0) return 0;
        *value = dm2_runtime_shop_party_has_item(
            rt, (uint16_t)data, rt->open_chest_valid ? 5 : 0) == 1;
        return 1;
    default: return 0;
    }
}

static void dm2_runtime_tile_trigger_dispatch(DM2_V1_RuntimeState *rt,
                                              const DM2_RuntimeTileTrigger *t)
{
    int16_t cursor;
    int steps = 0;
    if (!t->active) return;
    cursor = (int16_t)dm2_v1_dungeon_get_first_thing(t->dungeon, t->map,
                                                     t->x, t->y);
    while (cursor != DM2_V1_RECORD_HANDLE_END &&
           cursor != DM2_V1_RECORD_HANDLE_NULL && steps++ < 256) {
        const uint8_t *rec =
            dm2_v1_record_pool_address(&rt->record_pools, cursor);
        const int db = dm2_v1_record_handle_pool(cursor);
        int16_t next;
        if (!rec) return;
        if (t->wall_dir >= 0 && t->db == 10) {
            /* A champion's bones laid in the altar: cls1 0x15, cls2 0. */
            uint8_t cls2 = 0xffu;
            DM2_V1_SkprojectQueryCls2Receipt cls;
            uint16_t water = 0u, wall_index;
            const uint8_t *bones = dm2_v1_record_pool_address(
                &rt->record_pools, (int16_t)t->record);
            if (bones && dm2_runtime_wall_ornament_index(
                    rt, rec, (uint16_t)cursor, &wall_index) &&
                dm2_v1_query_gdat_entry_data_index(
                    dm2_v1_boot_asset_loader(rt->boot),
                    DM2_GDAT_CATEGORY_WALL_GFX, (uint8_t)wall_index,
                    DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0c, &water) &&
                water != 0u &&
                dm2_v1_skproject_query_cls2_from_record(
                    t->record, &rt->record_pools, &cls2, &cls) &&
                cls.valid && cls2 == 0u) {
                uint16_t bone_word = dm2_runtime_record_rd16(rt, bones + 2);
                DM2_V1_SkprojectItemChargeReceipt charge;
                const int hero = (int)dm2_v1_skproject_add_item_charge(
                    t->record, &bone_word, 0, &charge);
                DM2_V1_SourceTimer timer;
                if (hero >= rt->source_party.heros_in_party) return;
                memset(&timer, 0, sizeof(timer));
                timer.ticks_and_map = ((uint32_t)t->map << 24) |
                    ((t->tick + 1u) & DM2_V1_SOURCE_TIMER_TICK_MASK);
                timer.type = 0x0du;
                timer.actor = (uint8_t)hero;
                timer.value_a = (int16_t)(t->x | (t->y << 8));
                timer.value_b = (int16_t)(t->wall_dir | (2 << 8));
                (void)dm2_v1_source_timer_enqueue_allocated(
                    t->queue, &timer, NULL, NULL);
                return;
            }
        }
        if (db >= 4) return;
        if (db == 2) {
            dm2_runtime_tile_text_record(rt, t, (uint16_t)cursor, rec);
        } else if (db == 3) {
            int value, action;
            if (dm2_runtime_tile_actuator_reacts(rt, t, (uint16_t)cursor, rec,
                                                 &value)) {
                const uint16_t w4 = dm2_runtime_record_rd16(rt, rec + 4);
                value ^= (w4 >> 5) & 1;
                action = (w4 >> 3) & 3;
                if (action == 3) action = value ? 0 : 1;
                else if (!value) action = -1;
                if (action >= 0) {
                    if ((w4 & 0x40u) != 0u)
                        dm2_runtime_tile_noise(rt, t,
                            t->wall_dir >= 0 ? 9 : 0x0a,
                            dm2_runtime_tile_decoration(rt, t, rec), 0x88, 1,
                            1, 0x8c, 0x80);
                    (void)dm2_v1_invoke_actuator(t->queue, &rt->record_pools,
                                                 rec, action, 0, t->map,
                                                 t->tick);
                }
            }
        }
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &next))
            return;
        cursor = next;
    }
}

/* The party has no record on the tile, so both passes run together. */
static void dm2_runtime_party_tile_event(DM2_V1_RuntimeState *rt, int map,
                                         int x, int y, int place, int same)
{
    DM2_RuntimeTileTrigger t;
    if (!rt->boot || !rt->boot->dungeon_data || !rt->boot->dm2_state ||
        !rt->source_party_valid)
        return;
    dm2_runtime_tile_trigger_scan(rt, &t,
        (DM2_V1_DungeonData *)rt->boot->dungeon_data, &rt->timer_queue,
        rt->tick_count, map, x, y, 0xffffu, place, same);
    dm2_runtime_tile_trigger_dispatch(rt, &t);
}

/* Items ask if the party stands on the tile (c_moverec.cpp MOVE_RECORD_TO). */
static int dm2_runtime_tile_is_party(const DM2_V1_RuntimeState *rt, int map,
                                     int x, int y)
{
    const DM2_V1_GameState *gs = rt->boot
        ? (const DM2_V1_GameState *)rt->boot->dm2_state : NULL;
    return gs && gs->current_level == map && gs->party_x == x &&
        gs->party_y == y;
}

static DM2_RuntimeTileTrigger g_dm2_move_trigger;
static int g_dm2_move_trigger_off; /* plain CUT_RECORD_FROM/APPEND_RECORD_TO */

/* Called by dm2_v1_move_record_to around each cut and append. */
static void dm2_runtime_move_record_trigger(void *context,
    DM2_V1_RecordPoolSet *pools, DM2_V1_DungeonData *dungeon,
    DM2_V1_SourceTimerQueue *queue, int stage, uint16_t record, int map,
    int x, int y, uint32_t tick)
{
    DM2_V1_RuntimeState *rt = (DM2_V1_RuntimeState *)context;
    const int db = dm2_v1_record_handle_pool((int16_t)record);
    if (!rt || g_dm2_move_trigger_off || pools != &rt->record_pools || !queue || !rt->boot ||
        dungeon != (DM2_V1_DungeonData *)rt->boot->dungeon_data ||
        db < 4 || db > 14)
        return;
    /* What floats is cut from and appended to tiles without a sound; only a
     * record that leaves the map altogether tells its plate
     * (c_moverec.cpp:639-682, :940-967). */
    if (stage != DM2_V1_MOVE_TRIGGER_GONE &&
        dm2_runtime_record_floats(rt, record))
        return;
    if (stage != DM2_V1_MOVE_TRIGGER_ADDED)
        dm2_runtime_tile_trigger_scan(rt, &g_dm2_move_trigger, dungeon, queue,
            tick, map, x, y, record, stage == DM2_V1_MOVE_TRIGGER_ADDING,
            db == 4 ? 0 : dm2_runtime_tile_is_party(rt, map, x, y));
    if (stage != DM2_V1_MOVE_TRIGGER_ADDING)
        dm2_runtime_tile_trigger_dispatch(rt, &g_dm2_move_trigger);
}
