/* Thrown and shot items, and spells in flight.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * SKULLWIN/c_gui_vp.cpp:3458 DM2_DRAW_FLYING_ITEM, :2078 DM2_DRAW_ITEM;
 * c_querydb.cpp:3735 DM2_query_48ae_011a. */

static int dm2_runtime_item_picture_exists(const DM2_V1_AssetLoader *loader,
    uint8_t category, uint8_t item, uint8_t field,
    DM2_V1_QueryGdatSummaryImageReceipt *image)
{
    return dm2_v1_query_gdat_summary_image_receipt(loader, category, item,
                                                   field, image) &&
        image->accepted;
}

/* The picture of a missile in a cell of the view. An item with pictures of
 * its own for the flight uses them, any other is drawn as it lies on the
 * floor. Both are lifted 92 pixels above the floor at full size. */
int dm2_v1_runtime_flying_item_picture(
    const DM2_V1_RuntimeVisibleMissileSnapshot *live,
    uint8_t category, uint8_t item, uint16_t object, int cell, int distance,
    int lateral, int party_dir, DM2_V1_SourceImageRender *render)
{
    static const uint8_t stretch_table[17] = {
        0x60, 0x57, 0x4e, 0x47, 0x40, 0x3a, 0x34, 0x2f, 0x2b,
        0x27, 0x23, 0x1f, 0x1c, 0x1a, 0x17, 0x15, 0x13
    };
    enum { LIFT = -0x5c };
    const DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_QueryGdatSummaryImageReceipt image, other;
    const int spell = category == 0x0du;
    int pos, dir5, frame_class, field, flip = 0, base, scale;
    uint16_t rect_id, mask = 3u;

    if (!render) return 0;
    memset(render, 0, sizeof(*render));
    if (!live || cell < 0 || cell > 15 || !rt->boot ||
        !(loader = dm2_v1_boot_asset_loader(rt->boot))) return 0;
    pos = live->source.view_position_5x5;
    if (pos > 24) return 0;
    dir5 = dm2_v1_viewport_dir_from_5x5_pos((uint8_t)pos);
    if (dir5 < 0 || (distance == 0 && dir5 >= 2)) return 0;
    rect_id = (uint16_t)(0x8000u | (5000 + cell * 25 + pos));

    if (!dm2_runtime_item_picture_exists(loader, category, item, 8u, &image)) {
        /* DRAW_ITEM(object, cell, 0, -92, -1, NULL, 1, 0, 0) */
        const int row = 4 - pos / 5;
        const int chest = category == 0x14u && item < 8u;
        uint16_t offset = 0u;
        uint8_t kind, number;
        int open = 0;

        if (spell || (distance == 0 && row < 2)) return 0;
        if (chest)
            (void)dm2_runtime_item_record_class(
                (const DM2_V1_DungeonData *)rt->boot->dungeon_data, object,
                &kind, &number, &open);
        field = open ? 4 : 0;
        if (lateral == 0) {
            if (pos % 5 == 2 && dm2_runtime_item_picture_exists(loader,
                    category, item, (uint8_t)(field + 1), &other))
                ++field;
            else if (chest && pos % 5 > 2)
                flip = 1;
        } else if (chest && lateral == 1) {
            flip = 1;
        }
        if (!dm2_runtime_item_picture_exists(loader, category, item,
                                             (uint8_t)field, &image)) return 0;
        (void)dm2_v1_asset_load_image_offset(loader, category, 0xfe,
                                             (uint8_t)field, &offset);
        return dm2_runtime_place_source_picture(loader, &image, category, item,
            (uint8_t)field, rect_id, 0, stretch_table[1 + 4 * distance + row],
            image.metadata.query_offset_x + (int8_t)(offset >> 8),
            image.metadata.query_offset_y + LIFT + (int8_t)offset, flip,
            distance, render);
    }

    if (!dm2_runtime_item_picture_exists(loader, category, item, 12u, &other))
        frame_class = 3;
    else if (dm2_runtime_item_picture_exists(loader, category, item, 10u,
                                             &other))
        frame_class = 1;
    else
        frame_class = dm2_runtime_item_picture_exists(loader, category, item,
                                                      9u, &other) ? 0 : 2;
    /* A missile whose clock is not known has no direction. */
    if (frame_class != 3 && !live->timer_valid) return 0;
    field = dm2_v1_viewport_flying_item_image_field(frame_class,
        live->timer.direction, party_dir, live->source.x, live->source.y,
        lateral, dir5, spell, &flip);
    if (field < 0 || !dm2_runtime_item_picture_exists(loader, category, item,
                                                      (uint8_t)field, &image))
        return 0;
    if (spell) {
        mask = 0u;
        (void)dm2_v1_asset_load_word_value(loader, category, item, 1, &mask);
    }
    flip &= mask;
    if (distance == 0 &&
        (!spell || live->source.energy_remaining == 0xffu)) {
        base = scale = 0x40;
    } else {
        base = scale = dm2_v1_viewport_flying_item_scale64(distance, dir5);
        if (base <= 0) return 0;
        if (spell) {
            int energy = live->source.energy_remaining;
            if (object == 0xff82u) energy = energy / 2 + 0x80;
            scale = dm2_v1_viewport_calc_stretched_size(
                (energy * 128 / 255 + 1) >> 1, base);
            if (scale < 8) scale = 8;
        }
    }
    return dm2_runtime_place_source_picture_at(loader, &image, category, item,
        (uint8_t)field, rect_id, 0, scale, scale,
        image.metadata.query_offset_x, image.metadata.query_offset_y, 0,
        dm2_v1_viewport_calc_stretched_size(LIFT, base), flip, distance,
        render);
}
