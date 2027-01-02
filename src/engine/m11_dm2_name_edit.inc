/*
 * m11_dm2_name_edit.inc - a champion's name, typed on the character sheet.
 *
 * Included once by m11_game_view.c.  Follows DM2_hero_39796
 * (SKULLWIN/c_hero.cpp:464-652) and its click table: event 72 is RECT 0x267,
 * events 73 and 74 are the two name fields (RECT 0x275 and 0x224) and a click
 * anywhere else, event 75, brings the old name back.  Time stands still.
 */

static const size_t k_m11_dm2_name_max[2] = {7u, 15u};

int M11_GameView_Dm2NameEditActive(const M11_GameViewState *state)
{
    return state && state->active && state->dm2NameEditActive &&
        state->sourceKind == M11_GAME_SOURCE_DM2_BOOT;
}

static int m11_dm2_name_edit_in_rect(const M11_GameViewState *state,
                                     uint16_t rect_id, int x, int y)
{
    DM2_V1_BootExpandedRectReceipt rect;
    DM2_V1_InterfaceRect page;
    if (!dm2_v1_boot_query_blit_rect_for_dimensions(
            (DM2_V1_BootProfile *)state->dm2BootProfile, 7u, 224, 136,
            &page) ||
        !dm2_v1_boot_query_expanded_rect_receipt(
            (DM2_V1_BootProfile *)state->dm2BootProfile, rect_id, &rect) ||
        !rect.valid) return 0;
    x -= page.x;
    y -= page.y;
    return x >= rect.rect.x && x < rect.rect.x + rect.rect.w &&
        y >= rect.rect.y && y < rect.rect.y + rect.rect.h;
}

static int m11_dm2_name_edit_open(M11_GameViewState *state, int x, int y)
{
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    int champion, event_hero, next_champion;
    /* The Amiga SKUL.FTL has the same routine (0x1572a, events 73 to 75). The
     * FM Towns SKULL.EXP never uses the field of the last name (0x273). */
    if (!dm2_v1_boot_uses_pc_interface(state->dm2BootProfile) ||
        ((const DM2_V1_BootProfile *)state->dm2BootProfile)->platform ==
            DM2_PLATFORM_FMTOWNS_JA ||
        !m11_dm2_name_edit_in_rect(state, 0x267u, x, y)) return 0;
    champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    /* A champion on trial keeps the name. */
    if (champion < 0 ||
        !dm2_v1_runtime_get_inventory_name_source_state(&event_hero,
                                                        &next_champion) ||
        next_champion != 0 ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)champion, &hero))
        return 0;
    memset(state->dm2NameEdit, 0, sizeof(state->dm2NameEdit));
    memcpy(state->dm2NameEdit[0], hero.name1, k_m11_dm2_name_max[0]);
    memcpy(state->dm2NameEdit[1], hero.name2, k_m11_dm2_name_max[1]);
    state->dm2NameEditActive = 1;
    return 1;
}

static void m11_dm2_name_edit_trim(char *name)
{
    size_t length = strlen(name);
    while (length > 0u && name[length - 1u] == ' ') name[--length] = '\0';
}

M11_GameInputResult M11_GameView_Dm2NameEditText(M11_GameViewState *state,
                                                 const char *text)
{
    static const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ,.;: -()'?!";
    M11_GameInputResult result = M11_GAME_INPUT_IGNORED;
    if (!M11_GameView_Dm2NameEditActive(state) || !text) return result;
    for (; *text; ++text) {
        const int field = state->dm2NameEditActive - 1;
        char *name = state->dm2NameEdit[field];
        const size_t length = strlen(name);
        const char ch = *text >= 'a' && *text <= 'z' ? (char)(*text - 0x20)
                                                     : *text;
        if (length >= k_m11_dm2_name_max[field] || !strchr(allowed, ch) ||
            (ch == ' ' && length == 0u)) continue;
        name[length] = ch;
        name[length + 1u] = '\0';
        result = M11_GAME_INPUT_REDRAW;
    }
    return result;
}

M11_GameInputResult M11_GameView_Dm2NameEditKey(M11_GameViewState *state,
                                                M11_Dm2NameKey key)
{
    char *name;
    if (!M11_GameView_Dm2NameEditActive(state)) return M11_GAME_INPUT_IGNORED;
    name = state->dm2NameEdit[state->dm2NameEditActive - 1];
    if (key == M11_DM2_NAME_KEY_BACKSPACE) {
        const size_t length = strlen(name);
        if (length == 0u) return M11_GAME_INPUT_IGNORED;
        name[length - 1u] = '\0';
        return M11_GAME_INPUT_REDRAW;
    }
    m11_dm2_name_edit_trim(name);
    if (state->dm2NameEditActive == 1) {
        state->dm2NameEditActive = 2;
    } else if (key == M11_DM2_NAME_KEY_TAB) {
        state->dm2NameEditActive = 1;
    } else {
        (void)dm2_v1_runtime_rename_hero(
            dm2_v1_runtime_get_inventory_eye_champion_index(),
            state->dm2NameEdit[0], state->dm2NameEdit[1]);
        state->dm2NameEditActive = 0;
        m11_sync_dm2_state_from_runtime(state);
    }
    return M11_GAME_INPUT_REDRAW;
}

static M11_GameInputResult m11_dm2_name_edit_pointer(M11_GameViewState *state,
                                                     int x, int y)
{
    const int field = state->dm2NameEditActive;
    if (m11_dm2_name_edit_in_rect(state, 0x275u, x, y)) {
        state->dm2NameEditActive = 1;
    } else if (m11_dm2_name_edit_in_rect(state, 0x224u, x, y)) {
        state->dm2NameEditActive = 2;
    } else {
        state->dm2NameEditActive = 0;
        return M11_GAME_INPUT_REDRAW;
    }
    return field == state->dm2NameEditActive ? M11_GAME_INPUT_IGNORED
                                             : M11_GAME_INPUT_REDRAW;
}

/* The bar, both names at their own places and the cursor after the letters. */
static int m11_dm2_name_edit_draw(const M11_GameViewState *state,
                                  const DM2_V1_AssetLoader *loader,
                                  uint8_t *fb, int width, int height)
{
    DM2_V1_BootProfile *profile;
    const uint8_t *font = NULL;
    uint32_t hash = 0u;
    uint8_t colors[16];
    if (!M11_GameView_Dm2NameEditActive(state)) return 0;
    profile = (DM2_V1_BootProfile *)state->dm2BootProfile;
    if (!dm2_v1_boot_interface_font_table(profile, &font, &hash) || !font ||
        !m11_dm2_ui_colors(profile, colors)) return 0;
    m11_draw_dm2_inventory_glyph(fb, width, height, loader, 20, 0x267u);
    for (int i = 0; i < 2; ++i) {
        const char *name = state->dm2NameEdit[i];
        const uint16_t id = i ? 0x273u : 0x229u;
        const int length = (int)strlen(name);
        DM2_V1_InterfaceRect rect;
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                profile, id, length ? length * 6 - 1 : 1, 5, &rect)) continue;
        m11_dm2_ui_flat_string(fb, width, height, font, colors, rect.x,
                               rect.y, name, 11);
        if (state->dm2NameEditActive == i + 1)
            m11_dm2_ui_flat_string(fb, width, height, font, colors,
                                   rect.x + length * 6, rect.y, "_", 9);
    }
    return 1;
}
