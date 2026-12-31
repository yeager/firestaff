/* Creature pictures in the 3D view.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * SKULLWIN/c_querydb.cpp:3938 DM2_QUERY_CREATURE_PICST, :2990 DM2_query_4DA3,
 * :2381 DM2_QUERY_TEMP_PICST; c_gui_vp.cpp:4204 (draw the creature of a cell). */

/* Places a picture at a scale of stretch/64 in a RAW4 rectangle and clips it.
 * stretch_x is given for a wall seen at the edge of the view, which is wider.
 * x and y are the picture offsets before scaling; alignment -1 is the one of
 * the rectangle. */
static int dm2_runtime_place_source_picture_at(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_QueryGdatSummaryImageReceipt *image,
    uint8_t category, uint8_t index, uint8_t field, uint16_t rect_id,
    int alignment, int stretch_x, int stretch, int x, int y, int shift_x, int shift_y,
    int flip, int distance, DM2_V1_SourceImageRender *render)
{
    DM2_V1_WallOrnamentBlitRect blit;
    const int width =
        ((int)image->metadata.width * stretch_x + (stretch_x >> 1)) >> 6;
    const int height =
        ((int)image->metadata.height * stretch + (stretch >> 1)) >> 6;
    int x0, y0, x1, y1;

    memset(render, 0, sizeof(*render));
    x = dm2_v1_viewport_calc_stretched_size(x, stretch_x);
    y = dm2_v1_viewport_calc_stretched_size(y, stretch);
    if (flip & 1) x = -x;
    x += shift_x;
    y += shift_y;
    if (width <= 0 || height <= 0 ||
        dm2_v1_wall_ornament_query_loaded_blit_rect_with_offset_status(
            loader, rect_id, alignment, width, height, x, y, &blit) !=
            DM2_V1_WALL_BLIT_VISIBLE) return 0;
    x0 = blit.source_x * image->metadata.width / width;
    y0 = blit.source_y * image->metadata.height / height;
    x1 = ((blit.source_x + blit.source_width) * image->metadata.width +
          width - 1) / width;
    y1 = ((blit.source_y + blit.source_height) * image->metadata.height +
          height - 1) / height;
    if (x0 < 0 || y0 < 0 || x1 > image->metadata.width ||
        y1 > image->metadata.height || x1 <= x0 || y1 <= y0) return 0;
    if (flip & 1) {
        const int mirrored = image->metadata.width - x1;
        x1 = image->metadata.width - x0;
        x0 = mirrored;
    }
    if (flip & 2) {
        const int mirrored = image->metadata.height - y1;
        y1 = image->metadata.height - y0;
        y0 = mirrored;
    }
    render->category = category;
    render->index = index;
    render->field = field;
    render->mirror_flip = (uint8_t)flip;
    render->width = image->metadata.width;
    render->height = image->metadata.height;
    render->summary_hash = image->receipt_hash;
    render->palette_hash = image->palette_hash;
    render->light_distance = (uint8_t)(distance + 1);
    render->dst_rect = (DM2_V1_ViewportRect){
        blit.destination_x, blit.destination_y,
        blit.destination_width, blit.destination_height };
    render->src_rect = (DM2_V1_ViewportRect){ x0, y0, x1 - x0, y1 - y0 };
    render->stretch = (DM2_V1_ViewportRect){
        blit.source_x, blit.source_y, width, height };
    render->valid = 1u;
    return 1;
}

static int dm2_runtime_place_source_picture(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_QueryGdatSummaryImageReceipt *image,
    uint8_t category, uint8_t index, uint8_t field, uint16_t rect_id,
    int alignment, int stretch, int x, int y, int flip, int distance,
    DM2_V1_SourceImageRender *render)
{
    return dm2_runtime_place_source_picture_at(loader, image, category, index,
        field, rect_id, alignment, stretch, stretch, x, y, 0, 0, flip, distance, render);
}

/* DM2_QUERY_CREATURE_PICST. Returns 1 when the animation data of the type was
 * found; the picture itself may still be outside the view (valid 0). */
static int dm2_runtime_creature_picture(
    DM2_V1_RuntimeState *rt, const DM2_V1_AssetLoader *loader,
    int16_t handle, int cell, int distance, int party_dir,
    DM2_V1_SourceImageRender *out, uint8_t *out_pos, int *out_loaded)
{
    static const uint8_t distance_stretch[5] = {
        0x60, 0x40, 0x2b, 0x1c, 0x13                 /* table1d6b71 */
    };
    static const int8_t shake[8] = { 0, 1, 2, 3, 0, -3, -2, -1 };
    const uint8_t *record =
        dm2_v1_record_pool_address(&rt->record_pools, handle);
    const DM2_AIDefinition *ai;
    const uint8_t *slot = NULL, *sequence, *scales;
    DM2_V1_QueryGdatSummaryImageReceipt image;
    size_t sequence_size = 0u, scales_size = 0u;
    uint8_t now[8], place[8], type, field;
    uint16_t step, info, flags = 0u, colorkey = 0u;
    int facing, stretch, flip = 0, turned = 0, x = 0, y = 0, pos;

    memset(out, 0, sizeof(*out));
    *out_loaded = 0;
    if (!record || distance < 0 || distance > 4) return 0;
    type = record[4];
    ai = dm2_v1_creature_ai_spec(type);
    if (!ai) return 0;
    if (rt->caii_ready && rt->caii.valid && record[5] != 0xffu &&
        record[5] < rt->caii.capacity)
        slot = rt->caii.slots + (size_t)record[5] * DM2_V1_CAII_SLOT_SIZE;
    /* DM2_query_1c9a_02c3: a static creature keeps its frame in the record. */
    if (ai->w0AIFlags & DM2_AIFLAG_STATIC) {
        step = dm2_runtime_record_rd16(rt, record + 8);
        info = dm2_runtime_record_rd16(rt, record + 10);
    } else {
        if (!slot) return 0;
        step = (uint16_t)(slot[8] | (slot[9] << 8));
        info = (uint16_t)(slot[10] | (slot[11] << 8));
    }
    sequence = dm2_v1_asset_load_typed_sized(loader,
        DM2_GDAT_CATEGORY_CREATURES, type, DM2_GDAT_ENTRY_TYPE_RAW7,
        DM2_GDAT_CREATURE_ANIM_FRAME_SEQUENCE, &sequence_size);
    scales = dm2_v1_asset_load_typed_sized(loader,
        DM2_GDAT_CATEGORY_CREATURES, type, DM2_GDAT_ENTRY_TYPE_RAW7, 0xfe,
        &scales_size);
    if (!sequence || !scales ||
        !dm2_v1_skproject_query_4da3(type, step, &info,
            (uint32_t)rt->tick_count, sequence, (uint32_t)sequence_size, now,
            NULL)) return 0;
    if (slot) flags = slot[7];
    facing = (ai->w0AIFlags & 4u) ? 2
        : (party_dir - ((dm2_runtime_record_rd16(rt, record + 14) >> 8) & 3)) &
              3;

#define DM2_CREATURE_HAS(f) \
    (dm2_v1_query_gdat_summary_image_receipt( \
         loader, DM2_GDAT_CATEGORY_CREATURES, type, (uint8_t)(f), &image) && \
     image.accepted)
    field = now[facing];
    if (DM2_CREATURE_HAS(field)) {
        const int mirror = (now[7] >> (2 * (3 - facing))) & 3;
        flip = (mirror & 1) != 0 || ((flags & 0x40u) && (mirror & 2));
    } else {
        /* The picture from the other side, mirrored for a side view. */
        flip = turned = facing & 1;
        field = now[(facing + 2) & 3];
        if (!DM2_CREATURE_HAS(field)) {
            flip = 0;
            field = now[2];
            if (!DM2_CREATURE_HAS(field)) {
                const int before = flip;
                flip = 0;
                field = (uint8_t)(facing + 0xfa);
                if (!DM2_CREATURE_HAS(field)) {
                    const uint8_t other = (uint8_t)(((facing + 2) & 3) + 0xfa);
                    if ((facing & 1) && DM2_CREATURE_HAS(other)) {
                        flip = turned = 1;
                        field = other;
                    } else {
                        field = 0xfcu;
                        flip = before;
                        if (!DM2_CREATURE_HAS(field)) return 0;
                    }
                }
                if (flip != before) turned = 1;
            }
        }
    }
#undef DM2_CREATURE_HAS

    memcpy(place, now, sizeof(place));
    if (slot && slot[0x1a] == 0x13u) {
        /* A dying creature stays where its last step ended. */
        uint16_t last = (uint16_t)(slot[16] | (slot[17] << 8));
        if (dm2_v1_skproject_query_4da3(type,
                (uint16_t)(slot[14] | (slot[15] << 8)), &last,
                (uint32_t)rt->tick_count, sequence, (uint32_t)sequence_size,
                place, NULL)) now[5] = place[5];
        else memcpy(place, now, sizeof(place));
    }
    if ((size_t)now[5] * 4u + 4u > scales_size) return 0;
    stretch = dm2_v1_viewport_calc_stretched_size(
        scales[(size_t)now[5] * 4u + (size_t)facing],
        distance_stretch[distance]);
    pos = dm2_v1_viewport_rotate_5x5_pos(place[4], facing);
    if (pos < 0 || pos > 24) return 0;
    *out_pos = (uint8_t)pos;
    if (place[6] != 0u) {
        const int amount = (int8_t)place[6];
        const int along = facing == 0 ? -7 : facing == 2 ? 7 : 0;
        const int across = (facing & 1) ? (turned ? 0x40 : -0x40) : 0;
        x = dm2_v1_viewport_calc_stretched_size(across, amount);
        y = dm2_v1_viewport_calc_stretched_size(along, amount);
    }
    x += image.metadata.query_offset_x + shake[flags & 7u];
    y += image.metadata.query_offset_y + shake[(flags >> 3) & 7u];
    *out_loaded = 1;
    (void)dm2_v1_asset_load_word_value(loader, DM2_GDAT_CATEGORY_CREATURES,
                                       type, 4u, &colorkey);
    if (dm2_runtime_place_source_picture(loader, &image,
            DM2_GDAT_CATEGORY_CREATURES, type, field,
            (uint16_t)(0x8000u | (5000 + cell * 25 + pos)), -1, stretch, x, y,
            flip, distance, out))
        out->colorkey = colorkey ? colorkey : 4u;
    return 1;
}

/* The picture marks every living creature it shows with bit 1 of record word
 * 10; the creature's next thoughts read and clear it (c_gui_vp.cpp:4209). */
static void dm2_runtime_creature_seen(DM2_V1_RuntimeState *rt, int16_t handle)
{
    uint8_t *record = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                     handle);
    uint8_t *raw;
    uint16_t ai_flags = 0u;
    if (!record || !dm2_v1_creature_ai_spec_flags((int)record[4], &ai_flags) ||
        (ai_flags & 1u) != 0u)
        return;
    dm2_runtime_record_wr16(rt, record + 10, (uint16_t)(
        dm2_runtime_record_rd16(rt, record + 10) | 2u));
    raw = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        (DM2_V1_DungeonData *)rt->boot->dungeon_data, (uint16_t)handle, NULL,
        NULL, NULL);
    if (raw) memcpy(raw + 10, record + 10, 2u);
}

/* DM2_DRAW_STATIC_OBJECT draws the creature of every view cell up to three
 * tiles ahead, indoors and outdoors alike. DM2_DRAW_DUNGEON_TILES draws those
 * four tiles ahead (cells 16..20) itself, on open squares and in doorways
 * (SKULLWIN c_gui_vp.cpp:7101-7156). */
static void dm2_runtime_populate_creatures(
    DM2_V1_RuntimeState *rt, DM2_V1_ViewportState *viewport,
    int party_dir, int party_x, int party_y)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    const DM2_V1_G1CreatureMapChipRuntimeReceipt *receipt;
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_DungeonData *dungeon;
    const int dir = party_dir & 3, right = (party_dir + 1) & 3;

    if (!rt || !viewport) return;
    memset(&rt->g1_creature_v5_runtime, 0,
           sizeof(rt->g1_creature_v5_runtime));
    receipt = &rt->g1_creature_map_chip_runtime;
    if (receipt->valid && receipt->map == rt->dungeon_level) {
        rt->g1_creature_v5_runtime.valid = 1;
        rt->g1_creature_v5_runtime.map = rt->dungeon_level;
    }
    if (!rt->boot || !rt->boot->dungeon_data || !rt->record_pools_valid) return;
    loader = dm2_v1_boot_asset_loader(rt->boot);
    dungeon = (const DM2_V1_DungeonData *)rt->boot->dungeon_data;
    if (!loader) return;

    for (int forward = 4; forward >= 0; --forward) {
        for (int lateral = -2; lateral <= 2; ++lateral) {
            const int map_x = party_x + dx[dir] * forward + dx[right] * lateral;
            const int map_y = party_y + dy[dir] * forward + dy[right] * lateral;
            const DM2_V1_G1CreatureMapChipMaterial *material = NULL;
            const uint8_t *record;
            DM2_CreatureSprite *sprite;
            DM2_V1_SourceImageRender picture;
            DM2_V1_ViewportSpritePlacement placement;
            uint8_t pos = 12u;
            int cell, pass, loaded, found;
            int16_t handle;

            if (!dm2_v1_viewport_static_object_cell_for_map(
                    map_x, map_y, party_dir, party_x, party_y, &cell, &pass) ||
                cell < 1 || cell > 20 ||
                viewport->creature_count >= DM2_MAX_CREATURES_PER_SQ) continue;
            if (cell >= 16) {
                const int tile = dm2_v1_dungeon_c_map_get_tile_value(
                    dungeon, rt->dungeon_level, map_x, map_y);
                if (tile < 0 || (tile >> 5) == 3 || (tile >> 5) == 7)
                    continue;
            }
            handle = dm2_v1_get_creature_at(&rt->record_pools, dungeon,
                                            rt->dungeon_level, map_x, map_y);
            if (handle == DM2_V1_RECORD_HANDLE_NULL ||
                !(record = dm2_v1_record_pool_address(&rt->record_pools,
                                                      handle))) continue;
            found = dm2_runtime_creature_picture(rt, loader, handle, cell,
                forward, party_dir, &picture, &pos, &loaded);
            if (found) dm2_runtime_creature_seen(rt, handle);
            if (found && !picture.valid) continue; /* outside its rectangle */
            for (int i = 0; receipt->valid && receipt->map == rt->dungeon_level &&
                     i < receipt->material_count; ++i)
                if (receipt->materials[i].x == map_x &&
                    receipt->materials[i].y == map_y)
                    material = &receipt->materials[i];
            memset(&placement, 0, sizeof(placement));
            if (!dm2_v1_viewport_project_map_to_sprite(map_x, map_y, party_dir,
                    party_x, party_y, &placement) && !found) continue;
            if (material) {
                const int before = viewport->creature_count;
                dm2_runtime_append_creature_sprite(viewport, material,
                    placement.screen_x, placement.screen_y, placement.depth);
                if (viewport->creature_count == before) continue;
                sprite = &viewport->creatures[before];
            } else {
                if (!found) continue;
                sprite = &viewport->creatures[viewport->creature_count++];
                memset(sprite, 0, sizeof(*sprite));
                sprite->creature_type = record[4];
                sprite->source_kind = 2;
                sprite->object_id = (uint16_t)handle;
                sprite->map_x = (int16_t)map_x;
                sprite->map_y = (int16_t)map_y;
                sprite->source_material_proven = 1u;
                sprite->source_material_hash = picture.summary_hash;
                sprite->source_info_slot = record[5];
                sprite->health_pct = 100u;
                sprite->direction = (uint8_t)(
                    (dm2_runtime_record_rd16(rt, record + 14) >> 8) & 3u);
                sprite->depth = (int16_t)placement.depth;
                sprite->screen_x = (int16_t)placement.screen_x;
                sprite->screen_y = (int16_t)placement.screen_y;
            }
            if (rt->caii_ready && rt->caii.valid && record[5] != 0xffu &&
                record[5] < rt->caii.capacity)
                sprite->source_command = rt->caii.slots[
                    (size_t)record[5] * DM2_V1_CAII_SLOT_SIZE + 0x1au];
            if (!found) continue;
            sprite->picture = picture;
            sprite->depth = (int16_t)(forward - 1);
            sprite->source_occupancy_5x5_valid = 1u;
            sprite->source_occupancy_5x5 = pos;
        }
    }
}
