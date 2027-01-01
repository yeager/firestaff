/* Dungeon Master II: the buttons beside the view look pressed for a moment.
 *
 * SKULLWIN c_input.cpp:26-36 (table1d3efd) holds a small program for every
 * button. Each draws the pressed picture, waits 4 or 6 sixtieths of a second
 * and then acts (c_input.cpp:524-795, DM2_EXEC_EVENT). An arrow acts at once
 * and stays pressed for 4. Firestaff acts at once for every button and keeps
 * the old panel, with the button pressed, on the screen for that time. Only
 * the presented picture is touched; the game and its clock never wait. */

enum { DM2_PRESS_W = 320, DM2_PRESS_H = 200 };

static struct {
    int event, rune_group;
    int x, y, w, h;      /* the source click rectangle */
    int pending, shown;
    uint64_t until_ms;
    int rx, ry, rw, rh;  /* the part of the screen that stays */
    int have_last;
    uint8_t last[DM2_PRESS_W * DM2_PRESS_H];
    uint8_t held[DM2_PRESS_W * DM2_PRESS_H];
} s_dm2_press;

static void m11_dm2_press_record(int event, int x, int y, int w, int h, int group)
{
    s_dm2_press.event = event;
    s_dm2_press.rune_group = group;
    s_dm2_press.x = x; s_dm2_press.y = y;
    s_dm2_press.w = w; s_dm2_press.h = h;
    s_dm2_press.pending = 1;
}

static int m11_dm2_press_possible(const M11_GameViewState *state)
{
    return state && state->active &&
        state->sourceKind == M11_GAME_SOURCE_DM2_BOOT && state->dm2BootProfile &&
        dm2_v1_boot_uses_pc_interface(state->dm2BootProfile) &&
        !state->dm2State.startup_menu_active &&
        !state->dm2StartupSaveSelectActive && !state->dm2SaveMenuActive &&
        !state->dm2DosSoundDialogActive && !state->dm2DosFatalMenuActive &&
        !dm2_v1_runtime_game_ended() && !dm2_v1_runtime_all_heroes_defeated() &&
        !dm2_v1_runtime_is_sleeping();
}

/* Which button a click is on, asked before the click changes the panel. */
static int m11_dm2_press_find(const M11_GameViewState *state, int x, int y,
                              int button_mask, DM2_V1_DungeonInputReceipt *hit,
                              int *out_group)
{
    DM2_V1_DungeonInputOwner owner;
    const DM2_V1_BootProfile *profile;
    const int16_t sx = (int16_t)x, sy = (int16_t)y;
    *out_group = 0;
    if (!(button_mask & DM1_V1_MOUSE_MASK_LEFT_PC34) ||
        !m11_dm2_press_possible(state)) return 0;
    profile = state->dm2BootProfile;
    memset(hit, 0, sizeof(*hit));
    if (!dm2_v1_dungeon_input_owner_init(&owner, profile->graphics_md5)) return 0;
    if (state->inventoryPanelActive &&
        dm2_v1_runtime_pending_champion() >= 0) {
        hit->event_index = 160;
        return m11_dm2_pending_champion_event(x, y, button_mask) == 160;
    }
    if (state->inventoryPanelActive &&
        dm2_v1_dungeon_input_owner_route_pc_view(
            &owner, DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT, sx, sy,
            button_mask, NULL, NULL, hit) && hit->accepted)
        return hit->event_index == 11 || hit->event_index == 147 ||
               hit->event_index == 145 || hit->event_index == 142 ||
               hit->event_index == 140;
    if (state->spellPanelOpen)
        *out_group = state->spellBuffer.runeCount;
    if (!((state->spellPanelOpen &&
           dm2_v1_dungeon_input_owner_route_pc_spell(
               &owner, sx, sy, button_mask, hit)) ||
          (dm2_v1_runtime_active_hand_panel_visible() &&
           dm2_v1_dungeon_input_owner_route_pc_champion_turn(
               &owner, sx, sy, button_mask, hit)) ||
          dm2_v1_dungeon_input_owner_route(
              &owner, sx, sy, button_mask, NULL, NULL, hit)) || !hit->accepted)
        return 0;
    switch (hit->event_index) {
    case 1: case 2: case 3: case 4: case 5: case 6:
        return !dm2_v1_runtime_push_pull_active();
    case 93: case 94: case 107: case 108: case 112: case 113: case 114: case 115:
    case 95: case 96: case 97: case 98:
    case 101: case 102: case 103: case 104: case 105: case 106:
    case 116: case 117: case 118: case 119: case 120: case 121: case 122: case 123:
        return 1;
    default:
        return 0;
    }
}

/* An arrow key presses the same arrow (c_input.cpp:845, table1d3d23). */
static void m11_dm2_press_key(const M11_GameViewState *state, M12_MenuInput input)
{
    DM2_V1_InterfaceRect rect;
    const DM2_V1_BootProfile *profile;
    int event = input == M12_MENU_INPUT_TURN_LEFT ? 1 :
                input == M12_MENU_INPUT_TURN_RIGHT ? 2 :
                input == M12_MENU_INPUT_UP ? 3 :
                input == M12_MENU_INPUT_STRAFE_RIGHT ? 4 :
                input == M12_MENU_INPUT_DOWN ? 5 :
                input == M12_MENU_INPUT_STRAFE_LEFT ? 6 : 0;
    DM2_V1_BootExpandedRectReceipt box;
    if (!event || !m11_dm2_press_possible(state) || state->inventoryPanelActive ||
        dm2_v1_runtime_push_pull_active()) return;
    profile = state->dm2BootProfile;
    if (!dm2_v1_boot_query_expanded_rect_receipt(profile, (uint16_t)(39 + event), &box) ||
        !box.valid || !dm2_v1_boot_query_blit_rect_for_dimensions(profile,
            (uint16_t)(39 + event), box.rect.w, box.rect.h, &rect)) return;
    m11_dm2_press_record(event, rect.x, rect.y, rect.w, rect.h, 0);
}

/* The sixteen-colour editions show the interface in colours 16-31
 * (m11_dm2_use_interface_colors), and there colour 10 of the arrows and of the
 * action pictures lets the black panel through. */
static int m11_dm2_press_bank(const M11_GameViewState *state)
{
    const DM2_V1_AssetLoader *loader =
        dm2_v1_boot_asset_loader((DM2_V1_BootProfile *)state->dm2BootProfile);
    return loader && (loader->gdat_version == 4u ||
                      dm2_v1_asset_loader_uses_physical_16_color_palette(loader))
               ? 16 : 0;
}

static uint8_t m11_dm2_press_color(const uint8_t pal[16], uint8_t color,
                                   int bank, int key)
{
    if (color >= 16u) return color;
    if (bank && color == key) return (uint8_t)bank;
    return (uint8_t)(pal[color] + bank);
}

/* Draws picture 1/index/field with its middle on the middle of the button.
 * With `normal` the pixels that differ from the unpressed picture stay: the
 * name of an action or the thing in a hand lies on top of the button. */
static int m11_dm2_press_picture(const M11_GameViewState *state, int category,
                                 int index, int field, int normal, int mirror,
                                 int rect_id, uint8_t *fb)
{
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)state->dm2BootProfile;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    uint8_t *on = NULL, *off = NULL, pal[16], offpal[16];
    int w, h, stride, ow = 0, oh = 0, ostride = 0, x0, y0, drawn = 0;
    uint32_t hash;
    const int bank = m11_dm2_press_bank(state);
    const int key = index == 3 || index == 4 ? 10 : -1;
    if (!loader || !dm2_v1_asset_load_image_local_palette(
            loader, category, index, field, pal, &hash) ||
        dm2_v1_boot_gdat_image_asset_fetch(profile, category, index, field,
                                           &on, &w, &h, &stride) != 0) return 0;
    if (normal >= 0 &&
        (!dm2_v1_asset_load_image_local_palette(loader, category, index, normal,
                                                offpal, &hash) ||
         dm2_v1_boot_gdat_image_asset_fetch(profile, category, index, normal,
                                            &off, &ow, &oh, &ostride) != 0 ||
         ow != w || oh != h)) goto done;
    if (rect_id) {
        DM2_V1_InterfaceRect rect;
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                profile, (uint16_t)rect_id, w, h, &rect)) goto done;
        x0 = rect.x; y0 = rect.y;
    } else {
        x0 = s_dm2_press.x + (s_dm2_press.w - w) / 2;
        y0 = s_dm2_press.y + (s_dm2_press.h - h) / 2;
    }
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int sx = mirror ? w - 1 - x : x, X = x0 + x, Y = y0 + y;
            uint8_t color, *to;
            if (X < 0 || Y < 0 || X >= DM2_PRESS_W || Y >= DM2_PRESS_H) continue;
            to = fb + Y * DM2_PRESS_W + X;
            if (off) {
                color = off[y * ostride + sx];
                if (*to != m11_dm2_press_color(offpal, color, bank, key)) continue;
            }
            color = on[y * stride + sx];
            *to = m11_dm2_press_color(pal, color, bank, key);
        }
    drawn = 1;
done:
    if (on) dm2_v1_boot_gdat_image_asset_free(on);
    if (off) dm2_v1_boot_gdat_image_asset_free(off);
    return drawn;
}

/* DM2_EXEC_EVENT case 10: the rune in black on the pressed stone. */
static void m11_dm2_press_rune(const M11_GameViewState *state, uint8_t *fb)
{
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)state->dm2BootProfile;
    const uint8_t *font = NULL;
    DM2_V1_InterfacePalette palette;
    uint32_t hash = 0;
    uint8_t ink;
    const int ch = 0x60 + 6 * s_dm2_press.rune_group + s_dm2_press.event - 101;
    const int x0 = s_dm2_press.x + (s_dm2_press.w - 5) / 2;
    const int y0 = s_dm2_press.y + (s_dm2_press.h - 5) / 2;
    if (!dm2_v1_boot_interface_font_table(profile, &font, &hash) ||
        !dm2_v1_boot_interface_palette(profile, &palette)) return;
    ink = m11_dm2_press_color(palette.palette16, 0,
                              m11_dm2_press_bank(state), -1);
    for (int row = 0; row < 6; ++row)
        for (int col = 0; col < 5; ++col)
            if (font[row * 128 + ch] & (0x10 >> col))
                fb[(y0 + row) * DM2_PRESS_W + x0 + col] = ink;
}

static int m11_dm2_press_draw(const M11_GameViewState *state, uint8_t *fb)
{
    const int e = s_dm2_press.event;
    /* the panel beside the view, above the arrows */
    s_dm2_press.rx = 224; s_dm2_press.ry = 40;
    s_dm2_press.rw = 96; s_dm2_press.rh = 88;
    if (e >= 1 && e <= 6) {
        s_dm2_press.rx = s_dm2_press.x; s_dm2_press.ry = s_dm2_press.y;
        s_dm2_press.rw = s_dm2_press.w; s_dm2_press.rh = s_dm2_press.h;
        return m11_dm2_press_picture(state, 1, 3, 2 * e + 1, -1, 0, 39 + e, fb);
    }
    if (e == 112) return m11_dm2_press_picture(state, 1, 4, 0x0f, -1, 0, 0, fb);
    if (e == 93) return m11_dm2_press_picture(state, 1, 4, 0x11, -1, 0, 0, fb);
    if (e == 94) return m11_dm2_press_picture(state, 1, 4, 0x13, -1, 0, 0, fb);
    if (e >= 113 && e <= 115)
        return m11_dm2_press_picture(state, 1, 4, 22, 21, 0, 0x3f + e - 113, fb);
    if (e >= 116 && e <= 123) {
        /* DM2_DRAW_HAND_ACTION_ICONS, c_gui_draw.cpp:2341-2400 */
        const int hand = (e - 116) & 1, place = (e - 116) / 2;
        return m11_dm2_press_picture(state, 1, 4, 2 * hand + 3, 2 * hand + 2, 0,
                                     (hand ? 0x46 : 0x4a) + place, fb);
    }
    if (e >= 95 && e <= 98) {
        /* DM2_DRAW_SQUAD_SPELL_AND_LEADER_ICON, c_gui_draw.cpp:1070-1094 */
        const int place = e - 95, on = place > 1 ? 9 : 7;
        return m11_dm2_press_picture(state, 1, 4, on, on - 1,
                                     place == 1 || place == 2, 0x57 + place, fb);
    }
    if (e >= 101 && e <= 106) {
        if (!m11_dm2_press_picture(state, 1, 5, 8, -1, 0, 0, fb)) return 0;
        m11_dm2_press_rune(state, fb);
        return 1;
    }
    if (e == 107) return m11_dm2_press_picture(state, 1, 5, 0x0a, -1, 0, 0, fb);
    if (e == 108) {
        /* DM2_DRAW_SPELL_TO_BE_CAST(1): the runes stay on the pressed bar. */
        DM2_V1_InterfacePalette palette;
        uint8_t before[DM2_PRESS_W * DM2_PRESS_H];
        uint8_t ink;
        memcpy(before, fb, sizeof(before));
        if (!dm2_v1_boot_interface_palette((DM2_V1_BootProfile *)state->dm2BootProfile,
                                           &palette) ||
            !m11_dm2_press_picture(state, 1, 5, 9, -1, 0, 0xfc, fb)) return 0;
        ink = m11_dm2_press_color(palette.palette16, 0,
                                  m11_dm2_press_bank(state), -1);
        for (int i = 0; i < s_dm2_press.rune_group; ++i) {
            DM2_V1_InterfaceRect rect;
            if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                    state->dm2BootProfile, (uint16_t)(0x105 + i), 5, 5, &rect)) continue;
            for (int y = rect.y; y < rect.y + 6 && y < DM2_PRESS_H; ++y)
                for (int x = rect.x; x < rect.x + 5 && x < DM2_PRESS_W; ++x)
                    if (x >= 0 && y >= 0 &&
                        before[y * DM2_PRESS_W + x] == ink)
                        fb[y * DM2_PRESS_W + x] = ink;
        }
        return 1;
    }
    /* DM2_DRAW_CHARSHEET_OPTION_ICON: close, sleep and disk on the sheet.
     * The save menu covers more than the view, so everything waits. */
    s_dm2_press.rx = 0; s_dm2_press.ry = 0;
    s_dm2_press.rw = DM2_PRESS_W; s_dm2_press.rh = DM2_PRESS_H;
    /* DM2_DRAW_CRYOCELL_LEVER(1), c_gui_draw.cpp:414, c_events.cpp:2027. The
     * source has no wait here: the lever stays down until the view is drawn
     * again, which is held as long as the other buttons. */
    if (e == 160) return m11_dm2_press_picture(state, 9, 0x5b, 0xfb, -1, 0, 0x1ee, fb);
    return m11_dm2_press_picture(state, 7, 0,
        e == 140 ? 0x10 : e == 142 || e == 145 ? 0x0e : 0x0c, -1, 0, 0, fb);
}

int M11_GameView_ShowDm2PressedControl(const M11_GameViewState *state,
                                       unsigned char *frame, uint64_t now_ms)
{
    if (!state || !frame || state->sourceKind != M11_GAME_SOURCE_DM2_BOOT) {
        s_dm2_press.pending = s_dm2_press.shown = s_dm2_press.have_last = 0;
        return 0;
    }
    if (s_dm2_press.pending) {
        const int e = s_dm2_press.event;
        /* table1d3efd: 4 for the arrows and for turning a champion, else 6 */
        const int ticks = (e >= 1 && e <= 6) || e == 93 || e == 94 ? 4 : 6;
        s_dm2_press.pending = 0;
        s_dm2_press.shown = 0;
        if (s_dm2_press.have_last) {
            memcpy(s_dm2_press.held, s_dm2_press.last, sizeof(s_dm2_press.held));
            if (m11_dm2_press_draw(state, s_dm2_press.held)) {
                s_dm2_press.shown = 1;
                s_dm2_press.until_ms = now_ms + (uint64_t)(ticks * 1000 + 59) / 60u;
            }
        }
    }
    memcpy(s_dm2_press.last, frame, sizeof(s_dm2_press.last));
    s_dm2_press.have_last = 1;
    if (!s_dm2_press.shown || now_ms >= s_dm2_press.until_ms) {
        s_dm2_press.shown = 0;
        return 0;
    }
    for (int y = s_dm2_press.ry; y < s_dm2_press.ry + s_dm2_press.rh; ++y)
        if (y >= 0 && y < DM2_PRESS_H && s_dm2_press.rx >= 0 &&
            s_dm2_press.rx + s_dm2_press.rw <= DM2_PRESS_W)
            memcpy(frame + y * DM2_PRESS_W + s_dm2_press.rx,
                   s_dm2_press.held + y * DM2_PRESS_W + s_dm2_press.rx,
                   (size_t)s_dm2_press.rw);
    return 1;
}

void M11_GameView_HideDm2PressedControl(unsigned char *frame)
{
    if (frame && s_dm2_press.have_last)
        memcpy(frame, s_dm2_press.last, sizeof(s_dm2_press.last));
}

int M11_GameView_Dm2PressedControlDone(uint64_t now_ms)
{
    return s_dm2_press.shown && now_ms >= s_dm2_press.until_ms;
}
