/*
 * dm2_v1_runtime_step_creature.inc - the party walks towards a creature.
 *
 * Included once by dm2_v1_runtime.c.  Follows the creature half of
 * SKULLWIN/c_move.cpp:65 DM2_12b4_0881 and :476-545 DM2_PERFORM_MOVE
 * (readable: SKWINSPX/src/v4/skcore.cpp:6144, skgame.cpp:1956-1977).
 */

enum {
    DM2_STEP_FREE = 0,  /* nobody in the way, or somebody who was shoved */
    DM2_STEP_STOP = 1,  /* the party just stays */
    DM2_STEP_BUMP = 2   /* ... and hurts itself on something solid */
};

/* MOVE_RECORD_TO of a creature with its think timer
 * (skdungn.cpp:2935-2955). */
static int dm2_runtime_shove_creature(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int map, int16_t creature,
    const DM2_AIDefinition *ai, int x, int y, int dir)
{
    static const int8_t dx[4] = {0, 1, 0, -1};
    static const int8_t dy[4] = {-1, 0, 1, 0};
    const int to_x = x + dx[dir], to_y = y + dy[dir];
    const uint8_t *record;
    int moved, released = 0;

    record = dm2_v1_record_pool_address(&rt->record_pools, creature);
    if (!record) return 0;
    /* c_move.cpp:685-705: a command that depends on the place starts over. */
    if (record[5] != 0xffu && rt->caii.valid && rt->caii.slots &&
        record[5] < rt->caii.capacity) {
        const uint8_t command = rt->caii.slots[
            (size_t)record[5] * DM2_V1_CAII_SLOT_SIZE + 0x1a];
        int known = 0;
        if (command != 0xffu && command != 0x13u &&
            (dm2_v1_ccm_dispatch_timing_flags(command, &known) & 4u) != 0u &&
            known) {
            (void)dm2_v1_caii_delete_timer(&rt->record_pools, &rt->caii,
                                           &rt->timer_queue, creature, NULL);
            released = 1;
        }
    }
    rt->source_push_pull_execution_creature = (uint16_t)creature;
    moved = dm2_runtime_push_pull_move_creature(rt, map, x, y, to_x, to_y);
    if (!moved) return 0;
    record = dm2_v1_record_pool_address(&rt->record_pools, creature);
    if (record && record[5] != 0xffu && rt->caii.valid && rt->caii.slots &&
        record[5] < rt->caii.capacity) {
        const uint8_t *slot = rt->caii.slots +
            (size_t)record[5] * DM2_V1_CAII_SLOT_SIZE;
        const uint32_t ticket = (uint32_t)(slot[2] | (slot[3] << 8));
        DM2_V1_CreatureScheduleReceipt schedule;
        memset(&schedule, 0, sizeof(schedule));
        if (released)
            (void)dm2_v1_caii_schedule_creature_at(
                &rt->record_pools, dungeon, &rt->caii, &rt->timer_queue, map,
                (unsigned long)rt->tick_count, to_x, to_y, &schedule);
        else if (ticket != 0u && ticket != 0xffffu)
            (void)dm2_v1_source_timer_update_payload(&rt->timer_queue, ticket,
                                                     to_x, to_y, map);
    }
    if ((ai->w0AIFlags & 1u) == 0u) {
        DM2_V1_CaiiAttackReceipt attack;
        memset(&attack, 0, sizeof(attack));
        (void)dm2_v1_caii_attack_creature(
            &rt->record_pools, dungeon, &rt->caii, &rt->timer_queue,
            &rt->session_rng, map, (unsigned long)rt->tick_count, creature,
            to_x, to_y, dm2_v1_runtime_get_party_x(),
            dm2_v1_runtime_get_party_y(), 0x4002u, 10, 0, &attack);
    }
    return 1;
}

/* What the creature on or near (x, y) does to a step in direction `dir`. */
static int dm2_runtime_step_meets_creature(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int map, int x, int y, int dir)
{
    const DM2_V1_GameState *gs =
        (const DM2_V1_GameState *)rt->boot->dm2_state;
    const DM2_AIDefinition *ai = NULL;
    const uint8_t *record;
    uint32_t near_creature = 0xffffu;
    DM2_RuntimeFloorCreatureQuery query;
    int16_t creature = dm2_v1_get_creature_at(&rt->record_pools, dungeon,
                                              map, x, y);
    if (creature != DM2_V1_RECORD_HANDLE_NULL &&
        (record = dm2_v1_record_pool_address(&rt->record_pools, creature)) &&
        dm2_v1_creature_ai_spec_def((int)record[4], &ai) && ai &&
        (ai->w0AIFlags & 0x8000u) == 0u) {
        const int is_static = (ai->w0AIFlags & 1u) != 0u;
        const int solid = is_static || ai->Weight == 0xffu;
        const int turn = ((record[0x0f] & 3) + gs->party_dir) & 3;
        int16_t width = 0, height = 0;
        const uint8_t *tiles = dm2_runtime_level_tiles(
            dungeon, map, 0, &width, &height);
        DM2_V1_SkprojectIsCreatureMovableThereReceipt movable;
        uint16_t found = 0xffffu;
        /* DM2_12b4_0953: it is halfway into or out of the square. */
        if ((turn & 1) != 0 &&
            dm2_runtime_near_creature_query(rt, &query) &&
            dm2_runtime_floor_creature_pos(record, 16u, (uint8_t)turn,
                                           &query) % 5 != 2 && /* c_move.cpp:32-61 */
            !query.failed)
            return DM2_STEP_STOP;
        if (rt->source_party.heros_in_party <= 0) return DM2_STEP_STOP;
        if (tiles && width > 0 && height > 0 && ai->Weight != 0xffu &&
            dm2_v1_skproject_is_creature_movable_there_variant(
                (int16_t)x, (int16_t)y, (uint8_t)dir, (uint16_t)creature,
                ai->Weight, tiles, width, height, &rt->record_pools,
                (uint8_t)map, tiles, width, height, DM2_V1_MOVABLE_THERE_DOS,
                dm2_runtime_push_pull_creature_at, NULL, rt, &found,
                &movable) &&
            dm2_runtime_push_pull_lift(rt, ai->Weight)) {
            if (solid) {
                int heroes[2];
                dm2_runtime_bump_party(rt, dir, dir + 2, x, y, heroes);
            }
            return dm2_runtime_shove_creature(rt, dungeon, map, creature, ai,
                                              x, y, dir)
                ? DM2_STEP_FREE : DM2_STEP_STOP;
        }
        if (!is_static && rt->caii_ready && rt->caii.valid) {
            DM2_V1_CaiiAttackReceipt attack;
            if (solid) { /* c_move.cpp:509-542: the party is hurt first */
                int heroes[2];
                dm2_runtime_bump_party(rt, dir, dir + 2, x, y, heroes);
            }
            memset(&attack, 0, sizeof(attack));
            (void)dm2_v1_caii_attack_creature(
                &rt->record_pools, dungeon, &rt->caii, &rt->timer_queue,
                &rt->session_rng, map, (unsigned long)rt->tick_count,
                creature, x, y, gs->party_x, gs->party_y, 0x4005u, 5, 0,
                &attack);
            return DM2_STEP_STOP;
        }
        return solid ? DM2_STEP_BUMP : DM2_STEP_STOP;
    }
    /* Somebody on the way in from a square next to it. */
    if (dm2_runtime_near_creature(rt, map, x, y, 0xffu, &near_creature,
                                  &query) &&
        near_creature != 0xffffu &&
        (record = dm2_v1_record_pool_address(&rt->record_pools,
                                             (int16_t)near_creature)) &&
        dm2_v1_creature_ai_spec_def((int)record[4], &ai) && ai &&
        (ai->w0AIFlags & 0x8000u) == 0u)
        return DM2_STEP_STOP;
    return DM2_STEP_FREE;
}
