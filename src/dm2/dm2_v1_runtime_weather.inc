/* Outdoor weather and distant scenery (included by dm2_v1_runtime.c).
 *
 * Source: SKULLWIN/c_weather.cpp DM2_UPDATE_WEATHER(0) and
 *         DM2_RETRIEVE_ENVIRONMENT_CMD_CD_FW, SKULLWIN/c_loadlevel.cpp:975-985,
 *         SKULLWIN/c_gui_vp.cpp DM2_ENVIRONMENT_DISPLAY_ELEMENTS,
 *         SKWINSPX/src/v4/skbkgrnd.cpp for the readable form. */

#define DM2_ENVIRONMENT_RECT_CLOUDS 6001 /* 0x1771 */
#define DM2_ENVIRONMENT_RECT_LIGHTNING 6002u

static int dm2_runtime_environment_loadable(const DM2_V1_AssetLoader *loader,
                                            int style, int field)
{
    const uint8_t *data;
    size_t size = 0u;
    data = dm2_v1_asset_load_typed_sized(loader, DM2_GDAT_CATEGORY_ENVIRONMENT,
        (uint8_t)style, DM2_GDAT_ENTRY_TYPE_IMAGE, (uint8_t)field, &size);
    return data && size != 0u;
}

/* c_loadlevel.cpp:975-985: which kinds of weather this graphics set has. */
static void dm2_runtime_refresh_weather_gates(DM2_V1_RuntimeState *rt,
    const DM2_V1_AssetLoader *loader)
{
    DM2_V1_UpdateWeatherState *chain = &rt->weather_chain;
    const int style = rt->map_graphics_style;
    chain->lightning_enabled = (int8_t)dm2_runtime_environment_loadable(
        loader, style, DM2_V1_WEATHER_BOLT_CMD_BASE);
    chain->rain_enabled = (int8_t)dm2_runtime_environment_loadable(
        loader, style, DM2_V1_WEATHER_RAIN_LIGHT_CMD);
    chain->clouds_enabled = (int8_t)dm2_runtime_environment_loadable(
        loader, style, DM2_V1_WEATHER_CLOUD_LIGHT_CMD);
}

static int dm2_runtime_environment_text(const DM2_V1_AssetLoader *loader,
    int style, int field, DM2_V1_WeatherCommandText *text)
{
    return dm2_v1_weather_environment_text(loader, (uint8_t)style,
                                           (uint8_t)field, text);
}

/* QUERY_CMDSTR_TEXT: a key that is not in the text is zero. */
static int32_t dm2_runtime_environment_key(
    const DM2_V1_WeatherCommandText *text, const char *key)
{
    int found = 0;
    int32_t value = 0;
    return dm2_v1_weather_cmdstr_query(text->text, sizeof(text->text), key,
                                       &found, &value) && found ? value : 0;
}

static void dm2_runtime_weather_noise(DM2_V1_RuntimeState *rt, int gen2,
    int category, int index, int field, int volume, int range, int x, int y,
    int delay)
{
    DM2_V1_SoundQueueEnv env = rt->sound_env;
    DM2_V1_SoundQueueReceipt sound;
    if (!rt->sound_queue_ready) return;
    env.current_map = (int16_t)rt->dungeon_level;
    env.facing = (uint16_t)rt->view_dir;
    env.party_x = (int16_t)dm2_v1_runtime_get_party_x();
    env.party_y = (int16_t)dm2_v1_runtime_get_party_y();
    env.gametick = (int32_t)rt->tick_count;
    memset(&sound, 0, sizeof(sound));
    if (gen2)
        (void)dm2_runtime_noise_gen2(&rt->sound_queue,
            (int8_t)category, (int8_t)field, (int8_t)0xfe, (int8_t)index,
            (int16_t)x, (int16_t)y, (int16_t)delay, (int16_t)volume,
            (int16_t)range, &env, &sound);
    else
        (void)dm2_runtime_noise_gen1(&rt->sound_queue,
            (int8_t)category, (int8_t)index, (int8_t)field, (int16_t)volume,
            (int16_t)range, (int16_t)x, (int16_t)y, (int16_t)delay, &env,
            &sound);
}

/* CALC_VECTOR_DIR draws a random bit when both axes are equally far. */
static int dm2_runtime_weather_in_view(DM2_V1_RuntimeState *rt, int dx, int dy)
{
    int across = dx < 0 ? -dx : dx, along = dy < 0 ? -dy : dy, dir;
    if (across == along) {
        if (dm2_v1_drops_randbit(&rt->session_rng)) ++across;
        else ++along;
    }
    dir = across >= along ? (dx >= 0 ? 1 : 3) : (dy >= 0 ? 2 : 0);
    return dir == (rt->view_dir & 3);
}

/* c_weather.cpp:295-420. Tries up to `attempts` random tiles of the map and
 * lets the lightning strike the first one that qualifies. Returns the number
 * of attempts that are left, 0 when nothing was struck. */
static int dm2_runtime_weather_strike(void *user, int attempts)
{
    DM2_V1_RuntimeState *rt = (DM2_V1_RuntimeState *)user;
    DM2_V1_DungeonData *dungeon =
        (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    DM2_V1_GameState *game = (DM2_V1_GameState *)rt->boot->dm2_state;
    const int map = rt->dungeon_level;
    const int intensity = rt->weather_chain.intensity;

    if (!dungeon || !game || map < 0 || map >= dungeon->level_count) return 0;
    for (; attempts > 0; --attempts) {
        const int x = dm2_v1_drops_rand16(&rt->session_rng, 32);
        const int y = dm2_v1_drops_rand16(&rt->session_rng, 32);
        const int party_x = game->party_x, party_y = game->party_y;
        int raw, distance;
        int16_t creature;
        DM2_V1_SkprojectTeleporterDetail gate;

        if (x >= dungeon->level_widths[map] || y >= dungeon->level_heights[map])
            continue;
        raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
        /* What SUMMARIZE_STONE_ROOM (c_gui_vp.cpp:2570-2760) calls floor: a
         * closed pit, a teleporter that is off or not seen and an open trick
         * wall too, but no gate (GET_TELEPORTER_DETAIL). */
        if (raw < 0 ||
            !((raw >> 5) == 1 || ((raw >> 5) == 2 && !(raw & 8)) ||
              ((raw >> 5) == 5 && (raw & 12) != 12) ||
              ((raw >> 5) == 6 && (raw & 4))) ||
            dm2_runtime_gate_at(rt, map, x, y, &gate))
            continue;
        if (x == party_x && y == party_y &&
            (intensity < 0xb6 || rt->tick_count < 0x2ee0 ||
             (int8_t)dm2_v1_get_glob_var(
                 (const DM2_V1_GlobVarState *)&game->glob_vars, 0x40) <=
                 rt->weather_chain.cloud_timer))
            continue;
        distance = dm2_v1_skproject_calc_square_distance(
            (int16_t)party_x, (int16_t)party_y, (int16_t)x, (int16_t)y);
        creature = (int16_t)dm2_v1_get_creature_at(&rt->record_pools, dungeon,
                                                   map, (int16_t)x, (int16_t)y);
        if (creature != -1 && creature != -2) {
            const uint8_t *record =
                dm2_v1_record_pool_address(&rt->record_pools, creature);
            const DM2_AIDefinition *ai =
                record ? dm2_v1_creature_ai_spec(record[4]) : NULL;
            if (!ai || ai->ArmorClass == 0xff) continue;
            if (distance > 2 && (distance > 3 ||
                !dm2_runtime_weather_in_view(rt, x - party_x, y - party_y)))
                continue;
        }
        (void)dm2_runtime_missile_cloud(rt, dungeon, map, x, y, 0xffb0u,
                                        intensity, 0xff);
        if ((rt->source_v1e0976 != 0 || rt->source_sleeping) &&
            intensity >= 0xb6 && distance <= 3 &&
            dm2_runtime_weather_in_view(rt, x - party_x, y - party_y))
            (void)dm2_v1_update_glob_var_direct(
                (DM2_V1_GlobVarState *)&game->glob_vars, 0x41, 1, 3);
        return attempts;
    }
    return 0;
}

/* c_weather.cpp:423-440: this graphics set sends lightning to one tile. */
static void dm2_runtime_weather_message(DM2_V1_RuntimeState *rt, int target)
{
    const int x = (target >> 8) & 0xff, y = target & 0xff;
    DM2_V1_SourceTimer timer;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = ((uint32_t)(rt->dungeon_level & 0xff) << 24) |
        (((uint32_t)rt->tick_count + 1u) & DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x04;
    timer.actor = 1;
    timer.value_a = (int16_t)(x | (y << 8));
    (void)dm2_v1_source_timer_enqueue_allocated(&rt->timer_queue, &timer, NULL,
                                                NULL);
    dm2_runtime_weather_noise(rt, 1, 0x0d, 0x30, 0x81, 0x6c,
        dm2_v1_drops_rand16(&rt->session_rng, 160), x, y, 1);
}

/* Append one live DistantEnvironment entry (the ten source bytes). */
static void dm2_runtime_environment_slot(DM2_V1_RuntimeState *rt,
    const DM2_V1_AssetLoader *loader, int field, int flip_mode,
    int offset_x, int offset_y)
{
    DM2_V1_WeatherCommandText text;
    DM2_V1_DistantEnvironmentReceipt *slot;
    int rect;
    uint32_t hash = 2166136261u;
    if (rt->weather_distant_slot_count >= DM2_V1_WEATHER_MAX_SLOTS ||
        !dm2_runtime_environment_text(loader, rt->map_graphics_style, field,
                                      &text)) return;
    slot = &rt->weather_distant_slots[rt->weather_distant_slot_count];
    memset(slot, 0, sizeof(*slot));
    slot->command = (uint8_t)field;
    slot->slot_index = (uint8_t)rt->weather_distant_slot_count++;
    rect = dm2_runtime_environment_key(&text, "cd");
    slot->raw[0] = (uint8_t)field;
    slot->raw[1] = (uint8_t)(flip_mode >= 0
        ? flip_mode : dm2_runtime_environment_key(&text, "fw"));
    slot->raw[2] = (uint8_t)rect;
    slot->raw[3] = (uint8_t)(rect >> 8);
    slot->raw[4] = (uint8_t)offset_x;
    slot->raw[5] = (uint8_t)(offset_x >> 8);
    slot->raw[6] = (uint8_t)offset_y;
    slot->raw[7] = (uint8_t)(offset_y >> 8);
    slot->raw[8] = slot->raw[9] = 0x40u;
    for (size_t i = 0u; i < sizeof(slot->raw); ++i)
        hash = (hash ^ slot->raw[i]) * 16777619u;
    slot->raw_hash = hash;
    slot->valid = 1;
}

/* DM2_UPDATE_WEATHER(0), once per game tick and once per map load. */
int dm2_v1_runtime_update_weather_frame(
    DM2_V1_DistantEnvironmentReceipt *out_slots, unsigned int *out_slot_count)
{
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_UpdateWeatherHost host = { dm2_runtime_weather_strike, rt };
    DM2_V1_UpdateWeatherFrameReceipt frame;
    DM2_V1_WeatherCommandText text;
    DM2_V1_GameState *game;
    unsigned int retrieve = 0u;
    uint16_t target = 0u;
    int style;

    if (out_slot_count) *out_slot_count = 0u;
    rt->weather_distant_slot_count = 0u;
    if (!rt->weather_chain_started || !rt->boot) return 0;
    loader = dm2_v1_boot_asset_loader(rt->boot);
    game = (DM2_V1_GameState *)rt->boot->dm2_state;
    style = rt->map_graphics_style;
    if (!loader || !game || style < 0 || style > 0xff) return 0;
    if (dm2_runtime_environment_text(loader, style,
                                     DM2_V1_WEATHER_CLOUD_LIGHT_CMD, &text))
        retrieve |= DM2_V1_UPDATE_WEATHER_RETRIEVE_CLOUD;
    if (dm2_runtime_environment_text(loader, style,
                                     DM2_V1_WEATHER_RAIN_LIGHT_CMD, &text))
        retrieve |= DM2_V1_UPDATE_WEATHER_RETRIEVE_RAIN;
    if (dm2_runtime_environment_text(loader, style,
                                     DM2_V1_WEATHER_BOLT_CMD_BASE, &text))
        retrieve |= DM2_V1_UPDATE_WEATHER_RETRIEVE_BOLT;
    (void)dm2_v1_query_gdat_entry_data_index(loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, (uint8_t)style,
        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x6c, &target);

    memset(&frame, 0, sizeof(frame));
    if (!dm2_v1_update_weather_0_with_host(&rt->weather_chain,
            (int32_t)rt->tick_count, retrieve, target, &rt->session_rng, &host,
            &frame) || !frame.valid) return 0;
    if (frame.light_flash_request)
        (void)dm2_v1_update_glob_var_direct(
            (DM2_V1_GlobVarState *)&game->glob_vars, 0x40, 0, 6);
    if (frame.invoke_message_request)
        dm2_runtime_weather_message(rt, target);

    if (frame.weather_gate) {
        if (frame.cloud_cmd)
            dm2_runtime_environment_slot(rt, loader, frame.cloud_cmd, -1, 0, 0);
        if (frame.rain_cmd)
            dm2_runtime_environment_slot(rt, loader, frame.rain_cmd, -1, 0, 0);
        if (frame.bolt_cmd && frame.bolt_rect_rand >= 0) {
            int x = 0, y = 0;
            /* DM2_rect_098d_04c7: a point between rectangles 6002 and 6003. */
            (void)dm2_v1_weather_rect_offset(loader,
                DM2_ENVIRONMENT_RECT_LIGHTNING, frame.bolt_rect_rand, &x, &y);
            dm2_runtime_environment_slot(rt, loader, frame.bolt_cmd,
                                         frame.bolt_dir, x, y);
        }
    }
    if (frame.thunder_sound)
        dm2_runtime_weather_noise(rt, 0, DM2_GDAT_CATEGORY_ENVIRONMENT, style,
            0, 0x19, 0x40, dm2_v1_runtime_get_party_x(),
            dm2_v1_runtime_get_party_y(), frame.thunder_volume);
    if (frame.light_recalc_requests && rt->c_light_map_descriptor.dynamic_light)
        (void)dm2_runtime_recalc_dynamic_light(rt,
            rt->gdat_scene_rain,
            rt->gdat_scene_highest_light_level);
    if (out_slots)
        memcpy(out_slots, rt->weather_distant_slots,
               rt->weather_distant_slot_count * sizeof(*out_slots));
    if (out_slot_count) *out_slot_count = rt->weather_distant_slot_count;
    return 1;
}

/* skbkgrnd.cpp ENVIRONMENT_COMPUTE_DISTANCE. */
static int dm2_runtime_environment_distance(int dir, int *x, int *y,
                                            int target_x, int target_y)
{
    int side, forward;
    unsigned square, root, next;
    switch (dir & 3) {
    case 0: side = target_x - *x; forward = *y - target_y; break;
    case 1: side = target_y - *y; forward = target_x - *x; break;
    case 2: side = *x - target_x; forward = target_y - *y; break;
    default: side = *y - target_y; forward = *x - target_x; break;
    }
    *x = side;
    *y = forward;
    if (forward < 1) return 0;
    square = (unsigned)(side * side + forward * forward) & 0xffffu;
    if (square <= 2u) return 1;
    next = square >> 1;
    do {
        root = next;
        next = (next + square / next) >> 1;
    } while (next < root);
    return (int)root;
}

/* ENVIRONMENT_DRAW_DISTANT_ELEMENT. */
static void dm2_runtime_environment_picture(DM2_V1_RuntimeState *rt,
    DM2_V1_ViewportState *viewport, const DM2_V1_AssetLoader *loader,
    const DM2_V1_WeatherDrawContext *context, int field, int rect, int fw,
    int stretch, int x, int y)
{
    DM2_V1_QueryGdatSummaryImageReceipt image;
    DM2_V1_SourceImageRender *render;
    const int kind = fw == 8 || fw == 0x40 ? 1 :
                     fw == 2 || fw == 0x20 ? 0x20 : 0;
    const int flip = kind != 0 &&
        dm2_v1_weather_flip_from_position((uint8_t)kind, context);

    if (rect == 0 ||
        viewport->environment_picture_count >= DM2_V1_ENVIRONMENT_PICTURE_MAX ||
        !dm2_v1_query_gdat_summary_image_receipt(loader, DM2_GDAT_CATEGORY_ENVIRONMENT,
            (uint8_t)rt->map_graphics_style, (uint8_t)field, &image)) return;
    render = &viewport->environment_pictures[
        viewport->environment_picture_count];
    /* The far scene does not come nearer in a half step: it is drawn at 52/64
     * inside the part of the view that is stretched out again
     * (SKULLWIN/c_gui_vp.cpp:414-443; dm2rect2 is 21,8 182x110). */
    if (viewport->half_step_light) {
        const int full = stretch == 0x40;
        x = dm2_v1_viewport_calc_stretched_size(x, 0x34) + (full ? 21 : 0);
        y = dm2_v1_viewport_calc_stretched_size(y, 0x34) +
            (!full ? -3 : rect == DM2_ENVIRONMENT_RECT_CLOUDS ? 2 : 8);
        stretch = dm2_v1_viewport_calc_stretched_size(stretch, 0x34);
    }
    if (!dm2_runtime_place_source_picture_at(loader, &image,
            DM2_GDAT_CATEGORY_ENVIRONMENT, (uint8_t)rt->map_graphics_style,
            (uint8_t)field, (uint16_t)rect, -1, stretch, stretch,
            image.metadata.query_offset_x, image.metadata.query_offset_y,
            x, y, flip, 0, render)) return;
    render->colorkey = rt->gdat_scene_colorkey;
    ++viewport->environment_picture_count;
}

/* DM2_ENVIRONMENT_DISPLAY_ELEMENTS: clouds, wet ground and lightning, then the
 * horizon and the buildings of the graphics set, all behind the walls. */
static void dm2_runtime_populate_environment(DM2_V1_RuntimeState *rt,
    DM2_V1_ViewportState *viewport, int party_dir, int party_x, int party_y,
    int map_offset_x, int map_offset_y, int map_level)
{
    const DM2_V1_AssetLoader *loader =
        rt->boot ? dm2_v1_boot_asset_loader(rt->boot) : NULL;
    DM2_V1_WeatherDrawContext context;
    const int style = rt->map_graphics_style;

    viewport->environment_picture_count = 0;
    if (!loader || style < 0 || style > 0xff) return;
    memset(&context, 0, sizeof(context));
    context.direction = (uint8_t)(party_dir & 3);
    context.player_direction = (uint8_t)(party_dir & 3);
    context.map_x = (int16_t)party_x;
    context.map_y = (int16_t)party_y;
    context.map_offset_x = (int16_t)map_offset_x;
    context.map_offset_y = (int16_t)map_offset_y;
    context.map_level = (int16_t)map_level;
    context.scene_flags = rt->gdat_scene_flags;
    context.game_tick = (uint16_t)rt->tick_count;

    if (rt->weather_chain_started && rt->weather_chain.weather_allowed)
        for (unsigned int i = 0; i < rt->weather_distant_slot_count; ++i) {
            const uint8_t *raw = rt->weather_distant_slots[i].raw;
            dm2_runtime_environment_picture(rt, viewport, loader, &context,
                raw[0], raw[2] | (raw[3] << 8), raw[1], raw[8],
                (int16_t)(raw[4] | (raw[5] << 8)),
                (int16_t)(raw[6] | (raw[7] << 8)));
        }
    for (int field = 0; field <= 0x63; ++field) {
        DM2_V1_WeatherCommandText text;
        int stretch = 0x40, x = 0, moves;
        if (!dm2_runtime_environment_loadable(loader, style, field) ||
            !dm2_runtime_environment_text(loader, style, field, &text))
            continue;
        moves = dm2_runtime_environment_key(&text, "mv");
        if (moves == 1) {
            int side = party_x + map_offset_x, forward = party_y + map_offset_y;
            const int distance = dm2_runtime_environment_distance(party_dir,
                &side, &forward, dm2_runtime_environment_key(&text, "xl"),
                dm2_runtime_environment_key(&text, "yl"));
            if (forward < 1) continue;
            stretch = 0x40 - (distance -
                              dm2_runtime_environment_key(&text, "fd"));
            if (stretch < 1) stretch = 1;
            stretch = (((stretch << 7) >> 6) + 1) >> 1;
            x = side * 210 / distance;
        } else if (moves != 0) {
            continue;
        }
        dm2_runtime_environment_picture(rt, viewport, loader, &context, field,
            dm2_runtime_environment_key(&text, "cd"),
            dm2_runtime_environment_key(&text, "fw"), stretch, x, 0);
    }
}
