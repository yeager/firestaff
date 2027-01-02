/*
 * dm2_v1_viewport_action_panel.inc - the commands of a hand and the runes.
 *
 * Included once by dm2_v1_viewport_renderer.c.  DOS program:
 * SKULLWIN/c_gui_draw.cpp DM2_guidraw_29ee_00a3 (black panel, rectangle 11),
 * DM2_DRAW_CMD_SLOT, DM2_DRAW_SPELL_PANEL, DM2_DRAW_SPELL_TO_BE_CAST and
 * DM2_DRAW_PLAYER_ATTACK_DIR; readable: SKWINSPX/src/v4/skguidrw.cpp:673-793.
 */

void dm2_v1_viewport_set_action_panel(DM2_V1_ViewportState *s,
                                      const DM2_V1_ViewportActionPanel *panel)
{
    if (!s) return;
    if (panel) s->action_panel = *panel;
    else memset(&s->action_panel, 0, sizeof(s->action_panel));
    s->dirty = 1;
}

/* DRAW_SIMPLE_STR: one pass, the rest of the cell stays as it is. */
static int dm2_v1_render_action_rune(DM2_V1_ViewportState *s,
                                     uint16_t rect_id, uint8_t rune)
{
    const uint8_t color = dm2_v1_hud_text_palette_color(s, DM2_COL_BLACK);
    DM2_V1_InterfaceRect rect;
    if (rune >= 128u || !s->gdat_interface_font_rows ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            (const DM2_V1_BootProfile *)s->asset_profile, rect_id, 5, 5,
            &rect))
        return 0;
    for (int row = 0; row < 6; ++row) {
        const uint8_t bits = s->gdat_interface_font_rows[row * 128 + rune];
        for (int col = 0; col < 5; ++col)
            if (bits & (0x10u >> col)) {
                DM2_V1_ViewportRect pixel = { rect.x + col, rect.y + row, 1,
                                              1 };
                dm2_v1_fill_rect(s, &pixel, color);
            }
    }
    return 1;
}

/* DRAW_PLAYER_ATTACK_DIR: the tile and the champion's figure on it. */
static int dm2_v1_render_action_direction(DM2_V1_ViewportState *s, int hero,
    const DM2_V1_InterfaceRect *clip, uint32_t *hash)
{
    const DM2_V1_HudChampionState *who = &s->hud_party.champions[hero];
    const DM2_V1_BootProfile *profile =
        (const DM2_V1_BootProfile *)s->asset_profile;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    DM2_V1_InterfaceRect rect;
    uint8_t palette[16], *pixels;
    uint32_t palette_hash = 0u;
    int width = 0, height = 0;
    const int field = dm2_v1_asset_squad_figure_field(s->asset_loader, hero);
    const int frame = ((who->dos_absdir + 4 -
                        s->hud_party.dos_party_direction) & 3) +
                      (s->hud_party.dos_invisibility ? 4 : 0);
    if (!s->gdat_scene_material_plan || !s->gdat_scene_material_plan->valid ||
        !dm2_v1_render_moneybox_image(s, DM2_GDAT_CATEGORY_GRAPHICSSET,
            s->gdat_scene_material_plan->graphicsset, 0xf6, 93u, clip, -1,
            NULL, 1, hash) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 94u, 17, 17,
                                                    &rect) ||
        rect.w != 17 || rect.h != 17 || rect.x < 0 || rect.y < 0 ||
        rect.x + 17 > DM2_VP_WIDTH ||
        rect.y + 17 > dm2_v1_viewport_draw_height(s) ||
        !dm2_v1_asset_load_image_local_palette(s->asset_loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, field, palette,
            &palette_hash))
        return 0;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, field, &width, &height,
        &format);
    if (!pixels) return 0;
    if (width != 136 || height != 17) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    dm2_v1_asset_color_squad_figure(s->asset_loader, hero, pixels,
                                    136u * 17u);
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    dm2_v1_figure_tremble(s, hero, &rect.x, &rect.y);
    for (int y = 0; y < 17; ++y)
        for (int x = 0; x < 17; ++x) {
            const uint8_t pixel = pixels[y * 136 + frame * 17 + x];
            if (pixel != 12u && (unsigned)(rect.x + x) < DM2_VP_WIDTH &&
                (unsigned)(rect.y + y) <
                    (unsigned)dm2_v1_viewport_draw_height(s))
                s->framebuffer[(rect.y + y) * s->fb_stride + rect.x + x] =
                    dm2_v1_material_palette_color(s, pixel,
                        &s->gdat_interface_palette_consumed_count);
        }
    dm2_v1_asset_free_pixels(pixels);
    /* c_gui_draw.cpp:785-797 puts the aura over the figure, clipped by the
     * same rectangle. */
    (void)dm2_v1_render_aura_at(s, s->framebuffer, s->fb_stride, who, 94u);
    /* c_gui_draw.cpp:800-801: the two buttons that turn the champion. */
    return dm2_v1_render_moneybox_image(s, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
               4, 16, 96u, clip, -1, NULL, 1, hash) &&
        dm2_v1_render_moneybox_image(s, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
               4, 18, 97u, clip, -1, NULL, 1, hash);
}

/* An image of the result panel, scaled in 64ths and centred on its
 * rectangle (DM2_QUERY_PICST_IT with c_image::w_34 and w_36). */
static int dm2_v1_render_result_image(DM2_V1_ViewportState *s, int category,
    int index, int field, uint16_t rect_id, int scale_x, int scale_y,
    const DM2_V1_InterfaceRect *clip)
{
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    DM2_V1_InterfaceRect rect;
    uint8_t *pixels;
    uint32_t palette_hash = 0u;
    int width = 0, height = 0, source_width, source_height, ok = 0;
    if (!dm2_v1_asset_load_image_local_palette(s->asset_loader, category,
            index, field, s->active_asset_palette16, &palette_hash))
        return 0;
    pixels = dm2_v1_asset_load_image_field(s->asset_loader, category, index,
        field, &source_width, &source_height, &format);
    if (!pixels) return 0;
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = 1;
    width = dm2_v1_viewport_calc_stretched_size(source_width, scale_x);
    height = dm2_v1_viewport_calc_stretched_size(source_height, scale_y);
    if (width > 0 && height > 0 &&
        dm2_v1_boot_query_blit_rect_for_dimensions(
            (const DM2_V1_BootProfile *)s->asset_profile, rect_id, width,
            height, &rect)) {
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x) {
                const int dx = rect.x + x, dy = rect.y + y;
                if (dx < clip->x || dy < clip->y || dx >= clip->x + clip->w ||
                    dy >= clip->y + clip->h)
                    continue;
                s->framebuffer[dy * s->fb_stride + dx] =
                    dm2_v1_material_palette_color(s,
                        pixels[(y * source_height / height) * source_width +
                               x * source_width / width],
                        &s->gdat_interface_palette_consumed_count);
            }
        ok = 1;
    }
    dm2_v1_asset_free_pixels(pixels);
    return ok;
}

/* DM2_SHOW_ATTACK_RESULT (SKULLWIN/c_gui_draw.cpp:864-1011): the size of a
 * hit, or a picture that says why the blow, shot or spell failed. */
static int dm2_v1_render_action_result(DM2_V1_ViewportState *s,
                                       const DM2_V1_InterfaceRect *clip)
{
    const DM2_V1_ViewportActionPanel *panel = &s->action_panel;
    const int result = panel->result;
    DM2_V1_InterfaceRect rect;
    char digits[8];
    int index = 4, field = 1, scale_x = 64, scale_y = 64, length;
    if (result == -6) field = 0x19;
    else if (result == -2) field = 0x17;
    else if (result == -1) field = 0x18;
    else if (result < 0) {
        index = 5;
        field = result == -3 ? 0x0e : result == -4 ? 0x0c : 0x0d;
    } else if (result <= 40) {
        scale_x = result <= 15 ? 0x1f : 0x2f;
        scale_y = 0x35;
    }
    if (!dm2_v1_render_result_image(s, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                                    index, field, 57u, scale_x, scale_y, clip))
        return 0;
    if (result == -2) {
        if (!dm2_v1_render_result_image(s, 7, 0,
                panel->result_left_hand ? 0x34 : 0x38, 126u, 64, 64, clip))
            return 0;
        return panel->result_weapon < 0 ||
            dm2_v1_render_result_image(s, 0x10, panel->result_weapon, 0x18,
                                       125u, 64, 64, clip);
    }
    if (result < 0) return 1;
    length = snprintf(digits, sizeof(digits), "%d", result);
    if (!s->gdat_interface_font_rows ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            (const DM2_V1_BootProfile *)s->asset_profile, 57u,
            length * 6 - 1, 5, &rect))
        return 0;
    for (int glyph = 0; glyph < length; ++glyph)
        for (int row = 0; row < 6; ++row) {
            const uint8_t bits = s->gdat_interface_font_rows[
                row * 128 + (unsigned char)digits[glyph]];
            for (int col = 0; col < 5; ++col) {
                DM2_V1_ViewportRect pixel = { rect.x + glyph * 6 + col,
                                              rect.y + row, 1, 1 };
                dm2_v1_fill_rect(s, &pixel, dm2_v1_hud_text_palette_color(
                    s, (bits & (0x10u >> col)) ? 4u : DM2_COL_BLACK));
            }
        }
    return 1;
}

static void dm2_v1_render_action_panel(DM2_V1_ViewportState *s)
{
    const DM2_V1_ViewportActionPanel *panel;
    const DM2_V1_BootProfile *profile;
    DM2_V1_InterfaceRect clip;
    DM2_V1_ViewportRect area;
    uint8_t palette[16];
    uint32_t palette_hash, hash = 2166136261u;
    int palette_ready, drawn, ok = 0;
    if (!s || s->action_panel.kind == DM2_V1_ACTION_PANEL_NONE ||
        s->render_dungeon_backbuffer_only || !s->asset_profile ||
        !s->asset_loader || !s->framebuffer)
        return;
    panel = &s->action_panel;
    profile = (const DM2_V1_BootProfile *)s->asset_profile;
    memcpy(palette, s->active_asset_palette16, sizeof(palette));
    palette_hash = s->active_asset_palette_hash;
    palette_ready = s->active_asset_palette_ready;
    drawn = s->moneybox_panel_draw_count;
    memset(&clip, 0, sizeof(clip));
    if ((panel->kind != DM2_V1_ACTION_PANEL_RESULT &&
         panel->hero >= s->hud_party.champion_count) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(
            profile, 11u, DM2_VP_WIDTH, DM2_VP_HEIGHT, &clip))
        goto done;
    area = (DM2_V1_ViewportRect){ clip.x, clip.y, clip.w, clip.h };
    dm2_v1_fill_rect(s, &area,
                     dm2_v1_hud_text_palette_color(s, DM2_COL_BLACK));
    if (panel->kind == DM2_V1_ACTION_PANEL_RESULT) {
        ok = dm2_v1_render_action_result(s, &clip);
        goto done;
    }
    if (!dm2_v1_render_dos_command_slot_buttons(s) ||
        !dm2_v1_render_hud_name_at_rect(s, 0x3du,
            s->hud_party.champions[panel->hero].name,
            panel->hero == s->hud_party.leader_index))
        goto done;
    if (panel->kind == DM2_V1_ACTION_PANEL_HAND) {
        for (int slot = 0; slot < panel->command_count; ++slot)
            if (!dm2_v1_render_moneybox_image(s,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4, 21,
                    (uint16_t)(63 + slot), &clip, -1, NULL, 1, &hash) ||
                !dm2_v1_render_hud_name_at_rect(s, (uint16_t)(66 + slot),
                    panel->command_names[slot], 0))
                goto done;
    } else {
        if (!dm2_v1_render_moneybox_image(s,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 5,
                panel->rune_column + 1, 92u, &clip, -1, NULL, 1, &hash))
            goto done;
        for (int rune = 0; panel->rune_column < 4u && rune < 6; ++rune)
            if (!dm2_v1_render_action_rune(s, (uint16_t)(255 + rune),
                    (uint8_t)(0x60 + panel->rune_column * 6 + rune)))
                goto done;
        for (int rune = 0; rune < 4 && panel->runes[rune]; ++rune)
            if (!dm2_v1_render_action_rune(s, (uint16_t)(261 + rune),
                                           (uint8_t)panel->runes[rune]))
                goto done;
    }
    ok = dm2_v1_render_action_direction(s, panel->hero, &clip, &hash);
done:
    if (!ok)
        dm2_v1_block_source_material(
            s, DM2_V1_VIEWPORT_BLOCKED_MATERIAL_HUD_CORE);
    s->moneybox_panel_draw_count = drawn;
    memcpy(s->active_asset_palette16, palette, sizeof(palette));
    s->active_asset_palette_hash = palette_hash;
    s->active_asset_palette_ready = palette_ready;
}
