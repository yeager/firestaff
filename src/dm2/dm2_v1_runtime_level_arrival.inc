/* What a level's records do when the party arrives or leaves.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * DM2_LOAD_NEWMAP walks the level the party leaves and then the one it
 * reaches (SKULLWIN/c_loadlevel.cpp:1125-1365 DM2_3a15_38b6; readable form
 * SKWINSPX/src/v4/skcore.cpp:2679-2745). */

#define DM2_ACTUATOR_ARRIVAL_DEPARTURE 0x21u
#define DM2_ACTUATOR_ORNATE_ANIMATOR 0x2cu
#define DM2_TEXT_USE_ARRIVAL_CREATURE 0x15u

static void dm2_runtime_level_text(DM2_V1_RuntimeState *rt,
                                   DM2_V1_DungeonData *dungeon, int map, int x,
                                   int y, uint8_t *record)
{
    const uint16_t w2 = dm2_runtime_record_rd16(rt, record + 2);
    /* The visible bit marks a creature that has been made already. */
    if ((w2 & 7u) != 2u || (w2 >> 11) != DM2_TEXT_USE_ARRIVAL_CREATURE) return;
    dm2_runtime_new_creature_on_tile(
        rt, map, x, y, (w2 >> 3) & 0xffu,
        dm2_v1_drops_randdir(&rt->session_rng));
    dm2_runtime_record_wr16(rt, record + 2, (uint16_t)(w2 | 1u));
    (void)dm2_runtime_copy_tile_chain_to_image(rt, dungeon, map, x, y);
}

static void dm2_runtime_level_actuators(DM2_V1_RuntimeState *rt,
                                        DM2_V1_DungeonData *dungeon, int map,
                                        int arriving)
{
    for (int x = 0; x < dungeon->level_widths[map]; ++x)
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            const int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
            int16_t link;
            if (raw < 0 || (raw & 0x10) == 0) continue;
            link = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
            for (int step = 0; step < 1024 &&
                     link != DM2_V1_RECORD_HANDLE_END &&
                     link != DM2_V1_RECORD_HANDLE_NULL &&
                     dm2_v1_record_handle_pool(link) <= 3; ++step) {
                uint8_t *record =
                    dm2_v1_record_pool_address_mut(&rt->record_pools, link);
                int16_t next;
                if (!record ||
                    !dm2_v1_record_pool_next_link(&rt->record_pools, link,
                                                  &next))
                    break;
                if (dm2_v1_record_handle_pool(link) == 2 && arriving) {
                    dm2_runtime_level_text(rt, dungeon, map, x, y, record);
                } else if (dm2_v1_record_handle_pool(link) == 3) {
                    const uint16_t w4 = dm2_runtime_record_rd16(rt, record + 4);
                    const unsigned type =
                        dm2_runtime_record_rd16(rt, record + 2) & 0x7fu;
                    const int revert = (w4 >> 5) & 1, action = (w4 >> 3) & 3;
                    if (type == DM2_ACTUATOR_ARRIVAL_DEPARTURE) {
                        if (action == 3)
                            (void)dm2_v1_invoke_actuator(&rt->timer_queue,
                                &rt->record_pools, record,
                                (revert ^ arriving) ? 0 : 1, 0, map,
                                rt->tick_count);
                        else if (revert != (arriving != 0))
                            (void)dm2_v1_invoke_actuator(&rt->timer_queue,
                                &rt->record_pools, record, action, 0, map,
                                rt->tick_count);
                    } else if (type == DM2_ACTUATOR_ORNATE_ANIMATOR &&
                               arriving && (w4 & 1u) != 0u) {
                        dm2_runtime_queue_ornate_activation_sound(rt, link,
                            record, map, x, y, rt->tick_count, raw >> 5 == 0);
                    }
                }
                link = next;
            }
        }
}

static void dm2_runtime_party_arrives(DM2_V1_RuntimeState *rt);

/* Call once the party's level and its graphics lists are current. */
static void dm2_runtime_level_arrival(DM2_V1_RuntimeState *rt)
{
    DM2_V1_DungeonData *dungeon;
    int map, left;
    if (rt && rt->level_arrival_waits) return;
    if (!rt || !rt->boot || !rt->boot->dm2_state || !rt->source_party_valid ||
        !rt->record_pools_valid ||
        !(dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data))
        return;
    map = ((DM2_V1_GameState *)rt->boot->dm2_state)->current_level;
    left = rt->entered_level_plus_one - 1;
    if (map < 0 || map >= dungeon->level_count || map == left) return;
    rt->entered_level_plus_one = map + 1;
    if (left >= 0 && left < dungeon->level_count)
        dm2_runtime_level_actuators(rt, dungeon, left, 0);
    /* LOAD_LOCALLEVEL_DYN updates the weather once more on a new level
     * (c_loadlevel.cpp:1079). */
    if (left >= 0) (void)dm2_v1_runtime_update_weather_frame(NULL, NULL);
    dm2_runtime_level_actuators(rt, dungeon, map, 1);
    /* The main loop then puts the party down once more (startend.cpp:794). */
    if (left >= 0) dm2_runtime_party_arrives(rt);
}
