/* Real PC3.4 Prison handoff regression.
 *
 * A completed ENTRANCE.C receipt is not sufficient evidence that the live
 * M11 page consumed PANEL.C's C013 movement raster.  Exercise the same
 * title -> Prison command used by the executable probe and require a real
 * GRAPHICS.DAT C013 pixel to reach its native screen rectangle.
 */

#include "m11_game_view.h"
#include "dm1_v1_champion_status_layout_pc34_compat.h"
#include "csb_v1_champion_panel_hud_pc34_compat.h"
#include "asset_loader_m11.h"
#include "render_sdl_m11.h"
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_csbwin_layout_0232.h"
#include "csb_v1_csbwin_objdesc_022f.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "csb_v1_f0093_replacement_palette_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "font_m11.h"
#include "csb_v1_atari_save_runtime_handoff_pc34_compat.h"
#include "csb_v1_f0070_champion_formation_pc34_compat.h"
#include "firestaff/dm1/v1/box_movement_arrows_pc34_compat.h"
#include "gamepad_config_m12.h"
#include "main_loop_m11.h"
#include "fs_gesture_navigation_gate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

static int failures;

#define CHECK(condition, message) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL: %s\n", (message)); \
            ++failures; \
        } \
    } while (0)

static void format_hud_name(const unsigned char raw[CHAMPION_NAME_LENGTH],
                            char out[CHAMPION_NAME_LENGTH + 1])
{
    size_t i;
    size_t end = 0u;

    for (i = 0u; i < CHAMPION_NAME_LENGTH && raw[i] != 0u; ++i) {
        const unsigned char value = raw[i];
        out[i] = value >= 32u && value <= 126u ? (char)value : ' ';
        if (out[i] != ' ') end = i + 1u;
    }
    out[end] = '\0';
}

static void format_hud_title(const unsigned char raw[CHAMPION_TITLE_LENGTH],
                             char out[CHAMPION_TITLE_TEXT_CAPACITY])
{
    size_t i;
    size_t end = 0u;

    for (i = 0u; i < CHAMPION_TITLE_LENGTH && raw[i] != 0u; ++i) {
        const unsigned char value = raw[i];
        out[i] = value >= 32u && value <= 126u ? (char)value : ' ';
        if (out[i] != ' ') end = i + 1u;
    }
    out[end] = '\0';
}

/* F0292 uses G0411, independent of the selected inventory champion. */
static int atari_st_native_leader(const M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile =
        view ? (const CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    return profile && profile->runtime.party_state_valid
               ? profile->runtime.leader_index : -1;
}

/* Independent F0040 oracle: six-pixel cells sampled from M653's
 * eight-pixel source stride, opaque foreground/background. */
static void draw_atari_f0040_text(const M11_FontState *font,
    unsigned char *pixels, int x, int y, const char *text,
    unsigned char fg, unsigned char bg)
{
    while (*text) {
        int row, col;
        int source_x = (unsigned char)*text * M11_FONT_CHAR_CELL_WIDTH +
                       M11_FONT_X_OFFSET;
        for (row = 0; row < 6; ++row)
            for (col = 0; col < 6; ++col)
                if (x + col >= 0 && x + col < 320 && y + row >= 0 && y + row < 200)
                    pixels[(y + row) * 320 + x + col] =
                        M11_Font_GetPixel(font, source_x + col, row) ? fg : bg;
        x += 6;
        ++text;
    }
}

static int check_atari_st_champion_status_name(
    const M11_GameViewState *view, const unsigned char *framebuffer,
    int champion_index)
{
    unsigned char expected[320 * 200];
    const struct ChampionState_Compat *champion;
    char name[CHAMPION_NAME_LENGTH + 1];
    int x;
    uint8_t color;
    int row;

    if (!view || !framebuffer || champion_index < 0 ||
        champion_index >= view->world.party.championCount ||
        champion_index >= 4 || !view->originalFontAvailable ||
        !M11_Font_IsLoaded(&view->originalFont)) return 0;
    x = champion_index * 69;
    color = champion_index == atari_st_native_leader(view) ? 9u : 13u;
    champion = &view->world.party.champions[champion_index];
    if (!champion->present || champion->hp.current == 0u) return 0;
    format_hud_name(champion->name, name);
    memcpy(expected, framebuffer, sizeof(expected));
    for (row = 0; row < 7; ++row)
        memset(expected + (size_t)row * 320u + (size_t)x, 17, 43u);
    draw_atari_f0040_text(&view->originalFont, expected,
                          x + 1, 1, name, (uint8_t)(color + 16u), 17);
    for (row = 0; row < 9; ++row) {
        if (memcmp(expected + (size_t)row * 320u + (size_t)x,
                   framebuffer + (size_t)row * 320u + (size_t)x,
                   43u) != 0) {
            int column;
            for (column = 0; column < 43; ++column) {
                const size_t offset = (size_t)row * 320u +
                    (size_t)x + (size_t)column;
                if (expected[offset] != framebuffer[offset]) {
                    fprintf(stderr,
                            "Atari F0292 name mismatch champion=%d active=%d font=%d row=%d col=%d expected=%u actual=%u\n",
                            champion_index,
                            view->world.party.activeChampionIndex,
                            M11_Font_ResolvedGraphicIndex(&view->originalFont),
                            row, column, (unsigned int)expected[offset],
                            (unsigned int)framebuffer[offset]);
                    return 0;
                }
            }
            return 0;
        }
    }
    return 1;
}

/* CHAMDRAW.C F0291:540-547 skips the matching non-inventory
 * candidate's status frames. Atari C033/C034 have 32-pixel storage
 * rows, with an 18-pixel visible crop and C12 transparency. */
static int check_atari_st_candidate_status_frame(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    const M11_AssetSlot *frame;
    DM1_V1_ChampionStatusRectPc34 rect;
    unsigned char normal[320 * 200], candidate[320 * 200];
    int owner = -1, saved_candidate, saved_inventory, changed = 0, ok = 1;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->runtime.party_state_valid) return 0;
    for (int i = 0; i < profile->runtime.party_state.ChampionCount && i < 4; ++i)
        if (profile->runtime.party_state.Champions[i].CurrentHealth) {
            owner = i;
            break;
        }
    if (owner < 0 ||
        !dm1_v1_champion_status_hand_slot_box_rect_pc34(owner, 0, &rect) ||
        rect.x < 0 || rect.y < 0 || rect.x + 18 > 320 || rect.y + 18 > 200)
        return 0;
    frame = M11_AssetLoader_Load(&view->assetLoader,
        (profile->runtime.party_state.Champions[owner].Wounds & 1u) ? 34u : 33u);
    if (!frame || !frame->loaded || !frame->pixels ||
        frame->width != 32 || frame->height != 18) return 0;
    saved_candidate = profile->runtime.candidate_champion_ordinal;
    saved_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    profile->runtime.candidate_champion_ordinal = 0;
    memset(normal, 0, sizeof(normal));
    M11_GameView_Draw(view, normal, 320, 200);
    profile->runtime.candidate_champion_ordinal = owner + 1;
    memset(candidate, 0, sizeof(candidate));
    M11_GameView_Draw(view, candidate, 320, 200);
    profile->runtime.candidate_champion_ordinal = saved_candidate;
    view->inventoryPanelActive = saved_inventory;
    for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x) {
        size_t pos = (size_t)(rect.y + y) * 320u + (size_t)(rect.x + x);
        unsigned char pixel = frame->pixels[y * 32 + x];
        if ((x != 0 && x != 17 && y != 0 && y != 17) || pixel == 12) continue;
        if ((normal[pos] & 15u) != pixel) ok = 0;
        if ((normal[pos] & 15u) != (candidate[pos] & 15u)) ++changed;
    }
    return ok && changed > 0;
}

/* Check the native F0355/F0290 text independently of the compositor.
 * F0040 reads six glyph pixels from each eight-pixel M653 cell. */
static int check_atari_st_inventory_values(const M11_GameViewState *view,
                                            const unsigned char *pixels)
{
    static const char *const labels[] = {"HEALTH", "STAMINA", "MANA"};
    const struct ChampionState_Compat *champion;
    int values[3], maximums[3], index, field, part, row, col;
    if (!view || !pixels || !view->inventoryPanelActive ||
        !view->originalFontAvailable) return 0;
    index = view->world.party.activeChampionIndex;
    if (index < 0 || index >= view->world.party.championCount ||
        index >= CHAMPION_MAX_PARTY) return 0;
    champion = &view->world.party.champions[index];
    values[0] = champion->hp.current; maximums[0] = champion->hp.maximum;
    values[1] = champion->stamina.current / 10u;
    maximums[1] = champion->stamina.maximum / 10u;
    values[2] = champion->mana.current; maximums[2] = champion->mana.maximum;
    for (field = 0; field < 3; ++field) {
        char current[16], maximum[16];
        const char *texts[4];
        const int xs[4] = {5, 55, 73, 79};
        snprintf(current, sizeof(current), "%3d", values[field] % 1000);
        snprintf(maximum, sizeof(maximum), "%3d", maximums[field] % 1000);
        texts[0] = labels[field]; texts[1] = current;
        texts[2] = "/"; texts[3] = maximum;
        for (part = 0; part < 4; ++part) {
            for (int ch = 0; texts[part][ch]; ++ch) {
                int source_x = (unsigned char)texts[part][ch] *
                               M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET;
                for (row = 0; row < 6; ++row)
                    for (col = 0; col < 6; ++col) {
                        int expected = M11_Font_GetPixel(&view->originalFont,
                                                         source_x + col, row)
                                           ? 13 : 12;
                        int y = 33 + 116 + 8 * field - 4 + row;
                        int x = xs[part] + 6 * ch + col;
                        if (pixels[y * 320 + x] != expected) {
                            fprintf(stderr, "Atari F0290 field=%d part=%d at %d,%d expected=%d actual=%u\n",
                                    field, part, x, y, expected,
                                    (unsigned)pixels[y * 320 + x]);
                            return 0;
                        }
                    }
            }
        }
    }
    return 1;
}

static int check_atari_st_inventory_champion_identity(
    const M11_GameViewState *view, const unsigned char *framebuffer)
{
    unsigned char expected[320 * 200];
    const struct ChampionState_Compat *champion;
    char name[CHAMPION_NAME_LENGTH + 1];
    char title[CHAMPION_TITLE_TEXT_CAPACITY];
    int title_x;
    int right;
    int row;
    const int champion_index = view ? view->world.party.activeChampionIndex : -1;
    const uint8_t color = champion_index >= 0 &&
        champion_index == atari_st_native_leader(view) ? 9u : 13u;

    if (!view || !framebuffer || !view->inventoryPanelActive ||
        champion_index < 0 || champion_index >= view->world.party.championCount ||
        !view->originalFontAvailable ||
        !M11_Font_IsLoaded(&view->originalFont)) return 0;
    champion = &view->world.party.champions[champion_index];
    if (!champion->present || champion->hp.current == 0u) return 0;
    format_hud_name(champion->name, name);
    format_hud_title(champion->title, title);
    title_x = 3 + (int)(6u * strlen(name));
    if (title[0] && title[0] != ',' && title[0] != ';' && title[0] != '-')
        title_x += 6;
    right = title[0] ? title_x + (int)(6u * strlen(title)) :
                       3 + (int)(6u * strlen(name));
    if (right > 224) right = 224;
    memcpy(expected, framebuffer, sizeof(expected));
    draw_atari_f0040_text(&view->originalFont, expected,
                          3, 36, name, color, 12);
    if (title[0]) {
        draw_atari_f0040_text(&view->originalFont, expected,
                              title_x, 36, title, color, 12);
    }
    for (row = 36; row < 44; ++row) {
        if (memcmp(expected + (size_t)row * 320u + 3u,
                   framebuffer + (size_t)row * 320u + 3u,
                   (size_t)(right - 3)) != 0) return 0;
    }
    return right > 3;
}

/* F0292 draws the complete C008 surface for a dead champion, then prints
 * the name in C13. Compare the source pixels as well as the name overlay. */
static int check_atari_st_dead_status(const char *graphics_path,
                                      const M11_GameViewState *view,
                                      const unsigned char *framebuffer,
                                      int index)
{
    unsigned char *graphic = NULL;
    unsigned char expected[320 * 200];
    CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt = {0};
    char name[CHAMPION_NAME_LENGTH + 1];
    int width = 0, height = 0;
    if (!graphics_path || !view || !framebuffer || index < 0 || index >= 4 ||
        index >= view->world.party.championCount ||
        !csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
            graphics_path, 8u, &graphic, &width, &height, &receipt) ||
        !receipt.valid || !graphic || width < 67 || height < 29) {
        fprintf(stderr, "C008 decode valid=%d size=%dx%d\n", receipt.valid, width, height);
        free(graphic);
        return 0;
    }
    memcpy(expected, framebuffer, sizeof(expected));
    /* F0292 is above the Atari palette switch, so its indices use the
     * top-palette bank in the presented framebuffer. */
    for (int row = 0; row < 29; ++row)
        for (int col = 0; col < 67; ++col)
            expected[row * 320 + index * 69 + col] =
                (unsigned char)(graphic[row * width + col] + 16u);
    free(graphic);
    format_hud_name(view->world.party.champions[index].name, name);
    /* S20/S21 F0292 blits C008 and calls F0053 directly; the unused
     * portion of the name strip remains the original C008 pixels. */
    draw_atari_f0040_text(&view->originalFont, expected,
                          index * 69 + 1, 1, name, 29, 17);
    for (int row = 0; row < 29; ++row)
        for (int col = 0; col < 67; ++col) {
            int offset = row * 320 + index * 69 + col;
            if (expected[offset] != framebuffer[offset]) {
                fprintf(stderr, "C008 mismatch index%d at%d,%d expected%u actual%u\n",
                        index, col, row, expected[offset], framebuffer[offset]);
                return 0;
            }
        }
    return 1;
}

static int check_atari_st_inventory_champion_portrait(
    const char *graphics_path, const M11_GameViewState *view,
    const unsigned char *framebuffer)
{
    const CSB_V1_BootProfile *profile;
    const CSB_V1_Champion *champion;
    int index;
    if (!graphics_path || !view || !framebuffer || !view->inventoryPanelActive ||
        !view->csbBootProfile) return 0;
    profile = (const CSB_V1_BootProfile *)view->csbBootProfile;
    index = view->world.party.activeChampionIndex;
    if (!profile->runtime.party_state_valid || index < 0 ||
        index >= profile->runtime.party_state.ChampionCount ||
        index >= CHAMPION_MAX_PARTY) return 0;
    champion = &profile->runtime.party_state.Champions[index];
    if (!champion->CurrentHealth) return 0;
    for (int y = 0; y < 29; ++y) {
        for (int x = 0; x < 32; ++x) {
            unsigned char pair = champion->Portrait[y * 16 + x / 2];
            unsigned char color = (unsigned char)((x & 1) ? pair & 15u : pair >> 4);
            if (framebuffer[y * 320 + index * 69 + 7 + x] != color) return 0;
        }
    }
    return 1;
}

/* F0354 owns the live M516 portrait, including a completely black bitmap.
 * Change the runtime only, leaving the M11 mirror deliberately stale. */
static int check_atari_st_inventory_portrait_owner(
    const char *graphics_path, M11_GameViewState *view)
{
    unsigned char frame[320 * 200], saved[CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT];
    CSB_V1_BootProfile *profile;
    CSB_V1_Champion *champion;
    int index, ok;
    if (!graphics_path || !view || !view->inventoryPanelActive ||
        !view->csbBootProfile) return 0;
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    index = view->world.party.activeChampionIndex;
    if (!profile->runtime.party_state_valid || index < 0 ||
        index >= profile->runtime.party_state.ChampionCount ||
        index >= CHAMPION_MAX_PARTY) return 0;
    champion = &profile->runtime.party_state.Champions[index];
    memcpy(saved, champion->Portrait, sizeof(saved));
    memset(champion->Portrait, 0, sizeof(saved));
    champion->Portrait[0] = 0x7eu;
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(view, frame, 320, 200);
    ok = check_atari_st_inventory_champion_portrait(graphics_path, view, frame);
    memcpy(champion->Portrait, saved, sizeof(saved));
    return ok;
}

/* F0394 paints the native C009 bitmap before the F0397/F0398 text.
 * Check the intervening pixels against original media, excluding glyph cells
 * and the caster controls which F0393 repaints. */
static int check_atari_st_spell_background(const char *graphics_path,
                                            const unsigned char *framebuffer)
{
    unsigned char *background = NULL;
    int width = 0, height = 0, ok = 1;
    CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;
    memset(&receipt, 0, sizeof(receipt));
    if (!graphics_path || !framebuffer ||
        !csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
            graphics_path, 9u, &background, &width, &height, &receipt) ||
        !receipt.valid || width != 96 || height != 33) {
        free(background);
        return 0;
    }
    for (int y = 50; y <= 74; ++y) {
        for (int x = 224; x < 320; ++x) {
            int in_available = y >= 54 && y <= 59 && x >= 239 &&
                (x - 239) / 14 < 6 && (x - 239) % 14 < 6;
            int in_entered = y >= 66 && y <= 71 && x >= 241 &&
                (x - 241) / 9 < 4 && (x - 241) % 9 < 6;
            if (!in_available && !in_entered &&
                framebuffer[y * 320 + x] != background[(y - 42) * 96 + x - 224])
                ok = 0;
        }
    }
    free(background);
    return ok;
}

static int check_atari_st_runtime_palette(
    const char *graphics_path, const CSB_V1_BootProfile *profile)
{
    CSB_V1_CSBWinLayout0232 layout;
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    uint8_t charges[8] = { 0u };
    uint8_t palette_index = 0u;
    uint8_t expected[256][3];
    uint8_t actual[256][3];
    uint16_t map_colors[2] = { 0u, 0u };
    int map_colors_valid = 0;
    int champion_index;
    int color;

    if (!graphics_path || !profile || !M11_Render_CopyIndexedPaletteRgb8(actual) ||
        !csb_v1_csbwin_layout_0232_read_graphics_dat(graphics_path, &layout) ||
        !layout.valid) return 0;
    runtime = &profile->runtime;
    dungeon = runtime->dungeon_handle;
    if (runtime->party_state_valid && dungeon &&
        runtime->current_level >= 0 && runtime->current_level < dungeon->level_count &&
        runtime->party_state.ChampionCount >= 0 &&
        runtime->party_state.ChampionCount <= CSB_V1_MAX_CHAMPIONS) {
        if (dungeon->map_experience_multiplier[runtime->current_level] != 0) {
            for (champion_index = 0;
                 champion_index < runtime->party_state.ChampionCount;
                 ++champion_index) {
                int slot;
                for (slot = 1; slot >= 0; --slot) {
                    const uint16_t thing = runtime->party_state.Champions[
                        champion_index].Slots[slot];
                    const uint8_t *record;
                    int type;
                    int size;
                    int icon;
                    if (thing == THING_NONE || thing == THING_ENDOFLIST) continue;
                    record = csb_v1_dungeon_get_thing_record(
                        dungeon, thing, &type, NULL, &size);
                    if (!record || size < 4) return 0;
                    icon = csb_v1_boot_runtime_object_icon_index_pc34(
                        profile, thing);
                    if (type == THING_TYPE_WEAPON && icon >= 4 && icon <= 7) {
                        const uint16_t word = (uint16_t)record[2] |
                            ((uint16_t)record[3] << 8);
                        charges[champion_index * 2 + (1 - slot)] =
                            (uint8_t)((word >> 10) & 0x0fu);
                    }
                }
            }
            if (!csb_v1_csbwin_layout_0232_select_light_palette(
                    &layout,
                    dungeon->map_experience_multiplier[runtime->current_level],
                    runtime->party_state.MagicalLightAmount, charges,
                    &palette_index)) return 0;
        }
    }
    if (dungeon && runtime->current_level >= 0 &&
        runtime->current_level < dungeon->level_count) {
        struct DungeonMapDesc_Compat map;
        memset(&map, 0, sizeof(map));
        map.creatureTypeCount =
            (unsigned char)dungeon->map_creature_type_count[runtime->current_level];
        memcpy(map.allowedCreatureTypes,
               dungeon->raw_data + dungeon->level_offsets[runtime->current_level] +
                   dungeon->level_widths[runtime->current_level] *
                       dungeon->level_heights[runtime->current_level],
               map.creatureTypeCount);
        map_colors_valid = csb_v1_f0093_atari_st_palette_colors(
            &map, palette_index, map_colors);
    }
    for (color = 0; color < 256; ++color) {
        /* The top 16-colour bank remains the initial palette while the
         * dungeon uses the current light palette. */
        const unsigned int source_palette = color >= 16 && color < 32
                                                ? 0u : palette_index;
        uint16_t source = layout.viewport_palettes[source_palette][color & 15];
        /* F0093 gives entries 9 and 10 the map's own creature colours. */
        if (source_palette == palette_index && !(color >= 16 && color < 32) &&
            ((color & 15) == 9 || (color & 15) == 10) && map_colors_valid)
            source = map_colors[(color & 15) - 9];
        if ((source & 0xf888u) != 0u) return 0;
        expected[color][0] = (uint8_t)(((source >> 8) & 7u) * 34u);
        expected[color][1] = (uint8_t)(((source >> 4) & 7u) * 34u);
        expected[color][2] = (uint8_t)((source & 7u) * 34u);
    }
    return memcmp(expected, actual, sizeof(expected)) == 0;
}

/* The disposable path is deliberately published only after the real PC3.4
 * title/Prison boot has completed.  `FIRESTAFF_QUICKSAVE_PATH` is consumed
 * by the F0433/F0435 menu route, not by the original TITLE.C/ENTRANCE.C
 * launch transaction.  Keeping it out of the process environment during
 * boot prevents an old user override from changing this real-data ingress
 * proof. */
static int set_test_quicksave_path(const char *path)
{
    if (!path || !path[0]) return 0;
#ifdef _WIN32
    return _putenv_s("FIRESTAFF_QUICKSAVE_PATH", path) == 0;
#else
    return setenv("FIRESTAFF_QUICKSAVE_PATH", path, 1) == 0;
#endif
}

static const char *csb_data_dir(char *fallback, size_t fallback_size)
{
    const char *path = getenv("FIRESTAFF_CSB_DATA_DIR");
    const char *home;

    if (path && path[0]) return path;
    home = getenv("HOME");
    if (!home || !home[0] || !fallback || fallback_size == 0u) return NULL;
    snprintf(fallback, fallback_size, "%s/.firestaff/data/csb", home);
    return fallback;
}

static int is_original_atari_save_file(const char *path)
{
    FILE *file;
    long length;
    unsigned char *bytes = NULL;
    CSB_V1_AtariSaveInfo info;
    int valid;

    if (!path || !(file = fopen(path, "rb"))) return 0;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        fseek(file, 0L, SEEK_SET) != 0 ||
        !(bytes = (unsigned char *)malloc((size_t)length)) ||
        fread(bytes, 1u, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return 0;
    }
    fclose(file);
    valid = csb_v1_atari_save_decode_pc34_compat(bytes, (size_t)length,
                                                   &info) == CSB_V1_ATARI_SAVE_OK;
    free(bytes);
    return valid;
}

static int read_original_atari_save_info(const char *path,
                                         CSB_V1_AtariSaveInfo *out_info)
{
    FILE *file;
    long length;
    unsigned char *bytes = NULL;
    int valid;

    if (!path || !out_info || !(file = fopen(path, "rb"))) return 0;
    memset(out_info, 0, sizeof(*out_info));
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        fseek(file, 0L, SEEK_SET) != 0 ||
        !(bytes = (unsigned char *)malloc((size_t)length)) ||
        fread(bytes, 1u, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return 0;
    }
    fclose(file);
    valid = csb_v1_atari_save_decode_pc34_compat(bytes, (size_t)length,
                                                   out_info) == CSB_V1_ATARI_SAVE_OK;
    free(bytes);
    return valid;
}

/* CSBWin's C232 record owns the Atari ST HUD page.  Compare every source
 * row after M11 has drawn it, rather than accepting a merely non-black
 * lower screen.  This keeps the real-data capture tied to the exact
 * package-selected layout and graphic records. */
static int check_atari_st_c232_hud_frame(const char *graphics_path,
                                         const unsigned char *framebuffer)
{
    CSB_V1_CSBWinLayout0232 layout;
    CSB_V1_CSBWinHudMaterialPlan0232 plan;
    unsigned char expected[320 * 200];
    unsigned char covered[320 * 200];
    size_t index;
    int matched = 0;

    if (!graphics_path || !graphics_path[0] || !framebuffer ||
        !csb_v1_csbwin_layout_0232_read_graphics_dat(graphics_path, &layout) ||
        !csb_v1_csbwin_layout_0232_build_hud_material_plan(&layout, &plan)) {
        return 0;
    }
    memset(expected, 0, sizeof(expected));
    memset(covered, 0, sizeof(covered));
    for (index = 0u; index < plan.count; ++index) {
        const CSB_V1_CSBWinHudMaterial0232 *entry = &plan.entries[index];
        CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;
        unsigned char *source = NULL;
        int source_width = 0;
        int source_height = 0;
        int destination_width = entry->destination.x2 - entry->destination.x1 + 1;
        int destination_height = entry->destination.y2 - entry->destination.y1 + 1;
        int row;

        memset(&receipt, 0, sizeof(receipt));
        if (!csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                graphics_path, entry->graphic_index, &source, &source_width,
                &source_height, &receipt) || !receipt.valid || !source ||
            entry->source_x > (uint16_t)source_width ||
            destination_width > source_width - (int)entry->source_x ||
            destination_height > source_height) {
            free(source);
            return 0;
        }
        for (row = 0; row < destination_height; ++row) {
            const unsigned char *source_row = source +
                (size_t)row * (size_t)source_width + entry->source_x;
            unsigned char *expected_row = expected +
                (size_t)(entry->destination.y1 + row) * 320u +
                entry->destination.x1;
            unsigned char *covered_row = covered +
                (size_t)(entry->destination.y1 + row) * 320u +
                entry->destination.x1;
            memcpy(expected_row, source_row, (size_t)destination_width);
            memset(covered_row, 1, (size_t)destination_width);
        }
        free(source);
        ++matched;
    }
    /* ReDMCSB CHAMDRAW.C F0288 draws live C028 champion icons into these
     * C232 direction rectangles. They are dynamic output, not static C232
     * background material, so exclude them from this static-pixel comparison. */
    for (index = 0u; index < 4u; ++index) {
        const CSB_V1_CSBWinRect0232 *rect = &layout.party_direction[index];
        int y;
        for (y = rect->y1; y <= rect->y2; ++y) {
            int x;
            for (x = rect->x1; x <= rect->x2; ++x)
                covered[(size_t)y * 320u + (size_t)x] = 0u;
        }
    }
    /* F0292 owns the live champion labels over the first eight scanlines;
     * they are dynamic text, not C232 material pixels. */
    for (index = 0u; index < 4u; ++index) {
        int y;
        const size_t x = index * 69u;
        for (y = 0; y < 9; ++y)
            memset(covered + (size_t)y * 320u + x, 0, 43u);
    }
    /* F0393/F0394 draw the selected caster and the C011 spell strip
     * over C232. These live pixels have their own source checks. */
    for (int y = 42; y <= 49; ++y)
        memset(covered + (size_t)y * 320u + 233u, 0, 87u);
    for (int y = 50; y <= 73; ++y)
        memset(covered + (size_t)y * 320u + 224u, 0, 96u);
    for (index = 0u; index < sizeof(expected); ++index) {
        if (covered[index] && framebuffer[index] != expected[index]) {
            fprintf(stderr, "Atari C232 static mismatch at (%zu,%zu): %u != %u\n",
                    index % 320u, index / 320u, framebuffer[index], expected[index]);
            return 0;
        }
    }
    return plan.valid && matched == CSB_V1_CSBWIN_LAYOUT_0232_HUD_MATERIAL_COUNT;
}

static void format_csbwin_life_force(unsigned int value, char out[4])
{
    char scratch[5] = { ' ', ' ', ' ', ' ', '\0' };
    int cursor = 4;

    if (value > 9999u) value = 9999u;
    do {
        scratch[--cursor] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u && cursor > 0);
    memcpy(out, scratch + 1, 4u);
}

/* Reconstruct exactly the source TextToViewport calls from CSBCode.cpp
 * ShowHideInventory and Character.cpp PrintLifeForces.  M653 is raw item
 * 0x822d and TextOut_OneLine starts at its supplied y minus four rows. */
static void draw_atari_inventory_text(const M11_FontState *font,
    unsigned char *pixels, int x, int y, const char *text)
{
    for (; *text; ++text, x += 6)
        (void)M11_Font_DrawChar(font, pixels, 224, 136, x, y,
                               (unsigned char)*text, 13u, 12, 1);
}

static int draw_atari_st_csbwin_inventory_life_forces(
    const char *graphics_path, const struct ChampionState_Compat *champion,
    unsigned char *pixels)
{
    static const char *const labels[] = { "HEALTH", "STAMINA", "MANA" };
    static const int lines[] = { 116, 124, 132 };
    CSB_AtariStLoader loader;
    M11_FontState font;
    unsigned char raw_font[M11_FONT_BITMAP_BYTES];
    unsigned int values[3];
    unsigned int maximums[3];
    int index;
    int ok = 0;

    if (!graphics_path || !champion || !pixels || !champion->present ||
        champion->hp.current == 0u) return 0;
    csb_atari_st_graphics_loader_init(&loader);
    M11_Font_Init(&font);
    if (!csb_atari_st_graphics_loader_open(&loader, graphics_path) ||
        loader.item_count != 563u ||
        loader.items[0x22du].decompressed_size != M11_FONT_BITMAP_BYTES ||
        csb_atari_st_graphics_loader_read_item(
            &loader, 0x22du, raw_font, sizeof(raw_font)) !=
            M11_FONT_BITMAP_BYTES ||
        !M11_Font_LoadFromRawBitmap(&font, M11_FONT_GRAPHIC_INDEX_LEGACY,
                                    raw_font, sizeof(raw_font))) {
        goto done;
    }
    values[0] = champion->hp.current;
    values[1] = champion->stamina.current / 10u;
    values[2] = champion->mana.current;
    maximums[0] = champion->hp.maximum;
    maximums[1] = champion->stamina.maximum / 10u;
    maximums[2] = champion->mana.maximum;
    for (index = 0; index < 3; ++index) {
        char value_text[4];
        char maximum_text[4];
        const int y = lines[index] - 4;

        format_csbwin_life_force(values[index], value_text);
        format_csbwin_life_force(maximums[index], maximum_text);
        draw_atari_inventory_text(&font, pixels, 5, y, labels[index]);
        draw_atari_inventory_text(&font, pixels, 55, y, value_text);
        draw_atari_inventory_text(&font, pixels, 73, y, "/");
        draw_atari_inventory_text(&font, pixels, 79, y, maximum_text);
    }
    ok = 1;
done:
    csb_atari_st_graphics_loader_close(&loader);
    return ok;
}

/* CSBWin CSBCode.cpp::ShowHideInventory begins by copying C017 to the
 * C0128 viewport. Character state and health/stamina/mana retain separate
 * owners, but backpack icons are DrawItem crops from C232's atlas geometry;
 * this checks the complete source-owned layer that this route publishes. */
/* F0345 paints these native graphics over C017 when the action hand is
 * empty. Coordinates are relative to G0296. */
static int overlay_atari_food_graphic(const char *path, unsigned index,
    unsigned char *dst, int x, int y, int w, int h, unsigned char key)
{
    unsigned char *src = NULL;
    int width = 0, height = 0;
    CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt = {0};
    if (!csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
            path, index, &src, &width, &height, &receipt) || !receipt.valid ||
        !src || width != w || height != h) { free(src); return 0; }
    for (int row = 0; row < h; ++row)
        for (int col = 0; col < w; ++col)
            if (src[row * w + col] != key)
                dst[(y + row) * 224 + x + col] = src[row * w + col];
    free(src);
    return 1;
}

/* F0292 draws F0290 before F0345. The opaque C020 pixels must cover
 * the overlapping maximum-value cells, even when those digits are visible
 * in the ordinary inventory frame. */
static int check_atari_food_covers_maximum_values(
    const char *path, const M11_GameViewState *view, const unsigned char *frame)
{
    unsigned char *panel = NULL;
    int width = 0, height = 0, checked = 0, matches = 1;
    CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt = {0};
    if (!view || !view->v1FoodWaterPanelActive || !frame ||
        !csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
            path, 20u, &panel, &width, &height, &receipt) ||
        !receipt.valid || !panel || width != 144 || height != 73) {
        free(panel);
        return 0;
    }
    for (int y = 60; y <= 72; ++y) {
        for (int x = 0; x < 17; ++x) {
            unsigned char color = panel[y * width + x];
            if (color == 8u) continue;
            ++checked;
            if (frame[(85 + y) * 320 + 128 + x] != color) matches = 0;
        }
    }
    free(panel);
    return checked > 0 && matches;
}

static int check_atari_st_c017_inventory_viewport(
    const char *graphics_path, const M11_GameViewState *view,
    const unsigned char *framebuffer)
{
    unsigned char *expected = NULL;
    CSB_V1_CSBWinLayout0232 layout;
    const CSB_V1_BootProfile *profile;
    const struct ChampionState_Compat *champion;
    int width = 0;
    int height = 0;
    int row;
    int matches = 0;
    CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;

    memset(&receipt, 0, sizeof(receipt));
    if (!graphics_path || !view || !framebuffer || !view->csbBootProfile ||
        !csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
            graphics_path, 17u, &expected, &width, &height, &receipt) ||
        !receipt.valid || width != 224 || height != 136 ||
        !csb_v1_csbwin_layout_0232_read_graphics_dat(graphics_path, &layout) ||
        /* PANEL.C F0355 owns G0423 independently of the leader G0411. */
        !layout.valid || view->dm1InventoryChampionOrdinal <= 0 ||
        view->dm1InventoryChampionOrdinal > view->world.party.championCount ||
        view->dm1InventoryChampionOrdinal > CHAMPION_MAX_PARTY) {
        free(expected);
        return 0;
    }
    profile = (const CSB_V1_BootProfile *)view->csbBootProfile;
    champion = &view->world.party.champions[view->dm1InventoryChampionOrdinal - 1];
    for (int source_slot = 0;
         source_slot < (int)CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_COUNT;
         ++source_slot) {
        const int m11_slot = csb_v1_runtime_m11_inventory_slot_for_csb_slot_pc34(
            source_slot);
        const unsigned short thing = (m11_slot >= 0 &&
            m11_slot < CHAMPION_SLOT_COUNT) ? champion->inventory[m11_slot] :
            THING_NONE;
        const CSB_V1_CSBWinIconDisplay0232 *destination =
            &layout.icon_display[CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_FIRST +
                                 source_slot];
        int object_name_index;
        CSB_V1_CSBWinInventoryIconMaterial0232 material;
        unsigned char *atlas = NULL;
        int atlas_width = 0;
        int atlas_height = 0;

        if (source_slot <= 5) {
            unsigned char *frame = NULL;
            int frame_width = 0;
            int frame_height = 0;

            memset(&receipt, 0, sizeof(receipt));
            if (!csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                    graphics_path, (champion->wounds & (1u << source_slot)) ?
                    34u : 33u, &frame, &frame_width, &frame_height, &receipt) ||
                !receipt.valid || !frame || frame_width < 18 ||
                frame_height < 18) {
                free(frame);
                free(expected);
                return 0;
            }
            for (row = 0; row < 18; ++row) {
                int column;
                for (column = 0; column < 18; ++column) {
                    const unsigned char pixel = frame[(size_t)row *
                        (size_t)frame_width + column];
                    if ((pixel & 0x0fu) != 12u) {
                        expected[(size_t)(destination->pixel_y - 1 + row) *
                                 224u + destination->pixel_x - 1 + column] =
                            pixel & 0x0fu;
                    }
                }
            }
            free(frame);
        }
        if (thing == THING_NONE || thing == THING_ENDOFLIST) {
            /* CSBWin Character.cpp::DisplayBackpackItem's exact empty-slot
             * icon selection.  The real atlas crop below must prove that the
             * production C017 layer did not leave these slots as background. */
            if (source_slot <= 5) {
                object_name_index = 212 + 2 * source_slot +
                    ((champion->wounds & (1u << source_slot)) ? 1 : 0);
            } else if (source_slot >= 10 && source_slot <= 13) {
                object_name_index = 208 + (source_slot - 10);
            } else {
                object_name_index = 204;
            }
        } else {
            object_name_index = csb_v1_boot_runtime_object_icon_index_pc34(
                profile, thing);
            if (source_slot == 1 &&
                (object_name_index == 144 || object_name_index == 30)) {
                ++object_name_index;
            }
        }
        memset(&material, 0, sizeof(material));
        memset(&receipt, 0, sizeof(receipt));
        if (object_name_index < 0 ||
            !csb_v1_csbwin_layout_0232_build_inventory_icon_material(
                &layout, (uint16_t)source_slot,
                (uint16_t)object_name_index, &material) || !material.valid ||
            !csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                graphics_path, material.graphic_index, &atlas, &atlas_width,
                &atlas_height, &receipt) || !receipt.valid || !atlas ||
            material.source_x + 16u > (uint16_t)atlas_width ||
            material.source_y + 16u > (uint16_t)atlas_height) {
            free(atlas);
            free(expected);
            return 0;
        }
        for (row = 0; row < 16; ++row) {
            memcpy(expected + (size_t)(material.destination.pixel_y + row) *
                       224u + material.destination.pixel_x,
                   atlas + (size_t)(material.source_y + row) *
                       (size_t)atlas_width + material.source_x, 16u);
        }
        free(atlas);
    }
    if (view->v1FoodWaterPanelActive) {
        const CSB_V1_Champion *native = &profile->runtime.party_state
            .Champions[view->dm1InventoryChampionOrdinal - 1];
        if (!overlay_atari_food_graphic(graphics_path, 20, expected, 80, 52, 144, 73, 8) ||
            !overlay_atari_food_graphic(graphics_path, 30, expected, 112, 60, 48, 9, 12) ||
            !overlay_atari_food_graphic(graphics_path, 31, expected, 112, 83, 48, 9, 12) ||
            (native->PoisonEventCount && !overlay_atari_food_graphic(
                graphics_path, 32, expected, 112, 105, 96, 15, 12))) {
            free(expected); return 0;
        }
        for (int bar = 0; bar < 2; ++bar) {
            int value = bar ? native->Water : native->Food;
            int width = value + 1024;
            unsigned char color = value < -512 ? 8u : value < 0 ? 11u : bar ? 14u : 5u;
            int y = bar ? 92 : 69;
            if (width == 3072) --width;
            width >>= 5;
            for (int r = 0; r < 7; ++r)
                for (int c = 0; c <= width; ++c)
                    expected[(y + 2 + r) * 224 + 115 + c] = 0;
            for (int r = 0; r < 7; ++r)
                for (int c = 0; c <= width; ++c)
                    expected[(y + r) * 224 + 113 + c] = color;
        }
    }
    if (!draw_atari_st_csbwin_inventory_life_forces(
            graphics_path, champion, expected)) {
        free(expected);
        return 0;
    }
    /* F0292 writes the inventory owner's name and title at viewport (3,3).
     * G0411 remains the leader; G0423 owns the selected inventory. */
    {
        unsigned char text_pixels[320 * 200] = {0};
        char name[CHAMPION_NAME_LENGTH + 1];
        char title[CHAMPION_TITLE_TEXT_CAPACITY];
        int title_x, text_width;
        unsigned char color = view->dm1InventoryChampionOrdinal - 1 ==
                              atari_st_native_leader(view) ? 9u : 13u;
        for (row = 0; row < 6; ++row)
            memcpy(text_pixels + (size_t)(36 + row) * 320u + 48u,
                   expected + (size_t)(3 + row) * 224u, 224u);
        format_hud_name(champion->name, name);
        format_hud_title(champion->title, title);
        draw_atari_f0040_text(&view->originalFont, text_pixels, 51, 36,
                              name, color, 12u);
        title_x = 51 + (int)strlen(name) * 6;
        if (title[0] && title[0] != ',' && title[0] != ';' && title[0] != '-')
            title_x += 6;
        draw_atari_f0040_text(&view->originalFont, text_pixels, title_x, 36,
                              title, color, 12u);
        text_width = (int)strlen(title) * 6;
        if (text_width) text_width += title_x - 51;
        else text_width = (int)strlen(name) * 6;
        for (row = 0; row < 6; ++row)
            memcpy(expected + (size_t)(3 + row) * 224u + 3u,
                   text_pixels + (size_t)(36 + row) * 320u + 51u,
                   (size_t)text_width);
    }
    /* F0292 also prints LOAD and its decimal value at (104,132)
     * and (148,132), with opaque C12 glyph backgrounds. */
    {
        unsigned char text_pixels[320 * 200] = {0};
        int owner = view->dm1InventoryChampionOrdinal - 1;
        const CSB_V1_Champion *native = &profile->runtime.party_state.Champions[owner];
        unsigned maximum = csb_v1_runtime_champion_maximum_load_pc34_compat(
            &profile->runtime, owner);
        char kg[4], max_kg[4], value[16];
        unsigned char color = (unsigned char)CSB_ChampionPanel_LoadColor(
            (int)native->Load, (int)maximum);
        format_csbwin_life_force(native->Load / 10u, kg);
        format_csbwin_life_force((maximum + 5u) / 10u, max_kg);
        snprintf(value, sizeof(value), "%s.%u/%s", kg, native->Load % 10u, max_kg);
        draw_atari_f0040_text(&view->originalFont, text_pixels, 48 + 104, 33 + 128,
                              "LOAD ", color, 12u);
        draw_atari_f0040_text(&view->originalFont, text_pixels, 48 + 148, 33 + 128,
                              value, color, 12u);
        for (row = 0; row < 6; ++row) {
            memcpy(expected + (size_t)(128 + row) * 224u + 104u,
                   text_pixels + (size_t)(161 + row) * 320u + 152u, 30u);
            memcpy(expected + (size_t)(128 + row) * 224u + 148u,
                   text_pixels + (size_t)(161 + row) * 320u + 196u,
                   strlen(value) * 6u);
        }
    }
    matches = 1;
    for (row = 0; row < height; ++row) {
        if (memcmp(framebuffer + (size_t)(33 + row) * 320u,
                   expected + (size_t)row * 224u, 224u) != 0) {
            for (int col = 0; col < 224; ++col) {
                unsigned char actual = framebuffer[(33 + row) * 320 + col];
                unsigned char wanted = expected[row * 224 + col];
                if (actual != wanted) {
                    fprintf(stderr, "C017 mismatch at %d,%d: %u != %u\n",
                            col, row, actual, wanted);
                    break;
                }
            }
            matches = 0;
            break;
        }
    }
    free(expected);
    return matches;
}

/* Walk from the saved pose using ordinary M11 commands. Only corridor
 * squares without creatures are considered for this route. */
extern void M11_GameView_TestPrepareCsbAtariSourceFrame(M11_GameViewState *);

/* Publish the current pose before querying frame-owned click bounds. */
static void prepare_atari_input_frame(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    uint32_t seed;
    int seed_valid;
    if (!profile) return;
    seed = profile->runtime.csbwin_random_seed;
    seed_valid = profile->runtime.csbwin_random_seed_valid;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    profile->runtime.csbwin_random_seed = seed;
    profile->runtime.csbwin_random_seed_valid = seed_valid;
}

static int check_atari_natural_floor_route(M11_GameViewState *view,
                                          CSB_V1_RuntimeProfile *runtime,
                                          int keep_object)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
    int parent[1024], queue[1024], route[1024];
    int width, height, head = 0, tail = 0, goal = -1, facing = -1, cell = -1;
    int start, length = 0, x, y, d, bx, by, bw, bh;
    unsigned char frame[320 * 200];
    if (!dungeon || runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count) return 0;
    width = dungeon->level_widths[runtime->current_level];
    height = dungeon->level_heights[runtime->current_level];
    if (width <= 0 || height <= 0 || width > 32 || height > 32) return 0;
    start = runtime->party_y * 32 + runtime->party_x;
    if (start < 0 || start >= 1024) return 0;
    for (x = 0; x < 1024; ++x) parent[x] = -2;
    parent[start] = -1;
    queue[tail++] = start;
    while (head < tail && goal < 0) {
        int pos = queue[head++];
        x = pos % 32; y = pos / 32;
        for (d = 0; d < 4; ++d) {
            int nx = x + dx[d], ny = y + dy[d], thing, guard, group = 0, candidate = -1;
            if (nx < 0 || ny < 0 || nx >= width || ny >= height ||
                csb_v1_dungeon_get_square_type(dungeon, runtime->current_level, nx, ny) != 1)
                continue;
            thing = csb_v1_dungeon_get_first_thing(dungeon, runtime->current_level, nx, ny);
            for (guard = 0; guard < 128 && thing >= 0 && thing != 0xfffe && thing != 0xffff; ++guard) {
                int type = (thing >> 10) & 15, relative = (((thing >> 14) & 3) - d) & 3;
                if (type == 4) group = 1;
                if ((relative == 2 || relative == 3) &&
                    csb_v1_runtime_object_icon_index(runtime, (uint16_t)thing) >= 0 &&
                    csb_v1_runtime_object_icon_index(runtime, (uint16_t)thing) != 147)
                    candidate = relative;
                thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, (uint16_t)thing);
            }
            if (!group && candidate >= 0) {
                goal = pos; facing = d; cell = candidate;
                break;
            }
        }
        for (d = 0; d < 4; ++d) {
            int nx = x + dx[d], ny = y + dy[d], pos2, thing, guard;
            if (nx < 0 || ny < 0 || nx >= width || ny >= height) continue;
            pos2 = ny * 32 + nx;
            if (parent[pos2] != -2 ||
                csb_v1_dungeon_get_square_type(dungeon, runtime->current_level, nx, ny) != 1)
                continue;
            thing = csb_v1_dungeon_get_first_thing(dungeon, runtime->current_level, nx, ny);
            for (guard = 0; guard < 128 && thing >= 0 && thing != 0xfffe && thing != 0xffff; ++guard) {
                if (((thing >> 10) & 15) == 4) break;
                thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, (uint16_t)thing);
            }
            if (thing >= 0 && thing != 0xfffe && thing != 0xffff) continue;
            parent[pos2] = pos;
            queue[tail++] = pos2;
        }
    }
    if (goal < 0) return 0;
    for (x = goal; parent[x] >= 0; x = parent[x]) route[length++] = x;
    for (x = length - 1; x >= 0; --x) {
        int next = route[x], delta = next % 32 - runtime->party_x;
        int delta_y = next / 32 - runtime->party_y;
        int dir = delta == 1 ? 1 : delta == -1 ? 3 : delta_y == 1 ? 2 : 0;
        for (d = 0; d < 4 && (runtime->party_dir & 3) != dir; ++d)
            (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_TURN_RIGHT);
        if ((runtime->party_dir & 3) != dir) return 0;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_UP);
        if (runtime->party_x != next % 32 || runtime->party_y != next / 32) return 0;
    }
    for (d = 0; d < 4 && (runtime->party_dir & 3) != facing; ++d)
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_TURN_RIGHT);
    if ((runtime->party_dir & 3) != facing) return 0;
    prepare_atari_input_frame(view);
    M11_GameView_Draw(view, frame, 320, 200);
    if (!M11_GameView_GetCsbAtariFloorClickBounds(view, cell, &bx, &by, &bw, &bh)) {
        view->csbAtariStSourceViewportValid = 0;
        return 0;
    }
    (void)M11_GameView_HandlePointer(view, bx + bw / 2, by + bh / 2, 1);
    (void)M11_GameView_HandlePointerButtonRelease(
        view, bx + bw / 2, by + bh / 2, DM1_V1_MOUSE_MASK_LEFT_PC34);
    view->csbAtariStSourceViewportValid = 0;
    {
        unsigned short hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
        int relative, drop_x, drop_y;
        if (hand == THING_NONE) return 0;
        if (keep_object) return 1;
        relative = (((hand >> 14) & 3) - facing) & 3;
        if (relative != 2 && relative != 3) return 0;
        drop_x = relative == 2 ? 145 : 75;
        drop_y = 135;
        (void)M11_GameView_HandlePointer(view, drop_x, drop_y, 1);
        (void)M11_GameView_HandlePointerButtonRelease(
            view, drop_x, drop_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        return DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view) == THING_NONE;
    }
}

/* F0172 maps each wall sensor's one-based local ornament to the level's
 * ornament table. F0192 identifies the Vi Altar as global ornament 2. */
static int atari_vi_altar_wall(const CSB_V1_DungeonData *dungeon,
                              int level, int x, int y, int side)
{
    int thing, guard, ordinal = 0;
    uint8_t global;
    if (csb_v1_dungeon_get_square_type(dungeon, level, x, y) != 0) return 0;
    thing = csb_v1_dungeon_get_first_thing(dungeon, level, x, y);
    for (guard = 0; guard < 128 && thing >= 0 && thing != 0xfffe && thing != 0xffff; ++guard) {
        int type = (thing >> 10) & 15, size = 0;
        if (type > 3) break; /* Sensor is the last wall thing type. */
        if (type == 3 && ((thing >> 14) & 3) == side) {
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)thing, NULL, NULL, &size);
            if (record && size >= 6) ordinal = record[5] >> 4;
        }
        thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, (uint16_t)thing);
    }
    return ordinal > 0 && csb_v1_dungeon_get_wall_ornament_index(
        dungeon, level, ordinal - 1, &global) && global == 2;
}

static int check_atari_natural_vi_altar(M11_GameViewState *view,
                                        CSB_V1_RuntimeProfile *runtime)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
    int parent[1024], queue[1024], route[1024];
    int width, height, head = 0, tail = 0, goal = -1, facing = -1;
    int start, length = 0, x, y, d, bx, by, bw, bh;
    unsigned char frame[320 * 200];
    if (!dungeon || runtime->current_level < 0 || runtime->current_level >= dungeon->level_count) return 0;
    width = dungeon->level_widths[runtime->current_level];
    height = dungeon->level_heights[runtime->current_level];
    if (width <= 0 || height <= 0 || width > 32 || height > 32) return 0;
    start = runtime->party_y * 32 + runtime->party_x;
    if (start < 0 || start >= 1024) return 0;
    for (x = 0; x < 1024; ++x) parent[x] = -2;
    parent[start] = -1;
    queue[tail++] = start;
    while (head < tail && goal < 0) {
        int pos = queue[head++];
        x = pos % 32; y = pos / 32;
        for (d = 0; d < 4; ++d) {
            int nx = x + dx[d], ny = y + dy[d], next, thing, guard;
            if (nx < 0 || ny < 0 || nx >= width || ny >= height) continue;
            if (atari_vi_altar_wall(dungeon, runtime->current_level, nx, ny, (d + 2) & 3)) {
                goal = pos; facing = d; break;
            }
            next = ny * 32 + nx;
            if (parent[next] != -2 || csb_v1_dungeon_get_square_type(
                    dungeon, runtime->current_level, nx, ny) != 1) continue;
            thing = csb_v1_dungeon_get_first_thing(dungeon, runtime->current_level, nx, ny);
            for (guard = 0; guard < 128 && thing >= 0 && thing != 0xfffe && thing != 0xffff; ++guard) {
                if (((thing >> 10) & 15) == 4) break;
                thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, (uint16_t)thing);
            }
            if (thing >= 0 && thing != 0xfffe && thing != 0xffff) continue;
            parent[next] = pos; queue[tail++] = next;
        }
    }
    if (goal < 0) return 0;
    for (x = goal; parent[x] >= 0; x = parent[x]) route[length++] = x;
    for (x = length - 1; x >= 0; --x) {
        int next = route[x], delta = next % 32 - runtime->party_x;
        int delta_y = next / 32 - runtime->party_y;
        int dir = delta == 1 ? 1 : delta == -1 ? 3 : delta_y == 1 ? 2 : 0;
        for (d = 0; d < 4 && (runtime->party_dir & 3) != dir; ++d)
            (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_TURN_RIGHT);
        if ((runtime->party_dir & 3) != dir) return 0;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_UP);
        if (runtime->party_x != next % 32 || runtime->party_y != next / 32) return 0;
    }
    for (d = 0; d < 4 && (runtime->party_dir & 3) != facing; ++d)
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_TURN_RIGHT);
    if ((runtime->party_dir & 3) != facing) return 0;
    prepare_atari_input_frame(view);
    M11_GameView_Draw(view, frame, 320, 200);
    if (!M11_GameView_GetCsbAtariViAltarClickBounds(view, &bx, &by, &bw, &bh)) {
        view->csbAtariStSourceViewportValid = 0;
        return 0;
    }
    {
        unsigned short hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
        int sx, sy;
        if (hand == THING_NONE) {
            view->csbAtariStSourceViewportValid = 0;
            return 0;
        }
        sx = bx + bw / 2;
        sy = by + bh / 2;
        (void)M11_GameView_HandlePointer(view, sx, sy, 1);
        (void)M11_GameView_HandlePointerButtonRelease(view, sx, sy, DM1_V1_MOUSE_MASK_LEFT_PC34);
        view->csbAtariStSourceViewportValid = 0;
        if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view) != THING_NONE) return 0;
        prepare_atari_input_frame(view);
        M11_GameView_Draw(view, frame, 320, 200);
        if (!M11_GameView_GetCsbAtariViAltarClickBounds(view, &bx, &by, &bw, &bh)) {
            view->csbAtariStSourceViewportValid = 0;
            return 0;
        }
        (void)M11_GameView_HandlePointer(view, bx + bw / 2, by + bh / 2, 1);
        (void)M11_GameView_HandlePointerButtonRelease(view, bx + bw / 2, by + bh / 2,
                                                      DM1_V1_MOUSE_MASK_LEFT_PC34);
        view->csbAtariStSourceViewportValid = 0;
        return (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view) & 0x3fff) == (hand & 0x3fff);
    }
}

static void check_atari_vi_altar_route(const M11_GameLaunchSpec *spec)
{
    M11_GameViewState view;
    CSB_V1_BootProfile *profile;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, spec)) {
        CHECK(0, "Atari Vi Altar route session starts");
        M11_GameView_Shutdown(&view);
        return;
    }
    profile = (CSB_V1_BootProfile *)view.csbBootProfile;
    CHECK(profile && check_atari_natural_floor_route(&view, &profile->runtime, 1) &&
              check_atari_natural_vi_altar(&view, &profile->runtime),
          "Atari saved pose walks with an original object to the Vi Altar and transfers it through rendered clicks");
    M11_GameView_Shutdown(&view);
}

/* A disposable original MINI session exercises the viewport's held-object
 * click. Pose selection is controlled here so every source record remains
 * original and the test does not depend on a particular walking route. */
static void check_atari_floor_drop(const M11_GameLaunchSpec *spec)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    static const int click_x[4] = {64, 150, 145, 75};
    static const int click_y[4] = {158, 158, 135, 135};
    M11_GameViewState view;
    CSB_V1_BootProfile *profile;
    CSB_V1_RuntimeProfile *runtime;
    uint16_t grabbed = THING_NONE;
    int x, y, cell = -1, target_x = -1, target_y = -1, dir;
    int found = 0, thing, guard;

    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, spec)) {
        CHECK(0, "disposable Atari floor interaction session starts");
        M11_GameView_Shutdown(&view);
        return;
    }
    profile = (CSB_V1_BootProfile *)view.csbBootProfile;
    runtime = profile ? &profile->runtime : NULL;
    CHECK(runtime && runtime->dungeon_handle, "Atari floor interaction has a dungeon");
    if (!runtime || !runtime->dungeon_handle) goto done;
    CHECK(check_atari_natural_floor_route(&view, runtime, 0),
          "Atari saved pose walks to a rendered object, picks it up and drops it");
    dir = runtime->party_dir & 3;
    for (x = 0; x < runtime->dungeon_handle->level_widths[runtime->current_level] && !found; ++x) {
        for (y = 0; y < runtime->dungeon_handle->level_heights[runtime->current_level] && !found; ++y) {
            if (csb_v1_dungeon_get_square_type(runtime->dungeon_handle,
                    runtime->current_level, x, y) != 1) continue;
            runtime->party_x = x;
            runtime->party_y = y;
            for (cell = 0; cell < 4; ++cell) {
                if (csb_v1_runtime_grab_floor_object_for_view_cell_pc34(
                        runtime, cell, &grabbed)) {
                    target_x = x + (cell >= 2 ? dx[dir] : 0);
                    target_y = y + (cell >= 2 ? dy[dir] : 0);
                    found = 1;
                    break;
                }
            }
        }
    }
    CHECK(found, "original Atari dungeon supplies a grabbable floor object");
    if (!found) goto done;
    CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&view, grabbed),
          "M11 receives the original floor object");
    (void)M11_GameView_HandlePointer(&view, click_x[cell], click_y[cell], 1);
    (void)M11_GameView_HandlePointerButtonRelease(
        &view, click_x[cell], click_y[cell], DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) == THING_NONE &&
              runtime->party_state.LeaderHandThing == THING_NONE,
          "Atari pile click releases the leader hand");
    thing = csb_v1_dungeon_get_first_thing(runtime->dungeon_handle,
        runtime->current_level, target_x, target_y);
    for (guard = 0; guard < 128 && thing != 0xfffe && thing != 0xffff; ++guard) {
        if (((uint16_t)thing & 0x3fffu) == (grabbed & 0x3fffu)) break;
        thing = csb_v1_dungeon_f0159_get_next_thing_pc34(
            runtime->dungeon_handle, (uint16_t)thing);
    }
    CHECK(guard < 128 && thing != 0xfffe && thing != 0xffff &&
              (((thing >> 14) & 3) == ((dir + cell) & 3)),
          "Atari pile click links the original object in its selected cell");
done:
    M11_GameView_Shutdown(&view);
}

/* F0377/F0664 on Amiga uses native C696 zones. The held mouse
 * remains owned while the same closed imaginary wall is ahead. */
static int csb_test_read_wall_mouse(void *user, struct M11_Dm1CurrentMouseState *out)
{
    ++*(int *)user;
    out->buttons = 2;
    return 1;
}

static void check_amiga_imaginary_wall_click(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    unsigned char raw[160] = {0};
    unsigned char layout[32] = {0xfc,0x0d,0,1,2,0xe8,2,0xea,
        0,9,0,4,0,80,0,56,0,2,2,0xe8,0,111,0,14,0,1,2,0xe8,0,112,0,14};
    int reads = 0;
    CHECK(view && profile && dungeon, "allocate Amiga wall click fixture");
    if (!view || !profile || !dungeon) goto done;
    csb_v1_runtime_init(&profile->runtime, NULL);
    profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    profile->runtime.variant_id = profile->variant_id;
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.champion_count = 1;
    profile->runtime.leader_index = 0;
    profile->runtime.party_state.LeaderHandThing = 0xffff;
    profile->runtime.party_x = 0;
    profile->runtime.party_y = 1;
    profile->runtime.party_dir = 0;
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 1;
    dungeon->level_heights[0] = 2;
    dungeon->level_offsets[0] = 80;
    dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 62;
    dungeon->square_first_thing_count = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    raw[80] = 0xc1; /* closed imaginary wall ahead */
    raw[81] = 0x98;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(0);
    view->csbAmigaLayout696 = layout;
    view->csbAmigaLayout696Size = sizeof(layout);
    view->world.party.championCount = 1;
    view->world.party.activeChampionIndex = -1;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 100;
    /* This fixture exercises the click owner, not the native death tick. */
    view->championDeathHandledMask = 1;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    strcpy(view->sourceId, "csb");
    view->dm1CurrentMouse.readCurrent = csb_test_read_wall_mouse;
    view->dm1CurrentMouse.user = &reads;
    CHECK(M11_GameView_HandlePointerButton(view, 112, 47, 2) ==
              M11_GAME_INPUT_REDRAW && reads == 1 &&
              view->dm1PressingClosedWall && view->dm1SourcePointerHidden,
          "Amiga F0664 holds closed imaginary wall at C746");
    dungeon->raw_data = NULL; /* The fixture owns the stack bytes. */
    csb_v1_dungeon_set_current(NULL);
done:
    free(dungeon);
    free(profile);
    free(view);
}

/* Original A31M/A33M/A35E/A35M C696 has C110 width 39 at the
 * screen's right edge. C111 anchors it at x=281, and C112 gives
 * C113..C116 19x14 cells. G0447 must not treat x=274..280 as C125/C128. */
static void check_csb_amiga_champion_icon_bounds(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
    };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    size_t i;
    CHECK(view && profile, "allocate native Amiga icon bounds fixture");
    if (!view || !profile) goto done;
    M11_GameView_Init(view);
    csb_v1_runtime_init(&profile->runtime, NULL);
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.champion_count = 1;
    profile->runtime.leader_index = 0;
    profile->runtime.party_state.LeaderHandThing = THING_NONE;
    profile->runtime.party_state.PartyDirection = 0;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    strcpy(view->sourceId, "csb");
    view->world.party.championCount = 1;
    view->world.party.activeChampionIndex = 0;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 100;
    view->championDeathHandledMask = 1;
    for (i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        int row, x;
        profile->variant_id = variants[i];
        profile->runtime.variant_id = variants[i];
        for (row = 0; row < 2; ++row) {
            profile->runtime.party_state.Champions[0].Cell = row ? 3 : 0;
            view->csbAmigaHeldChampionIconOrdinal = 0;
            for (x = 274; x <= 280; ++x) {
                CHECK(M11_GameView_HandlePointerButton(
                          view, x, row ? 21 : 7, M11_DM1_MOUSE_MASK_LEFT) ==
                          M11_GAME_INPUT_IGNORED &&
                          view->csbAmigaHeldChampionIconOrdinal == 0,
                      "Amiga C113/C116 left seam is inert");
            }
            CHECK(M11_GameView_HandlePointerButton(
                      view, 281, row ? 21 : 7, M11_DM1_MOUSE_MASK_LEFT) ==
                      M11_GAME_INPUT_REDRAW &&
                      view->csbAmigaHeldChampionIconOrdinal ==
                          (unsigned int)(row ? 4 : 1),
                  "Amiga C113/C116 first pixel picks up its champion");
        }
    }
    view->csbBootProfile = NULL;
    M11_GameView_Shutdown(view);
    csb_v1_runtime_cleanup(&profile->runtime);
done:
    free(profile);
    free(view);
}

/* Exercise the real pointer dispatcher with independent G0411 and G0423.
 * PANEL.C F0355 opens another champion's inventory without changing the
 * leader. CLIKCHAM.C F0367 selects that inventory owner before G0455
 * resolves a hand box. The two-champion party is a minimal runtime fixture. */
static void check_csb_inventory_owner_status_hand_selects_leader(
    CSB_V1_VariantId variant)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CHECK(view && profile, "allocate CSB status dispatch fixture");
    if (!view || !profile) goto done;
    M11_GameView_Init(view);
    csb_v1_runtime_init(&profile->runtime, NULL);
    profile->variant_id = variant;
    profile->runtime.variant_id = profile->variant_id;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 2;
    profile->runtime.champion_count = 2;
    profile->runtime.leader_index = 0;
    profile->runtime.party_state.LeaderIndex = 0;
    profile->runtime.party_state.LeaderHandThing = THING_NONE;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    strcpy(view->sourceId, "csb");
    view->world.party.championCount = 2;
    view->world.party.activeChampionIndex = 0;
    for (int i = 0; i < 2; ++i) {
        profile->runtime.party_state.Champions[i].CurrentHealth = 100;
        view->world.party.champions[i].present = 1;
        view->world.party.champions[i].hp.current = 100;
    }
    CHECK(M11_GameView_HandlePointerButton(view, 120, 15, 2) ==
              M11_GAME_INPUT_REDRAW &&
          view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 2 &&
          profile->runtime.leader_index == 0,
          "opening champion 2 inventory preserves champion 1 as leader");
    CHECK(M11_GameView_HandlePointerButton(view, 77, 15, 2) ==
              M11_GAME_INPUT_REDRAW &&
          profile->runtime.leader_index == 1 &&
          profile->runtime.party_state.LeaderIndex == 1 &&
          view->dm1InventoryChampionOrdinal == 2 &&
          !view->v1InventoryDragActive,
          "F0367 selects the open inventory owner before the hand slot");
    view->csbBootProfile = NULL;
    M11_GameView_Shutdown(view);
    csb_v1_runtime_cleanup(&profile->runtime);
done:
    free(profile);
    free(view);
}

/* GAMELOOP.C ages movement locks once before its input wait loop.
 * Repeated commands in the same source tick must not age that clock. */
static void check_csb_input_does_not_advance_clock(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    unsigned char raw[160] = {0};
    CHECK(view && profile && dungeon, "allocate CSB input clock fixture");
    if (!view || !profile || !dungeon) goto done;
    csb_v1_runtime_init(&profile->runtime, NULL);
    profile->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    profile->runtime.variant_id = profile->variant_id;
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.champion_count = 1;
    profile->runtime.leader_index = 0;
    profile->runtime.party_state.LeaderHandThing = 0xffff;
    profile->runtime.party_y = 1;
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 1;
    dungeon->level_heights[0] = 2;
    dungeon->level_offsets[0] = 80;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    raw[80] = 0xc1;
    raw[81] = 0x98;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(0);
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    strcpy(view->sourceId, "csb");
    view->world.party.championCount = 1;
    view->world.party.activeChampionIndex = -1;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 100;
    view->championDeathHandledMask = 1;
    view->world.gameTick = 123;
    view->world.disabledMovementTicks = 3;
    view->world.projectileDisabledMovementTicks = 4;
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_TURN_RIGHT) ==
              M11_GAME_INPUT_REDRAW, "first CSB turn accepted");
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_TURN_RIGHT) ==
              M11_GAME_INPUT_REDRAW, "second CSB turn accepted");
    CHECK(profile->runtime.party_dir == 2, "both CSB turns applied");
    CHECK(view->world.gameTick == 123 &&
              view->world.disabledMovementTicks == 3 &&
              view->world.projectileDisabledMovementTicks == 4,
          "input does not advance source clock or movement locks");
    dungeon->raw_data = NULL;
    csb_v1_dungeon_set_current(NULL);
    profile->runtime.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile->runtime);
done:
    free(dungeon);
    free(profile);
    free(view);
}

/* Check the container only. A present but invalid archive or missing
 * member must still reach the boot validation and fail the test. */
static int csb_test_media_container_missing(const char *path)
{
    char container[2048];
    const char *member;
    size_t length;
    struct stat status;
    if (!path || !path[0]) return 1;
    member = strstr(path, "::");
    length = member ? (size_t)(member - path) : strlen(path);
    if (!length || length >= sizeof(container)) return 0;
    memcpy(container, path, length);
    container[length] = '\0';
    if (stat(container, &status) == 0) return 0;
    return errno == ENOENT || errno == ENOTDIR;
}

int main(void)
{
    check_csb_inventory_owner_status_hand_selects_leader(CSB_V1_VARIANT_REFERENCE_I34_EN);
    check_csb_inventory_owner_status_hand_selects_leader(CSB_V1_VARIANT_ST20_EN);
    check_csb_inventory_owner_status_hand_selects_leader(CSB_V1_VARIANT_ST21_EN);
    char fallback[1024];
    const char *data_dir = csb_data_dir(fallback, sizeof(fallback));
    const char *csbwin_data_dir = getenv("FIRESTAFF_CSBWIN_DATA_DIR");
    const char *csbwin_resume_data_dir =
        getenv("FIRESTAFF_CSBWIN_REAL_DATA_DIR");
    const char *csbwin_resume_save = getenv("FIRESTAFF_CSBWIN_REAL_SAVE");
    const char *fmtowns_data_dir = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    const char *fmtowns_user_save = getenv("FIRESTAFF_CSB_FMTOWNS_USER_SAVE");
    const char *mode_text = getenv("FIRESTAFF_CSB_PRESENTATION_MODE");
    const char *atari_mini = getenv("FIRESTAFF_CSB_ATARI_MINI");
    const char *csbwin_graphics = getenv("FIRESTAFF_CSBWIN_GRAPHICS");
    const char *quicksave_path = getenv("FIRESTAFF_CSB_TEST_QUICKSAVE_PATH");
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    unsigned char framebuffer[320 * 200];
    int tick;
    int x;
    int y;
    int c013_nonblack = 0;
    int viewport_nonblack = 0;
    int relaunch_save_available = 0;
    uint32_t relaunch_game_time = 0u;
    int relaunch_level = -1;
    int relaunch_x = -1;
    int relaunch_y = -1;
    int relaunch_dir = -1;
    const M11_AssetSlot *c013;
    unsigned char *decoded = NULL;
    int decoded_w = 0;
    int decoded_h = 0;
    CSB_V1_StartupGraphicDecodeReceipt_PC34 decode_receipt;

    /* F31E/F31J has its own zone-addressed G0447 ordering.  Exercise the
     * production M11 resume route against an authentic CSBGAME.DAT: C012
     * must select from C151, C007 must toggle only from C187, and the
     * right-button C007 tile must still toggle through the native table.
     * ReDMCSB COMMAND.C:374-396 (MEDIA730/731), layout-696 C151/C187. */
    check_csb_input_does_not_advance_clock();
    check_amiga_imaginary_wall_click();
    check_csb_amiga_champion_icon_bounds();
    if (getenv("FIRESTAFF_CSB_FMTOWNS_UI_DEATH_TEST") &&
        fmtowns_data_dir && fmtowns_user_save) {
        CSB_V1_BootStartupLaunch_PC34 launch = {0};
        CSB_V1_RuntimeStartupHandoffReceipt_PC34 handoff = {0};
        CSB_V1_RuntimeProfile *runtime;
        int icon;
        CHECK(csb_v1_boot_startup_launch_alloc_with_variant_pc34(
                  fmtowns_data_dir, NULL, NULL, NULL, NULL,
                  CSB_V1_VARIANT_FMTOWNS_JA, &launch) && launch.profile,
              "native F31 Japanese profile opens");
        if (!launch.profile) return 1;
        CHECK(csb_v1_boot_apply_startup_handoff_pc34(
                  launch.profile, fmtowns_user_save, NULL, &handoff),
              "native F31 save resumes");
        if (!handoff.direct_resume_loaded) {
            csb_v1_boot_startup_launch_cleanup_pc34(&launch);
            return 1;
        }
        runtime = &launch.profile->runtime;
        CHECK(csb_v1_runtime_set_leader(runtime, 0) >= 0,
              "native F31 first champion becomes leader");
        M11_GameView_Init(&view);
        view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        view.csbBootProfile = launch.profile;
        view.inventoryPanelActive = 1;
        view.dm1InventoryChampionOrdinal = 1;
        (void)DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view);
        icon = ((runtime->party_state.Champions[0].Cell + 4 -
                 runtime->party_dir) & 3) + 1;
        view.inventoryPanelActive = 1;
        view.dm1InventoryChampionOrdinal = 1;
        view.v1EyePressActive = 1;
        view.dm1EyeDelayPending = 1;
        view.dm1PressingMouth = 1;
        view.dm1PressingClosedWall = 1;
        view.dm1IgnoreMouseMovements = 1;
        view.dm1SourcePointerHidden = 1;
        view.dm1HeldChampionIconOrdinal = (unsigned int)icon;
        view.dm1SourceMouseBound.active = 1;
        runtime->party_state.Champions[0].CurrentHealth = 0;
        (void)DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view);
        CHECK(!view.inventoryPanelActive && !view.dm1InventoryChampionOrdinal &&
              !view.v1EyePressActive && !view.dm1EyeDelayPending &&
              !view.dm1PressingMouth && !view.dm1PressingClosedWall &&
              !view.dm1IgnoreMouseMovements &&
              !view.dm1SourcePointerHidden && !view.dm1HeldChampionIconOrdinal &&
              !view.dm1SourceMouseBound.active,
              "native F31 death closes its inventory and releases owned holds");
        view.csbBootProfile = NULL;
        csb_v1_boot_startup_launch_cleanup_pc34(&launch);
        return failures ? 1 : 0;
    }
    if (fmtowns_data_dir && fmtowns_data_dir[0] &&
        fmtowns_user_save && fmtowns_user_save[0]) {
        const CSB_V1_BootProfile *fmtowns_profile;
        memset(&spec, 0, sizeof(spec));
        spec.title = "CHAOS STRIKES BACK";
        spec.gameId = "csb";
        spec.sourceId = "csb";
        spec.dataDir = fmtowns_data_dir;
        spec.savePath = fmtowns_user_save;
        spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
        spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        spec.presentationWidth = 320;
        spec.presentationHeight = 200;
        M11_GameView_Init(&view);
        CHECK(M11_GameView_Start(&view, &spec),
              "real FM Towns CSBGAME.DAT opens the F31 live runtime");
        fmtowns_profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
        CHECK(fmtowns_profile &&
                  (fmtowns_profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
                   fmtowns_profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) &&
                  view.csbState.level_loaded &&
                  !view.csbState.startup_entrance_active,
              "real FM Towns save reaches a native live HUD session");
        view.world.party.activeChampionIndex = 1;
        CHECK(M11_GameView_HandlePointerButton(
                  &view, 0, 14, M11_DM1_MOUSE_MASK_LEFT) ==
                  M11_GAME_INPUT_REDRAW &&
                  view.world.party.activeChampionIndex == 0 &&
                  !view.inventoryPanelActive,
              "real FM Towns C012 status box selects without opening C017");
        CHECK(M11_GameView_HandlePointerButton(
                  &view, 43, 14, M11_DM1_MOUSE_MASK_LEFT) ==
                  M11_GAME_INPUT_REDRAW && view.inventoryPanelActive,
              "real FM Towns C007 bar opens C017 through native G0447");
        CHECK(M11_GameView_HandlePointerButton(
                  &view, 0, 14, M11_DM1_MOUSE_MASK_RIGHT) ==
                  M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
              "real FM Towns right-button C007 tile closes C017 through native G0447");
        M11_GameView_Shutdown(&view);
        if (failures) return 1;
        puts("PASS: FM Towns native G0447 HUD input route");
        return 0;
    }

    /* A real legacy CSBWin save bypasses ANIM.C just as LOADSAVE.C F0435
     * does.  The regular C001--C005 regression below deliberately has no
     * save and therefore cannot prove that the post-load C232 HUD and
     * C0128 viewport reach the user-visible M11 page.  Keep this opt-in
     * corpus path ahead of it: an explicit source save must never be
     * mistaken for a title-only boot. */
    if (csbwin_resume_data_dir && csbwin_resume_data_dir[0] &&
        csbwin_resume_save && csbwin_resume_save[0]) {
        const CSB_V1_BootProfile *profile;

        memset(&spec, 0, sizeof(spec));
        spec.title = "CHAOS STRIKES BACK";
        spec.gameId = "csb";
        spec.sourceId = "csb";
        spec.dataDir = csbwin_resume_data_dir;
        spec.savePath = csbwin_resume_save;
        spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
        spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        spec.presentationWidth = 320;
        spec.presentationHeight = 200;
        M11_GameView_Init(&view);
        CHECK(M11_GameView_Start(&view, &spec),
              "stock CSBWin csbgame2.dat opens the F0435 runtime route");
        profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
        CHECK(profile &&
                  (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
                   profile->variant_id == CSB_V1_VARIANT_ST21_EN) &&
                  profile->runtime.current_level == 4 &&
                  profile->runtime.party_x == 22 &&
                  profile->runtime.party_y == 18 &&
                  profile->runtime.party_dir == 2 &&
                  profile->runtime.party_state.ChampionCount == 2 &&
                  !view.csbState.startup_title_active &&
                  view.csbAtariStRuntimeHandoffComplete,
              "stock CSBWin resume reaches its saved Atari ST runtime state");
        CHECK(view.originalFontAvailable &&
                  M11_Font_IsLoaded(&view.originalFont) &&
                  M11_Font_ResolvedGraphicIndex(&view.originalFont) ==
                      M11_FONT_GRAPHIC_INDEX_LEGACY,
              "stock CSBWin binds raw C822D M653 without a PC or host fallback");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        for (y = 33; y < 169; ++y) {
            for (x = 0; x < 224; ++x) {
                if (framebuffer[y * 320 + x] != 0u) ++viewport_nonblack;
            }
        }
        CHECK(viewport_nonblack > 0,
              "stock CSBWin resume presents source-owned C0128 viewport pixels");
        CHECK(profile && check_atari_st_c232_hud_frame(profile->graphics_path,
                                                        framebuffer),
              "stock CSBWin resume presents every C232-owned HUD pixel");
        CHECK(check_atari_st_champion_status_name(&view, framebuffer, 0) &&
                  check_atari_st_champion_status_name(&view, framebuffer, 1),
              "stock CSBWin resume draws both live F0292 C232 champion names");
        CHECK(check_atari_st_candidate_status_frame(&view),
              "Atari F0291 suppresses the matching candidate status frame");
        if (profile) {
            /* Exercise the source-owned death display without changing the
             * original save or the subsequent live runtime route. */
            CSB_V1_BootProfile *mutable_profile = (CSB_V1_BootProfile *)profile;
            int health = mutable_profile->runtime.party_state.Champions[1].CurrentHealth;
            mutable_profile->runtime.party_state.Champions[1].CurrentHealth = 0;
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            CHECK(check_atari_st_dead_status(profile->graphics_path, &view,
                                              framebuffer, 1),
                  "Atari F0292 draws the complete C008 dead box and C13 name without live bars");
            mutable_profile->runtime.party_state.Champions[1].CurrentHealth = health;
        }
        /* COMMAND.C F0361/F0380 routes a turn through the CSB GAMEBLOCK,
         * not the generic DM1 world mirror.  A right turn is safe to prove
         * against the stock save: it mutates only the live party direction
         * and formation, leaves the source save untouched, and forces the
         * subsequent C0128 composition to consume the new orientation. */
        CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) ==
                  M11_GAME_INPUT_REDRAW &&
                  profile->runtime.party_dir == 3 &&
                  profile->runtime.party_state.PartyDirection == 3 &&
                  view.world.party.direction == 3,
              "stock CSBWin resume routes TURN RIGHT through the live GAMEBLOCK");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        CHECK(check_atari_st_c232_hud_frame(profile->graphics_path,
                                            framebuffer),
              "stock CSBWin turn redraw keeps the complete C232 HUD composition");
        /* This stock save is enclosed at its restored pose: C0128's west
         * cell is a source wall.  The command must still reach F0380's live
         * queue and then preserve the GAMEBLOCK pose; ignoring the input or
         * walking through the source wall would both be regressions. */
        CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                  M11_GAME_INPUT_REDRAW &&
                  profile->runtime.last_input_dispatch.dequeued &&
                  profile->runtime.last_input_dispatch.command ==
                      DM1_V1_COMMAND_MOVE_FORWARD &&
                  profile->runtime.party_x == 22 &&
                  profile->runtime.party_y == 18 &&
                  view.world.party.mapX == 22 && view.world.party.mapY == 18,
              "stock CSBWin resume preserves the source wall-blocked movement result");
        /* The restored GAMEBLOCK has exactly two living champions.  F1/F2
         * must select those source slots directly: opening the first panel,
         * switching to the second, then pressing F2 again closes that same
         * panel.  This prevents the resume route from falling back to the
         * synthetic Atari-MINI champion fixture. */
        CHECK(M11_GameView_HandleInput(
                  &view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                  M11_GAME_INPUT_REDRAW && view.inventoryPanelActive &&
                  view.world.party.activeChampionIndex == 0,
              "stock CSBWin F1 opens the first restored champion inventory");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        CHECK(profile && check_atari_st_c017_inventory_viewport(
                             profile->graphics_path, &view, framebuffer),
              "stock CSBWin F1 presents C017, C033/C034 and C232 source icons");
        {
            CSB_V1_CSBWinLayout0232 layout;
            memset(&layout, 0, sizeof(layout));
            DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&view);
            CHECK(profile && csb_v1_csbwin_layout_0232_read_graphics_dat(
                                 profile->graphics_path, &layout) && layout.valid &&
                      M11_GameView_HandlePointerButton(
                          &view, 48 + (layout.mouth_box.x1 + layout.mouth_box.x2) / 2,
                          33 + (layout.mouth_box.y1 + layout.mouth_box.y2) / 2,
                          M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW &&
                      view.inventoryPanelActive && view.v1FoodWaterPanelActive,
                  "stock CSBWin C232 mouth wins over the overlapping top-row route");
            {
                const struct ChampionState_Compat *champion =
                    &view.world.party.champions[view.world.party.activeChampionIndex];
                CSB_V1_StartupGraphicDecodeReceipt_PC34 label_receipt;
                unsigned char *food_label = NULL;
                int label_width = 0;
                int label_height = 0;
                int bar_width = ((int)champion->food + 1024) / 32;
                int water_bar_width = ((int)champion->water + 1024) / 32;
                unsigned char bar_color = champion->food < -512 ? 8u :
                    (champion->food < 0 ? 11u : 5u);
                unsigned char water_bar_color = champion->water < -512 ? 8u :
                    (champion->water < 0 ? 11u : 14u);
                int label_pixel = -1;

                if (bar_width >= 96) bar_width = 95;
                if (water_bar_width >= 96) water_bar_width = 95;
                memset(framebuffer, 0, sizeof(framebuffer));
                M11_GameView_Draw(&view, framebuffer, 320, 200);
                CHECK(check_atari_food_covers_maximum_values(
                          profile->graphics_path, &view, framebuffer),
                      "Atari F0345 covers overlapping F0290 maximum values");
                CHECK(bar_width >= 0 &&
                          framebuffer[(33 + 69) * 320 + 113] == bar_color &&
                          framebuffer[(33 + 92) * 320 + 113] == water_bar_color &&
                          framebuffer[(33 + 69) * 320 + 113 + bar_width + 1] == 12u &&
                          framebuffer[(33 + 92) * 320 + 113 + water_bar_width + 1] == 12u,
                      "stock CSBWin mouth frame uses Viewport.cpp food/water bar geometry");
                memset(&label_receipt, 0, sizeof(label_receipt));
                CHECK(profile && csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                                     profile->graphics_path, 30u, &food_label,
                                     &label_width, &label_height, &label_receipt) &&
                          label_receipt.valid && food_label &&
                          label_width >= layout.food_label_box.x2 -
                              layout.food_label_box.x1 + 1 &&
                          label_height >= layout.food_label_box.y2 -
                              layout.food_label_box.y1 + 1,
                      "stock CSBWin mouth frame resolves real C030 label material");
                if (food_label) {
                    int pixel;
                    for (pixel = 0; pixel < label_width * label_height; ++pixel) {
                        if (food_label[pixel] != 0u) {
                            label_pixel = pixel;
                            break;
                        }
                    }
                    CHECK(label_pixel >= 0 &&
                              framebuffer[(33 + layout.food_label_box.y1 +
                                           label_pixel / label_width) * 320 +
                                          layout.food_label_box.x1 +
                                          label_pixel % label_width] ==
                                  food_label[label_pixel],
                          "stock CSBWin mouth frame copies C030 at C232's decoded destination");
                }
                free(food_label);
                {
                    CSB_V1_StartupGraphicDecodeReceipt_PC34 poison_receipt;
                    unsigned char *poison_label = NULL;
                    int poison_width = 0;
                    int poison_height = 0;
                    int poison_pixel = -1;

                    view.csbwinPoisonCount[
                        view.world.party.activeChampionIndex] = 1u;
                    memset(framebuffer, 0, sizeof(framebuffer));
                    M11_GameView_Draw(&view, framebuffer, 320, 200);
                    memset(&poison_receipt, 0, sizeof(poison_receipt));
                    CHECK(profile && csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                                         profile->graphics_path, 32u, &poison_label,
                                         &poison_width, &poison_height,
                                         &poison_receipt) && poison_receipt.valid &&
                              poison_label && poison_width >=
                                  layout.poison_box.x2 - layout.poison_box.x1 + 1 &&
                              poison_height >=
                                  layout.poison_box.y2 - layout.poison_box.y1 + 1,
                          "CSBWin poisonCount route resolves real C032 material");
                    if (poison_label) {
                        int pixel;
                        for (pixel = 0; pixel < poison_width * poison_height; ++pixel) {
                            if (poison_label[pixel] != 0u) {
                                poison_pixel = pixel;
                                break;
                            }
                        }
                        CHECK(poison_pixel >= 0 &&
                                  framebuffer[(33 + layout.poison_box.y1 +
                                               poison_pixel / poison_width) * 320 +
                                              layout.poison_box.x1 +
                                              poison_pixel % poison_width] ==
                                      poison_label[poison_pixel],
                              "CSBWin poisonCount route copies C032 at C232's decoded destination");
                    }
                    free(poison_label);
                    view.csbwinPoisonCount[
                        view.world.party.activeChampionIndex] = 0u;
                }
            }
        }
        CHECK(M11_GameView_HandleInput(
                  &view, M12_MENU_INPUT_CHAMPION_2_INVENTORY) ==
                  M11_GAME_INPUT_REDRAW && view.inventoryPanelActive &&
                  view.dm1InventoryChampionOrdinal == 2 &&
                  view.v1FoodWaterPanelActive,
              "stock CSBWin F2 switches to the second restored champion inventory");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        CHECK(profile && check_atari_st_c017_inventory_viewport(
                             profile->graphics_path, &view, framebuffer),
              "stock CSBWin F2 keeps C017, C033/C034 and C232 source icons");
        CHECK(M11_GameView_HandleInput(
                  &view, M12_MENU_INPUT_CHAMPION_2_INVENTORY) ==
                  M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
              "stock CSBWin F2 closes its restored champion inventory");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        CHECK(profile && check_atari_st_c232_hud_frame(profile->graphics_path,
                                                        framebuffer),
              "stock CSBWin close restores the complete C232 HUD composition");
        M11_GameView_Shutdown(&view);
        if (failures) return 1;
        puts("PASS: stock CSBWin F0435 C0128/C232 runtime frame");
        return 0;
    }

    if (csbwin_data_dir && csbwin_data_dir[0]) {
        static const struct {
            unsigned int graphic;
            int width;
            int height;
            const char *name;
        } source_hud_graphics[] = {
            { 9u, 96, 33, "C009 CSBWin spell background" },
            { 10u, 96, 45, "C010 CSBWin action panel" },
            { 13u, 96, 45, "C013 CSBWin movement panel" },
            { 17u, 224, 136, "C017 normal HUD panel" },
            { 28u, 80, 14, "C028 CSBWin champion direction strip" }
        };
        const CSB_V1_StartupRuntimeAssetSession_PC34 *session;
        char csbwin_graphics_path[1200];
        int nonblack = 0;
        size_t graphic_index;

        snprintf(csbwin_graphics_path, sizeof(csbwin_graphics_path),
                 "%s/graphics.dat", csbwin_data_dir);
        for (graphic_index = 0u;
             graphic_index < sizeof(source_hud_graphics) /
                 sizeof(source_hud_graphics[0]);
             ++graphic_index) {
            unsigned char *hud_pixels = NULL;
            int hud_width = 0;
            int hud_height = 0;
            int decoded;
            CSB_V1_StartupGraphicDecodeReceipt_PC34 hud_receipt;

            memset(&hud_receipt, 0, sizeof(hud_receipt));
            decoded = csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                csbwin_graphics_path, source_hud_graphics[graphic_index].graphic,
                &hud_pixels, &hud_width, &hud_height, &hud_receipt);
            CHECK(decoded && hud_receipt.valid &&
                      hud_width == source_hud_graphics[graphic_index].width &&
                      hud_height == source_hud_graphics[graphic_index].height,
                  source_hud_graphics[graphic_index].name);
            free(hud_pixels);
        }

        memset(&spec, 0, sizeof(spec));
        spec.title = "CHAOS STRIKES BACK";
        spec.gameId = "csb";
        spec.sourceId = "csb";
        spec.dataDir = csbwin_data_dir;
        spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
        spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        spec.presentationWidth = 320;
        spec.presentationHeight = 200;
        M11_GameView_Init(&view);
        CHECK(M11_GameView_Start(&view, &spec),
              "CSBWin standard GRAPHICS.DAT opens its original C001-C005 startup route");
        session = (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
            view.csbStartupRuntimeAssetSession;
        CHECK(session && session->valid && session->full_startup_ready &&
                  !session->hud_assets_bound &&
                  !view.csbStartupReleaseAppCaptureReceipt.valid &&
                  view.csbState.startup_title_active,
              "CSBWin standard route stays startup-only without inventing PC3.4 C040 HUD ownership");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        for (y = 0; y < 200; ++y) {
            for (x = 0; x < 320; ++x) {
                if (framebuffer[y * 320 + x] != 0u) ++nonblack;
            }
        }
        CHECK(nonblack > 0,
              "CSBWin standard route presents decoded original startup pixels");
        M11_GameView_Shutdown(&view);
        if (failures) return 1;
        puts("PASS: CSBWin standard C001-C005 startup-only route");
        return 0;
    }

    /* The remaining branch exercises an Atari MINI.DAT resume.  It must
     * never discover an arbitrary first CSB edition from a mixed media root:
     * that can select Amiga or FM Towns while the assertions below inspect
     * Atari C013/C232 data.  CSBWin and FM Towns have their explicit routes
     * above; this route needs an operator-selected original Atari save. */
    if (!data_dir || !data_dir[0] || !atari_mini || !atari_mini[0]) {
        puts("SKIP: explicit Atari MINI.DAT resume corpus is required");
        return failures ? 1 : 77;
    }
    if (csb_test_media_container_missing(data_dir) ||
        csb_test_media_container_missing(atari_mini)) {
        puts("SKIP: Atari CSB media container is unavailable");
        return failures ? 1 : 77;
    }
    if (csbwin_graphics && csbwin_graphics[0]) {
        memset(&decode_receipt, 0, sizeof(decode_receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                  csbwin_graphics, 1u, &decoded, &decoded_w, &decoded_h,
                  &decode_receipt) && decode_receipt.valid &&
                  decoded_w == 320 && decoded_h == 200,
              "CSBWin standard GRAPHICS.DAT decodes C001 title source");
        free(decoded);
        decoded = NULL;
        decoded_w = 0;
        decoded_h = 0;
        memset(&decode_receipt, 0, sizeof(decode_receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                  csbwin_graphics, 2u, &decoded, &decoded_w, &decoded_h,
                  &decode_receipt) && decode_receipt.valid &&
                  decoded_w == 128 && decoded_h == 161,
              "CSBWin standard GRAPHICS.DAT decodes C002 left-door source");
        free(decoded);
        decoded = NULL;
        decoded_w = 0;
        decoded_h = 0;
        memset(&decode_receipt, 0, sizeof(decode_receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                  csbwin_graphics, 3u, &decoded, &decoded_w, &decoded_h,
                  &decode_receipt) && decode_receipt.valid &&
                  decoded_w == 128 && decoded_h == 161,
              "CSBWin standard GRAPHICS.DAT decodes C003 right-door source");
        free(decoded);
        decoded = NULL;
        decoded_w = 0;
        decoded_h = 0;
        memset(&decode_receipt, 0, sizeof(decode_receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                  csbwin_graphics, 4u, &decoded, &decoded_w, &decoded_h,
                  &decode_receipt) && decode_receipt.valid &&
                  decoded_w == 320 && decoded_h == 200,
              "CSBWin standard GRAPHICS.DAT decodes C004 entrance source");
        free(decoded);
        decoded = NULL;
        decoded_w = 0;
        decoded_h = 0;
        memset(&decode_receipt, 0, sizeof(decode_receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                  csbwin_graphics, 5u, &decoded, &decoded_w, &decoded_h,
                  &decode_receipt) && decode_receipt.valid &&
                  decoded_w == 320 && decoded_h == 200,
              "CSBWin standard GRAPHICS.DAT decodes C005 credits source");
        free(decoded);
        decoded = NULL;
        decoded_w = 0;
        decoded_h = 0;
        if (failures) return 1;
    }
    memset(&spec, 0, sizeof(spec));
    spec.title = "CHAOS STRIKES BACK";
    spec.gameId = "csb";
    spec.sourceId = "csb";
    spec.dataDir = data_dir;
    spec.savePath = atari_mini && atari_mini[0] ? atari_mini : NULL;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = mode_text && mode_text[0]
        ? atoi(mode_text) : M12_PRESENTATION_V1_ORIGINAL;
    if (spec.presentationMode < M12_PRESENTATION_V1_ORIGINAL ||
        spec.presentationMode > M12_PRESENTATION_V22_MODERN) {
        fputs("SKIP: invalid CSB presentation mode\n", stderr);
        return failures ? 1 : 77;
    }
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;

    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fputs("FAIL: selected CSB media did not start in M11\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (spec.savePath) {
        const CSB_V1_BootProfile *profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        CHECK(profile && profile->runtime.party_state.ChampionCount == 1 &&
                  strcmp(profile->runtime.party_state.Champions[0].Name,
                         "HALK") == 0 &&
                  profile->runtime.party_x == 22 &&
                  profile->runtime.party_y == 18 &&
                  profile->runtime.party_dir == 2 &&
                  profile->runtime.current_level == 4,
              "real Atari MINI.DAT restores its party pose and champion into M11 CSB runtime");
            CHECK(view.world.party.championCount == 1 &&
                  memcmp(view.world.party.champions[0].name, "HALK", 4u) == 0 &&
                  view.world.party.mapX == 22 && view.world.party.mapY == 18 &&
                  view.world.party.direction == 2 && view.world.party.mapIndex == 4,
              "M11 party mirror consumes the real Atari MINI.DAT champion state");
        /* Atari ST executes ANIM.C before it transfers to FTLCODE. MINI.DAT
         * supplies the restored GAMEBLOCK but does not replace that original
         * program boundary with the PC3.4 C013/C017 HUD route. ReDMCSB
         * ANIM.C:67-94 opens ANIMATE.DAT/SCR and names FTLCODE; STARTUP1.C:
         * 162-168 likewise enters through the source startup loop before
         * F0435 LOADSAVE succeeds. */
        if (profile && (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
                        profile->variant_id == CSB_V1_VARIANT_ST21_EN)) {
            for (tick = 0; tick < 800 && view.csbState.startup_title_active;
                 ++tick) {
                (void)M11_GameView_AdvanceIdleTick(&view);
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            for (y = 33; y < 169; ++y) {
                for (x = 0; x < 224; ++x) {
                    if (framebuffer[y * 320 + x] != 0u) {
                        ++viewport_nonblack;
                    }
                }
            }
            CHECK(!view.csbState.startup_title_active &&
                      view.csbAtariStRuntimeHandoffComplete &&
                      view.csbState.level_loaded,
                  "real Atari MINI.DAT crosses the original ANIM.C FTLCODE handoff");
            CHECK(viewport_nonblack > 0,
                  "real Atari MINI.DAT consumes source-owned Atari ST viewport material");
            CHECK(check_atari_st_c232_hud_frame(profile->graphics_path,
                                                 framebuffer),
                  "real Atari MINI.DAT frame preserves static C232 HUD material outside live C028 icons");
            CHECK(check_atari_st_champion_status_name(&view, framebuffer, 0),
                  "real Atari MINI.DAT draws HALK's live F0292 C232 name row");
            if (profile && profile->runtime.party_state.ChampionCount > 0) {
                CSB_V1_BootProfile *mutable_profile = (CSB_V1_BootProfile *)profile;
                int leader = mutable_profile->runtime.leader_index;
                /* G0411 can be NONE even with a living champion. The
                 * presentation mirror may still supply an active slot. */
                mutable_profile->runtime.leader_index = -1;
                memset(framebuffer, 0, sizeof(framebuffer));
                M11_GameView_Draw(&view, framebuffer, 320, 200);
                CHECK(check_atari_st_champion_status_name(&view, framebuffer, 0),
                      "Atari F0292 uses C13 when G0411 has no leader");
                mutable_profile->runtime.leader_index = leader;
            }
            if (profile && profile->runtime.party_state.ChampionCount > 0) {
                CSB_V1_BootProfile *mutable_profile = (CSB_V1_BootProfile *)profile;
                int health = mutable_profile->runtime.party_state.Champions[0].CurrentHealth;
                mutable_profile->runtime.party_state.Champions[0].CurrentHealth = 0;
                memset(framebuffer, 0, sizeof(framebuffer));
                M11_GameView_Draw(&view, framebuffer, 320, 200);
                CHECK(check_atari_st_dead_status(profile->graphics_path, &view,
                                                  framebuffer, 0),
                      "real Atari F0292 draws the C008 dead box and C13 name without live bars");
                mutable_profile->runtime.party_state.Champions[0].CurrentHealth = health;
            }
            CHECK(check_atari_st_runtime_palette(profile->graphics_path, profile),
                  "real Atari dungeon frame installs the F0337 C232 light palette");
            CHECK(M11_GameView_HandleInput(
                      &view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                      M11_GAME_INPUT_REDRAW &&
                      view.world.party.championCount == 1 &&
                      view.inventoryPanelActive,
                  "real Atari MINI.DAT F1 opens the GAMEBLOCK champion inventory");
            {
                unsigned char base_frame[320 * 200];
                unsigned char mouth_frame[320 * 200];
                unsigned int mouth_changes = 0u;
                unsigned int outside_changes = 0u;
                memset(base_frame, 0, sizeof(base_frame));
                M11_GameView_Draw(&view, base_frame, 320, 200);
                CHECK(check_atari_st_inventory_values(&view, base_frame),
                      "real Atari F0355/F0290 draws native labels and values");
                CHECK(check_atari_st_inventory_champion_identity(&view,
                                                                 base_frame),
                      "real Atari F0292 draws the inventory champion name and title in C017");
                CHECK(check_atari_st_inventory_champion_portrait(
                          profile->graphics_path, &view, base_frame),
                      "real Atari F0354 draws the selected portrait in its C232 status box");
                CHECK(check_atari_st_inventory_portrait_owner(profile->graphics_path, &view),
                      "Atari F0354 uses the champion bitmap rather than the party-slot C026 crop");
                view.v1MouthAnimationFrameCount = 4;
                view.v1MouthVisualIconIndex = 206;
                memset(mouth_frame, 0, sizeof(mouth_frame));
                M11_GameView_Draw(&view, mouth_frame, 320, 200);
                view.v1MouthAnimationFrameCount = 0;
                view.v1MouthVisualIconIndex = 0;
                for (int py = 0; py < 200; ++py) {
                    for (int px = 0; px < 320; ++px) {
                        if (base_frame[py * 320 + px] ==
                            mouth_frame[py * 320 + px]) continue;
                        if (px >= 56 && px < 72 && py >= 46 && py < 62)
                            ++mouth_changes;
                        else
                            ++outside_changes;
                    }
                }
                CHECK(mouth_changes > 0u && outside_changes == 0u,
                      "Atari F0349 C206 mouth frame draws only at ReDMCSB screen (56,46)");
                if (mouth_changes > 0u && outside_changes == 0u)
                    puts("PASS: authentic Atari C232 draws F0349 C206 at (56,46)");
            }
            {
                CSB_V1_CSBWinLayout0232 layout;
                CSB_AtariStLoader objectLoader;
                uint8_t objectBytes[0x0c0e];
                int tested = 0;
                csb_atari_st_graphics_loader_init(&objectLoader);
                CHECK(csb_atari_st_graphics_loader_open(&objectLoader, profile->graphics_path) &&
                          csb_atari_st_graphics_loader_read_item(&objectLoader, 0x22f,
                              objectBytes, sizeof(objectBytes)) == (int)sizeof(objectBytes),
                      "original Atari C559 object-info bytes are available");
                csb_atari_st_graphics_loader_close(&objectLoader);
                if (failures == 0) {
                    CSB_V1_CSBWinObjectDescriptionTable022f objectTable;
                    int aspects_match = view.csbAtariStObjectAspectsValid &&
                        csb_v1_csbwin_objdesc_022f_decode(
                            objectBytes, sizeof(objectBytes), &objectTable);
                    int weapons_match = view.csbAtariStWeaponAspectsValid;
                    if (aspects_match) {
                        for (int aspect = 0;
                             aspect < (int)CSB_V1_CSBWIN_OBJDESC_022F_COUNT;
                             ++aspect) {
                            if (objectTable.entries[aspect].graphic_class >= 85u ||
                                view.csbAtariStObjectAspects[aspect] !=
                                    objectTable.entries[aspect].graphic_class) {
                                aspects_match = 0;
                                break;
                            }
                        }
                    }
                    for (int weapon = 0;
                         weapons_match && weapon <
                             (int)CSB_V1_CSBWIN_OBJDESC_022F_G0238_COUNT;
                         ++weapon) {
                        unsigned int ordinal = 0u;
                        if (!csb_v1_csbwin_objdesc_022f_weapon_m066(
                                objectBytes, sizeof(objectBytes),
                                (unsigned int)weapon, &ordinal) ||
                            view.csbAtariStWeaponAspects[weapon] != ordinal) {
                            weapons_match = 0;
                        }
                    }
                    CHECK(aspects_match,
                          "live Atari projectile selectors use authentic C559/G0237 aspects");
                    CHECK(weapons_match,
                          "live Atari weapon selectors use authentic C559/G0238 M066 ordinals");
                }
                if (failures) { M11_GameView_Shutdown(&view); return 1; }
                CHECK(csb_v1_csbwin_layout_0232_read_graphics_dat(
                          profile->graphics_path, &layout) && layout.valid,
                      "real Atari inventory exposes its original slot coordinates");
                if (layout.valid) {
                    CHECK(profile->runtime.dungeon_handle != NULL,
                          "original Atari dungeon supplies the interaction corpus");
                    /* CHAMPION.C F0302:662ff exchanges the selected slot
                     * with the leader hand. Use original dungeon records,
                     * not generated equipment or a replacement party. */
                    for (int type = 5; profile->runtime.dungeon_handle && type <= 10; ++type) {
                    for (int record = 0; record < profile->runtime.dungeon_handle->thing_type_counts[type]; ++record) {
                    const uint8_t *recordBytes = csb_v1_dungeon_get_thing_record(
                        profile->runtime.dungeon_handle, (uint16_t)((type << 10) | record),
                        NULL, NULL, NULL);
                    CHECK(recordBytes != NULL, "original Atari object record is readable");
                    /* DUNGEON.C F0166:2115: Next=NONE denotes an unused
                     * allocation, not an original gameplay object. */
                    if (!recordBytes || (recordBytes[0] == 0xff && recordBytes[1] == 0xff)) continue;
                    for (int slot = 0; slot < 30; ++slot) {
                        static const uint16_t equipmentMasks[13] = {
                            0xffff, 0xffff, 2, 8, 16, 32, 256, 128, 128, 128, 4, 256, 64
                        }; /* ReDMCSB DATA.C G0038:320-333. */
                        int host = csb_v1_runtime_m11_inventory_slot_for_csb_slot_pc34(slot);
                        unsigned short original;
                        int canReturn;
                        int px, py;
                        if (host < 0 || host >= CHAMPION_SLOT_COUNT) continue;
                        /* DATA.C G0038 restricts equipment, while backpack
                         * slots use mask 0xffff. Place original records in this disposable
                         * runtime, then restore the utility's empty slot. */
                        original = (unsigned short)((type << 10) | record);
                        {
                            /* F0141 DUNGEON.C:1136-1163 selects ObjectInfo.
                             * Dungeon records are normalized little-endian;
                             * C559's six-byte entries retain source BE words. */
                            unsigned word = recordBytes[2] | ((unsigned)recordBytes[3] << 8);
                            unsigned info = type == 5 ? 23 + (word & 127) :
                                type == 6 ? 69 + (word & 127) :
                                type == 7 ? 0 : type == 8 ? 2 + ((word >> 8) & 127) :
                                type == 9 ? 1 + ((recordBytes[4] >> 1) & 3) : 127 + (word & 127);
                            uint16_t allowed = 0;
                            CHECK(info < 180, "original object-info index fits C559");
                            if (info < 180) {
                                const uint8_t *entry = objectBytes + 0x7a6 + info * 6;
                                allowed = (uint16_t)(((unsigned)entry[4] << 8) | entry[5]);
                            }
                            CHECK(csb_v1_runtime_object_allowed_slots_from_boot_profile_pc34(
                                      view.csbBootProfile, original) == allowed,
                                  "runtime allowed slots match original C559 bytes");
                            canReturn = (allowed & (slot < 13 ? equipmentMasks[slot] : 0xffff)) != 0;
                        }
                        CHECK(csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                                  view.csbBootProfile, 0, slot, original),
                              "Atari inventory accepts controlled original-record placement");
                        (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
                        (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
                        px = layout.icon_display[8 + slot].pixel_x + 7;
                        py = 33 + layout.icon_display[8 + slot].pixel_y + 7;
                        CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) == THING_NONE,
                              "original Atari inventory roundtrip starts with an empty hand");
                        (void)M11_GameView_HandlePointer(&view, px, py, 1);
                        (void)M11_GameView_HandlePointerButtonRelease(
                            &view, px, py, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) == original,
                              "Atari pickup and release retain the original resident in hand");
                        (void)M11_GameView_HandlePointer(&view, px, py, 1);
                        (void)M11_GameView_HandlePointerButtonRelease(
                            &view, px, py, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) ==
                                  (canReturn ? THING_NONE : original) &&
                                  view.world.party.champions[0].inventory[host] ==
                                  (canReturn ? original : THING_NONE),
                              "Atari replacement obeys the original equipment mask");
                        if (!canReturn) DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&view);
                        {
                            uint16_t resident = THING_NONE;
                            for (int candidate = 0;
                                 candidate < profile->runtime.dungeon_handle->thing_type_counts[5];
                                 ++candidate) {
                                uint16_t thing = (uint16_t)((5 << 10) | candidate);
                                const uint8_t *bytes = csb_v1_dungeon_get_thing_record(
                                    profile->runtime.dungeon_handle, thing, NULL, NULL, NULL);
                                if (thing != original && bytes &&
                                    !(bytes[0] == 0xff && bytes[1] == 0xff)) {
                                    resident = thing;
                                    break;
                                }
                            }
                            CHECK(resident != THING_NONE &&
                                      csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                                          view.csbBootProfile, 0, slot, resident) &&
                                      csb_v1_runtime_write_leader_hand_from_boot_profile_pc34(
                                          view.csbBootProfile, original),
                                  "occupied-slot test uses two distinct original objects");
                            (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
                            (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
                            /* CHAMPION.C F0302:697-711 checks the incoming
                             * mask before removing either existing object. */
                            (void)M11_GameView_HandlePointer(&view, px, py, 1);
                            (void)M11_GameView_HandlePointerButtonRelease(
                                &view, px, py, DM1_V1_MOUSE_MASK_LEFT_PC34);
                            CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) ==
                                      (canReturn ? resident : original) &&
                                      view.world.party.champions[0].inventory[host] ==
                                      (canReturn ? original : resident),
                                  "Atari occupied-slot exchange preserves both original objects");
                            DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&view);
                        }
                        ++tested;
                        CHECK(csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                                  view.csbBootProfile, 0, slot, THING_NONE),
                              "Atari interaction restores the utility champion's empty slot");
                        if (slot >= 13) {
                            int destination = 13 + ((slot - 13 + 1) % 17);
                            int targetHost = csb_v1_runtime_m11_inventory_slot_for_csb_slot_pc34(destination);
                            int tx = layout.icon_display[8 + destination].pixel_x + 7;
                            int ty = 33 + layout.icon_display[8 + destination].pixel_y + 7;
                            CHECK(csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                                      view.csbBootProfile, 0, slot, original),
                                  "Atari drag starts from an original object");
                            (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
                            (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
                            (void)M11_GameView_HandlePointer(&view, px, py, 1);
                            (void)M11_GameView_HandlePointerButtonRelease(
                                &view, tx, ty, DM1_V1_MOUSE_MASK_LEFT_PC34);
                            CHECK(targetHost >= 0 && targetHost < CHAMPION_SLOT_COUNT &&
                                      DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) == THING_NONE &&
                                      view.world.party.champions[0].inventory[host] == THING_NONE &&
                                      view.world.party.champions[0].inventory[targetHost] == original,
                                  "Atari cross-slot drag uses the native destination rectangle");
                            CHECK(csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                                      view.csbBootProfile, 0, destination, THING_NONE),
                                  "Atari drag restores the empty destination");
                        }
                        if (failures) {
                            fprintf(stderr, "Atari corpus failure: type=%d record=%d slot=%d\n",
                                    type, record, slot);
                            M11_GameView_Shutdown(&view);
                            return 1;
                        }
                    }
                    }
                    }
                    CHECK(tested > 0, "original Atari MINI.DAT inventory sweep is nonempty");
                    printf("PASS: original Atari inventory corpus: %d object/slot checks\n", tested);
                    {
                        int chestChecks = 0;
                        /* COMMAND.C G0456:217-227: Atari's eight screen
                         * rectangles are 16x16, not inventory's 18x18. */
                        static const int left[8] = {117,106,111,128,145,162,179,196};
                        static const int top[8] = {92,109,126,131,134,136,137,138};
                        for (int chestIndex = 0;
                             chestIndex < profile->runtime.dungeon_handle->thing_type_counts[9];
                             ++chestIndex) {
                            uint16_t chest = (uint16_t)((9 << 10) | chestIndex);
                            uint16_t residents[8];
                            int count = csb_v1_runtime_read_container_slots(&profile->runtime, chest, residents);
                            if (count <= 0) continue;
                            unsigned char beforeChest[320 * 200];
                            /* Normalize the panel before each original chest.
                             * The preceding iteration leaves the inventory open. */
                            if (view.inventoryPanelActive) {
                                (void)M11_GameView_ToggleInventoryPanel(&view);
                            }
                            CHECK(!view.inventoryPanelActive, "Atari chest test starts with inventory closed");
                            if (view.inventoryPanelActive) { M11_GameView_Shutdown(&view); return 1; }
                            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                                      M11_GAME_INPUT_REDRAW && view.inventoryPanelActive &&
                                      view.dm1InventoryChampionOrdinal == 1,
                                  "Atari chest test opens champion one inventory for baseline");
                            if (!view.inventoryPanelActive || view.dm1InventoryChampionOrdinal != 1) {
                                M11_GameView_Shutdown(&view); return 1;
                            }
                            memset(beforeChest, 0, sizeof(beforeChest));
                            M11_GameView_Draw(&view, beforeChest, 320, 200);
                            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                                      M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
                                  "Atari chest test closes inventory before installing the chest");
                            if (view.inventoryPanelActive) { M11_GameView_Shutdown(&view); return 1; }
                            /* F0355/F0347/F0342/F0333 opens the container
                             * when the inventory opens, not via a test-only call. */
                            CHECK(csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                                      view.csbBootProfile, 0, 1, chest) &&
                                  M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                                      M11_GAME_INPUT_REDRAW &&
                                  view.inventoryPanelActive && view.dm1InventoryChampionOrdinal == 1 &&
                                  view.v1OpenChestThing == chest && view.v1OpenChestSlotsValid,
                                  "original Atari inventory toggle opens its action-hand chest");
                            if (failures) { M11_GameView_Shutdown(&view); return 1; }
                            {
                                unsigned char *panel = NULL;
                                int pw = 0, ph = 0, checked = 0, transparent = 0;
                                unsigned char expectedPanel[224 * 136] = {0};
                                CSB_V1_StartupGraphicDecodeReceipt_PC34 panelReceipt;
                                memset(&panelReceipt, 0, sizeof(panelReceipt));
                                CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                                          profile->graphics_path, 25u, &panel, &pw, &ph, &panelReceipt) &&
                                          panelReceipt.valid && pw == 144 && ph == 73,
                                      "Atari chest exposes original C025 panel pixels");
                                memset(framebuffer, 0, sizeof(framebuffer));
                                M11_GameView_Draw(&view, framebuffer, 320, 200);
                                if (panel && pw == 144 && ph == 73) {
                                    /* CHEST.C F0333 preserves the underlying
                                     * viewport wherever C025 has key 8. Test
                                     * preservation, not a fabricated fill. */
                                    for (int cy = 0; cy < 136; ++cy)
                                        memcpy(expectedPanel + cy * 224, beforeChest + (33 + cy) * 320, 224);
                                    for (int cy = 0; cy < ph; ++cy) for (int cx = 0; cx < pw; ++cx)
                                        if (panel[cy * pw + cx] != 8u)
                                            expectedPanel[(52 + cy) * 224 + 80 + cx] = panel[cy * pw + cx];
                                        else ++transparent;
                                    for (int iconSlot = 0; iconSlot < 8; ++iconSlot) {
                                        int icon = iconSlot < count ? csb_v1_boot_runtime_object_icon_index_pc34(
                                            profile, residents[iconSlot]) : 204;
                                        int group = 0, aw = 0, ah = 0;
                                        unsigned char *atlas = NULL;
                                        CSB_V1_StartupGraphicDecodeReceipt_PC34 atlasReceipt;
                                        for (int g = 1; g < 7; ++g)
                                            if (icon >= layout.object_graphic_first[g]) group = g;
                                        int relative = icon - layout.object_graphic_first[group];
                                        int ax = (relative % 16) * 16, ay = (relative / 16) * 16;
                                        memset(&atlasReceipt, 0, sizeof(atlasReceipt));
                                        CHECK(icon >= 0 && csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                                                  profile->graphics_path, (uint16_t)(42 + group),
                                                  &atlas, &aw, &ah, &atlasReceipt) && atlasReceipt.valid &&
                                                  ax + 16 <= aw && ay + 16 <= ah,
                                              "Atari chest icon has an original atlas crop");
                                        if (atlas && ax >= 0 && ay >= 0 && ax + 16 <= aw && ay + 16 <= ah)
                                            for (int iy = 0; iy < 16; ++iy)
                                                memcpy(expectedPanel + (top[iconSlot] - 33 + iy) * 224 + left[iconSlot],
                                                       atlas + (ay + iy) * aw + ax, 16);
                                        free(atlas);
                                    }
                                    /* PANEL.C F0342 calls F0339 after F0333:
                                     * the action-hand chest paints C018/C019
                                     * over C025 with color 8 transparent. */
                                    {
                                        unsigned char *arrow = NULL;
                                        int aw = 0, ah = 0;
                                        CSB_V1_StartupGraphicDecodeReceipt_PC34 arrowReceipt;
                                        memset(&arrowReceipt, 0, sizeof(arrowReceipt));
                                        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                                                  profile->graphics_path, view.v1EyePressActive ? 19u : 18u,
                                                  &arrow, &aw, &ah, &arrowReceipt) &&
                                                  arrowReceipt.valid && aw == 16 && ah == 9,
                                              "Atari chest exposes original C018 arrow");
                                        if (arrow && aw == 16 && ah == 9) {
                                            for (int ay = 0; ay < ah; ++ay) for (int ax = 0; ax < aw; ++ax) {
                                                unsigned char pixel = arrow[ay * aw + ax];
                                                if (pixel != 8u)
                                                    expectedPanel[(57 + ay) * 224 + 83 + ax] = pixel;
                                            }
                                        }
                                        free(arrow);
                                    }
                                    /* beforeChest already contains the native F0290
                                     * text. F0333 overlays C025 after that text. */
                                    for (int cy = 0; cy < ph; ++cy) for (int cx = 0; cx < pw; ++cx) {
                                        int sx = 80 + cx, sy = 85 + cy;
                                        CHECK(framebuffer[sy * 320 + sx] == expectedPanel[(sy - 33) * 224 + sx],
                                              "Atari chest background matches original C025 pixels");
                                        ++checked;
                                    }
                                }
                                CHECK(checked > 0, "Atari chest panel comparison is nonempty");
                                printf("Atari C025 comparison: pixels=%d transparent=%d\n", checked, transparent);
                                free(panel);
                                if (failures) { M11_GameView_Shutdown(&view); return 1; }
                            }
                            for (int position = 0; position < count; ++position) {
                                (void)M11_GameView_HandlePointer(&view, left[position] + 8, top[position] + 8, 1);
                                (void)M11_GameView_HandlePointerButtonRelease(&view,
                                    left[position] + 8, top[position] + 8, DM1_V1_MOUSE_MASK_LEFT_PC34);
                                CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) == residents[position],
                                      "Atari chest click picks up its original resident");
                                DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&view);
                                ++chestChecks;
                                if (failures) { M11_GameView_Shutdown(&view); return 1; }
                            }
                            DM1_V1_M11Runtime_CloseOpenChestPc34Compat(&view);
                            CHECK(csb_v1_runtime_write_container_slots_from_boot_profile_pc34(
                                      view.csbBootProfile, chest, residents),
                                  "Atari chest test restores the original linked contents");
                        }
                        CHECK(chestChecks > 0, "Atari chest corpus contains original residents");
                        CHECK(csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                                  view.csbBootProfile, 0, 1, THING_NONE),
                              "Atari chest test restores the original empty action hand");
                    }
                }
            }
            CHECK(M11_GameView_HandleInput(
                      &view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                      M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
                  "real Atari MINI.DAT F1 closes inventory through the same GAMEBLOCK route");
            /* CSB 2.x Atari's G0447 shifts the left edge of each visible
             * C007..C010 bar-graph toggle one pixel right (44, 113, 182,
             * 251). Pixel 43 is the inert seam after C012's adjacent status
             * surface, not part of C007. ReDMCSB COMMAND.C:92-100. */
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 43, 14, M11_DM1_MOUSE_MASK_LEFT) ==
                      M11_GAME_INPUT_IGNORED && !view.inventoryPanelActive,
                  "real Atari MINI.DAT keeps the C007 left-edge gap out of inventory input");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 44, 14, M11_DM1_MOUSE_MASK_LEFT) ==
                      M11_GAME_INPUT_REDRAW && view.inventoryPanelActive &&
                      M11_GameView_HandlePointerButton(
                          &view, 44, 14, M11_DM1_MOUSE_MASK_LEFT) ==
                      M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
                  "real Atari MINI.DAT uses the native C007 bar-graph input box");
            /* Atari ST's G0447 additionally owns the complete C007 tile
             * with the right button.  That route is distinct from the
             * narrow left C007 bar and must not fall into M11's PC HUD
             * compatibility geometry. ReDMCSB COMMAND.C:97-100. */
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 0, 14, M11_DM1_MOUSE_MASK_RIGHT) ==
                      M11_GAME_INPUT_REDRAW && view.inventoryPanelActive &&
                      M11_GameView_HandlePointerButton(
                          &view, 0, 14, M11_DM1_MOUSE_MASK_RIGHT) ==
                      M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
                  "real Atari MINI.DAT uses the native right-button C007 tile");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 67, 14, M11_DM1_MOUSE_MASK_RIGHT) ==
                      M11_GAME_INPUT_IGNORED && !view.inventoryPanelActive,
                  "real Atari MINI.DAT keeps the C007 right-button gap inert");
            /* Atari ST 2.x retains G0447 C125..C128 at
             * 274..299/301..319, not the PC action-icon surface. IO.C
             * F0070 owns the durable GAMEBLOCK mutation; GEM owns only the
             * transient cursor bitmap. */
            ((CSB_V1_BootProfile *)view.csbBootProfile)
                ->runtime.party_state.PartyDirection = 0;
            ((CSB_V1_BootProfile *)view.csbBootProfile)
                ->runtime.party_state.Champions[0].Cell = 0;
            ((CSB_V1_BootProfile *)view.csbBootProfile)
                ->runtime.party_state.Champions[0].Direction = 0;
            ((CSB_V1_BootProfile *)view.csbBootProfile)
                ->runtime.party_state.Champions[0].Attributes = 0;
            view.csbAtariStHeldChampionIconOrdinal = 0u;
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 280, 10, M11_DM1_MOUSE_MASK_LEFT) ==
                      M11_GAME_INPUT_REDRAW &&
                      view.csbAtariStHeldChampionIconOrdinal == 1u &&
                      profile->runtime.party_state.Champions[0].Cell == 0,
                  "real Atari MINI.DAT C125 picks up the native F0070 formation icon");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 310, 20, M11_DM1_MOUSE_MASK_LEFT) ==
                      M11_GAME_INPUT_REDRAW &&
                      view.csbAtariStHeldChampionIconOrdinal == 0u &&
                      profile->runtime.party_state.Champions[0].Cell == 2 &&
                      (profile->runtime.party_state.Champions[0].Attributes &
                       CSB_V1_F0070_ATTRIBUTE_ICON_DIRTY_PC34) != 0,
                  "real Atari MINI.DAT C127 releases through native F0070");
            CHECK(M11_GameView_HandlePointerButton(&view, 234, 43, 0x0002) ==
                      M11_GAME_INPUT_REDRAW && view.spellPanelOpen &&
                      M11_GameView_HandleInput(
                          &view, M12_MENU_INPUT_SPELL_RUNE_1) ==
                          M11_GAME_INPUT_REDRAW &&
                      profile->runtime.party_state.Champions[0]
                          .Incantation[0] == 0x60 &&
                      profile->runtime.party_state.Champions[0]
                          .SymbolStep == 1u,
                  "real Atari MINI.DAT C101 writes F0399 incantation fields into GAMEBLOCK");
            CHECK(M11_GameView_HandlePointerButton(&view, 306, 64, 0x0002) ==
                      M11_GAME_INPUT_REDRAW &&
                      profile->runtime.party_state.Champions[0]
                          .Incantation[0] == 0 &&
                      profile->runtime.party_state.Champions[0]
                          .SymbolStep == 0u,
            "real Atari MINI.DAT C107 keeps F0400's deletion in GAMEBLOCK");
            /* Atari ST CSB uses the literal G0452 C112 pass rectangle
             * (285..318,77..83). CLIKMENU.C F0371 calls F0391(-1) there;
             * MENU.C F0391 always follows that with F0388, so the action
             * menu must close without performing or spending an action. */
            CHECK(M11_GameView_SetActingChampion(&view, 0) &&
                      M11_GameView_GetActingChampionOrdinal(&view) == 1u &&
                      M11_GameView_HandlePointerButton(
                          &view, 285, 77, M11_DM1_MOUSE_MASK_LEFT) ==
                          M11_GAME_INPUT_REDRAW &&
                      M11_GameView_GetActingChampionOrdinal(&view) == 0u,
                  "real Atari MINI.DAT C112 pass closes the native action menu");
            /* ReDMCSB COMMAND.C F0380 tests G0311 together with the
             * projectile's absolute launch direction before it dequeues a
             * C003..C006 movement command.  The live M11 route must pass
             * the throw/shoot producer's retained G0310 direction through
             * to that queue; an old literal -1 bypassed this gate.  Keep the
             * test on the authentic MINI.DAT handoff rather than a
             * caller-built dungeon profile. */
            view.world.projectileDisabledMovementTicks = 2;
            view.world.lastProjectileDisabledMovementDirection =
                profile->runtime.party_dir;
            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                      M11_GAME_INPUT_REDRAW &&
                      profile->runtime.last_input_dispatch.movementDisabledGate &&
                      profile->runtime.input_command_queue.count == 1u,
                  "real Atari MINI.DAT preserves the projectile-direction movement gate");
            /* Drain neither a test-only blocked command nor a stale throw
             * lock into the later save/resume assertions.  F0380 leaves the
             * command queued while its movement gate is active. */
            ((CSB_V1_BootProfile *)view.csbBootProfile)
                ->runtime.input_command_queue.count = 0u;
            view.world.projectileDisabledMovementTicks = 0;
            view.world.lastProjectileDisabledMovementDirection = -1;
            if (quicksave_path && quicksave_path[0]) {
                uint32_t saved_game_time = profile->runtime.game_time;
                int save_path_bound = set_test_quicksave_path(quicksave_path);
                char backup_path[1024];
                int backup_path_bound = 0;

                /* The archive runner deliberately supplies CSBGAME.DAT, the
                 * source slot family whose replacement rotates to .BAK in
                 * LOADSAVE.C F0433. Arbitrary Firestaff paths must not gain
                 * that original-media convention. */
                if (strlen(quicksave_path) >= strlen("CSBGAME.DAT") &&
                    strcmp(quicksave_path + strlen(quicksave_path) -
                           strlen("CSBGAME.DAT"), "CSBGAME.DAT") == 0) {
                    int length = snprintf(
                        backup_path, sizeof(backup_path), "%.*s.BAK",
                        (int)(strlen(quicksave_path) - 4u), quicksave_path);
                    backup_path_bound = length >= 0 &&
                        (size_t)length < sizeof(backup_path);
                }

                CHECK(save_path_bound &&
                          csb_v1_runtime_original_atari_save_source_current(
                              &profile->runtime),
                      "real Atari save binds its disposable path to an authenticated MINI.DAT template");
                if (save_path_bound) {
                    uint32_t relaunch_game_time;
                    int relaunch_level;
                    int relaunch_x;
                    int relaunch_y;
                    int relaunch_dir;
                    M11_GameLaunchSpec resumed_spec;
                    M11_GameViewState resumed_view;
                    const CSB_V1_BootProfile *resumed_profile;
                    CSB_V1_AtariSaveInfo first_save_info;
                    CSB_V1_AtariSaveInfo current_save_info;
                    CSB_V1_AtariSaveInfo backup_save_info;

                    remove(quicksave_path);
                    if (backup_path_bound) remove(backup_path);
                    CHECK(M11_GameView_HandleInput(&view,
                                                   M12_MENU_INPUT_DISK_MENU) ==
                              M11_GAME_INPUT_REDRAW &&
                              view.csbDiskMenuActive &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_DOWN) ==
                                  M11_GAME_INPUT_REDRAW &&
                              view.csbDiskMenuSelectedChoice == 2 &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_ACCEPT) ==
                                  M11_GAME_INPUT_REDRAW,
                          "real Atari Ctrl-S Save and Play reaches F0433");
                    CHECK(is_original_atari_save_file(quicksave_path),
                          "real Atari Ctrl-S writes an authenticated original save, not FSSB");
                    CHECK(read_original_atari_save_info(quicksave_path,
                                                        &first_save_info) &&
                              first_save_info.game_time == saved_game_time,
                          "first Atari F0433 write preserves its source-owned game clock");
                    for (tick = 0; tick < 5; ++tick) {
                        (void)M11_GameView_AdvanceIdleTick(&view);
                    }
                    saved_game_time = profile->runtime.game_time;
                    CHECK(M11_GameView_HandleInput(&view,
                                                   M12_MENU_INPUT_DISK_MENU) ==
                              M11_GAME_INPUT_REDRAW &&
                              view.csbDiskMenuActive &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_DOWN) ==
                                  M11_GAME_INPUT_REDRAW &&
                              view.csbDiskMenuSelectedChoice == 2 &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_ACCEPT) ==
                                  M11_GAME_INPUT_REDRAW,
                          "second real Atari Ctrl-S Save and Play replaces the original slot");
                    CHECK(read_original_atari_save_info(quicksave_path,
                                                        &current_save_info) &&
                              current_save_info.game_time == saved_game_time,
                          "second Atari F0433 write advances the source-format slot");
                    if (backup_path_bound) {
                        CHECK(read_original_atari_save_info(backup_path,
                                                            &backup_save_info) &&
                                  backup_save_info.game_time ==
                                      first_save_info.game_time,
                              "second Atari F0433 write rotates the prior original slot to .BAK");
                    }
                    CHECK(M11_GameView_HandleInput(&view,
                                                   M12_MENU_INPUT_DISK_MENU) ==
                              M11_GAME_INPUT_REDRAW &&
                              view.csbDiskMenuSelectedChoice == 1 &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_ACCEPT) ==
                                  M11_GAME_INPUT_REDRAW,
                          "real Atari Ctrl-S Load Saved Game reaches F0435");
                    profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
                    CHECK(profile && profile->runtime.game_time == saved_game_time &&
                              view.loadGameTick == saved_game_time,
                          "F0435 restores the original Atari quicksave clock into M11");
                    /* ReDMCSB LOADSAVE.C F0433 writes the source-format game
                     * state which STARTUP1.C lines 162-165 later gives to
                     * F0435.  Exercise that independent process boundary,
                     * rather than treating the in-process Load Saved Game
                     * action as sufficient resume proof.  The source MINI.DAT
                     * remains read-only; only the explicit disposable path is
                     * written. */
                    relaunch_game_time = profile ? profile->runtime.game_time : 0u;
                    relaunch_level = profile ? profile->runtime.current_level : -1;
                    relaunch_x = profile ? profile->runtime.party_x : -1;
                    relaunch_y = profile ? profile->runtime.party_y : -1;
                    relaunch_dir = profile ? profile->runtime.party_dir : -1;
                    CHECK(M11_GameView_HandleInput(&view,
                                                   M12_MENU_INPUT_DISK_MENU) ==
                              M11_GAME_INPUT_REDRAW &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_DOWN) ==
                                  M11_GAME_INPUT_REDRAW &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_DOWN) ==
                                  M11_GAME_INPUT_REDRAW &&
                              view.csbDiskMenuSelectedChoice == 3 &&
                              M11_GameView_HandleInput(&view,
                                                       M12_MENU_INPUT_ACCEPT) ==
                                  M11_GAME_INPUT_RETURN_TO_MENU &&
                              is_original_atari_save_file(quicksave_path),
                          "real Atari Save and Quit writes the F0433 source-format artifact");
                    M11_GameView_Shutdown(&view);
                    resumed_spec = spec;
                    resumed_spec.savePath = quicksave_path;
                    M11_GameView_Init(&resumed_view);
                    CHECK(M11_GameView_Start(&resumed_view, &resumed_spec),
                          "cold M11 start accepts the real Atari Save and Quit artifact");
                    for (tick = 0; tick < 800 &&
                           resumed_view.csbState.startup_title_active; ++tick) {
                        (void)M11_GameView_AdvanceIdleTick(&resumed_view);
                    }
                    resumed_profile = (const CSB_V1_BootProfile *)
                        resumed_view.csbBootProfile;
                    CHECK(resumed_profile &&
                              resumed_view.csbAtariStRuntimeHandoffComplete &&
                              resumed_view.csbState.level_loaded &&
                              resumed_profile->runtime.game_time ==
                                  relaunch_game_time &&
                              resumed_profile->runtime.current_level ==
                                  relaunch_level &&
                              resumed_profile->runtime.party_x == relaunch_x &&
                              resumed_profile->runtime.party_y == relaunch_y &&
                              resumed_profile->runtime.party_dir == relaunch_dir,
                          "cold F0435 resume restores the saved Atari pose and clock");
                    memset(framebuffer, 0, sizeof(framebuffer));
                    M11_GameView_Draw(&resumed_view, framebuffer, 320, 200);
                    CHECK(resumed_profile &&
                              check_atari_st_c232_hud_frame(
                                  resumed_profile->graphics_path, framebuffer),
                          "cold Atari resume redraws the complete C232-owned HUD");
                    if (resumed_profile) {
                        int resumed_direction = resumed_profile->runtime.party_dir;

                        /* ReDMCSB COMMAND.C F0361 lines 677-684 accepts the
                         * C004 side-step keyboard row alongside forward and
                         * turns.  MINI.DAT supplies the live GAMEBLOCK; only
                         * its authentic dungeon decides whether this attempt
                         * advances or is blocked. */
                        CHECK(M11_GameView_HandleInput(
                                  &resumed_view,
                                  M12_MENU_INPUT_STRAFE_RIGHT) ==
                                  M11_GAME_INPUT_REDRAW &&
                                  resumed_profile->runtime.last_input_dispatch.command ==
                                      DM1_V1_COMMAND_MOVE_RIGHT,
                              "cold Atari resume admits first C004 side-step through the live command queue");
                        CHECK(M11_GameView_HandleInput(
                                  &resumed_view,
                                  M12_MENU_INPUT_TURN_RIGHT) ==
                                  M11_GAME_INPUT_REDRAW &&
                                  resumed_profile->runtime.party_dir ==
                                      ((resumed_direction + 1) & 3) &&
                                  resumed_view.csbState.party_dir ==
                                      resumed_profile->runtime.party_dir,
                              "cold Atari resume routes C002 through the live command queue");
                        resumed_direction = resumed_profile->runtime.party_dir;
                        CHECK(M11_GamepadActionToMenuInput(
                                  M12_ACTION_TURN_RIGHT, 1) ==
                                  M12_MENU_INPUT_TURN_RIGHT &&
                                  M11_GameView_HandleInput(
                                      &resumed_view,
                                      M11_GamepadActionToMenuInput(
                                          M12_ACTION_TURN_RIGHT, 1)) ==
                                      M11_GAME_INPUT_REDRAW &&
                                  resumed_profile->runtime.party_dir ==
                                      ((resumed_direction + 1) & 3) &&
                                  resumed_view.csbState.party_dir ==
                                      resumed_profile->runtime.party_dir,
                              "controller TURN_RIGHT reaches the real Atari GAMEBLOCK command queue");
                        resumed_direction = resumed_profile->runtime.party_dir;
                        CHECK(fs_gesture_gate_init() &&
                                  fs_gesture_gate_set_active_game(
                                      FS_GG_GAME_CSB) == FS_GG_GAME_DM1 &&
                                  fs_gesture_gate_set_enabled(
                                      FS_GG_GAME_CSB, 1) >= 0 &&
                                  M11_GameView_HandleTouchEvent(
                                      &resumed_view, M11_TOUCH_EVENT_DOWN,
                                      120, 100, 1000u) ==
                                      M11_GAME_INPUT_IGNORED &&
                                  M11_GameView_HandleTouchEvent(
                                      &resumed_view, M11_TOUCH_EVENT_UP,
                                      190, 100, 1100u) ==
                                      M11_GAME_INPUT_REDRAW &&
                                  resumed_profile->runtime.party_dir ==
                                      ((resumed_direction + 1) & 3) &&
                                  resumed_view.csbState.party_dir ==
                                      resumed_profile->runtime.party_dir,
                              "touch swipe reaches C002 through the real Atari GAMEBLOCK command queue");
                        /* A suspended contact must not survive focus loss.
                         * Reuse the authenticated Atari session and its C002
                         * route rather than constructing a test dungeon. */
                        resumed_direction = resumed_profile->runtime.party_dir;
                        CHECK(M11_GameView_HandleTouchEvent(
                                  &resumed_view, M11_TOUCH_EVENT_DOWN,
                                  120, 100, 1200u) == M11_GAME_INPUT_IGNORED,
                              "real Atari touch begins before focus pause");
                        M11_GameView_SetPauseReason(&resumed_view,
                            M11_GAME_PAUSE_REASON_FOCUS, 1);
                        CHECK(M11_GameView_HandleTouchEvent(
                                  &resumed_view, M11_TOUCH_EVENT_UP,
                                  190, 100, 1250u) == M11_GAME_INPUT_IGNORED &&
                                  resumed_profile->runtime.party_dir == resumed_direction,
                              "focus pause rejects touch completion without turning");
                        M11_GameView_SetPauseReason(&resumed_view,
                            M11_GAME_PAUSE_REASON_FOCUS, 0);
                        CHECK(M11_GameView_HandleTouchEvent(
                                  &resumed_view, M11_TOUCH_EVENT_UP,
                                  190, 100, 1300u) == M11_GAME_INPUT_IGNORED &&
                                  resumed_profile->runtime.party_dir == resumed_direction,
                              "focus return cannot complete the stale Atari swipe");
                        CHECK(M11_GameView_HandleTouchEvent(
                                  &resumed_view, M11_TOUCH_EVENT_DOWN,
                                  120, 100, 1400u) == M11_GAME_INPUT_IGNORED &&
                                  M11_GameView_HandleTouchEvent(
                                      &resumed_view, M11_TOUCH_EVENT_UP,
                                      190, 100, 1500u) == M11_GAME_INPUT_REDRAW &&
                                  resumed_profile->runtime.party_dir ==
                                      ((resumed_direction + 1) & 3),
                              "fresh Atari swipe works after focus return");
                        CHECK(M11_GameView_HandleTouchEvent(
                                  &resumed_view, M11_TOUCH_EVENT_DOWN,
                                  234, 43, 2000u) ==
                                  M11_GAME_INPUT_IGNORED &&
                                  M11_GameView_HandleTouchEvent(
                                      &resumed_view, M11_TOUCH_EVENT_CANCEL,
                                      -1, 999, 2010u) ==
                                      M11_GAME_INPUT_IGNORED &&
                                  M11_GameView_HandleTouchEvent(
                                      &resumed_view, M11_TOUCH_EVENT_DOWN,
                                      234, 43, 3000u) ==
                                      M11_GAME_INPUT_IGNORED &&
                                  M11_GameView_HandleTouchEvent(
                                      &resumed_view, M11_TOUCH_EVENT_UP,
                                      234, 43, 3100u) ==
                                      M11_GAME_INPUT_REDRAW &&
                                  resumed_view.spellPanelOpen,
                              "touch cancel cannot leak into the real Atari C100 HUD tap route");
                    }
                    M11_GameView_Shutdown(&resumed_view);
                    remove(quicksave_path);
                    if (backup_path_bound) remove(backup_path);
                    if (failures) return 1;
                    puts("PASS: real Atari MINI.DAT save-and-quit cold resume");
                    return 0;
                }
            }
            M11_GameView_Shutdown(&view);
            if (failures) return 1;
            puts("PASS: real Atari MINI.DAT reaches live Atari ST M11 runtime");
            return 0;
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        for (y = 33; y < 169; ++y) {
            for (x = 0; x < 224; ++x) {
                if (framebuffer[y * 320 + x] != 0u) {
                    ++viewport_nonblack;
                }
            }
        }
        c013 = M11_AssetLoader_Load(&view.assetLoader, 13u);
        CHECK(!view.csbState.startup_title_active &&
                  !view.csbState.startup_entrance_active &&
                  c013 && c013->loaded && c013->pixels,
              "real MINI.DAT Resume enters live CSB with source-owned HUD material");
        CHECK(c013->width == 87u && c013->height == 45u,
              "real MINI.DAT Resume retains the native source C013 HUD dimensions");
        CHECK(view.csbState.runtime_viewport_source_session_ready &&
                  viewport_nonblack > 0,
              "real MINI.DAT Resume consumes a source-owned F0128 viewport");
        /* C009/C011 consume the real GAMEBLOCK party. Draw the unmodified
         * live frame, then open the spell panel through C100 rather than
         * seeding an M11-only party or spell state. */
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        CHECK(M11_GameView_HandlePointerButton(&view, 234, 43, 0x0002) ==
                  M11_GAME_INPUT_REDRAW &&
                  view.world.party.championCount == 1 &&
                  view.spellPanelOpen,
              "CSB C100 opens the spell panel from the real GAMEBLOCK party");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        CHECK(check_atari_st_spell_background(profile->graphics_path, framebuffer),
              "Atari F0394 retains C009 pixels between the native spell glyphs");
        {
            CSB_V1_BootProfile *mutable_profile =
                (CSB_V1_BootProfile *)view.csbBootProfile;
            unsigned short mana_before = view.world.party.champions[0].mana.current;

            CHECK(mana_before > 1u &&
                      M11_GameView_HandleInput(
                          &view, M12_MENU_INPUT_SPELL_RUNE_1) ==
                          M11_GAME_INPUT_REDRAW &&
                      view.spellBuffer.runeCount == 1 &&
                      view.spellBuffer.runes[0] == 0x60u &&
                      view.world.party.champions[0].mana.current < mana_before &&
                      mutable_profile &&
                      mutable_profile->runtime.party_state.Champions[0]
                          .CurrentMana ==
                          (int16_t)view.world.party.champions[0].mana.current &&
                      mutable_profile->runtime.party_state.Champions[0]
                          .Incantation[0] == 0x60 &&
                      mutable_profile->runtime.party_state.Champions[0]
                          .Incantation[1] == 0 &&
                      mutable_profile->runtime.party_state.Champions[0]
                          .SymbolStep == 1u,
                  "real Atari GAMEBLOCK persists C101 mana, incantation, and F0399 SymbolStep");
            CHECK(M11_GameView_HandlePointerButton(&view, 306, 64, 0x0002) ==
                      M11_GAME_INPUT_REDRAW &&
                      view.spellBuffer.runeCount == 0 &&
                      mutable_profile->runtime.party_state.Champions[0]
                          .Incantation[0] == 0 &&
                      mutable_profile->runtime.party_state.Champions[0]
                          .SymbolStep == 0u,
                  "real Atari C107 recant clears the persisted F0400 incantation without refunding mana");
            (void)M11_GameView_ClearSpell(&view);
        }
        /* The actual saved party contains one champion. F2 must stay inert
         * against that real GAMEBLOCK instead of relying on a caller-seeded
         * second M11 champion. */
        CHECK(M11_GameView_HandleInput(&view,
                                       M12_MENU_INPUT_CHAMPION_2_INVENTORY) ==
                  M11_GAME_INPUT_REDRAW &&
                  view.world.party.championCount == 1 &&
                  !view.inventoryPanelActive,
              "CSB F2 rejects a champion absent from the real PC3.4 GAMEBLOCK");
        CHECK(M11_GameView_HandleInput(&view,
                                       M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                  M11_GAME_INPUT_REDRAW &&
                  view.world.party.championCount == 1 &&
                  view.inventoryPanelActive,
              "CSB F1 refreshes GAMEBLOCK party before opening champion inventory");
        {
            int hand_x = 0;
            int hand_y = 0;
            int hand_w = 0;
            int hand_h = 0;

            /* C020..C027 take the same source M516 owner as the inventory
             * grid. The real PC3.4 session has only champion 0, so C022
             * must not touch a nonexistent second champion. */
            CHECK(M11_GameView_GetV1StatusHandSlotBoxZone(
                      1, 0, &hand_x, &hand_y, &hand_w, &hand_h) &&
                      M11_GameView_HandlePointerButton(
                          &view, hand_x + hand_w / 2, hand_y + hand_h / 2,
                          M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED &&
                      view.world.party.championCount == 1,
                  "CSB C022 status-hand click refreshes GAMEBLOCK before selecting its champion");
        }
        M11_GameView_Shutdown(&view);
        if (failures) return 1;
        puts("PASS: real Atari MINI.DAT reaches live M11 CSB HUD");
        return 0;
    }
    memset(&decode_receipt, 0, sizeof(decode_receipt));
    CHECK(csb_v1_boot_decode_graphics_dat_asset_pc34(
              view.csbBootProfile ?
                  ((CSB_V1_BootProfile *)view.csbBootProfile)->graphics_path : "",
              13u, &decoded, &decoded_w, &decoded_h, &decode_receipt) &&
              decoded_w == 87 && decoded_h == 45,
          "PC3.4 decoder supplies native C013 source");
    free(decoded);
    decoded = NULL;
    decoded_w = 0;
    decoded_h = 0;
    memset(&decode_receipt, 0, sizeof(decode_receipt));
    CHECK(csb_v1_boot_decode_graphics_dat_asset_pc34(
              ((CSB_V1_BootProfile *)view.csbBootProfile)->graphics_path,
              28u, &decoded, &decoded_w, &decoded_h, &decode_receipt) &&
              decoded_w == 76 && decoded_h == 14,
          "PC3.4 decoder supplies native C028 source");
    free(decoded);
    decoded = NULL;
    for (tick = 0; tick < 120; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    /* M11 has already converted SDL mouse buttons to PC34 masks.  The
     * generic Entrance compatibility boundary also accepts raw SDL-left
     * mask 0x0001, which is M11's right button.  A real Prison frame must
     * therefore leave C200 untouched on a right click in its source box.
     * ReDMCSB COMMAND.C G0445/F0358; ENTRANCE.C F0441/F0806. */
    CHECK(view.csbState.startup_entrance_active &&
              !view.csbState.startup_entrance_opening_active &&
              M11_GameView_HandlePointerButton(
                  &view, 245, 46, M11_DM1_MOUSE_MASK_RIGHT) ==
                  M11_GAME_INPUT_IGNORED &&
              view.csbState.startup_entrance_active &&
              !view.csbState.startup_entrance_opening_active,
          "real Prison entrance right click cannot masquerade as C200 left input");
    CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_REDRAW,
          "original Enter route accepts Prison handoff");
    for (tick = 0; tick < 200; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        M11_GameView_Draw(&view, framebuffer, 320, 200);
    }
    CHECK(!view.csbState.startup_title_active &&
              !view.csbState.startup_entrance_active,
          "Prison handoff reaches live runtime");
    CHECK(!view.inventoryPanelActive,
          "Prison handoff reaches the live HUD rather than an inventory surface");

    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    c013 = M11_AssetLoader_Load(&view.assetLoader, 13u);
    CHECK(c013 && c013->loaded && c013->pixels &&
              c013->width == 87u && c013->height == 45u,
          "runtime cache contains decoded C013 movement source");
    /* DATA.C G0002 / MENUDRAW.C C013: 233,124, 87x45. */
    for (y = 124; y < 169; ++y) {
        for (x = 233; x < 320; ++x) {
            if (framebuffer[y * 320 + x] != 0u) {
                ++c013_nonblack;
            }
        }
    }
    CHECK(c013_nonblack > 0,
          "live Prison framebuffer consumes real C013 movement pixels");
    {
        CSB_V1_BootProfile *profile =
            (CSB_V1_BootProfile *)view.csbBootProfile;
        DM1_V1_MovementArrowRectPc34 turn_right_rect;
        DM1_V1_MovementArrowRectPc34 forward_rect;
        int old_direction = profile ? profile->runtime.party_dir : -1;

        CHECK(profile && M11_GameView_HandleInput(
                  &view, M12_MENU_INPUT_TURN_RIGHT) == M11_GAME_INPUT_REDRAW,
              "live Prison keyboard routes C002 through the CSB command queue");
        CHECK(profile && profile->runtime.party_dir ==
                  ((old_direction + 1) & 3) &&
                  view.csbState.party_dir == profile->runtime.party_dir,
              "live Prison C002 turn updates both CSB runtime and M11 mirror");
        CHECK(profile && M11_GameView_HandleInput(
                  &view, M12_MENU_INPUT_UP) == M11_GAME_INPUT_REDRAW,
              "live Prison keyboard routes C003 through the CSB command queue");
        CHECK(profile && profile->runtime.last_input_dispatch.dequeued &&
                  profile->runtime.last_input_dispatch.command ==
                      DM1_V1_COMMAND_MOVE_FORWARD &&
                  profile->runtime.last_input_dispatch.dispatchedMove,
              "live Prison C003 reaches the real dungeon movement dispatcher");
        CHECK(dm1_v1_movement_arrow_rect_pc34(
                  DM1_V1_MOVEMENT_ARROW_INDEX_TURN_RIGHT_PC34,
                  &turn_right_rect) &&
                  M11_GameView_HandlePointerButton(
                      &view,
                      turn_right_rect.x + turn_right_rect.w / 2,
                      turn_right_rect.y + turn_right_rect.h / 2,
                      M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "live Prison C002 pointer route reaches the CSB command queue");
        CHECK(profile && profile->runtime.party_dir ==
                  ((old_direction + 2) & 3) &&
                  view.csbState.party_dir == profile->runtime.party_dir,
              "live Prison C002 pointer updates the CSB runtime and M11 mirror");
        CHECK(dm1_v1_movement_arrow_rect_pc34(
                  DM1_V1_MOVEMENT_ARROW_INDEX_FORWARD_PC34,
                  &forward_rect) &&
                  M11_GameView_HandlePointerButton(
                      &view,
                      forward_rect.x + forward_rect.w / 2,
                      forward_rect.y + forward_rect.h / 2,
                      M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_REDRAW,
              "live Prison C003 pointer route reaches the CSB command queue");
        CHECK(profile && profile->runtime.last_input_dispatch.dequeued &&
                  profile->runtime.last_input_dispatch.command ==
                      DM1_V1_COMMAND_MOVE_FORWARD &&
                  profile->runtime.last_input_dispatch.dispatchedMove,
              "live Prison C003 pointer reaches the real dungeon movement dispatcher");
        /* Presentation V2 only changes the CSB raster.  G0448 still owns
         * every C007 viewport click, so a left-edge click must enter C080
         * rather than the old host-only left-third turn shortcut.  Prison's
         * real front square has no matching click sensor here; irrespective
         * of whether the source click redraws, it must not rotate or move
         * the GAMEBLOCK party.  ReDMCSB COMMAND.C:403 and :2322. */
        if (spec.presentationMode != M12_PRESENTATION_V1_ORIGINAL) {
            int viewport_direction = profile ? profile->runtime.party_dir : -1;
            int viewport_x = profile ? profile->runtime.party_x : -1;
            int viewport_y = profile ? profile->runtime.party_y : -1;
            (void)M11_GameView_HandlePointerButton(
                &view, 52, 40, M11_DM1_MOUSE_MASK_LEFT);
            CHECK(profile && profile->runtime.party_dir == viewport_direction &&
                      profile->runtime.party_x == viewport_x &&
                      profile->runtime.party_y == viewport_y,
                  "CSB V2 viewport click retains source C080 instead of host steering");
        }
    }
    if (quicksave_path && quicksave_path[0]) {
        const CSB_V1_BootProfile *profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        uint32_t saved_game_time;
        int save_path_bound = 0;
        FILE *save_file;

        /* This is intentionally opt-in: a real-media probe must never
         * overwrite the player's normal quicksave.  The caller supplies a
         * disposable path through M11's normal F5/F9 environment override.
         * ReDMCSB COMMAND.C F0361 opens C140 from Ctrl-S, whose source menu
         * invokes LOADSAVE.C F0433/F0435.  Exercise that complete route
         * after the real Prison handoff rather than calling the save helpers
         * directly. */
        save_path_bound = set_test_quicksave_path(quicksave_path);
        CHECK(save_path_bound,
              "real-data save probe binds its explicit disposable save path after boot");
        if (save_path_bound) {
            saved_game_time = profile ? profile->runtime.game_time : 0u;
            CHECK(profile &&
                      M11_GameView_HandleInput(&view,
                                                M12_MENU_INPUT_DISK_MENU) ==
                          M11_GAME_INPUT_REDRAW &&
                      view.csbDiskMenuActive && view.dialogOverlayActive &&
                      view.dialogChoiceCount == 4 &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
                          M11_GAME_INPUT_REDRAW &&
                      view.csbDiskMenuSelectedChoice == 2 &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                          M11_GAME_INPUT_REDRAW &&
                      !view.csbDiskMenuActive && !view.dialogOverlayActive,
                  "real Ctrl-S C140 Save and Play writes a native CSB quicksave");
            save_file = fopen(quicksave_path, "rb");
            CHECK(save_file != NULL,
                  "live Prison quicksave materializes at its explicit path");
            if (save_file) {
                fclose(save_file);
            }
            for (tick = 0; tick < 5; ++tick) {
                (void)M11_GameView_AdvanceIdleTick(&view);
            }
            CHECK(profile && profile->runtime.game_time >= saved_game_time,
                  "live Prison runtime remains clocked after saving");
            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_DISK_MENU) ==
                      M11_GAME_INPUT_REDRAW &&
                      view.csbDiskMenuSelectedChoice == 1 &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                          M11_GAME_INPUT_REDRAW &&
                      !view.csbDiskMenuActive && !view.dialogOverlayActive,
                  "real Ctrl-S C140 Load Saved Game resumes its native CSB quicksave");
            profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
            CHECK(profile && profile->runtime.game_time == saved_game_time &&
                      view.loadGameTick == saved_game_time &&
                      view.lastSaveTick == saved_game_time,
                  "F0435 resume restores the Prison quicksave clock into M11");
            for (tick = 0; tick < 101; ++tick) {
                CHECK(csb_v1_boot_runtime_tick_pc34(
                          (CSB_V1_BootProfile *)view.csbBootProfile, NULL),
                      "live Prison session advances its source-owned game clock");
            }
            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_DISK_MENU) ==
                      M11_GAME_INPUT_REDRAW &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
                          M11_GAME_INPUT_REDRAW &&
                      view.csbDiskMenuSelectedChoice == 2 &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                          M11_GAME_INPUT_REDRAW,
                  "real Ctrl-S C140 Save Game writes the native runtime save");
            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_DISK_MENU) ==
                      M11_GAME_INPUT_REDRAW &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
                          M11_GAME_INPUT_REDRAW &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
                          M11_GAME_INPUT_REDRAW &&
                      view.csbDiskMenuSelectedChoice == 3 &&
                      M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                          M11_GAME_INPUT_RETURN_TO_MENU,
                  "real Ctrl-S C140 Quit Game leaves after the recent save");
            profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
            CHECK(profile && profile->runtime.game_time == view.lastSaveTick,
                  "CSB Save Game records the F0433 runtime clock, not a DM1 world tick");
            if (profile) {
                /* ReDMCSB LOADSAVE.C F0433 persists the state consumed by a
                 * later F0435 process, not only an in-memory QuickLoad. Keep
                 * this explicit disposable path until the cold-start check
                 * below has rebuilt an independent M11/boot profile. */
                relaunch_save_available = 1;
                relaunch_game_time = profile->runtime.game_time;
                relaunch_level = profile->runtime.current_level;
                relaunch_x = profile->runtime.party_x;
                relaunch_y = profile->runtime.party_y;
                relaunch_dir = profile->runtime.party_dir;
            }
        }
    }
    {
        /* Real PC I34 C161 evidence: use an authenticated mirror record
         * decoded from this GRAPHICS/DUNGEON pair, append it through F0280's
         * GAMEBLOCK bridge, then require F0282 to consume the profile's live
         * G0349 stream. This is deliberately after the save transaction: it
         * must not alter the real Prison save/resume assertion above. */
        CSB_V1_BootProfile *profile =
            (CSB_V1_BootProfile *)view.csbBootProfile;
        CSB_V1_PartyState party;
        uint32_t seed = UINT32_C(0x13579bdf);
        uint32_t expected_seed = seed;
        unsigned int before[CSB_V1_STAT_COUNT];
        unsigned int increments[CSB_V1_STAT_COUNT] = {0};
        int candidate_index;
        int stat;
        int appended = 0;

        CHECK(profile && view.mirrorCatalog.count > 0,
              "real PC3.4 Prison exposes a source mirror for C161 runtime proof");
        if (profile && view.mirrorCatalog.count > 0) {
            profile->runtime.csbwin_random_seed_valid = 1;
            profile->runtime.csbwin_random_seed = seed;
            candidate_index = profile->runtime.party_state_valid
                ? profile->runtime.party_state.ChampionCount : 0;
            appended = csb_v1_runtime_append_mirror_candidate_source_compat(
                      &profile->runtime,
                      &view.mirrorCatalog.records[0].champion) == 0;
            CHECK(appended,
                  "F0280 bridge appends the real PC3.4 mirror candidate");
            if (appended) {
            CHECK(csb_v1_runtime_get_party_state(&profile->runtime, &party) >= 0 &&
                      party.ChampionCount == candidate_index + 1,
                  "real C161 candidate is the final contiguous GAMEBLOCK entry");
            for (stat = 0; stat < CSB_V1_STAT_COUNT; ++stat) {
                before[stat] = party.Champions[candidate_index]
                    .Statistics[stat][CSB_V1_STAT_CUR];
            }
            for (tick = 0; tick < 12; ++tick) {
                uint16_t raw;
                expected_seed = expected_seed * UINT32_C(0xbb40e62d) +
                    UINT32_C(11);
                raw = (uint16_t)(expected_seed >> 8);
                ++increments[raw % CSB_V1_STAT_COUNT];
            }
            CHECK(csb_v1_runtime_reincarnate_pending_mirror_candidate_source_compat(
                      &profile->runtime, candidate_index),
                  "C161 finalizes against the live PC3.4 G0349 stream");
            CHECK(csb_v1_runtime_get_party_state(&profile->runtime, &party) >= 0 &&
                      profile->runtime.csbwin_random_seed == expected_seed,
                  "C161 advances G0349 exactly twelve F0027 calls");
            for (stat = 0; stat < CSB_V1_STAT_COUNT; ++stat) {
                CHECK(party.Champions[candidate_index].Statistics[stat]
                          [CSB_V1_STAT_CUR] == before[stat] + increments[stat] &&
                          party.Champions[candidate_index].Statistics[stat]
                          [CSB_V1_STAT_MAX] == before[stat] + increments[stat],
                      "PC3.4 C161 applies source F0027 boosts including Luck");
            }
            CHECK(party.Champions[candidate_index].Skills[0] == 0 &&
                      party.Champions[candidate_index].SkillExperience[0] == 0 &&
                      party.Champions[candidate_index]
                          .SkillTemporaryExperience[0] == 0,
                  "C161 clears source-owned skill state before its boosts");
            }
        }
    }
        if (view.csbAtariStRuntimeHandoffComplete && view.originalFontAvailable) {
            unsigned char expected[320 * 200] = {0};
            int matches = 1;
            int saved_resting = view.resting;
            view.resting = 1;
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            draw_atari_f0040_text(&view.originalFont, expected,
                                 93, 33 + 69 - 4, "WAKE UP", 4, 0);
            for (y = 33; y < 169; ++y)
                /* The native viewport is 0..223; the HUD starts at 224. */
                for (x = 0; x < 224; ++x)
                    if (framebuffer[y * 320 + x] != expected[y * 320 + x]) {
                        if (matches) fprintf(stderr, "Wake mismatch %d,%d: %u != %u\n",
                            x, y, framebuffer[y * 320 + x], expected[y * 320 + x]);
                        matches = 0;
                    }
            CHECK(matches, "Atari F0379 clears and prints the native wake viewport");
            view.resting = saved_resting;
            M11_GameView_Draw(&view, framebuffer, 320, 200);
        }
    M11_GameView_Shutdown(&view);
    if (atari_mini && atari_mini[0] && spec.savePath)
        check_atari_vi_altar_route(&spec);
    if (atari_mini && atari_mini[0] && spec.savePath)
        check_atari_floor_drop(&spec);
    if (relaunch_save_available) {
        M11_GameLaunchSpec resumed_spec = spec;
        M11_GameViewState resumed_view;
        const CSB_V1_BootProfile *resumed_profile;

        resumed_spec.savePath = quicksave_path;
        M11_GameView_Init(&resumed_view);
        CHECK(M11_GameView_Start(&resumed_view, &resumed_spec),
              "cold M11 launch accepts the real PC3.4 Save and Quit artifact");
        resumed_profile = (const CSB_V1_BootProfile *)resumed_view.csbBootProfile;
        CHECK(resumed_profile && !resumed_view.csbState.startup_title_active &&
                  !resumed_view.csbState.startup_entrance_active &&
                  resumed_profile->runtime.game_time == relaunch_game_time &&
                  resumed_profile->runtime.current_level == relaunch_level &&
                  resumed_profile->runtime.party_x == relaunch_x &&
                  resumed_profile->runtime.party_y == relaunch_y &&
                  resumed_profile->runtime.party_dir == relaunch_dir,
              "cold F0435 resume restores the saved PC3.4 runtime pose and clock");
        M11_GameView_Shutdown(&resumed_view);
        remove(quicksave_path);
    }
    if (failures) return 1;
    puts("PASS: csb_v1_m11_prison_runtime_hud_pc34");
    return 0;
}
