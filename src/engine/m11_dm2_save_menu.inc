/*
 * m11_dm2_save_menu.inc - DOS load and save panel with ten numbered games.
 *
 * Included once by m11_game_view.c.  Follows SKULLWIN/c_dialog.cpp
 * (DM2_dialog_2066_33e7 86, OPEN_DIALOG_PANEL 352, 398a 454, 3820 44) and
 * c_savegame.cpp (SELECT_LOAD_GAME 745, GAME_SAVE_MENU 2086).
 */

#define M11_DM2_SAVE_NAME_MAX 31

static void m11_dm2_save_menu_set_slot(M11_GameViewState *state, int slot)
{
    state->dm2StartupSaveSelectSelectedRow = slot;
    if (state->dm2StartupSaveSelectNames[slot][0])
        snprintf(state->dm2SaveMenuName, sizeof(state->dm2SaveMenuName),
                 "%.31s", state->dm2StartupSaveSelectNames[slot]);
    else
        /* c_dialog.cpp:29 DM2_2066_33c4. */
        snprintf(state->dm2SaveMenuName, sizeof(state->dm2SaveMenuName),
                 "GAME %d", slot);
    state->dm2SaveMenuEditing = 0;
}

static int m11_dm2_save_menu_open(M11_GameViewState *state)
{
    M11_DM2_StartupSaveSlot slots[10];
    int count = 0, slot = 0;
    if (!state || !dm2_v1_boot_uses_pc_interface(state->dm2BootProfile) ||
        !dm2_v1_runtime_sksave_ready()) return 0;
    /* DISPLAY_RIGHT_PANEL_SQUAD_HANDS comes first in GAME_SAVE_MENU
     * (SKULLWIN/c_savegame.cpp:2094): a hand's panel or an open bag closes.
     * An open magic map takes one call to fold and one to leave. */
    if (dm2_v1_runtime_close_action_panel())
        (void)dm2_v1_runtime_close_action_panel();
    memset(state->dm2StartupSaveSelectNames, 0,
           sizeof(state->dm2StartupSaveSelectNames));
    if (m11_dm2_startup_save_slots(state, slots, &count))
        for (int i = 0; i < count; ++i)
            snprintf(state->dm2StartupSaveSelectNames[slots[i].slot],
                     sizeof(state->dm2StartupSaveSelectNames[0]), "%s",
                     slots[i].label[0] ? slots[i].label : "?");
    if (state->dm2DosLastSaveSlotPlusOne > 0 &&
        state->dm2DosLastSaveSlotPlusOne <= 10) {
        slot = state->dm2DosLastSaveSlotPlusOne - 1;
    } else {
        while (slot < 9 && state->dm2StartupSaveSelectNames[slot][0]) ++slot;
    }
    state->dm2SaveMenuActive = 1;
    state->dm2SaveMenuPage = state->dm2SaveMenuRestart =
        state->dm2SaveMenuFromPage = 0;
    m11_dm2_save_menu_set_slot(state, slot);
    return 1;
}

/* The disk opens box 0x1b first: save, quit, restart or resume
 * (SKULLWIN/c_savegame.cpp:2106-2153). The older program of FM Towns has box
 * 0x12 for games on a hard disk, with save, quit and resume, and box 0x0b with
 * FORMAT for floppies (SKWIN/SkWinCore.cpp:30613 GAME_SAVE_MENU). */
static int m11_dm2_leave_box(const M11_GameViewState *state)
{
    DM2_V1_SourceMenuPlan plan;
    if (dm2_v1_boot_source_menu_plan(state->dm2BootProfile, 0x1bu, &plan) &&
        plan.count == 4u) return 0x1b;
    if (dm2_v1_boot_source_menu_plan(state->dm2BootProfile, 0x12u, &plan) &&
        plan.count == 3u) return 0x12;
    return 0;
}

static int m11_dm2_leave_menu_open(M11_GameViewState *state)
{
    if (!m11_dm2_save_menu_open(state)) return 0;
    state->dm2SaveMenuPage = m11_dm2_leave_box(state);
    state->dm2SaveMenuFromPage = state->dm2SaveMenuPage != 0;
    state->dialogSelectedChoice = 0;
    return 1;
}

static int m11_dm2_save_menu_write(M11_GameViewState *state)
{
    char root[FSP_PATH_MAX], path[FSP_PATH_MAX], backup[FSP_PATH_MAX],
        temporary[FSP_PATH_MAX];
    const int slot = state->dm2StartupSaveSelectSelectedRow;
    uint8_t *bytes = NULL;
    size_t size = 0u;
    FILE *file;
    int ok;
    if (!m11_dm2_user_save_root(state, root) ||
        snprintf(path, sizeof(path), "%s/SKSAVE%d.DAT", root, slot) >=
            (int)sizeof(path) ||
        snprintf(backup, sizeof(backup), "%s/SKSAVE%d.BAK", root, slot) >=
            (int)sizeof(backup) ||
        snprintf(temporary, sizeof(temporary), "%s/SKSAVE%d.TMP", root,
                 slot) >= (int)sizeof(temporary) ||
        !FSP_CreateDirectoryRecursive(root) ||
        !dm2_v1_runtime_encode_sksave(state->dm2SaveMenuName, &bytes, &size))
        return 0;
    file = fopen(temporary, "wb");
    ok = file && fwrite(bytes, 1u, size, file) == size;
    if (file && fclose(file) != 0) ok = 0;
    free(bytes);
    if (!ok) {
        (void)remove(temporary);
        return 0;
    }
    /* c_savegame.cpp:2154-2155: the previous game becomes the backup. */
    if (FSP_FileExists(path)) {
        (void)remove(backup);
        (void)rename(path, backup);
    }
    if (rename(temporary, path) != 0) {
        (void)rename(backup, path);
        (void)remove(temporary);
        return 0;
    }
    M12_Config_SetLastSavePath(path);
    state->dm2DosLastSaveSlotPlusOne = slot + 1;
    state->lastSaveTick = (uint32_t)state->dm2State.tick_count;
    return 1;
}

/* GAME_SAVE_MENU returns to the page it was opened from: the champion sheet
 * comes back when a champion is still selected (skuievnt.cpp:920-924). */
static void m11_dm2_save_menu_close(M11_GameViewState *state)
{
    state->dm2SaveMenuActive = 0;
    state->inventoryPanelActive =
        dm2_v1_runtime_get_inventory_eye_champion_index() >= 0;
}

/* The codes of boxes 0x1b, 0x12 and 0x0c (c_savegame.cpp:2112-2150). */
enum {
    M11_DM2_LEAVE_SAVE = 0,
    M11_DM2_LEAVE_QUIT = 1, /* and OK in box 0x0c */
    M11_DM2_LEAVE_RESTART = 2,
    M11_DM2_LEAVE_RESUME = 3 /* and CANCEL in box 0x0c */
};

static M11_GameInputResult m11_dm2_leave_menu_choose(M11_GameViewState *state,
                                                     int code)
{
    const M11_GameInputResult leave = state->dm2SaveMenuRestart ||
        (state->dm2SaveMenuPage != 0x0c && code == M11_DM2_LEAVE_RESTART)
            ? M11_GAME_INPUT_RESTART_GAME : M11_GAME_INPUT_RETURN_TO_MENU;
    if (state->dm2SaveMenuPage == 0x0c) {
        if (code != M11_DM2_LEAVE_RESUME) return leave;
        state->dm2SaveMenuPage = m11_dm2_leave_box(state);
        state->dm2SaveMenuRestart = 0;
        state->dialogSelectedChoice = 0;
        return M11_GAME_INPUT_REDRAW;
    }
    switch (code) {
    case M11_DM2_LEAVE_SAVE:
        state->dm2SaveMenuPage = 0;
        return M11_GAME_INPUT_REDRAW;
    case M11_DM2_LEAVE_QUIT:
    case M11_DM2_LEAVE_RESTART:
        /* No question within a hundred ticks of loading or saving. */
        if ((uint32_t)state->dm2State.tick_count <=
            state->lastSaveTick + 100u) return leave;
        state->dm2SaveMenuRestart = code == M11_DM2_LEAVE_RESTART;
        state->dm2SaveMenuPage = 0x0c;
        state->dialogSelectedChoice = 1;
        return M11_GAME_INPUT_REDRAW;
    default:
        m11_dm2_save_menu_close(state);
        return M11_GAME_INPUT_REDRAW;
    }
}

static M11_GameInputResult m11_dm2_leave_menu_input(M11_GameViewState *state,
                                                    M12_MenuInput input)
{
    DM2_V1_SourceMenuPlan plan;
    if (!dm2_v1_boot_source_menu_plan(state->dm2BootProfile,
                                      (uint8_t)state->dm2SaveMenuPage, &plan) ||
        plan.count == 0u) {
        m11_dm2_save_menu_close(state);
        return M11_GAME_INPUT_REDRAW;
    }
    if (input == M12_MENU_INPUT_BACK)
        return m11_dm2_leave_menu_choose(state, M11_DM2_LEAVE_RESUME);
    if (input == M12_MENU_INPUT_UP || input == M12_MENU_INPUT_DOWN) {
        state->dialogSelectedChoice = (state->dialogSelectedChoice +
            (input == M12_MENU_INPUT_UP ? plan.count - 1 : 1)) % plan.count;
        return M11_GAME_INPUT_REDRAW;
    }
    if (input == M12_MENU_INPUT_ACCEPT && state->dialogSelectedChoice >= 0 &&
        state->dialogSelectedChoice < plan.count)
        return m11_dm2_leave_menu_choose(
            state, plan.code[state->dialogSelectedChoice]);
    return M11_GAME_INPUT_IGNORED;
}

static M11_GameInputResult m11_dm2_save_menu_input(M11_GameViewState *state,
                                                   M12_MenuInput input)
{
    const int slot = state->dm2StartupSaveSelectSelectedRow;
    if (state->dm2SaveMenuPage)
        return m11_dm2_leave_menu_input(state, input);
    if (input == M12_MENU_INPUT_BACK) {
        if (state->dm2SaveMenuFromPage) {
            state->dm2SaveMenuPage = m11_dm2_leave_box(state);
            state->dialogSelectedChoice = 0;
        } else {
            m11_dm2_save_menu_close(state);
        }
        return M11_GAME_INPUT_REDRAW;
    }
    if (input == M12_MENU_INPUT_UP || input == M12_MENU_INPUT_DOWN) {
        m11_dm2_save_menu_set_slot(
            state, (slot + (input == M12_MENU_INPUT_UP ? 9 : 1)) % 10);
        return M11_GAME_INPUT_REDRAW;
    }
    if (input == M12_MENU_INPUT_ACCEPT) {
        if (m11_dm2_save_menu_write(state)) {
            m11_dm2_save_menu_close(state);
            m11_set_status(state, "SAVE", "GAME SAVED");
        } else {
            m11_set_status(state, "SAVE", "SAVE FAILED");
        }
        return M11_GAME_INPUT_REDRAW;
    }
    return M11_GAME_INPUT_IGNORED;
}

int M11_GameView_Dm2SaveMenuActive(const M11_GameViewState *state)
{
    return state && state->active && state->dm2SaveMenuActive &&
        state->sourceKind == M11_GAME_SOURCE_DM2_BOOT;
}

/* c_dialog.cpp:236-273: letters become capitals, 31 characters at most. */
M11_GameInputResult M11_GameView_Dm2SaveMenuText(M11_GameViewState *state,
                                                 const char *text)
{
    size_t length;
    if (!M11_GameView_Dm2SaveMenuActive(state) || state->dm2SaveMenuPage ||
        !text)
        return M11_GAME_INPUT_IGNORED;
    length = strlen(state->dm2SaveMenuName);
    for (; *text; ++text) {
        const unsigned char ch = (unsigned char)*text;
        if (ch < 0x20u || ch > 0x7eu || length >= M11_DM2_SAVE_NAME_MAX)
            continue;
        state->dm2SaveMenuName[length++] =
            ch >= 'a' && ch <= 'z' ? (char)(ch - 0x20u) : (char)ch;
    }
    state->dm2SaveMenuName[length] = '\0';
    state->dm2SaveMenuEditing = 1;
    return M11_GAME_INPUT_REDRAW;
}

M11_GameInputResult M11_GameView_Dm2SaveMenuBackspace(
    M11_GameViewState *state)
{
    size_t length;
    if (!M11_GameView_Dm2SaveMenuActive(state) || state->dm2SaveMenuPage)
        return M11_GAME_INPUT_IGNORED;
    length = strlen(state->dm2SaveMenuName);
    if (length > 0u) state->dm2SaveMenuName[length - 1u] = '\0';
    state->dm2SaveMenuEditing = 1;
    return M11_GAME_INPUT_REDRAW;
}

static int m11_dm2_ui_point_in_rect(const DM2_V1_BootProfile *profile,
                                    uint16_t rect_id, int w, int h,
                                    int x, int y)
{
    DM2_V1_InterfaceRect rect;
    return dm2_v1_boot_query_blit_rect_for_dimensions(profile, rect_id, w, h,
                                                      &rect) &&
        x >= rect.x && x < rect.x + rect.w &&
        y >= rect.y && y < rect.y + rect.h;
}

/* DM2_DRAW_GAMELOAD_DIALOGUE_TO_SCREEN (SKULLWIN/c_gfx_main.cpp:48-77): in the
 * middle of the screen (RECT 5) outside the game, over the view (RECT 7) in
 * it. */
static int m11_dm2_dialog_page_rect(const M11_GameViewState *state,
                                    DM2_V1_InterfaceRect *rect)
{
    return dm2_v1_boot_query_blit_rect_for_dimensions(
        state->dm2BootProfile,
        state->dm2DosSoundDialogActive || state->dm2SaveMenuActive ? 7u : 5u,
        224, 136, rect);
}

/* The panel is made in the 224x136 page and shown at rectangle 5 or 7. In the
 * page, 466 and 467 are the buttons, 451 the list and 453 the name.
 * Returns 1 for the left button, 2 for the right one, 3 for the name and
 * 10 + row for a game. */
static int m11_dm2_save_panel_hit(const M11_GameViewState *state, int x, int y)
{
    const DM2_V1_BootProfile *profile = state->dm2BootProfile;
    DM2_V1_InterfaceRect rect;
    if (!m11_dm2_dialog_page_rect(state, &rect)) return 0;
    x -= rect.x;
    y -= rect.y;
    if (m11_dm2_ui_point_in_rect(profile, 466u, 90, 21, x, y)) return 1;
    if (m11_dm2_ui_point_in_rect(profile, 467u, 90, 21, x, y)) return 2;
    if (state->dm2SaveMenuActive &&
        m11_dm2_ui_point_in_rect(profile, 453u, 200, 9, x, y)) return 3;
    if (dm2_v1_boot_query_blit_rect_for_dimensions(profile, 451u, 200, 70,
                                                   &rect) &&
        x >= rect.x && x < rect.x + rect.w && y >= rect.y &&
        y < rect.y + rect.h) {
        const int row = (y - rect.y) / 7;
        return 10 + (row > 9 ? 9 : row);
    }
    return 0;
}

/* DM2_0aaf_02f8 (SKULLWIN/c_0aaf.cpp:251-748): the rectangles of the buttons by
 * their number, 200 pixels wide for one and two, 90 for four. */
static uint16_t m11_dm2_menu_button_rect(int count, int button)
{
    static const uint16_t rects[10] = { 0x1ce, 0x1cf, 0x1ce, 0x1cf, 0x1d2,
                                        0x1d3, 0x1d0, 0x1d1, 0x1d2, 0x1d3 };
    return rects[(count == 2 ? 1 : count == 3 ? 3 : count == 4 ? 6 : 0) +
                 button];
}

/* The button of a menu at a point, or -1. */
static int m11_dm2_menu_page_hit(const M11_GameViewState *state,
                                 const DM2_V1_SourceMenuPlan *plan,
                                 int x, int y)
{
    DM2_V1_InterfaceRect page;
    if (!m11_dm2_dialog_page_rect(state, &page)) return -1;
    for (int i = 0; i < plan->count && i < 4; ++i) {
        const uint16_t rect = m11_dm2_menu_button_rect(plan->count, i);
        if (m11_dm2_ui_point_in_rect(state->dm2BootProfile, rect,
                                     rect < 0x1d0u ? 200 : 90, 21, x - page.x,
                                     y - page.y)) return i;
    }
    return -1;
}

static M11_GameInputResult m11_dm2_save_menu_pointer(M11_GameViewState *state,
                                                     int x, int y, int buttons)
{
    int hit;
    if (!(buttons & DM1_V1_MOUSE_MASK_LEFT_PC34))
        return M11_GAME_INPUT_IGNORED;
    if (state->dm2SaveMenuPage) {
        DM2_V1_SourceMenuPlan plan;
        if (dm2_v1_boot_source_menu_plan(state->dm2BootProfile,
                (uint8_t)state->dm2SaveMenuPage, &plan) &&
            (hit = m11_dm2_menu_page_hit(state, &plan, x, y)) >= 0)
            return m11_dm2_leave_menu_choose(state, plan.code[hit]);
        return M11_GAME_INPUT_IGNORED;
    }
    hit = m11_dm2_save_panel_hit(state, x, y);
    if (hit == M11_DM2_SAVE_PANEL_ACCEPT_BUTTON)
        return m11_dm2_save_menu_input(state, M12_MENU_INPUT_ACCEPT);
    if (hit == 1 || hit == 2)
        return m11_dm2_save_menu_input(state, M12_MENU_INPUT_BACK);
    if (hit == 3) state->dm2SaveMenuEditing = 1;
    if (hit >= 10) m11_dm2_save_menu_set_slot(state, hit - 10);
    return M11_GAME_INPUT_REDRAW;
}

static M11_GameInputResult m11_dm2_load_panel_pointer(M11_GameViewState *state,
                                                      int x, int y,
                                                      int buttons)
{
    int hit;
    if (!(buttons & DM1_V1_MOUSE_MASK_LEFT_PC34))
        return M11_GAME_INPUT_IGNORED;
    hit = m11_dm2_save_panel_hit(state, x, y);
    if (hit == M11_DM2_SAVE_PANEL_ACCEPT_BUTTON)
        return m11_dm2_startup_save_select_handle_choice(
            state, state->dm2StartupSaveSelectSelectedRow + 1);
    if (hit == 1 || hit == 2)
        return m11_dm2_startup_save_select_handle_choice(
            state, state->dialogChoiceCount);
    for (int i = 0; hit >= 10 && i < state->dm2StartupSaveSelectVisibleCount;
         ++i)
        if (state->dm2StartupSaveSelectVisibleSlots[i] == hit - 10) {
            state->dm2StartupSaveSelectSelectedRow = i;
            state->dialogSelectedChoice = i + 1;
        }
    return M11_GAME_INPUT_REDRAW;
}

static void m11_dm2_ui_centered(uint8_t *fb, int width, int height,
                                const DM2_V1_BootProfile *profile,
                                const uint8_t *font, const uint8_t *colors,
                                uint16_t rect_id, const char *text, int color)
{
    DM2_V1_InterfaceRect rect;
    int text_width, text_height;
    dm2_v1_text_size(text, &text_width, &text_height);
    if (text_width > 0 && dm2_v1_boot_query_blit_rect_for_dimensions(
                              profile, rect_id, text_width, text_height, &rect))
        m11_dm2_ui_flat_string(fb, width, height, font, colors, rect.x,
                          rect.y + rect.h - 5,
                          text, color);
}

/* The line of a menu, centered in its space. One that fills most of the width
 * is split between words (SKULLWIN/c_0aaf.cpp:560-748, c_gfx_str.cpp:636). */
static void m11_dm2_draw_menu_line(uint8_t *page, const uint8_t *font,
                                   const uint8_t *colors,
                                   const DM2_V1_BootExpandedRectReceipt *space,
                                   const char *source)
{
    char text[128], row[64];
    size_t n = 0u;
    int width, limit, rows = 0, y;
    /* The one code in these texts is 15, the drive that holds the games. */
    for (const char *p = source; *p && n + 3u < sizeof(text); ++p) {
        if (*p != 1) {
            text[n++] = *p;
            continue;
        }
        if (!*++p) break;
        text[n++] = 'C';
        text[n++] = ':';
    }
    text[n] = '\0';
    dm2_v1_text_size(text, &width, NULL);
    limit = space->rect.w;
    if (width > limit - limit / 8 && width < limit + limit / 4)
        limit = width - width / 4;
    if (dm2_v1_text_is_kana(text)) limit = width;
    for (int pass = 0; pass < 2; ++pass) {
        const char *p = text;
        y = space->rect.y + (space->rect.h - rows * 8 + 2) / 2 + 1;
        while (*p) {
            size_t length = strlen(p), taken;
            const size_t most = (size_t)(limit + 1) / 6u;
            if (limit != width && length > most) {
                length = most;
                while (length > 0u && p[length] != ' ') --length;
                if (length == 0u) length = most;
            }
            taken = length + (p[length] == ' ');
            if (length >= sizeof(row)) length = sizeof(row) - 1u;
            if (pass == 0) {
                ++rows;
            } else {
                int row_width;
                memcpy(row, p, length);
                row[length] = '\0';
                dm2_v1_text_size(row, &row_width, NULL);
                m11_dm2_ui_flat_string(page, 224, 136, font, colors,
                                       (224 - row_width) / 2, y, row, 11);
                y += 8;
            }
            p += taken;
        }
    }
}

/* The page DM2_0aaf_02f8 makes: picture, version, buttons and one line of text
 * (field 0x14) in the middle of the space above them. */
static int m11_dm2_draw_menu_page(const M11_GameViewState *state,
                                  uint8_t *page, int box,
                                  const uint8_t *font, const uint8_t *colors)
{
    const DM2_V1_BootProfile *profile = state->dm2BootProfile;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    DM2_V1_SourceMenuPlan plan;
    DM2_V1_GdatTextReceipt line;
    DM2_V1_BootExpandedRectReceipt space;
    if (!loader ||
        !dm2_v1_boot_source_menu_plan(profile, (uint8_t)box, &plan) ||
        plan.count > 4u) return 0;
    memset(page, colors[0], 224u * 136u);
    m11_draw_dm2_static_picture(page, 224, 136, loader, 0x1a, box, 0, 4u);
    m11_dm2_ui_centered(page, 224, 136, profile, font, colors, 0x1c2u,
                        "V1.0", 12);
    for (int i = 0; i < plan.count; ++i)
        m11_dm2_ui_centered(page, 224, 136, profile, font, colors,
                            m11_dm2_menu_button_rect(plan.count, i),
                            plan.text[i], 11);
    if (box == 0x87 ||
        !dm2_v1_query_gdat_text_receipt(loader, 0x1a, (uint8_t)box, 0x14,
                                        &line) ||
        !line.accepted ||
        !dm2_v1_boot_query_expanded_rect_receipt(
            profile, plan.count > 1u ? 0x1d7u : 0x1d5u, &space) ||
        !space.valid) return 1;
    m11_dm2_draw_menu_line(page, font, colors, &space,
                           (const char *)line.text);
    return 1;
}

/* Box 0x80 loads a game, box 0x81 with its name field saves one. */
static int m11_dm2_draw_save_panel(const M11_GameViewState *state,
                                   uint8_t *fb, int width, int height)
{
    const DM2_V1_BootProfile *profile = state->dm2BootProfile;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    const int saving = state->dm2SaveMenuActive;
    const int box = saving ? 0x81 : 0x80;
    const int selected = saving ? state->dm2StartupSaveSelectSelectedRow
        : state->dm2StartupSaveSelectVisibleSlots[
              state->dm2StartupSaveSelectSelectedRow];
    DM2_V1_InterfaceRect panel, rect;
    DM2_V1_SourceMenuPlan labels;
    uint8_t page[224 * 136];
    const uint8_t *font = NULL;
    uint32_t font_hash = 0u;
    uint8_t colors[16];
    if (!loader || !m11_dm2_ui_colors(profile, colors) ||
        !dm2_v1_boot_interface_font_table((DM2_V1_BootProfile *)profile,
                                          &font, &font_hash) || !font ||
        !m11_dm2_dialog_page_rect(state, &panel) ||
        panel.w != 224 || panel.h != 136 || panel.x < 0 || panel.y < 0 ||
        panel.x + 224 > width || panel.y + 136 > height) return 0;
    if (saving && state->dm2SaveMenuPage) {
        if (!m11_dm2_draw_menu_page(state, page, state->dm2SaveMenuPage, font,
                                    colors)) return 0;
        goto show;
    }
    if (!dm2_v1_boot_source_menu_plan(profile, (uint8_t)box, &labels) ||
        labels.count < 2u ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 451u, 200, 70,
                                                    &rect)) return 0;
    memset(page, colors[0], sizeof(page));
    m11_draw_dm2_static_picture(page, 224, 136, loader, 0x1a, box, 0, 4u);
    m11_dm2_ui_centered(page, 224, 136, profile, font, colors, 0x1c2u,
                        "V1.0", 12);
    m11_dm2_ui_centered(page, 224, 136, profile, font, colors, 0x1d2u,
                        labels.text[0], 11);
    m11_dm2_ui_centered(page, 224, 136, profile, font, colors, 0x1d3u,
                        labels.text[1], 11);
    for (int i = 0; i < 10; ++i) {
        /* c_savegame.cpp:12, 712: "0 UNUSED" with the digit of the row. */
        char unused[9] = "0 UNUSED";
        unused[0] = (char)('0' + i);
        m11_dm2_ui_flat_string(page, 224, 136, font, colors, rect.x,
                               rect.y + i * 7,
                               state->dm2StartupSaveSelectNames[i][0]
                                   ? state->dm2StartupSaveSelectNames[i]
                                   : unused,
                               i == selected ? 15 : 11);
    }
    if (saving && dm2_v1_boot_query_blit_rect_for_dimensions(
                      profile, 453u, 200, 9, &rect)) {
        m11_dm2_ui_flat_string(page, 224, 136, font, colors, rect.x,
                               rect.y, state->dm2SaveMenuName, 15);
        /* c_dialog.cpp:68-76 */
        if (state->dm2SaveMenuEditing)
            m11_fill_rect(page, 224, 136,
                rect.x + 6 * (int)strlen(state->dm2SaveMenuName),
                rect.y, 6, rect.h - 4, colors[11]);
    }
show:
    for (int y = 0; y < 136; ++y)
        memcpy(fb + (size_t)(panel.y + y) * (size_t)width + panel.x,
               page + y * 224, 224u);
    return 1;
}
