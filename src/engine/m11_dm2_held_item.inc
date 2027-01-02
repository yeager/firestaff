/* The object in the leader's hand follows the pointer in Dungeon Master II.
 * Part of m11_game_view.c. */

/* What the pointer covered, so that Modern can lift it off the page and lay a
 * picture over the finished dungeon. */
static struct {
    const M11_GameViewState *owner;
    int x, y, number;
    uint8_t before[18 * 18], after[18 * 18], drawn[18 * 18];
} s_dm2HeldItem;

/* SKULLWIN/c_hero.cpp:4090-4125 makes the lifted champion's 17x17 figure the
 * pointer, without a shadow and with its hotspot at 8,6. SKULL.EXP of FM Towns
 * does the same at file offset 0x4b2e4-0x4b38c. */
static int m11_dm2_lifted_champion_pixels(const M11_GameViewState *state,
    uint8_t pixels[18 * 18], uint8_t drawn[18 * 18])
{
    const DM2_V1_AssetLoader *loader;
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *sheet;
    int hero = 0, frame = 0, width = 0, height = 0, field;

    if (!M11_GameView_Dm2LiftedChampion(state, &hero, &frame) || !state->dm2BootProfile ||
        !(loader = dm2_v1_boot_asset_loader(state->dm2BootProfile))) return 0;
    field = dm2_v1_asset_squad_figure_field(loader, hero);
    memset(&summary, 0, sizeof(summary));
    if (!dm2_v1_query_gdat_summary_image_receipt(loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
            6, field, &summary) || !summary.accepted ||
        !(sheet = dm2_v1_asset_load_image_field(loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
            6, field, &width, &height, &format))) return 0;
    if (width != 136 || height != 17) {
        dm2_v1_asset_free_pixels(sheet);
        return 0;
    }
    dm2_v1_asset_color_squad_figure(loader, hero, sheet, 136u * 17u);
    memset(drawn, 0, 18u * 18u);
    memset(pixels, 0, 18u * 18u);
    for (int y = 0; y < 17; ++y)
        for (int x = 0; x < 17; ++x) {
            const uint8_t color = sheet[y * 136 + frame * 17 + x];
            if (color == 12u) continue;
            drawn[y * 18 + x] = 1;
            pixels[y * 18 + x] = summary.palette16[color & 15u];
        }
    dm2_v1_asset_free_pixels(sheet);
    return 1;
}

/* SKWINSPX/src/v4/skguidrw.cpp DRAW_SHADOWED_HAND_CURSOR: the 16x16 icon over
 * a black copy two pixels down and to the right. CHANGE_CURSOR_HAND_ITEM gives
 * the 18x18 image its hotspot at 8,8. */
static int m11_dm2_held_item_pixels(const M11_GameViewState *state,
    uint8_t pixels[18 * 18], uint8_t drawn[18 * 18], int *number)
{
    const DM2_V1_BootProfile *profile;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_RuntimeInventoryIconSource source;
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *icon;
    int width = 0, height = 0;

    if (!M11_GameView_Dm2LeaderHandObjectIconAvailable(state) ||
        !(profile = (const DM2_V1_BootProfile *)state->dm2BootProfile) ||
        !(loader = dm2_v1_boot_asset_loader(profile)) ||
        !dm2_v1_runtime_get_leader_hand_icon_source(&source)) return 0;
    memset(&summary, 0, sizeof(summary));
    if (!dm2_v1_query_gdat_summary_image_receipt(loader, source.category,
            source.item_type, source.image_field, &summary) || !summary.accepted) return 0;
    icon = dm2_v1_asset_load_image_field(loader, source.category, source.item_type,
                                         source.image_field, &width, &height, &format);
    if (!icon) return 0;
    memset(drawn, 0, 18u * 18u);
    memset(pixels, 0, 18u * 18u);
    for (int pass = 0; pass < 2; ++pass)
        for (int y = 0; y < 16 && y < height; ++y)
            for (int x = 0; x < 16 && x < width; ++x) {
                const uint8_t color = icon[y * width + x];
                const int at = pass ? y * 18 + x : (y + 2) * 18 + x + 2;
                if (color == 12u) continue;
                drawn[at] = 1;
                pixels[at] = !pass ? 0u : summary.metadata.bits_per_pixel == 4u
                    ? summary.palette16[color & 15u] : color;
            }
    dm2_v1_asset_free_pixels(icon);
    if (number) *number = m11_modern_dm2_item_number(
        source.category, source.item_type, source.image_field);
    return 1;
}

static void m11_draw_dm2_held_item(const M11_GameViewState *state,
    uint8_t *framebuffer, int width, int height)
{
    uint8_t pixels[18 * 18], drawn[18 * 18];
    int number = -1;
    const int left = state ? state->pointerX - 8 : 0;
    int top = state ? state->pointerY - 8 : 0;

    s_dm2HeldItem.owner = NULL;
    if (!state || !framebuffer || !state->pointerPositionKnown) return;
    if (m11_dm2_lifted_champion_pixels(state, pixels, drawn))
        top += 2;
    else if (!m11_dm2_held_item_pixels(state, pixels, drawn, &number)) return;
    memset(s_dm2HeldItem.drawn, 0, sizeof(s_dm2HeldItem.drawn));
    for (int at = 0; at < 18 * 18; ++at) {
        const int x = left + at % 18, y = top + at / 18;
        if (!drawn[at] || x < 0 || y < 0 || x >= width || y >= height) continue;
        s_dm2HeldItem.before[at] = framebuffer[y * width + x];
        s_dm2HeldItem.after[at] = pixels[at];
        s_dm2HeldItem.drawn[at] = 1;
        framebuffer[y * width + x] = pixels[at];
    }
    if (width != 320 || height != 200) return;
    s_dm2HeldItem.owner = state;
    s_dm2HeldItem.number = number;
    s_dm2HeldItem.x = left;
    s_dm2HeldItem.y = top;
}

int M11_GameView_Dm2HeldItem(const M11_GameViewState *state,
    const uint8_t indexed[320 * 200], uint8_t restored[320 * 200],
    uint8_t pixels[18 * 18], uint8_t drawn[18 * 18], int *number, int *left, int *top)
{
    int found = 0;
    if (!state || !indexed || !restored || !pixels || !drawn || !number || !left || !top ||
        s_dm2HeldItem.owner != state) return 0;
    memcpy(restored, indexed, 320u * 200u);
    memcpy(pixels, s_dm2HeldItem.after, sizeof(s_dm2HeldItem.after));
    memcpy(drawn, s_dm2HeldItem.drawn, sizeof(s_dm2HeldItem.drawn));
    for (int at = 0; at < 18 * 18; ++at) {
        const int on = (s_dm2HeldItem.y + at / 18) * 320 + s_dm2HeldItem.x + at % 18;
        /* A new page, or a menu above it, no longer shows these pixels. */
        if (!drawn[at] || indexed[on] != pixels[at]) continue;
        restored[on] = s_dm2HeldItem.before[at];
        ++found;
    }
    if (!found) return 0;
    *number = s_dm2HeldItem.number;
    *left = s_dm2HeldItem.x;
    *top = s_dm2HeldItem.y;
    return 1;
}
