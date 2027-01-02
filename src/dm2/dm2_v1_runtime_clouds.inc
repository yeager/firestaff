/* Explosions, gas and other clouds in the 3D view.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * SKULLWIN/c_gui_vp.cpp:1091 DM2_guivp_32cb_2d8c draws every cloud record of
 * a cell after the cell's other contents, :1057 DM2_guivp_32cb_2cf3 picks the
 * picture. A cloud in the party's own square is a grain over the whole view. */

/* The clouds of one square, in the order they are drawn. Returns how many
 * were written to clouds[]. */
static int dm2_runtime_cell_clouds(
    DM2_V1_RuntimeState *rt, const DM2_V1_AssetLoader *loader,
    const DM2_V1_DungeonData *dungeon, int map, int map_x, int map_y, int dir,
    int cell, int pass, int forward, DM2_V1_ViewportCloud *clouds, int capacity)
{
    /* table1d6d5a: the quarters from far to near; -1 is the middle. */
    static const int8_t quarters[4][5] = {
        { 0, 1, -1, 3, 2 }, { 1, 2, -1, 0, 3 },
        { 2, 3, -1, 1, 0 }, { 3, 0, -1, 2, 1 }
    };
    static const int place[4] = { 6, 8, 18, 16 }; /* table1d2752 */
    /* table1d6b71 and the table behind it, which starts at entry 2. */
    static const uint8_t sizes[19] = {
        0x1c, 0x13, 0x60, 0x57, 0x4e, 0x47, 0x40, 0x3a, 0x34, 0x2f,
        0x2b, 0x27, 0x23, 0x1f, 0x1c, 0x1a, 0x17, 0x15, 0x13
    };
    DM2_V1_GameState *game = (DM2_V1_GameState *)rt->boot->dm2_state;
    int count = 0;

    for (int turn = 0; turn < 5; ++turn) {
        int16_t handle = (int16_t)dm2_v1_dungeon_get_first_thing(
            dungeon, map, map_x, map_y);
        for (int guard = 0; guard < 256 &&
             !DM2_V1_RECORD_HANDLE_IS_NONE(handle); ++guard) {
            const int16_t at = handle;
            const uint8_t *record = dm2_v1_record_pool_address(
                &rt->record_pools, at);
            DM2_V1_ViewportCloud *cloud;
            DM2_V1_QueryGdatSummaryImageReceipt image;
            DM2_V1_GdatEntryQueryReceipt field_picture;
            uint16_t word, mirror = 0u, fixed = 0u;
            int type, strength, pos, size, scale, x, y, flip;

            if (!record || !dm2_v1_record_pool_next_link(
                    &rt->record_pools, at, &handle)) break;
            if (dm2_v1_record_handle_pool(at) != 15 ||
                count >= capacity)
                continue;
            word = dm2_runtime_record_rd16(rt, record + 2);
            type = word & 0x7f;
            cloud = &clouds[count];
            memset(cloud, 0, sizeof(*cloud));
            cloud->type = (uint8_t)type;
            cloud->source_pass = (int8_t)pass;
            cloud->source_cell = (int8_t)cell;
            cloud->display_index = -1;
            memset(&field_picture, 0, sizeof(field_picture));
            if (dm2_v1_query_gdat_entry_if_loadable(loader,
                    DM2_GDAT_CATEGORY_SPELL_MISSILES, (uint8_t)type,
                    DM2_GDAT_ENTRY_TYPE_IMAGE, 0x14, &field_picture) &&
                field_picture.loadable_raw) {
                /* Drawn like the field of a teleporter. */
                if (turn != 4) continue;
                cloud->field = 1u;
                ++count;
                continue;
            }
            if (quarters[dir][turn] != ((word & 0x80u)
                    ? -1 : (int)((uint16_t)at >> 14))) continue;
            (void)dm2_v1_query_gdat_entry_data_index(loader,
                DM2_GDAT_CATEGORY_SPELL_MISSILES, (uint8_t)type,
                DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0, &mirror);
            (void)dm2_v1_query_gdat_entry_data_index(loader,
                DM2_GDAT_CATEGORY_SPELL_MISSILES, (uint8_t)type,
                DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x41, &fixed);
            flip = (int)(dm2_v1_drops_rand24(&rt->session_rng) & 3u) & mirror;
            strength = fixed ? 0xff : word >> 8;
            if (cell == 0) {
                cloud->grain = (uint8_t)(0x42 +
                    (strength >> 5 == 0 ? 0 : strength >> 5 > 3 ? 2 : 1));
                ++count;
            }
            if (type == 0x30 && game)
                (void)dm2_v1_update_glob_var_direct(
                    (DM2_V1_GlobVarState *)&game->glob_vars,
                    cell == 0 ? 0x41 : 0x40, 1, 3);
            if (cell == 0 ? type != 0x30 : forward == 0 && turn < 3)
                continue;
            pos = dm2_v1_viewport_rotate_5x5_pos(
                (word & 0x80u) ? 12 : place[(uint16_t)at >> 14], dir);
            if (pos < 0 || pos > 24) continue;
            cloud->display_index =
                (int8_t)dm2_v1_viewport_static_object_display_index(cell,
                                                                    pos);
            if (!dm2_v1_query_gdat_summary_image_receipt(loader,
                    DM2_GDAT_CATEGORY_SPELL_MISSILES, (uint8_t)type, 0x41,
                    &image) || !image.accepted) continue;
            size = sizes[2 + 4 * forward + 2 - pos / 5];
            scale = strength + 1 > 48 ? strength + 1 : 48;
            scale = (scale * size >> 8) & ~1;
            scale = scale < 8 ? 8 : scale > 64 ? 64 : scale;
            x = image.metadata.query_offset_x;
            y = image.metadata.query_offset_y;
            if (strength > 0xa0) {
                /* A strong explosion shakes: it stands off its place. */
                int part = 0xc0 - (strength - 0xa0);
                if (cell == 0) part = 0x1e;
                y += (DM2_GFX_BACKBUFFER_H << 3) / part;
                if (!(word & 0x80u)) {
                    part = (DM2_GFX_BACKBUFFER_W << 3) / (part - 10);
                    x += turn == 1 || turn == 4 ? -part : part;
                }
            }
            if (dm2_runtime_place_source_picture_at(loader, &image,
                    DM2_GDAT_CATEGORY_SPELL_MISSILES, (uint8_t)type, 0x41,
                    (uint16_t)(0x8000u | (5000 + cell * 25 + pos)), 0,
                    scale, scale, 0, 0,
                    dm2_v1_viewport_calc_stretched_size(x, size),
                    dm2_v1_viewport_calc_stretched_size(y, size),
                    flip, forward, &cloud->picture)) {
                cloud->picture.colorkey = 10u;
                cloud->picture.light_distance =
                    DM2_V1_LIGHT_OF_THE_PARTY;
                if (cell != 0) ++count;
            }
        }
    }
    return count;
}

static void dm2_runtime_populate_clouds(
    DM2_V1_RuntimeState *rt, DM2_V1_ViewportState *viewport,
    int party_dir, int party_x, int party_y)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    const int dir = party_dir & 3, right = (party_dir + 1) & 3;
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_DungeonData *dungeon;

    viewport->cloud_count = 0;
    if (!rt || !rt->boot || !rt->boot->dungeon_data || !rt->record_pools_valid ||
        !(loader = dm2_v1_boot_asset_loader(rt->boot))) return;
    dungeon = (const DM2_V1_DungeonData *)rt->boot->dungeon_data;

    for (int forward = 3; forward >= 0; --forward)
    for (int lateral = -2; lateral <= 2; ++lateral) {
        const int map_x = party_x + dx[dir] * forward + dx[right] * lateral;
        const int map_y = party_y + dy[dir] * forward + dy[right] * lateral;
        int cell, pass;

        if (map_x < 0 || map_y < 0 ||
            map_x >= dungeon->level_widths[rt->dungeon_level] ||
            map_y >= dungeon->level_heights[rt->dungeon_level] ||
            !dm2_v1_viewport_static_object_cell_for_map(map_x, map_y,
                party_dir, party_x, party_y, &cell, &pass) ||
            cell < 0 || cell > 15 || cell == 9 || cell == 10) continue;
        viewport->cloud_count += dm2_runtime_cell_clouds(rt, loader, dungeon,
            rt->dungeon_level, map_x, map_y, dir, cell, pass, forward,
            &viewport->clouds[viewport->cloud_count],
            DM2_V1_VIEWPORT_CLOUD_MAX - viewport->cloud_count);
    }
}
