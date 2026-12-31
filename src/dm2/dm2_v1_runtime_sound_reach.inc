/*
 * dm2_v1_runtime_sound_reach.inc - how far a sound travels to the party.
 *
 * Included once by dm2_v1_runtime.c.  CHECK_RECOMPUTE_LIGHT
 * (SKULLWIN/c_light.cpp:490-530) spreads out from the party over at most 25
 * squares with FIND_WALK_PATH mode 8 and goal 0x1b, on the party's map and on
 * the one behind a neighbouring scene door.  QUEUE_NOISE_GEN1 looks the
 * walking distance up (R_1FB7D, c_sfx.cpp:88-135) and drops a sound that has
 * no way to the party.  Here the spread is done when a sound asks for it.
 */

#define DM2_SOUND_REACH 25

typedef struct {
    int valid;
    int tick, map, x, y, style;
    int maps[2];                   /* the party's map, the one next to it */
    uint8_t steps[2][32][32];      /* v1e08cc and v1e08c8 */
} DM2_RuntimeSoundReach;

static DM2_RuntimeSoundReach g_dm2_sound_reach;

/* CREATURE_GO_THERE, mode 8 (c_1c9a.cpp:2950-3125).  Returns the cost of
 * entering the square, 0 when sound stops there and -1 at a thick wall. A
 * teleporter in action moves *map, *x and *y. */
static int dm2_runtime_sound_enters(DM2_Mind *m, const int maps[2],
                                    int wall_cost, int *map, int *x, int *y)
{
    for (int hop = 0; hop < 12; ++hop) {
        int raw, kind;
        m->map = *map;
        if (!mind_inside(m, *x, *y)) return 0;
        raw = mind_tile(m, *x, *y);
        kind = raw >> 5;
        if (kind == 6) kind = (raw & 5) != 0 ? 1 : 0;
        if (kind == 0) return wall_cost >= 0x32 ? -1 : wall_cost;
        if (kind == 1 || kind == 2) return 1;
        if (kind == 4) {
            const int state = raw & 7;
            const uint16_t door = mind_door_at(m, *x, *y);
            int strength;
            if (state <= 1 || state == 5 || door == DM2_MIND_NULL) return 1;
            strength = (int)mind_door_gdat(m, door, 0x11);
            if (strength == 0)
                strength = mind_door_gdat(m, door, 0x10) == 0u ? 6 : 1;
            if (state == 4 || strength <= 1) return strength;
            if (state == 2)
                return strength > 3 ? strength / 2 - strength / 4 : 1;
            return strength > 3 ? strength / 2 : strength - 1;
        }
        if (kind != 5) return 0;
        if ((raw & 8) == 0) {
            if (mind_teleporter_detail(m, *x, *y) &&
                m->detail_map != maps[0] && m->detail_map != maps[1])
                return 0;
            return 1;
        } else {
            const uint16_t at = mind_first(m, *x, *y);
            uint16_t w2;
            int target;
            if (at == DM2_MIND_END || mind_db(at) != 1) return 1;
            target = mind_word(m, at, 4) >> 8;
            if (target != maps[0] && target != maps[1]) return 1;
            w2 = mind_word(m, at, 2);
            *map = target;
            *x = w2 & 0x1f;
            *y = (w2 >> 5) & 0x1f;
        }
    }
    return 0;
}

static void dm2_runtime_sound_mark(DM2_RuntimeSoundReach *reach, int map,
                                   int x, int y, int value)
{
    for (int plane = 0; plane < 2; ++plane)
        if (map >= 0 && reach->maps[plane] == map && x >= 0 && x < 32 &&
            y >= 0 && y < 32)
            reach->steps[plane][x][y] |= (uint8_t)value;
}

/* MOVE_2FCF_0B8B (c_move.cpp:950-1020): the map behind a scene door on the
 * party's square or next to it, else -1. */
static int dm2_runtime_neighbour_map(DM2_Mind *m, int map, int x, int y)
{
    m->map = map;
    if (mind_teleporter_detail(m, x, y)) return m->detail_map;
    for (int dir = 0; dir < 4; ++dir)
        if (mind_teleporter_detail(m, x + dm2_v1_dir_dx[dir],
                                   y + dm2_v1_dir_dy[dir]))
            return m->detail_map;
    return -1;
}

static int dm2_runtime_sound_mind(DM2_V1_RuntimeState *rt, DM2_Mind *m)
{
    memset(m, 0, sizeof(*m));
    if (!rt->boot || !rt->record_pools_valid) return 0;
    m->rt = rt;
    m->dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    m->game = (DM2_V1_GameState *)rt->boot->dm2_state;
    m->loader = dm2_v1_boot_asset_loader(rt->boot);
    return m->dungeon && m->game && m->loader &&
        m->game->current_level >= 0 &&
        m->game->current_level < m->dungeon->level_count;
}

static void dm2_runtime_sound_spread(DM2_RuntimeSoundReach *reach,
                                     DM2_Mind *m)
{
    /* Two maps of 32 x 32 squares, each entered once. */
    static struct { uint8_t plane, x, y, steps; } queue[2048];
    static uint8_t seen[2][32][32];
    int count = 0, wall_cost;
    uint16_t word = 0u;
    memset(reach->steps, 0, sizeof(reach->steps));
    memset(seen, 0, sizeof(seen));
    (void)dm2_v1_query_gdat_entry_data_index(
        m->loader, 8, (uint8_t)m->rt->map_graphics_style,
        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x72, &word);
    wall_cost = word == 0u ? 1 : (int16_t)word; /* c_loadlevel.cpp:998-1002 */
    if (reach->x < 0 || reach->x > 31 || reach->y < 0 || reach->y > 31)
        return;
    queue[count].plane = 0;
    queue[count].x = (uint8_t)reach->x;
    queue[count].y = (uint8_t)reach->y;
    queue[count++].steps = 1;
    seen[0][reach->x][reach->y] = 1;
    dm2_runtime_sound_mark(reach, reach->map, reach->x, reach->y, 1);
    m->map = reach->map;
    if (mind_teleporter_detail(m, reach->x, reach->y))
        dm2_runtime_sound_mark(reach, m->detail_map, m->detail_x,
                               m->detail_y, 1);
    /* A square that costs more is entered later than its neighbours. */
    for (int steps = 1; steps <= DM2_SOUND_REACH + 1; ++steps) {
        for (int at = 0; at < count; ++at) {
            const int from = reach->maps[queue[at].plane];
            if (queue[at].steps != steps) continue;
            for (int dir = 0; dir < 4; ++dir) {
                const int next_x = queue[at].x + dm2_v1_dir_dx[dir];
                const int next_y = queue[at].y + dm2_v1_dir_dy[dir];
                int map = from, x = next_x, y = next_y, plane, cost;
                m->map = from;
                if (!mind_inside(m, x, y) || x > 31 || y > 31 ||
                    seen[queue[at].plane][x][y])
                    continue;
                cost = dm2_runtime_sound_enters(m, reach->maps, wall_cost,
                                                &map, &x, &y);
                if (cost <= 0) {
                    /* 0x80 and the side it was heard from: a sound inside a
                     * wall is as far away as the nearest open square. */
                    dm2_runtime_sound_mark(reach, from, next_x, next_y,
                        cost < 0 ? 0x80 | (1 << dir) : steps + 1);
                    if (cost == 0) seen[queue[at].plane][next_x][next_y] = 1;
                    continue;
                }
                plane = map == reach->maps[0] ? 0 : 1;
                if (x > 31 || y > 31 || seen[plane][x][y]) continue;
                seen[plane][x][y] = 1;
                if (steps <= DM2_SOUND_REACH) {
                    dm2_runtime_sound_mark(reach, map, x, y, steps + 1);
                    if (map != from || x != next_x || y != next_y) {
                        dm2_runtime_sound_mark(reach, from, next_x, next_y,
                                               steps + 1);
                    } else {
                        m->map = map;
                        if (mind_teleporter_detail(m, x, y))
                            dm2_runtime_sound_mark(reach, m->detail_map,
                                m->detail_x, m->detail_y, steps + 1);
                    }
                }
                if (steps + cost <= DM2_SOUND_REACH + 1 &&
                    count < (int)(sizeof(queue) / sizeof(queue[0]))) {
                    queue[count].plane = (uint8_t)plane;
                    queue[count].x = (uint8_t)x;
                    queue[count].y = (uint8_t)y;
                    queue[count++].steps = (uint8_t)(steps + cost);
                }
            }
        }
    }
}

typedef struct {
    DM2_V1_RuntimeState *rt;
    int map;
} DM2_RuntimeSoundProbe;

/* R_1FB7D: steps between the party and the square, -1 when out of earshot. */
static int16_t dm2_runtime_sound_probe(void *context, int16_t x, int16_t y)
{
    const DM2_RuntimeSoundProbe *probe =
        (const DM2_RuntimeSoundProbe *)context;
    DM2_RuntimeSoundReach *reach = &g_dm2_sound_reach;
    DM2_Mind mind;
    int plane, value;
    if (!dm2_runtime_sound_mind(probe->rt, &mind)) return -1;
    if (!reach->valid || reach->tick != (int)probe->rt->tick_count ||
        reach->map != mind.game->current_level ||
        reach->x != mind.game->party_x || reach->y != mind.game->party_y ||
        reach->style != (int)probe->rt->map_graphics_style) {
        reach->valid = 1;
        reach->tick = (int)probe->rt->tick_count;
        reach->map = reach->maps[0] = mind.game->current_level;
        reach->x = mind.game->party_x;
        reach->y = mind.game->party_y;
        reach->style = (int)probe->rt->map_graphics_style;
        reach->maps[1] = dm2_runtime_neighbour_map(&mind, reach->map,
                                                   reach->x, reach->y);
        if (reach->maps[1] == reach->maps[0]) reach->maps[1] = -1;
        dm2_runtime_sound_spread(reach, &mind);
    }
    if (probe->map == reach->maps[0]) plane = 0;
    else if (probe->map == reach->maps[1]) plane = 1;
    else return -1;
    if (x < 0 || x > 31 || y < 0 || y > 31) return -1;
    value = reach->steps[plane][x][y];
    if ((value & 0x80) != 0) {
        value = 0x7f;
        for (int dir = 0; dir < 4; ++dir) {
            const int nx = x + dm2_v1_dir_dx[dir];
            const int ny = y + dm2_v1_dir_dy[dir];
            if (nx >= 0 && nx < 32 && ny >= 0 && ny < 32 &&
                reach->steps[plane][nx][ny] != 0u &&
                reach->steps[plane][nx][ny] < value)
                value = reach->steps[plane][nx][ny];
        }
    }
    return (int16_t)(value - 1);
}

/* c_sfx.cpp:326-330: the timer that plays a delayed sound. */
static void dm2_runtime_sound_timer(DM2_V1_RuntimeState *rt, int map,
                                    DM2_V1_SoundQueueState *state,
                                    DM2_V1_SoundQueueReceipt *receipt)
{
    DM2_V1_SourceTimer timer;
    if (!receipt->valid || !receipt->timer_queue_pending) return;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = ((uint32_t)(map & 0xff) << 24) |
        ((uint32_t)receipt->timer_mticks & DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = receipt->timer_type;
    timer.actor = receipt->timer_actor;
    timer.value_a = receipt->timer_a;
    if (dm2_v1_source_timer_enqueue_allocated(&rt->timer_queue, &timer, NULL,
                                              NULL) !=
        DM2_V1_SOURCE_TIMER_OK) {
        /* Without its timer the slot would never be free again. */
        state->delayed[receipt->delayed_slot_index].l_00 = 0;
        return;
    }
    receipt->timer_queue_pending = 0;
    receipt->timer_queued = 1;
}

/* The globals QUEUE_NOISE_GEN1 reads: the party's place, the audible maps and
 * the way between their coordinates. */
static void dm2_runtime_sound_place(DM2_V1_RuntimeState *rt,
                                    DM2_RuntimeSoundProbe *probe,
                                    DM2_V1_SoundQueueEnv *env)
{
    DM2_Mind mind;
    int party_map, other;
    probe->rt = rt;
    probe->map = env->current_map;
    env->occlusion_probe = dm2_runtime_sound_probe;
    env->occlusion_ctx = probe;
    if (!dm2_runtime_sound_mind(rt, &mind)) return;
    party_map = mind.game->current_level;
    other = dm2_runtime_neighbour_map(&mind, party_map, mind.game->party_x,
                                      mind.game->party_y);
    env->party_x = (int16_t)mind.game->party_x;
    env->party_y = (int16_t)mind.game->party_y;
    env->facing = (uint16_t)(rt->view_dir & 3);
    env->half_volume = rt->source_sleeping != 0;
    env->gate_map_a = (int16_t)party_map;
    env->gate_map_b = (int16_t)other;
    rt->sound_env.gate_map_b = (int16_t)other;
    if (env->current_map >= 0 &&
        env->current_map < mind.dungeon->level_count) {
        env->map_origin_dx = (int16_t)(
            mind.dungeon->map_offset_x[env->current_map] -
            mind.dungeon->map_offset_x[party_map]);
        env->map_origin_dy = (int16_t)(
            mind.dungeon->map_offset_y[env->current_map] -
            mind.dungeon->map_offset_y[party_map]);
    }
}

/* DM2_QUEUE_NOISE_GEN1 and DM2_QUEUE_NOISE_GEN2 (c_sfx.cpp:138-345). */
static int dm2_runtime_noise_gen1(DM2_V1_SoundQueueState *state, int8_t cls1,
    int8_t cls2, int8_t cls3, int16_t priority, int16_t volume, int16_t x,
    int16_t y, int16_t delay, const DM2_V1_SoundQueueEnv *env,
    DM2_V1_SoundQueueReceipt *receipt)
{
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    DM2_V1_SoundQueueEnv place = *env;
    DM2_V1_SoundQueueReceipt local;
    DM2_RuntimeSoundProbe probe;
    int result;
    if (!receipt) receipt = &local;
    dm2_runtime_sound_place(rt, &probe, &place);
    result = dm2_v1_sound_queue_noise_gen1(state, cls1, cls2, cls3, priority,
                                           volume, x, y, delay, &place,
                                           receipt);
    dm2_runtime_sound_timer(rt, place.current_map, state, receipt);
    return result;
}

static int dm2_runtime_noise_gen2(DM2_V1_SoundQueueState *state, int8_t cls1,
    int8_t cls2, int8_t cls3, int8_t cls_alt, int16_t x, int16_t y,
    int16_t delay, int16_t priority, int16_t volume,
    const DM2_V1_SoundQueueEnv *env, DM2_V1_SoundQueueReceipt *receipt)
{
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    DM2_V1_SoundQueueEnv place = *env;
    DM2_V1_SoundQueueReceipt local;
    DM2_RuntimeSoundProbe probe;
    int result;
    if (!receipt) receipt = &local;
    dm2_runtime_sound_place(rt, &probe, &place);
    result = dm2_v1_sound_queue_noise_gen2(state, cls1, cls2, cls3, cls_alt,
                                           x, y, delay, priority, volume,
                                           &place, receipt);
    dm2_runtime_sound_timer(rt, place.current_map, state, receipt);
    return result;
}
