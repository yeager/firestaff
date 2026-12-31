/* Text boards on walls.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * SKULLWIN/c_gui_vp.cpp:6286-6490 DM2_DRAW_WALL_ORNATE with picture number 0,
 * readable form SKWINSPX/src/v4/skguidrw.cpp:3670-3800. */

#define DM2_TEXT_BOARD_FRONT 0xfc
#define DM2_TEXT_BOARD_SIDE 0xfd
#define DM2_TEXT_BOARD_RIGHT_SIDE 0xfe

/* The message of a DB2 record, DM2_QUERY_MESSAGE_TEXT
 * (SKULLWIN/c_querydb.cpp:1239). The caller has checked that it is visible. */
static int dm2_runtime_wall_message(const DM2_V1_RuntimeState *rt,
    const DM2_V1_AssetLoader *loader, const DM2_V1_DungeonData *dungeon,
    int16_t handle, char *out, size_t capacity)
{
    const uint8_t *record =
        dm2_v1_record_pool_address(&rt->record_pools, handle);
    const int dos_paths = rt->boot->platform == DM2_PLATFORM_PC_EN ||
                          rt->boot->platform == DM2_PLATFORM_PC_FR ||
                          rt->boot->platform == DM2_PLATFORM_PC_JEWEL;
    char text[128];
    uint16_t word;

    out[0] = '\0';
    if (!record) return 0;
    word = dm2_runtime_record_rd16(rt, record + 2);
    if (((word >> 1) & 3u) == 0u) {
        if (!dm2_v1_dungeon_decode_text(dungeon, (uint16_t)(word >> 3), text,
                                        sizeof(text))) return 0;
    } else {
        DM2_V1_GdatTextReceipt message;
        memset(&message, 0, sizeof(message));
        if (!dm2_v1_query_gdat_text_receipt(loader, 3, 0,
                (uint8_t)((word >> 3) & 0xffu), &message) ||
            !message.accepted || message.byte_count >= sizeof(text)) return 0;
        memcpy(text, message.text, (size_t)message.byte_count + 1u);
    }
    if (!dm2_v1_scroll_text_format(text, out, capacity, dos_paths)) {
        out[0] = '\0';
        return 0;
    }
    return 1;
}

static void dm2_runtime_wall_sign(DM2_V1_RuntimeState *rt,
    DM2_V1_ViewportState *viewport, const DM2_V1_AssetLoader *loader,
    const DM2_V1_DungeonData *dungeon, const DM2_ViewSquare *surface,
    int cell, int face_lateral, int16_t text_handle)
{
    static const uint8_t stretch_of[23] = {     /* table1d6b71[table1d6b15] */
        0x60, 0x60, 0x60, 0x40, 0x40, 0x40, 0x2b, 0x2b, 0x2b, 0x2b, 0x2b,
        0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13
    };
    static const uint8_t distance_of[23] = {                /* table1d6b15 */
        0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4
    };
    const ptrdiff_t outer = surface - viewport->outer_wall_ornament_squares;
    const int square = outer >= 0 && outer < DM2_V1_OUTER_WALL_ORNAMENT_COUNT
        ? DM2_SQ_COUNT + (int)outer : (int)(surface - viewport->squares);
    const uint8_t set = (uint8_t)rt->map_graphics_style;
    DM2_V1_QueryGdatSummaryImageReceipt image;
    DM2_V1_WallSignRender *sign;
    uint8_t field = DM2_TEXT_BOARD_FRONT;
    uint16_t rect;
    int flip = 0, stretch, stretch_x;

    if (!loader || cell < 0 || cell > 22 || square < 0 ||
        square >= DM2_V1_WALL_ORNAMENT_RENDER_MAX || !rt->record_pools_valid ||
        !dm2_v1_wall_ornament_rect_number(cell, face_lateral, 12u, &rect))
        return;
    sign = &viewport->wall_signs[square];
    stretch = stretch_x = stretch_of[cell];
    if (face_lateral != 0) {
        if (cell == 9 || cell == 10 || cell == 14 || cell == 15)
            stretch_x = dm2_runtime_side_stretch(loader,
                DM2_GDAT_CATEGORY_GRAPHICSSET, set, cell < 14 ? 2 : 3);
        field = DM2_TEXT_BOARD_SIDE;
        if (face_lateral > 0) {
            memset(&image, 0, sizeof(image));
            if (dm2_v1_query_gdat_summary_image_receipt(loader,
                    DM2_GDAT_CATEGORY_GRAPHICSSET, set,
                    DM2_TEXT_BOARD_RIGHT_SIDE, &image) && image.accepted)
                field = DM2_TEXT_BOARD_RIGHT_SIDE;
            else
                flip = 1;
        }
    }
    memset(&image, 0, sizeof(image));
    if (!dm2_v1_query_gdat_summary_image_receipt(loader,
            DM2_GDAT_CATEGORY_GRAPHICSSET, set, field, &image) ||
        !image.accepted ||
        !dm2_runtime_place_source_picture_at(loader, &image,
            DM2_GDAT_CATEGORY_GRAPHICSSET, set, field, rect, 0, stretch_x,
            stretch, image.metadata.query_offset_x,
            image.metadata.query_offset_y, 0, 0, flip, distance_of[cell],
            &sign->panel)) return;
    sign->panel.colorkey = (uint16_t)rt->gdat_scene_colorkey;
    sign->graphicsset = set;
    if (face_lateral == 0 && text_handle != -1)
        (void)dm2_runtime_wall_message(rt, loader, dungeon, text_handle,
                                       sign->text, sizeof(sign->text));
}
