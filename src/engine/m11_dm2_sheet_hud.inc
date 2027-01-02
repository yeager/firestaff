/*
 * m11_dm2_sheet_hud.inc - DOS character sheet details, hand icons in the
 * champion boxes and the message line at the bottom of the screen.
 *
 * Included once by m11_game_view.c.  Follows SKWINSPX/src/v4/skguidrw.cpp
 * (DRAW_ITEM_ICON 2414, DRAW_PLAYER_3STAT_TEXT 2071, REFRESH_PLAYER_STAT_DISP
 * 3073) and sktext.cpp (DISPLAY_HINT_TEXT 159).
 */

static int m11_dm2_ui_colors(const DM2_V1_BootProfile *profile,
                             uint8_t colors[16])
{
    DM2_V1_InterfacePalette palette;
    DM2_V1_InterfaceActionTable actions;
    if (!dm2_v1_boot_interface_palette((DM2_V1_BootProfile *)profile,
                                       &palette)) return 0;
    if (!dm2_v1_boot_interface_action_table((DM2_V1_BootProfile *)profile,
                                            &actions)) {
        /* The Amiga and FM Towns files have no action table: their
         * interface pictures and text use the 16 screen colours. */
        if (profile->platform != DM2_PLATFORM_AMIGA_EN &&
            profile->platform != DM2_PLATFORM_FMTOWNS_JA) return 0;
        for (int i = 0; i < 16; ++i) colors[i] = (uint8_t)i;
        return 1;
    }
    memcpy(colors, palette.palette16, 16u);
    return dm2_v1_interface_action_table_remap_palette(
        &actions, colors, 16u, 0u, -1, -1);
}

/* DRAW_STRONG_TEXT (SKULLWIN/c_gfx_str.cpp:141-161): the letters in black one
 * row down and one row down to the right, then in their own colour. */
static void m11_dm2_ui_string_passes(uint8_t *fb, int width, int height,
                                     const uint8_t *font,
                                     const uint8_t *colors, int x, int y,
                                     const char *text, int color, int first)
{
    if (dm2_v1_text_is_kana(text)) {
        for (int pass = first; pass < 3; ++pass)
            (void)m11_dm2_kana_string(fb, width, height, x + (pass == 1),
                                      y + 4 + (pass < 2), text,
                                      colors[pass < 2 ? 0 : color]);
        return;
    }
    for (int pass = first; pass < 3; ++pass)
        for (int i = 0; text[i]; ++i) {
            const uint8_t ch = (uint8_t)text[i];
            if (ch >= 128u) continue;
            for (int row = 0; row < 6; ++row) {
                const uint8_t bits = font[row * 128 + ch];
                for (int col = 0; col < 5; ++col) {
                    const int px = x + i * 6 + col + (pass == 1);
                    const int py = y + row + (pass < 2);
                    if ((bits & (0x10u >> col)) && px >= 0 && px < width &&
                        py >= 0 && py < height)
                        fb[(size_t)py * (size_t)width + (size_t)px] =
                            colors[pass < 2 ? 0 : color];
                }
            }
        }
}

static void m11_dm2_ui_string(uint8_t *fb, int width, int height,
                              const uint8_t *font, const uint8_t *colors,
                              int x, int y, const char *text, int color)
{
    m11_dm2_ui_string_passes(fb, width, height, font, colors, x, y, text,
                             color, 0);
}

/* DM2_DRAW_VP_STR (SKULLWIN/c_gfx_str.cpp) has no shadow. The panels with
 * questions and lists use it. */
static void m11_dm2_ui_flat_string(uint8_t *fb, int width, int height,
                                   const uint8_t *font, const uint8_t *colors,
                                   int x, int y, const char *text, int color)
{
    m11_dm2_ui_string_passes(fb, width, height, font, colors, x, y, text,
                             color, 2);
}

/* One picture at a RAW4 rectangle, colour 12 transparent. A frame picture is
 * placed one pixel outside the 16x16 slot (_2405_011f_RECT). */
static void m11_dm2_ui_picture(uint8_t *fb, int width, int height,
                               const DM2_V1_BootProfile *profile,
                               const DM2_V1_AssetLoader *loader,
                               int category, int index, int entry,
                               uint16_t rect_id, int frame)
{
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    DM2_V1_InterfaceRect rect;
    int16_t source_x = 0, source_y = 0;
    int image_width = 0, image_height = 0;
    uint8_t *pixels;
    memset(&summary, 0, sizeof(summary));
    if (!dm2_v1_query_gdat_summary_image_receipt(loader, category, index,
                                                 entry, &summary) ||
        !summary.accepted || summary.colors != 16u ||
        summary.metadata.bits_per_pixel != 4u) return;
    pixels = dm2_v1_asset_load_image_field(loader, category, index, entry,
                                           &image_width, &image_height,
                                           &format);
    if (!pixels) return;
    if ((format == DM2_IMG_FMT_IMG3 || format == DM2_IMG_FMT_U4) &&
        dm2_v1_boot_query_blit_rect_details(profile, rect_id,
            frame ? 16 : image_width, frame ? 16 : image_height,
            &rect, &source_x, &source_y)) {
        if (frame) {
            rect.x -= 1;
            rect.y -= 1;
            rect.w += 2;
            rect.h += 2;
            source_x = source_y = 0;
        }
        M11_Dm2ItemNote note;
        m11_dm2_note_item_before(&note, fb, width, height, category, index, entry,
                                 image_width, image_height, rect.x - source_x, rect.y - source_y);
        for (int y = 0; y < rect.h; ++y)
            for (int x = 0; x < rect.w; ++x) {
                const int sx = source_x + x, sy = source_y + y;
                const int dx = rect.x + x, dy = rect.y + y;
                uint8_t color;
                if (sx < 0 || sy < 0 || sx >= image_width ||
                    sy >= image_height || dx < 0 || dy < 0 || dx >= width ||
                    dy >= height) continue;
                color = pixels[(size_t)sy * (size_t)image_width + (size_t)sx];
                if (color < 16u && color != 12u)
                    fb[(size_t)dy * (size_t)width + (size_t)dx] =
                        summary.palette16[color];
            }
        m11_dm2_note_item_after(&note, fb);
    }
    dm2_v1_asset_free_pixels(pixels);
}

/* Frame and empty-slot outline of the first six slots. The item itself is
 * drawn by the caller. */
static void m11_dm2_ui_slot(uint8_t *fb, int width, int height,
                            const DM2_V1_BootProfile *profile,
                            const DM2_V1_AssetLoader *loader,
                            int champion, int slot, uint16_t rect_id,
                            int empty)
{
    uint8_t frame, outline;
    if (!dm2_v1_runtime_get_item_slab(champion, slot, &frame, &outline))
        return;
    m11_dm2_ui_picture(fb, width, height, profile, loader, 1, 2, frame,
                       rect_id, 1);
    if (empty)
        m11_dm2_ui_picture(fb, width, height, profile, loader,
                           DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, outline,
                           rect_id, 0);
}

/* DRAW_ITEMS_HANDS_OR_INVENTORY slots 0..7: both hands of every champion
 * whose sheet is closed. A champion on trial is left out. */
static void m11_dm2_draw_status_hands(const M11_GameViewState *state,
                                      uint8_t *fb, int width, int height)
{
    const DM2_V1_BootProfile *profile =
        (const DM2_V1_BootProfile *)state->dm2BootProfile;
    const DM2_V1_AssetLoader *loader;
    const int open = dm2_v1_runtime_get_inventory_eye_champion_index();
    const int count = dm2_v1_runtime_get_champion_count();
    if (!dm2_v1_boot_uses_pc_interface(profile) ||
        !(loader = dm2_v1_boot_asset_loader(profile))) return;
    for (int champion = 0; champion < count && champion < 4; ++champion) {
        if (champion == open || champion == dm2_v1_runtime_pending_champion())
            continue;
        for (int hand = 0; hand < 2; ++hand) {
            const uint16_t rect_id = (uint16_t)(0xd1 + champion * 2 + hand);
            DM2_V1_RuntimeInventoryIconSource item;
            const int held = dm2_v1_runtime_get_inventory_icon_source(
                (uint8_t)champion, (uint8_t)hand, &item);
            DM2_V1_RuntimeSourceHeroStateReceipt hero;
            if (!dm2_v1_runtime_get_source_hero_state((uint8_t)champion,
                                                      &hero) ||
                hero.cur_hp == 0) continue;
            m11_dm2_ui_slot(fb, width, height, profile, loader, champion,
                            hand, rect_id, !held);
            if (held)
                m11_dm2_ui_picture(fb, width, height, profile, loader,
                                   item.category, item.item_type,
                                   item.image_field, rect_id, 0);
        }
    }
}

/* Health, stamina, mana and load on the sheet, plus the frames round the
 * mouth and eye. */
static void m11_dm2_draw_sheet_text(const DM2_V1_BootProfile *profile,
                                    const DM2_V1_AssetLoader *loader,
                                    uint8_t *page, int width, int height)
{
    const int champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    int v[6];
    DM2_V1_GdatTextReceipt line;
    const uint8_t *font = NULL;
    uint8_t colors[16], fields[2];
    uint32_t font_hash = 0u;
    char text[4][64];
    int text_colors[4] = { 13, 13, 13, 13 };
    int load = 0, max = 0, color_max = 0;
    size_t n = 0u;
    if (!dm2_v1_boot_uses_pc_interface(profile) || champion < 0 || champion >= 4 ||
        !dm2_v1_runtime_get_hero_vitals(champion, v) ||
        !m11_dm2_ui_colors(profile, colors) ||
        !dm2_v1_boot_interface_font_table((DM2_V1_BootProfile *)profile,
                                          &font, &font_hash) || !font) return;
    snprintf(text[0], sizeof(text[0]), "%3d/%3d", v[0], v[1]);
    snprintf(text[1], sizeof(text[1]), "%3d/%3d", v[2] / 10, v[3] / 10);
    snprintf(text[2], sizeof(text[2]), "%3d/%3d", v[4], v[5]);
    text[3][0] = '\0';
    memset(&line, 0, sizeof(line));
    if (dm2_v1_runtime_get_hero_load(champion, &load, &max,
                                     &color_max) &&
        dm2_v1_query_gdat_text_receipt(loader,
            DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x2a, &line) &&
        line.accepted) {
        /* FORMAT_SKSTR codes 12, 13 and 14: load, its tenths and the limit. */
        for (const char *p = (const char *)line.text;
             *p && n + 8u < sizeof(text[3]); ++p) {
            if (*p != 1) {
                text[3][n++] = *p;
                continue;
            }
            if (!*++p) break;
            if (*p - 32 >= 12 && *p - 32 <= 14)
                n += (size_t)snprintf(text[3] + n, sizeof(text[3]) - n, "%d",
                    *p - 32 == 12 ? load / 10 : *p - 32 == 13 ? load % 10
                                                              : max / 10);
        }
        text[3][n] = '\0';
        text_colors[3] = load > color_max ? 8
            : load * 8 > color_max * 5 ? 11 : 13;
    }
    for (int i = 0; i < 4; ++i) {
        DM2_V1_InterfaceRect rect;
        int text_width, text_height;
        dm2_v1_text_size(text[i], &text_width, &text_height);
        if (text_width > 0 && dm2_v1_boot_query_blit_rect_for_dimensions(
                (DM2_V1_BootProfile *)profile,
                (uint16_t)(i < 3 ? 0x226 + i : 0x22b), text_width, text_height,
                &rect))
            m11_dm2_ui_string(page, width, height, font, colors, rect.x,
                              rect.y + rect.h - 5, text[i], text_colors[i]);
    }
    if (dm2_v1_runtime_get_status_indicator_fields(&fields[0], &fields[1]))
        for (int i = 0; i < 2; ++i)
            m11_dm2_ui_picture(page, width, height, profile, loader, 1, 2,
                               fields[i], (uint16_t)(0x221 + i), 1);
}

/* Collect the sentences the runtime has queued. In Japanese a line feed
 * starts a new line and removes the old one. */
static void m11_dm2_pull_hint_text(M11_GameViewState *state)
{
    char text[sizeof(state->dm2HintText)];
    int color = 15;
    while (dm2_v1_runtime_take_hint_text(text, sizeof(text), &color)) {
        const char *start = text;
        if (!dm2_v1_text_is_kana(text)) {
            dm2_v1_message_log_add(&state->dm2MessageLog, text, color,
                                   state->dm2State.tick_count);
            state->dm2HintText[0] = '\0';
            continue;
        }
        size_t end = strlen(text), used;
        while (end > 0u && text[end - 1u] == '\n') text[--end] = '\0';
        if (strchr(text, '\n')) {
            start = strrchr(text, '\n') + 1;
            state->dm2HintText[0] = '\0';
        }
        if (!*start) continue;
        used = strlen(state->dm2HintText);
        if (state->dm2HintColor != color ||
            used + strlen(start) + 1u > sizeof(state->dm2HintText)) used = 0u;
        snprintf(state->dm2HintText + used, sizeof(state->dm2HintText) - used,
                 "%s", start);
        state->dm2HintColor = color;
        /* sktext.cpp:155: the line stays for 70 game ticks. */
        state->dm2HintUntilTick = state->dm2State.tick_count + 70;
    }
}

/* The three message lines at y 180..199 (RAW4 rectangle 15). */
static void m11_dm2_draw_message_lines(const M11_GameViewState *state,
                                       uint8_t *fb, int width, int height)
{
    const DM2_V1_BootProfile *profile =
        (const DM2_V1_BootProfile *)state->dm2BootProfile;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    uint8_t colors[16];
    if (!dm2_v1_boot_uses_pc_interface(profile) || height < 200 ||
        !m11_dm2_ui_colors(profile, colors) ||
        !dm2_v1_boot_interface_font_table((DM2_V1_BootProfile *)profile,
                                          &font, &font_hash) || !font) return;
    for (int i = 0; i < DM2_V1_MESSAGE_LINES; ++i) {
        const DM2_V1_MessageLine *line = dm2_v1_message_log_line(
            &state->dm2MessageLog, i, state->dm2State.tick_count);
        const int y = 180 + i * DM2_V1_MESSAGE_LINE_HEIGHT;
        for (int j = 0; line && j < line->piece_count; ++j) {
            const DM2_V1_MessagePiece *piece = &line->pieces[j];
            const int length = (int)strlen(piece->text);
            /* DRAW_STRING fills the 6x6 box of every letter with black. */
            for (int py = y; py < y + 6 && py < height; ++py)
                for (int px = piece->x;
                     px < piece->x + 6 * length && px < width; ++px)
                    fb[(size_t)py * (size_t)width + (size_t)px] = colors[0];
            m11_dm2_ui_string(fb, width, height, font, colors, piece->x, y,
                              piece->text, piece->color & 15);
        }
    }
}

static void m11_draw_dm2_panel_string(
    uint8_t *framebuffer, int width, int height, const uint8_t *font,
    const uint8_t *palette, int x, int baseline, const char *text, int color);

/* DM2_events_38c8_0002 (SKULLWIN/c_events.cpp:328-352) darkens the movement
 * arrows (RECT 9) and the panel above them (RECT 11) with a chequer pattern
 * while neither can be used: asleep, paused, in the save menu and while a
 * champion is on trial. */
static void m11_dm2_darken_panels(const DM2_V1_BootProfile *profile,
                                  uint8_t *fb, int width, int height,
                                  uint8_t black, int arrows, int panel_above)
{
    for (int i = 0; i < 2; ++i) {
        DM2_V1_BootExpandedRectReceipt panel;
        if (!(i ? panel_above : arrows) ||
            !dm2_v1_boot_query_expanded_rect_receipt(profile, i ? 11u : 9u,
                                                     &panel) || !panel.valid)
            continue;
        m11_modern_page_note_dimming(fb, width, height, i, panel.rect.x, panel.rect.y,
                                     panel.rect.w, panel.rect.h);
        for (int y = panel.rect.y; y < panel.rect.y + panel.rect.h; ++y)
            for (int x = panel.rect.x; x < panel.rect.x + panel.rect.w; ++x)
                if (x >= 0 && x < width && y >= 0 && y < height &&
                    ((x ^ y) & 1) == 0)
                    fb[(size_t)y * (size_t)width + (size_t)x] = black;
    }
}

/* The movement arrows are dark while a sheet is open, and with them the panel
 * above while the save menu asks. */
static void m11_dm2_darken_arrows(const M11_GameViewState *state,
                                  uint8_t *fb, int width, int height)
{
    const DM2_V1_BootProfile *profile =
        (const DM2_V1_BootProfile *)state->dm2BootProfile;
    uint8_t colors[16];
    if ((state->inventoryPanelActive || state->dm2SaveMenuActive) &&
        m11_dm2_ui_colors(profile, colors))
        m11_dm2_darken_panels(profile, fb, width, height, colors[0], 1,
                              state->dm2SaveMenuActive ||
                                  state->dm2NameEditActive ||
                                  dm2_v1_runtime_pending_champion() >= 0);
}

/* Asleep the view is black with one line of text (DM2_DRAW_WAKE_UP_TEXT,
 * SKULLWIN/c_gui_draw.cpp:147-166).  A paused game looks the same with GAME
 * PAUSED (SKULLWIN/c_input.cpp:421-434: text 0x12, rectangle 6, colour 4). */
static void m11_dm2_draw_sleep_screen(const M11_GameViewState *state,
                                      uint8_t *fb, int width, int height)
{
    const DM2_V1_BootProfile *profile =
        (const DM2_V1_BootProfile *)state->dm2BootProfile;
    DM2_V1_GdatTextReceipt line;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    uint8_t colors[16];
    int text_width = 0;
    if ((!dm2_v1_runtime_is_sleeping() && !state->dm2GameFrozen) ||
        height < 200 ||
        !m11_dm2_ui_colors(profile, colors)) return;
    m11_fill_rect(fb, width, height, 0, 40, 224, 136, colors[0]);
    m11_dm2_darken_panels(profile, fb, width, height, colors[0], 1, 1);
    memset(&line, 0, sizeof(line));
    if (!dm2_v1_boot_interface_font_table((DM2_V1_BootProfile *)profile,
                                          &font, &font_hash) || !font ||
        !dm2_v1_query_gdat_text_receipt(
            dm2_v1_boot_asset_loader((DM2_V1_BootProfile *)profile),
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
            state->dm2GameFrozen ? 0x12 : 0x11, &line) ||
        !line.accepted) return;
    dm2_v1_text_size((const char *)line.text, &text_width, NULL);
    m11_draw_dm2_panel_string(fb, width, height, font, colors,
                              112 - (text_width + 1) / 2, 109,
                              (const char *)line.text, 4);
}

/* Japanese in the same black strip, one row of letters. */
static void m11_dm2_draw_hint_text(const M11_GameViewState *state,
                                   uint8_t *fb, int width, int height)
{
    const DM2_V1_BootProfile *profile =
        (const DM2_V1_BootProfile *)state->dm2BootProfile;
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    uint8_t colors[16];
    char line[128];
    const char *p = state->dm2HintText;
    if (!*p || state->dm2State.tick_count >= state->dm2HintUntilTick ||
        !dm2_v1_boot_uses_pc_interface(profile) || height < 200 ||
        !m11_dm2_ui_colors(profile, colors) ||
        !dm2_v1_boot_interface_font_table((DM2_V1_BootProfile *)profile,
                                          &font, &font_hash) || !font) return;
    /* The last row that fills the strip. */
    line[0] = '\0';
    while (*p) {
        const int n = dm2_v1_kana_row(p, 320, line, sizeof(line));
        if (n <= 0) break;
        p += n;
    }
    for (int y = 180; y < 200; ++y)
        memset(fb + (size_t)y * (size_t)width, colors[0],
               (size_t)(width < 320 ? width : 320));
    m11_dm2_ui_string(fb, width, height, font, colors, 0, 193, line,
                      state->dm2HintColor & 15);
}
