/* Pictures on the floor of a cell: pressure plates, grates, rugs, the paths
 * of the void set and the gates to other maps.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * SKULLWIN/c_gui_vp.cpp:4427-4800 DM2_DRAW_EXTERNAL_TILE,
 * readable form SKWINSPX/src/v4/skguidrw.cpp:5382-5500. */

#define DM2_FLOOR_WORD_COLORKEY 0x04
#define DM2_FLOOR_WORD_POSITION 0x05
#define DM2_FLOOR_WORD_NO_FLIP 0x07
#define DM2_FLOOR_WORD_HOLE_KEY 0x11
#define DM2_FLOOR_WORD_LARGE_BESIDE 0x60
#define DM2_FLOOR_WORD_NOT_FAR_SIDE 0x61
#define DM2_FLOOR_WORD_WEATHER_HOLE 0x63
#define DM2_FLOOR_FIELD_BEHIND_HOLE 0xc8

static uint16_t dm2_runtime_floor_picture_word(
    const DM2_V1_AssetLoader *loader, uint8_t index, int field)
{
    uint16_t word = 0u;
    (void)dm2_v1_asset_load_word_value(loader, DM2_GDAT_CATEGORY_FLOOR_GFX,
                                       index, field, &word);
    return word;
}

static int dm2_runtime_floor_picture_image(const DM2_V1_AssetLoader *loader,
    uint8_t index, uint8_t field, DM2_V1_QueryGdatSummaryImageReceipt *image)
{
    memset(image, 0, sizeof(*image));
    return dm2_v1_query_gdat_summary_image_receipt(loader,
        DM2_GDAT_CATEGORY_FLOOR_GFX, index, field, image) && image->accepted;
}

static int dm2_runtime_item_record_class(const DM2_V1_DungeonData *dungeon,
    uint16_t handle, uint8_t *category, uint8_t *item, int *open);

/* The things in two corners of a cell behind a gate, in the order of
 * DRAW_PUT_DOWN_ITEM (c_gui_vp.cpp:3893-4050). A gate is only looked through
 * straight ahead, so they are always in the middle column. */
static void dm2_runtime_floor_gate_items(
    const DM2_V1_AssetLoader *loader, const DM2_V1_DungeonData *dungeon,
    int map, int x, int y, int dir, int cell, int distance, int corner,
    DM2_V1_FloorPictureRender *out)
{
    int handle = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    int slot = 0;
    for (int guard = 0; guard < 256 && handle >= 0 && handle != 0xfffe;
         ++guard,
         handle = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)handle)) {
        DM2_V1_QueryGdatSummaryImageReceipt image;
        DM2_V1_StaticObjectSourcePlan plan;
        DM2_V1_SourceImageRender picture;
        uint8_t category, item;
        uint16_t offset = 0u;
        int open;
        if (((((unsigned)handle >> 14) - (unsigned)dir) & 3u) !=
                (unsigned)corner ||
            !dm2_runtime_item_record_class(dungeon, (uint16_t)handle,
                                           &category, &item, &open)) continue;
        if (out->beyond_count >= DM2_V1_FLOOR_PICTURE_BEYOND) return;
        if (!dm2_v1_viewport_static_object_source_plan(cell,
                dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(cell),
                dm2_v1_viewport_static_object_kind(category, item),
                handle >> 14, open, slot, dir, 0u, UINT32_MAX,
                &plan)) return;
        slot = (slot + 1) & 15;
        memset(&image, 0, sizeof(image));
        if (!dm2_v1_query_gdat_summary_image_receipt(loader, category, item,
                (uint8_t)plan.image_field, &image) || !image.accepted) continue;
        (void)dm2_v1_asset_load_image_offset(loader, category, 0xfe,
                                             (uint8_t)plan.image_field, &offset);
        if (dm2_runtime_place_source_picture(loader, &image, category, item,
                (uint8_t)plan.image_field, (uint16_t)plan.clip_rect_id, 0,
                plan.stretch_factor64,
                image.metadata.query_offset_x + plan.slot_x_offset +
                    (int8_t)(offset >> 8),
                image.metadata.query_offset_y + plan.slot_y_offset +
                    (int8_t)offset,
                plan.flip_mirror, distance, &picture)) {
            picture.colorkey = 10u; /* every item, c_gui_vp.cpp:2324 */
            out->beyond[out->beyond_count++] = picture;
        }
    }
}

static int dm2_runtime_cell_clouds(
    DM2_V1_RuntimeState *rt, const DM2_V1_AssetLoader *loader,
    const DM2_V1_DungeonData *dungeon, int map, int map_x, int map_y, int dir,
    int cell, int pass, int forward, DM2_V1_ViewportCloud *clouds,
    int capacity);

#define DM2_GATE_MISSILES 16

/* DM2_DRAW_FLYING_ITEM for the missiles at one of the 25 places of a cell
 * behind a gate. */
static void dm2_runtime_floor_gate_missiles(
    const DM2_V1_RuntimeVisibleMissileSnapshot *missiles, size_t count,
    int place, int cell, int distance, int dir, DM2_V1_FloorPictureRender *out)
{
    for (size_t i = 0; i < count; ++i) {
        DM2_V1_G1DirectMissileReceipt missile;
        DM2_V1_G1FlyingItemSelectorReceipt selector;
        if (missiles[i].source.view_position_5x5 != place) continue;
        if (out->beyond_count >= DM2_V1_FLOOR_PICTURE_BEYOND) return;
        if (!dm2_v1_runtime_live_missile_selector_receipt(
                missiles[i].source.object_id, &missile, &selector)) continue;
        if (dm2_v1_runtime_flying_item_picture(&missiles[i], selector.class1,
                selector.class2, selector.missile_object, cell, distance, 0,
                dir, &out->beyond[out->beyond_count]))
            out->beyond[out->beyond_count++].colorkey = 10u;
    }
}

/* Everything behind a gate, seen on the destination map.
 * c_gui_vp.cpp:4683-4725: farthest cell first, down to the one just behind
 * the gate. */
static void dm2_runtime_floor_gate_things(DM2_V1_RuntimeState *rt,
    const DM2_V1_AssetLoader *loader, const DM2_V1_DungeonData *dungeon,
    const DM2_V1_SkprojectTeleporterDetail *gate, int distance,
    DM2_V1_FloorPictureRender *out)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    static const uint8_t cell_at[5] = { 0, 3, 6, 11, 16 };   /* table1d6c19 */
    const int dir = gate->b_01 & 3;

    /* DRAW_STATIC_OBJECT draws no cell above 15. */
    for (int ahead = 3; ahead > distance; --ahead) {
        const int x = gate->b_02 + dx[dir] * (ahead - distance);
        const int y = gate->b_03 + dy[dir] * (ahead - distance);
        DM2_V1_SourceImageRender picture;
        DM2_V1_RuntimeVisibleMissileSnapshot missiles[DM2_GATE_MISSILES];
        DM2_V1_ViewportCloud clouds[8];
        DM2_V1_G1VisibleMapCell square;
        size_t missile_count = 0u;
        uint8_t pos = 0u, order[25];
        int loaded, creature, places, cloud_count;
        int16_t handle;

        if (gate->b_04 >= dungeon->level_count || x < 0 || y < 0 ||
            x >= dungeon->level_widths[gate->b_04] ||
            y >= dungeon->level_heights[gate->b_04]) continue;
        square.x = (int16_t)x;
        square.y = (int16_t)y;
        if (!dm2_v1_runtime_snapshot_visible_missile_chains(gate->b_04,
                &square, 1u, (uint8_t)dir, missiles, DM2_GATE_MISSILES,
                &missile_count)) missile_count = 0u;
        handle = dm2_v1_get_creature_at(&rt->record_pools, dungeon,
                                        gate->b_04, x, y);
        creature = handle != DM2_V1_RECORD_HANDLE_NULL &&
            dm2_runtime_creature_picture(rt, loader, handle, cell_at[ahead],
                                         ahead, dir, &picture, &pos, &loaded) &&
            picture.valid;
        /* DM2_DRAW_STATIC_OBJECT (c_gui_vp.cpp:4239-4425): at every place the
         * things that lie there, the creature, and what flies there. After a
         * creature the missiles of the seven places before it come again. */
        places = dm2_v1_viewport_static_object_display_order(cell_at[ahead],
                                                             order);
        for (int i = 0; i < places; ++i) {
            const int corner = order[i] == 6 ? 0 : order[i] == 8 ? 1 :
                order[i] == 18 ? 2 : order[i] == 16 ? 3 : -1;
            if (corner >= 0)
                dm2_runtime_floor_gate_items(loader, dungeon, gate->b_04, x, y,
                    dir, cell_at[ahead], ahead, corner, out);
            if (creature && order[i] == pos &&
                out->beyond_count < DM2_V1_FLOOR_PICTURE_BEYOND) {
                out->beyond[out->beyond_count++] = picture;
                for (int j = i < 7 ? i : i - 7; j < i; ++j)
                    dm2_runtime_floor_gate_missiles(missiles, missile_count,
                        order[j], cell_at[ahead], ahead, dir, out);
            }
            dm2_runtime_floor_gate_missiles(missiles, missile_count, order[i],
                cell_at[ahead], ahead, dir, out);
        }
        cloud_count = dm2_runtime_cell_clouds(rt, loader, dungeon, gate->b_04,
            x, y, dir, cell_at[ahead], 0, ahead, clouds,
            (int)(sizeof(clouds) / sizeof(clouds[0])));
        for (int i = 0; i < cloud_count &&
             out->beyond_count < DM2_V1_FLOOR_PICTURE_BEYOND; ++i)
            if (clouds[i].picture.valid)
                out->beyond[out->beyond_count++] = clouds[i].picture;
    }
}

/* The jambs of a doorway that is seen from the side, straight ahead or around
 * the party: SKULLWIN c_gui_vp.cpp:7015-7043 (tile kind 0x10, cell 3) and
 * :5316-5338 (the party's own tile). */
static void dm2_runtime_doorway_side_picture(
    const DM2_V1_RuntimeState *rt, const DM2_V1_AssetLoader *loader,
    const DM2_V1_DungeonData *dungeon, const DM2_V1_RecordPoolSet *pools,
    int map, int x, int y, int cell, int parity, DM2_V1_SourceImageRender *out)
{
    /* The viewport learns the map's graphics set and scene colour later. */
    const uint8_t set = (uint8_t)rt->map_graphics_style;
    const int first = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    const uint8_t *door = first < 0 ? NULL :
        dm2_v1_record_pool_address(pools, (int16_t)first);
    DM2_V1_QueryGdatSummaryImageReceipt image;
    uint16_t no_frames = 0u;
    int door_type;

    if (!door || dm2_v1_record_handle_pool((int16_t)first) != 0) return;
    door_type = (door[2] & 1u) ? dungeon->map_door_set1[map]
                               : dungeon->map_door_set0[map];
    (void)dm2_v1_asset_load_word_value(loader, DM2_GDAT_CATEGORY_DOORS,
                                       (uint8_t)door_type, 0x40, &no_frames);
    if (no_frames ||
        !dm2_v1_query_gdat_summary_image_receipt(loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, set, 6, &image) ||
        !image.accepted) return;
    if (dm2_runtime_place_source_picture(loader, &image,
            DM2_GDAT_CATEGORY_GRAPHICSSET, set, 6,
            (uint16_t)(0x8000 | (5000 + cell * 25 + 2)), -1,
            cell == 0 ? 0x40 : 0x2b, image.metadata.query_offset_x,
            image.metadata.query_offset_y, parity, cell == 0 ? 0 : 2, out))
        out->colorkey = (uint16_t)rt->gdat_scene_colorkey;
}

static void dm2_runtime_populate_floor_pictures(DM2_V1_RuntimeState *rt,
    DM2_V1_ViewportState *viewport, int party_dir, int party_x, int party_y)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    static const int8_t lateral_of[DM2_V1_FLOOR_PICTURE_CELLS] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2, 0,
        -1, 1, -2, 2, 0, -1, 1, -2, 2, -3, 3           /* table1d6afe */
    };
    static const uint8_t distance_of[DM2_V1_FLOOR_PICTURE_CELLS] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 3,
        3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4                /* table1d6b15 */
    };
    static const uint8_t field_of[DM2_V1_FLOOR_PICTURE_CELLS] = {
        0, 1, 1, 2, 3, 3, 4, 5, 5, 6, 6, 7,
        8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 9                /* table1d6c1e */
    };
    static const uint8_t near_field_of[DM2_V1_FLOOR_PICTURE_CELLS] = {
        2, 3, 3, 2, 3, 3, 2, 3, 3, 3, 3, 2,
        3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2                /* table1d6c35 */
    };
    static const uint8_t distance_stretch[5] = {
        0x60, 0x40, 0x2b, 0x1c, 0x13                   /* table1d6b71 */
    };
    const DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    const DM2_V1_SksaveMapOwner *owner;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_AssetLoader *loader;
    const int dir = party_dir & 3, map = rt ? rt->dungeon_level : -1;
    int parity;

    if (!viewport) return;
    memset(viewport->floor_pictures, 0, sizeof(viewport->floor_pictures));
    if (!rt || !rt->boot || !rt->boot->dungeon_data || !rt->record_pools_valid)
        return;
    dungeon = (const DM2_V1_DungeonData *)rt->boot->dungeon_data;
    loader = dm2_v1_boot_asset_loader(rt->boot);
    if (!loader || dungeon->square_bytes != 1) return;
    candidate = dm2_runtime_map_candidate(rt);
    owner = candidate ? &candidate->sksave_map_owner : NULL;
    parity = (int)(((int64_t)party_x + party_y + dir +
        viewport->gdat_scene_map_offset_x + viewport->gdat_scene_map_offset_y +
        viewport->gdat_scene_map_flip_seed) & 1);

    for (int cell = 0; cell < DM2_V1_FLOOR_PICTURE_CELLS; ++cell) {
        const int distance = distance_of[cell], lateral = lateral_of[cell];
        const int x = party_x + dx[dir] * distance - dy[dir] * lateral;
        const int y = party_y + dy[dir] * distance + dx[dir] * lateral;
        const int raw = dm2_v1_dungeon_c_map_get_tile_value(dungeon, map, x, y);
        const unsigned tile_class = raw < 0 ? 0u : (unsigned)raw >> 5;
        DM2_V1_FloorPictureRender *out = &viewport->floor_pictures[cell];
        DM2_V1_MagicMapTileSummaryReceipt summary;
        DM2_V1_SkprojectTeleporterDetail gate;
        DM2_V1_SkprojectGetTeleporterDetailReceipt gate_receipt;
        DM2_V1_QueryGdatSummaryImageReceipt image, behind;
        uint16_t root = DM2_THING_END_MARKER, position, colorkey, rect;
        int is_gate, flip = 0, stretch = 0x40, alignment = 0, pos = 12, frame;
        uint8_t index, field;

        if (tile_class == 4u && (cell == 0 || cell == 3) &&
            (((unsigned)raw >> 3) & 1u) == ((unsigned)dir & 1u)) {
            dm2_runtime_doorway_side_picture(rt, loader, dungeon,
                &rt->record_pools, map, x, y, cell, parity, &out->frame);
            continue;
        }
        if (!(tile_class == 1u || tile_class == 2u || tile_class == 5u ||
              (tile_class == 6u && ((unsigned)raw & 4u))) ||
            x < 0 || y < 0 || x >= dungeon->level_widths[map] ||
            y >= dungeon->level_heights[map]) continue;
        is_gate = tile_class == 5u &&
            dm2_v1_skproject_get_teleporter_detail_dungeon(dungeon,
                &rt->record_pools, map, x, y, &gate, &gate_receipt) &&
            gate_receipt.valid;
        if (distance > 3 && !is_gate) continue;
        /* A gate is only seen along its own axis, apart from the cells
         * right beside the party. */
        if (is_gate && cell != 1 && cell != 2 &&
            (gate.b_00 & 3) != dir && (gate.b_00 & 3) != ((dir + 2) & 3))
            continue;
        if (owner) {
            if (!dm2_v1_sksave_map_owner_tile_record_link(owner, map, x, y,
                                                          &root)) continue;
        } else {
            const int first = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
            if (first >= 0) root = (uint16_t)first;
        }
        if (!dm2_runtime_magic_map_floor_root_summary(dungeon, loader, owner,
                map, x, y, (uint8_t)raw, root, (uint32_t)rt->tick_count,
                &summary)) continue;
        index = (uint8_t)summary.words[5];
        frame = summary.words[5] >> 8;
        if (index == 0u || index == 0xffu) continue;
        if ((cell == 14 || cell == 15) && dm2_runtime_floor_picture_word(
                loader, index, DM2_FLOOR_WORD_NOT_FAR_SIDE)) continue;

        if (lateral >= 1) {
            flip = 1;
        } else if (lateral == 0 && !dm2_runtime_floor_picture_word(loader,
                       index, DM2_FLOOR_WORD_NO_FLIP)) {
            flip = parity ^ ((distance & 1) == 0);
        }
        colorkey = dm2_runtime_floor_picture_word(loader, index,
                                                  DM2_FLOOR_WORD_COLORKEY);
        if (!colorkey) colorkey = (uint16_t)rt->gdat_scene_colorkey;
        position = dm2_runtime_floor_picture_word(loader, index,
                                                  DM2_FLOOR_WORD_POSITION);
        if (position) {
            alignment = position >> 8;
            pos = (position & 0xff) - 1;
        }
        rect = (uint16_t)(0x8000 | (5000 + cell * 25 + pos));
        field = (uint8_t)(field_of[cell] + frame);
        if (!dm2_runtime_floor_picture_image(loader, index, field, &image)) {
            field = (uint8_t)(near_field_of[cell] + frame);
            stretch = distance_stretch[distance];
            if (!dm2_runtime_floor_picture_image(loader, index, field, &image))
                continue;
        }
        if ((cell == 1 || cell == 2) && dm2_runtime_floor_picture_word(
                loader, index, DM2_FLOOR_WORD_LARGE_BESIDE)) stretch = 0x60;

        out->gate = (uint8_t)is_gate;
        if (distance != 0 && (is_gate || dm2_runtime_floor_picture_word(
                loader, index, DM2_FLOOR_WORD_WEATHER_HOLE))) {
            /* The picture has a hole. The view behind it comes first and the
             * frame is drawn with both of its transparent colours. */
            out->frame.colorkey2 = dm2_runtime_floor_picture_word(loader,
                index, DM2_FLOOR_WORD_HOLE_KEY);
            if (lateral == 0) {
                /* The first picture's offset, scaled, is added to that of the
                 * one behind and scaled again (c_image.cpp:112-119). */
                const uint8_t inner =
                    (uint8_t)(field + DM2_FLOOR_FIELD_BEHIND_HOLE);
                int shift_x = dm2_v1_viewport_calc_stretched_size(
                    image.metadata.query_offset_x, stretch);
                const int shift_y = dm2_v1_viewport_calc_stretched_size(
                    image.metadata.query_offset_y, stretch);
                if (flip) shift_x = -shift_x;
                if (dm2_runtime_floor_picture_image(loader, index, inner,
                                                    &behind) &&
                    dm2_runtime_place_source_picture(loader, &behind,
                        DM2_GDAT_CATEGORY_FLOOR_GFX, index, inner, rect,
                        alignment, stretch,
                        behind.metadata.query_offset_x + shift_x,
                        behind.metadata.query_offset_y + shift_y, flip,
                        distance, &out->behind))
                    out->behind.colorkey = colorkey;
                if (is_gate)
                    dm2_runtime_floor_gate_things(rt, loader, dungeon,
                                                     &gate, distance, out);
            }
        }
        {
            const uint16_t hole = out->frame.colorkey2;
            /* A frame with a hole is mirrored into a buffer and mirrored again
             * on its way to the view (c_gui_vp.cpp:4740-4790 keeps the
             * blitmode of c_image.cpp:346-372). Only the offset stays
             * mirrored. */
            const int twice = flip && distance != 0 && (is_gate || hole != 0u ||
                dm2_runtime_floor_picture_word(loader, index,
                                               DM2_FLOOR_WORD_WEATHER_HOLE));
            const int shift = twice ? -dm2_v1_viewport_calc_stretched_size(
                image.metadata.query_offset_x, stretch) : 0;
            if (!dm2_runtime_place_source_picture_at(loader, &image,
                    DM2_GDAT_CATEGORY_FLOOR_GFX, index, field, rect, alignment,
                    stretch, stretch, twice ? 0 : image.metadata.query_offset_x,
                    image.metadata.query_offset_y, shift, 0,
                    twice ? 0 : flip, distance, &out->frame)) continue;
            out->frame.colorkey = colorkey;
            out->frame.colorkey2 = hole;
            /* c_gui_vp.cpp:4751-4790 */
            out->frame.key_after_light = distance != 0 && (is_gate ||
                dm2_runtime_floor_picture_word(loader, index,
                    DM2_FLOOR_WORD_WEATHER_HOLE) != 0u);
            out->weather_hole = distance != 0 &&
                dm2_runtime_floor_picture_word(loader, index,
                                               DM2_FLOOR_WORD_WEATHER_HOLE) != 0u;
        }
    }
}
