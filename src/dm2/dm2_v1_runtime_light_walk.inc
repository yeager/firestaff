/*
 * dm2_v1_runtime_light_walk.inc - light that reaches the party from the map.
 *
 * Included once by dm2_v1_runtime.c.  CHECK_RECOMPUTE_LIGHT
 * (SKWINSPX/src/v4/skgame.cpp:1690, SKULLWIN/c_light.cpp:490) walks outwards
 * from the party over every tile that does not block the view, up to the
 * distance in GRAPHICSSET word 0x6d, and adds what
 * ADD_BACKGROUND_LIGHT_FROM_TILE (skgame.cpp:1557, c_light.cpp:210) finds:
 * lamps and fires on walls and floors, glowing creatures, fireballs and
 * clouds.
 */

static int dm2_runtime_blocks_sight(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int map, int x, int y)
{
    const int raw = dm2_runtime_map_tile(rt, map, x, y), kind = raw >> 5;
    if (raw < 0 || kind == 0 || kind == 7) return 1;
    if (kind == 6) return (raw & 4) == 0;
    if (kind == 4 && (raw & 7) == 4) {
        const int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
            dungeon, map, x, y);
        const uint8_t *door = dm2_v1_record_handle_pool(link) == 0
            ? dm2_v1_record_pool_address(&rt->record_pools, link) : NULL;
        DM2_V1_SkprojectRebirthAltarReceipt graphics;
        uint16_t open = 0u;
        if (!door) return 1;
        memset(&graphics, 0, sizeof(graphics));
        (void)dm2_v1_skproject_is_rebirth_altar(door[2],
            dungeon->map_header_byte2[map], dungeon->map_header_byte3[map],
            dungeon->map_header_word_e[map], &graphics);
        if (!graphics.valid) return 1;
        (void)dm2_v1_query_gdat_entry_data_index(
            dm2_v1_boot_asset_loader(rt->boot), 14,
            graphics.altar_value & 0xff, DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0d,
            &open);
        return open == 0u;
    }
    return 0;
}

static unsigned dm2_runtime_light_frame(DM2_V1_RuntimeState *rt, int category,
                                        int index, uint32_t tick,
                                        uint32_t delta)
{
    DM2_V1_QueryOrnateAnimFrameReceipt frame;
    memset(&frame, 0, sizeof(frame));
    return dm2_v1_query_ornate_anim_frame_receipt(
               dm2_v1_boot_asset_loader(rt->boot), category, index, tick,
               delta, &frame) && frame.accepted ? (unsigned)frame.frame : 0u;
}

/* The decoration that SUMMARIZE_STONE_ROOM (skdungn.cpp:664) shows on the
 * floor, or on the wall side that faces someone looking in direction `dir`.
 * Returns its graphic or -1; *on tells whether it shows a later frame. */
static int dm2_runtime_light_decoration(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int map, int x, int y, int dir,
    int floor, int *on)
{
    int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    int graphic = -1, locked = 0;
    *on = 0;
    if (floor) {
        uint16_t word = 0u;
        (void)dm2_v1_query_gdat_entry_data_index(
            dm2_v1_boot_asset_loader(rt->boot), 8, rt->map_graphics_style,
            DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x6b, &word);
        if (word) {
            graphic = word & 0xff;
            *on = (word & 0x8000u) && dm2_runtime_light_frame(rt, 10, graphic,
                (uint32_t)rt->tick_count, 0u) != 0u;
        }
    }
    for (int steps = 0; steps < 256 && link != DM2_V1_RECORD_HANDLE_END &&
             link != DM2_V1_RECORD_HANDLE_NULL; ++steps) {
        const int pool = dm2_v1_record_handle_pool(link);
        const uint8_t *record =
            dm2_v1_record_pool_address(&rt->record_pools, link);
        uint32_t tick = (uint32_t)rt->tick_count, delta = 0u;
        int animated = 0, frame = 0, lock = 0, index = -1;
        if (!record || pool > 3) break;
        if ((floor || ((((uint16_t)link >> 14) - (unsigned)dir) & 3u) == 2u) &&
            !locked && pool == 2) {
            const uint16_t word = dm2_runtime_record_rd16(rt, record + 2);
            const int usage = word >> 11, shown = word & 1;
            if (((word >> 1) & 3) == 1) {
                index = (word >> 3) & 0xff;
                if (usage == 2) animated = 1;
                else if (usage == 5 || (!floor && usage == 13)) animated = shown;
                else if (!floor && (usage == 4 || usage == 7 || usage == 8))
                    animated = lock = shown;
                else if (floor && usage == 15) frame = 1;
                else if (floor && usage == 17)
                    frame = (dm2_runtime_map_tile(rt, map, x, y) & 8) != 0;
                else if (usage != 0 && !(usage == 6 && !floor) &&
                         !(floor && (usage == 10 || usage == 16))) index = -1;
            }
        } else if ((floor ||
                    ((((uint16_t)link >> 14) - (unsigned)dir) & 3u) == 2u) &&
                   !locked && pool == 3) {
            const uint16_t w2 = dm2_runtime_record_rd16(rt, record + 2);
            const uint16_t w4 = dm2_runtime_record_rd16(rt, record + 4);
            const int type = w2 & 0x7f, data = w2 >> 7, ordinal = w4 >> 12;
            const int active = w4 & 1, once = (w4 >> 2) & 1;
            if (ordinal > 0 && ordinal <= 16)
                index = floor ? rt->map_floor_gfx_list[ordinal - 1]
                              : rt->map_wall_gfx_list[ordinal - 1];
            if (index == 0xff || ordinal > (floor ? rt->map_floor_gfx_count
                                                 : rt->map_wall_gfx_count))
                index = -1;
            if (type == 0x32) {
                animated = active;
                tick = (uint32_t)data;
            } else if (type == 0x2c) {
                animated = active;
                delta = (uint32_t)(data & 0xff);
            } else if (floor) {
                if (type == 0x27) {
                    if (data - 1 != map) index = -1;
                    animated = active;
                }
            } else {
                switch (type) {
                case 0x7e: animated = lock = once; break;
                case 0x17: animated = once; break;
                case 0x18: frame = active ^ once; break;
                case 0x1a: animated = lock = once; break;
                case 0x1b: frame = active; animated = once == active; break;
                case 0x41: frame = data; break;
                case 0x46: frame = active; break;
                default: break;
                }
            }
        }
        if (index >= 0) {
            graphic = index;
            locked = !floor && lock;
            *on = animated ? dm2_runtime_light_frame(rt, floor ? 10 : 9, index,
                                                     tick, delta) != 0u
                           : frame != 0;
        }
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, link, &link))
            break;
    }
    return graphic == 0xff ? -1 : graphic;
}

/* Table 0x1d6712 at the time of day and the weather, in per cent. */
static int dm2_runtime_light_daylight(const DM2_V1_RuntimeState *rt,
                                      int strength)
{
    int hour = rt->weather_chain.storm_active + rt->weather_chain.day_word;
    hour = hour < 0 ? 0 : hour > 5 ? 5 : hour;
    return strength * dm2_v1_table_1d6712[hour] / 100;
}

static void dm2_runtime_light_from_tile(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int map, int x, int y, int distance,
    int dir, int seen_from_outside)
{
    static const int16_t daylight_loss[9] = { 0, 6, 14, 30, 42, 54, 76, 88, 96 };
    static const int16_t loss[6] = { 0, 10, 22, 45, 70, 90 };
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(rt->boot);
    const int raw = dm2_runtime_map_tile(rt, map, x, y);
    int kind = raw >> 5, light = 0, daylight = 0, flash = 0, graphic, on = 0;
    uint16_t strength = 0u;
    if (raw < 0 || kind == 7) return;
    if (kind == 6) kind = (raw & 4) ? 1 : 0;
    if (kind == 0) {
        uint16_t weather = 0u;
        if (!seen_from_outside) return;
        graphic = dm2_runtime_light_decoration(rt, dungeon, map, x, y, dir, 0,
                                               &on);
        if (graphic < 0 ||
            !dm2_v1_query_gdat_entry_data_index(loader, 9, graphic,
                DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0xf8, &strength) ||
            strength == 0u) return;
        (void)dm2_v1_query_gdat_entry_data_index(loader, 9, graphic,
            DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x63, &weather);
        if (weather)
            daylight = dm2_runtime_light_daylight(rt, strength & 0x7fff);
        else if (!(strength & 0x8000u) || on)
            light = strength & 0x7fff;
    } else {
        int16_t link;
        int skip = 0;
        if (seen_from_outside) return;
        if (kind == 1 || kind == 2 || kind == 5) {
            graphic = dm2_runtime_light_decoration(rt, dungeon, map, x, y, dir,
                                                   1, &on);
            if (graphic >= 0) {
                (void)dm2_v1_query_gdat_entry_data_index(loader, 10, graphic,
                    DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0xf8, &strength);
                if (strength == 0u) {
                    /* c_light.cpp:329 leaves here, before the records. */
                    skip = 1;
                } else {
                    DM2_V1_SkprojectTeleporterDetail detail;
                    DM2_V1_SkprojectGetTeleporterDetailReceipt receipt;
                    memset(&receipt, 0, sizeof(receipt));
                    if (kind == 5 &&
                        dm2_v1_skproject_get_teleporter_detail_dungeon(
                            dungeon, &rt->record_pools, map, x, y, &detail,
                            &receipt) && receipt.valid)
                        daylight = dm2_runtime_light_daylight(
                            rt, strength & 0x7fff);
                    else if (!(strength & 0x8000u) || on)
                        light = strength & 0x7fff;
                }
            }
        }
        if (skip) return;
        link = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
        for (int steps = 0; steps < 256 && link != DM2_V1_RECORD_HANDLE_END &&
                 link != DM2_V1_RECORD_HANDLE_NULL; ++steps) {
            const int pool = dm2_v1_record_handle_pool(link);
            const uint8_t *record =
                dm2_v1_record_pool_address(&rt->record_pools, link);
            if (!record) break;
            if (pool == 15) {
                const uint16_t word = dm2_runtime_record_rd16(rt, record + 2);
                const int type = word & 0x7f;
                if (type == 0 || type == 2 || type == 0x30)
                    flash += word >> 9;
            } else if (pool == 14 &&
                       dm2_runtime_record_rd16(rt, record + 2) == 0xff80u) {
                flash += (record[4] >> 1) - loss[3];
            } else if (pool == 4) {
                uint16_t glow = 0u;
                (void)dm2_v1_query_gdat_entry_data_index(loader, 15, record[4],
                    DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0xf8, &glow);
                light += glow & 0x7fff;
            }
            if (!dm2_v1_record_pool_next_link(&rt->record_pools, link, &link))
                break;
        }
    }
    if (distance <= 8 && daylight != 0) {
        daylight -= daylight_loss[distance];
        if (daylight < 3) daylight = 3;
    } else {
        daylight = 0;
    }
    if (distance > 5) distance = 5;
    if (light != 0) {
        light -= loss[distance];
        if (light < 2) light = 2;
    }
    if (flash != 0) {
        flash -= loss[distance];
        if (flash < 2) flash = 2;
    }
    rt->c_light_visibility.v1e0974 =
        (int16_t)(rt->c_light_visibility.v1e0974 + light + daylight);
    rt->c_light_visibility.v1e0978 =
        (int16_t)(rt->c_light_visibility.v1e0978 + flash);
}

static uint16_t dm2_runtime_light_walk_random(DM2_V1_RuntimeState *rt)
{
    const uint16_t bit = rt->light_walk_rng & 1u;
    rt->light_walk_rng = (uint16_t)(rt->light_walk_rng >> 1);
    if (bit) rt->light_walk_rng ^= 0xb400u;
    return bit;
}

static void dm2_runtime_try_light_mode8(DM2_V1_RuntimeState *rt, int px, int py)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    const DM2_V1_DungeonData *dungeon;
    const int map = rt ? rt->dungeon_level : -1;
    uint8_t seen[32][32];
    struct { uint8_t x, y, distance; } queue[32 * 32];
    int head = 0, tail = 0, width, height;
    uint16_t radius = 0u;
    if (!rt || !rt->boot || !rt->boot->dungeon_data ||
        !dm2_v1_boot_asset_loader(rt->boot) || !rt->record_pools_valid ||
        map < 0) return;
    dungeon = (const DM2_V1_DungeonData *)rt->boot->dungeon_data;
    width = dungeon->level_widths[map];
    height = dungeon->level_heights[map];
    rt->c_light_visibility.v1e0974 = 0;
    rt->c_light_visibility.v1e0978 = 0;
    (void)dm2_v1_query_gdat_entry_data_index(
        dm2_v1_boot_asset_loader(rt->boot), 8, rt->map_graphics_style,
        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x6d, &radius);
    if (radius > 8u) radius = 8u;
    if (radius != 0u && px >= 0 && py >= 0 && px < width && py < height &&
        width <= 32 && height <= 32) {
        memset(seen, 0, sizeof(seen));
        seen[px][py] = 1u;
        dm2_runtime_light_from_tile(rt, dungeon, map, px, py, 0, rt->view_dir,
                                    0);
        queue[tail].x = (uint8_t)px;
        queue[tail].y = (uint8_t)py;
        queue[tail++].distance = 0u;
        while (head < tail) {
            const int x = queue[head].x, y = queue[head].y;
            const int distance = queue[head++].distance + 1;
            const int turn = (rt->light_walk_rng & 1u) ? 1 : 3;
            int dir;
            (void)dm2_runtime_light_walk_random(rt);
            dir = rt->light_walk_rng & 3;
            /* Walls are seen one tile further than floors, as the tested
             * distance there is that of the tile in front of them. */
            for (int n = 0; n < 4; ++n, dir = (dir + turn) & 3) {
                const int tx = x + dx[dir], ty = y + dy[dir];
                if (tx < 0 || ty < 0 || tx >= width || ty >= height ||
                    seen[tx][ty]) continue;
                /* skcore.cpp:5150: a blocked tile that holds records is noted
                 * as 0xff, which the test above it lets through again, so
                 * each of its sides is looked at from where it is seen. */
                if (dm2_runtime_blocks_sight(rt, dungeon, map, tx, ty)) {
                    seen[tx][ty] =
                        (dm2_runtime_map_tile(rt, map, tx, ty) & 0x10) == 0;
                    dm2_runtime_light_from_tile(rt, dungeon, map, tx, ty,
                                                distance, dir, 1);
                } else if (distance <= (int)radius) {
                    seen[tx][ty] = 1u;
                    dm2_runtime_light_from_tile(rt, dungeon, map, tx, ty,
                                                distance, dir, 0);
                    queue[tail].x = (uint8_t)tx;
                    queue[tail].y = (uint8_t)ty;
                    queue[tail++].distance = (uint8_t)distance;
                }
            }
        }
    }
    rt->light_walked[0] = (int16_t)map;
    rt->light_walked[1] = rt->c_light_visibility.v1e0974;
    rt->light_walked[2] = rt->c_light_visibility.v1e0978;
    dm2_runtime_light_walk_done(rt);
}

/* CHECK_RECOMPUTE_LIGHT (SKULLWIN/c_light.cpp:490-592): the party has moved, or
 * something that glows has. The light is only added up again when the walk
 * finds another glow than the last one did, so a cloud that has darkened the
 * sky meanwhile shows no sooner. */
static void dm2_runtime_recompute_light(DM2_V1_RuntimeState *rt, int pending)
{
    const DM2_V1_GameState *game = (const DM2_V1_GameState *)rt->boot->dm2_state;
    if (!game || !rt->c_light_map_descriptor.valid) return;
    if (pending & 1) {
        int16_t before[3];
        memcpy(before, rt->light_walked, sizeof(before));
        dm2_runtime_try_light_mode8(rt, game->party_x, game->party_y);
        if (memcmp(before, rt->light_walked, sizeof(before)) != 0) pending |= 2;
    }
    if (pending & 2)
        (void)dm2_runtime_recalc_dynamic_light(rt, rt->gdat_scene_rain, rt->gdat_scene_highest_light_level);
}
