#include "m11_qol_runtime.h"
/*
 * test_csb_v1_m11_launcher_handoff_boundary.c
 *
 * M12 -> M11 CSB V1 normal launcher handoff boundary.
 *
 * CSB has broad direct-start, resume, and utility-import coverage. This
 * focused gate proves the production selected-menu path for a plain CSB
 * start: M12_StartupMenu_GetLaunchIntent() -> M11_GameView_OpenSelectedMenuEntry().
 *
 * Source-lock: ReDMCSB ENTRANCE.C F0806 lines 409-441 and 857-883.
 * A fresh CSB boot must stop at the entrance and block gameplay ticks until
 * the player chooses an entrance command.
 *
 * Skip-clean without user-supplied CSB data. With ~/.firestaff/data staged,
 * this becomes a real launcher-to-entrance proof.
 */

#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "m11_game_view.h"
#include "config_m12.h"
#include "fs_portable_compat.h"
#include "../src/engine/m11_csb_amiga_credits_input.h"
#include "../src/engine/m11_csb_atari_st_fade.h"
#include "../src/engine/m11_csb_amiga_credits_fade.h"
#include "asset_loader_m11.h"
#include "csb_v1_f0385_action_damage.h"
#include "csb_v1_boot.h"
#include "csb_v1_atari_save_decode_pc34_compat.h"
#include "csb_v1_atari_st_wall_ornament_data.h"
#include "csb_v1_dungeon_world_pc34_compat.h"
#include "asset_find_by_hash.h"
#include "csb_v1_amiga_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_champion_panel_hud_pc34_compat.h"
#include "csb_v1_csbwin_layout_0232.h"
#include "csb_v1_csbwin_viewport_graphics_map.h"
#include "csb_v1_f0070_champion_formation_pc34_compat.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "csb_v1_startup_real_asset_receipt.h"
#include "entrance_frontend_pc34_compat.h"
#include "firestaff/dm1/v1/box_movement_arrows_pc34_compat.h"
#include "firestaff_po_loader.h"
#include "firestaff/csb/v1/startup_sequence_pc34_compat.h"
#include "main_loop_m11.h"
#include <SDL3/SDL.h>
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"
#include "vga_palette_pc34_compat.h"
#include "csb_v2_presentation_mode_pc34.h"
#include "csb_v2_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <direct.h>
#include <process.h>
#include <sys/stat.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_PATH_SEP "\\"
#define TEST_GETPID() _getpid()
static int launcher_test_setenv(const char *name, const char *value, int overwrite)
{
    (void)overwrite;
    return _putenv_s(name, value);
}
#define setenv launcher_test_setenv
#define unsetenv(name) (void)_putenv_s((name), "")
#else
#include <sys/stat.h>
#include <unistd.h>
#define TEST_MKDIR(path) mkdir((path), 0700)
#define TEST_PATH_SEP "/"
#define TEST_GETPID() getpid()
#endif

unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

static int g_failures = 0;
static int g_passed = 0;
static int g_skipped = 0;

static void expect_true(int condition, const char* message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++g_failures;
    } else {
        ++g_passed;
    }
}

static int real_runtime_contains_db2_text(const CSB_V1_RuntimeProfile *runtime,
                                          const char *expected)
{
    const CSB_V1_DungeonData *dungeon;
    int index;
    if (!runtime || !expected || !(dungeon = runtime->dungeon_handle) ||
        !dungeon->raw_data || dungeon->text_data_base < 0)
        return 0;
    for (index = 0; index < dungeon->thing_type_counts[2]; ++index) {
        const uint8_t *record;
        int type;
        int size;
        int text_word;
        int offset;
        char decoded[CSB_V1_RUNTIME_TEXT_MESSAGE_MAX_CHARS];
        record = csb_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)((2u << 10) | (unsigned int)index),
            &type, NULL, &size);
        if (!record || type != 2 || size < 4) return 0;
        text_word = (int)record[2] | ((int)record[3] << 8);
        offset = (text_word >> 3) & 0x1fff;
        if (offset >= dungeon->text_word_count ||
            F0507_DUNGEON_DecodeTextAtOffset_Compat(
                (const unsigned short *)(const void *)(
                    dungeon->raw_data + dungeon->text_data_base),
                dungeon->text_word_count, offset, decoded,
                (int)sizeof(decoded)) < 0)
            return 0;
        if (strcmp(decoded, expected) == 0) return 1;
    }
    return 0;
}

static void expect_skip(const char* message) {
    fprintf(stderr, "SKIP: %s\n", message);
    ++g_skipped;
}

/* CSBWin CSBCode.cpp::ReadTablesFromGraphicsFile expands item C232 into
 * Palette552.  The initial Atari ST boot has no GAMEBLOCK light receipt, so
 * it must install Palette552[0] exactly; merely checking a repeated 16-colour
 * slot would let a PC/VGA palette pass unnoticed. */
static int expect_atari_st_initial_palette(const char *graphics_path) {
    CSB_V1_CSBWinLayout0232 layout;
    uint8_t actual[256][3];
    int color;

    if (!graphics_path || !graphics_path[0] ||
        !csb_v1_csbwin_layout_0232_read_graphics_dat(graphics_path, &layout) ||
        !layout.valid || !M11_Render_CopyIndexedPaletteRgb8(actual)) {
        return 0;
    }
    for (color = 0; color < 256; ++color) {
        const uint16_t source = layout.viewport_palettes[0][color & 15];
        const uint8_t expected[3] = {
            (uint8_t)(((source >> 8) & 7u) * 34u),
            (uint8_t)(((source >> 4) & 7u) * 34u),
            (uint8_t)((source & 7u) * 34u)
        };
        if ((source & 0xf888u) != 0u ||
            memcmp(actual[color], expected, sizeof(expected)) != 0) {
            return 0;
        }
    }
    return 1;
}

static void init_menu_without_gallery(M12_StartupMenuState* state,
                                      const char* data_dir,
                                      const char* game_id) {
    M12_StartupMenuInitOptions options;
    memset(&options, 0, sizeof(options));
    options.skipScreenshotGalleryScan = 1;
    M12_StartupMenu_InitWithOptions(state, data_dir, game_id, &options);
}

static void dismiss_initial_message(M12_StartupMenuState* state) {
    if (state && state->view == M12_MENU_VIEW_MESSAGE) {
        M12_StartupMenu_HandleInput(state, M12_MENU_INPUT_ACCEPT);
    }
}

static int count_nonzero_pixels(const unsigned char* pixels, size_t count) {
    size_t i;
    int nonzero = 0;
    if (!pixels) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        if (pixels[i] != 0u) {
            ++nonzero;
        }
    }
    return nonzero;
}

static int count_nonzero_region(const unsigned char *pixels, int stride,
                                int x, int y, int width, int height) {
    int row;
    int count = 0;
    if (!pixels || stride <= 0 || x < 0 || y < 0 || width <= 0 || height <= 0 ||
        x + width > stride) return 0;
    for (row = 0; row < height; ++row) {
        int column;
        for (column = 0; column < width; ++column) {
            if (pixels[(size_t)(y + row) * stride + x + column] != 0u) {
                ++count;
            }
        }
    }
    return count;
}

static int count_changed_pixels(const unsigned char* a,
                                const unsigned char* b,
                                size_t count) {
    size_t i;
    int changed = 0;
    if (!a || !b) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        if (a[i] != b[i]) {
            ++changed;
        }
    }
    return changed;
}

typedef struct {
    M11_GameViewState *view;
    unsigned int graphic_requests[64];
    unsigned int geometry_requests;
    unsigned int geometry_accepted;
    const uint8_t *graphics_data;
    size_t graphics_size;
} AmigaPitGraphicProbe;

static int provide_original_amiga_viewport_graphic(
    void *user_data, int graphic_index, const uint8_t **out_pixels,
    int *out_width, int *out_height)
{
    AmigaPitGraphicProbe *probe = (AmigaPitGraphicProbe *)user_data;
    const M11_AssetSlot *asset;
    if (!probe || !probe->view || !out_pixels || !out_width || !out_height ||
        graphic_index < 0) return 0;
    if (graphic_index < 64) ++probe->graphic_requests[graphic_index];
    asset = M11_AssetLoader_Load(&probe->view->assetLoader,
                                 (unsigned int)graphic_index);
    if (!asset || !asset->loaded || !asset->pixels ||
        asset->width == 0u || asset->height == 0u) return 0;
    *out_pixels = asset->pixels;
    *out_width = (int)asset->width;
    *out_height = (int)asset->height;
    return 1;
}

static int amiga_a31_c696_pit_position(const uint8_t *graphics,
                                       size_t graphics_size,
                                       int zone_index, int bitmap_width,
                                       int bitmap_height, int *out_x,
                                       int *out_y, int *out_screen_x,
                                       int *out_screen_y);

static int provide_original_amiga_f0104_pit_geometry(
    void *user_data, int graphic_index, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    AmigaPitGraphicProbe *probe = (AmigaPitGraphicProbe *)user_data;
    int screen_x, screen_y;
    int accepted;
    if (!probe || !out_x || !out_y || graphic_index < 49 ||
        graphic_index > 63 || zone_index < 850 || zone_index > 863)
        return 0;
    ++probe->geometry_requests;
    accepted = amiga_a31_c696_pit_position(
        probe->graphics_data, probe->graphics_size, zone_index,
        bitmap_width, bitmap_height, out_x, out_y, &screen_x, &screen_y) &&
        screen_x == 0 && screen_y == 33;
    if (accepted) ++probe->geometry_accepted;
    return accepted;
}

static uint16_t amiga_layout_u16(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static int amiga_layout_record(const uint8_t *layout, size_t size,
                              unsigned int record_index,
                              uint16_t *out_type, uint16_t *out_parent,
                              int16_t *out_x, int16_t *out_y)
{
    unsigned int ranges, range;
    size_t records_offset;
    int found = 0;

    if (!layout || size < 4u || amiga_layout_u16(layout) != 0xfc0du ||
        !out_type || !out_parent || !out_x || !out_y) return 0;
    ranges = amiga_layout_u16(layout + 2u);
    if (!ranges || ranges > (size - 4u) / 4u) return 0;
    records_offset = 4u + (size_t)ranges * 4u;
    for (range = 0; range < ranges; ++range) {
        const unsigned int first = amiga_layout_u16(
            layout + 4u + (size_t)range * 4u);
        const unsigned int last = amiga_layout_u16(
            layout + 6u + (size_t)range * 4u);
        size_t count;
        unsigned int index;
        if (last < first || last > 32767u) return 0;
        count = (size_t)last - first + 1u;
        if (count > (size - records_offset) / 8u) return 0;
        for (index = first; index <= last; ++index,
             records_offset += 8u) {
            const uint8_t *record = layout + records_offset;
            if (index != record_index) continue;
            if (found) return 0;
            *out_type = amiga_layout_u16(record);
            *out_parent = amiga_layout_u16(record + 2u);
            *out_x = (int16_t)amiga_layout_u16(record + 4u);
            *out_y = (int16_t)amiga_layout_u16(record + 6u);
            found = 1;
        }
    }
    return found;
}

static int amiga_a31_c696_pit_position(const uint8_t *graphics,
                                       size_t graphics_size,
                                       int zone_index, int bitmap_width,
                                       int bitmap_height, int *out_x,
                                       int *out_y, int *out_screen_x,
                                       int *out_screen_y)
{
    CSB_V1_AmigaGraphicsItem item;
    uint16_t type, parent;
    int16_t x, y;
    int actual_x, actual_y;
    const uint8_t *layout;
    size_t layout_size;

    if (!graphics || !out_x || !out_y || !out_screen_x || !out_screen_y ||
        !csb_v1_amiga_graphics_item(graphics, graphics_size, 696u, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        (size_t)item.dataOffset > graphics_size ||
        (size_t)item.decompressedByteCount >
            graphics_size - (size_t)item.dataOffset) return 0;
    layout = graphics + item.dataOffset;
    layout_size = item.decompressedByteCount;

    /* ReDMCSB C696: C003 is the 224x136 viewport and C004 its origin.
     * C850..C863 are floor-pit zones. Resolve their native anchors from
     * their C696 type and position, independently of the production F0635
     * helper below. */
    if (!amiga_layout_record(layout, layout_size, 3u, &type, &parent,
                             &x, &y) || type != 9u || parent != 0u ||
        x != 224 || y != 136 ||
        !amiga_layout_record(layout, layout_size, 4u, &type, &parent,
                             &x, &y) || type != 1u || parent != 3u ||
        x != 0 || y != 0 ||
        !amiga_layout_record(layout, layout_size, (unsigned int)zone_index,
                             &type, &parent, &x, &y) || parent != 4u ||
        (type != 11u && type != 12u && type != 15u) ||
        !csb_v1_media720_f0635_amiga_floorpit_origin(
            layout, layout_size, zone_index, bitmap_width, bitmap_height,
            &actual_x, &actual_y)) return 0;
    /* Independent COORD.C F0635 anchor oracle for C696's left, right and
     * center zone types. C007 is the screen origin of the viewport. */
    if (type == 11u) *out_x = x;
    else if (type == 12u) *out_x = x + 223 - (bitmap_width - 1);
    else *out_x = x + 112 - ((bitmap_width + 1) >> 1);
    *out_y = y;
    if (actual_x != *out_x || actual_y != *out_y) return 0;
    /* C007 is type 1, parent C003, at (0,33). DRAWVIEW.C F0097
     * blits G0296 to that zone. */
    *out_screen_x = 0;
    *out_screen_y = 33;
    return 1;
}

static unsigned int indexed_frame_hash(const unsigned char* pixels,
                                       size_t count) {
    unsigned int hash = 2166136261u;
    size_t i;

    if (!pixels || count == 0u) {
        return 0u;
    }
    for (i = 0u; i < count; ++i) {
        hash ^= pixels[i];
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

/* The production loop records the indexed M11 framebuffer only after it has
 * presented. Exercise that same receipt with each real package phase rather
 * than treating a decoded source surface as presentation evidence. */
static void record_presented_real_package_frame(M11_GameViewState* view,
                                                const unsigned char* frame,
                                                const char* message) {
    M11_BootProbeReceipt probe;
    unsigned int expected_hash;
    int special_palette;

    if (!view || !frame) {
        expect_true(0, message);
        return;
    }
    expected_hash = indexed_frame_hash(frame, 320u * 200u);
    special_palette = M11_GameView_GetPresentationSpecialPalette(view);
    if (special_palette >= 0) {
        expect_true(M11_GameView_CSBPresentedFrameMatchesCurrentSource(
                        view, frame, 320, 200, special_palette) == 1,
                    "M11 CSB title/entrance frame matches its current PC34 source plan");
    }
    M11_GameView_RecordCSBPresentedIndexedFrame(view, frame, 320, 200, 0, 0);
    expect_true(M11_GameView_GetBootProbeReceipt(view, &probe) == 1 &&
                    probe.csbPresentedFrameCaptureReady == 1 &&
                    probe.csbPresentedFrameWidth == 320 &&
                    probe.csbPresentedFrameHeight == 200 &&
                    probe.csbPresentedFrameHash == expected_hash,
                message);
}

static int rows_are_color(const unsigned char* pixels,
                          int first_row,
                          int last_row,
                          unsigned char color) {
    int x;
    int y;

    if (!pixels || first_row < 0 || last_row > 200 || first_row >= last_row) {
        return 0;
    }
    for (y = first_row; y < last_row; ++y) {
        for (x = 0; x < 320; ++x) {
            if (pixels[y * 320 + x] != color) {
                return 0;
            }
        }
    }
    return 1;
}

static int frame_rect_matches(const unsigned char* first,
                              const unsigned char* second,
                              int x,
                              int y,
                              int w,
                              int h) {
    int row;

    if (!first || !second || x < 0 || y < 0 || w <= 0 || h <= 0 ||
        x + w > 320 || y + h > 200) {
        return 0;
    }
    for (row = 0; row < h; ++row) {
        if (memcmp(first + (size_t)(y + row) * 320u + (size_t)x,
                   second + (size_t)(y + row) * 320u + (size_t)x,
                   (size_t)w) != 0) {
            return 0;
        }
    }
    return 1;
}

static int frame_region_matches_bitmap(const unsigned char *framebuffer,
                                       int frame_stride, int x, int y,
                                       const unsigned char *bitmap,
                                       int width, int height) {
    int row;
    if (!framebuffer || !bitmap || frame_stride < x + width || x < 0 ||
        y < 0 || width <= 0 || height <= 0) return 0;
    for (row = 0; row < height; ++row) {
        if (memcmp(framebuffer + (size_t)(y + row) * (size_t)frame_stride +
                   (size_t)x, bitmap + (size_t)row * (size_t)width,
                   (size_t)width) != 0) return 0;
    }
    return 1;
}

/* Native Amiga frames carry the copper palette bank in the high nibble.
 * Compare the source bitmap's four-bit pixels independently of that bank. */
static int frame_region_matches_csb_amiga_bitmap(
    const unsigned char *framebuffer, int stride, int x, int y,
    const unsigned char *bitmap, int width, int height)
{
    if (!framebuffer || !bitmap || x < 0 || y < 0 || width <= 0 ||
        height <= 0 || stride < x + width) return 0;
    for (int row = 0; row < height; ++row)
        for (int col = 0; col < width; ++col)
            if ((framebuffer[(y + row) * stride + x + col] & 15u) !=
                bitmap[row * width + col]) return 0;
    return 1;
}

static int frame_rect_is_color(const unsigned char* pixels,
                               int x,
                               int y,
                               int w,
                               int h,
                               unsigned char color) {
    int row;

    if (!pixels || x < 0 || y < 0 || w <= 0 || h <= 0 ||
        x + w > 320 || y + h > 200) {
        return 0;
    }
    for (row = 0; row < h; ++row) {
        int column;
        for (column = 0; column < w; ++column) {
            if (pixels[(size_t)(y + row) * 320u +
                       (size_t)(x + column)] != color) {
                return 0;
            }
        }
    }
    return 1;
}

/* ReDMCSB DATA.C G0021's first MEDIA425 row is the full-bright dungeon
 * palette used by native C013/C017/C040 records. Each source RGB4 component
 * maps to the indexed host RGB6 value by shifting it left two places. */
/* Independent MEDIA746 G0220 RGB4 rows and G0219 selectors.
 * DUNVIEW.C F0093 restores sets 8/12 and applies map-list writers in order. */
static void expect_amiga_f0093_rgb4(const M11_GameViewState *view)
{
    static const uint16_t source_rgb4[13][6] = {
        {0x0CA0, 0x0A80, 0x0860, 0x0640, 0x0420, 0x0200},
        {0x0060, 0x0040, 0x0020, 0x0000, 0x0000, 0x0000},
        {0x0860, 0x0640, 0x0420, 0x0200, 0x0000, 0x0000},
        {0x0640, 0x0420, 0x0200, 0x0000, 0x0000, 0x0000},
        {0x000A, 0x0008, 0x0006, 0x0004, 0x0002, 0x0000},
        {0x0008, 0x0006, 0x0004, 0x0002, 0x0000, 0x0000},
        {0x0808, 0x0606, 0x0404, 0x0202, 0x0000, 0x0000},
        {0x0A0A, 0x0808, 0x0606, 0x0404, 0x0202, 0x0000},
        {0x0FA0, 0x0C80, 0x0A60, 0x0840, 0x0620, 0x0400},
        {0x0F80, 0x0C60, 0x0A40, 0x0820, 0x0600, 0x0200},
        {0x0800, 0x0600, 0x0400, 0x0200, 0x0000, 0x0000},
        {0x0600, 0x0400, 0x0200, 0x0000, 0x0000, 0x0000},
        {0x0C86, 0x0A64, 0x0842, 0x0620, 0x0400, 0x0200}
    };
    static const uint8_t selectors[27] = {
        0x01,0x20,0x00,0x31,0x34,0x34,0x00,0x00,0x00,
        0x00,0x00,0x00,0x20,0x30,0x78,0x65,0x00,0x00,
        0xA9,0x65,0xA9,0xCB,0x00,0xCB,0xCB,0xCB,0xCB
    };
    const CSB_V1_BootProfile *profile =
        (const CSB_V1_BootProfile *)view->csbBootProfile;
    const CSB_V1_DungeonData *d = profile ? profile->runtime.dungeon_handle : NULL;
    uint8_t rgb8[256][3];
    int owners[2] = {8, 12}, ok = 0, level, count;
    if (d && (level = profile->runtime.current_level) >= 0 &&
        level < d->level_count && d->raw_data &&
        (count = d->map_creature_type_count[level]) >= 0 && count <= 16) {
        size_t start = (size_t)d->level_offsets[level] +
            (size_t)d->level_widths[level] * (size_t)d->level_heights[level];
        if (start <= (size_t)d->raw_size && (size_t)count <= (size_t)d->raw_size - start) {
            ok = M11_Render_CopyIndexedPaletteRgb8(rgb8);
            for (int i = 0; i < count && ok; ++i) {
                unsigned int creature = d->raw_data[start + (size_t)i];
                if (creature >= 27u) { ok = 0; break; }
                unsigned int selector = selectors[creature];
                if (selector & 15u) owners[0] = (int)(selector & 15u) - 1;
                if (selector >> 4) owners[1] = (int)(selector >> 4) - 1;
            }
            for (int row = 0; row < 6 && ok; ++row) {
                for (int slot = 0; slot < 2; ++slot) {
                    uint16_t expected = source_rgb4[owners[slot]][row];
                    int index = (row + 1) * 16 + 9 + slot;
                    for (int ch = 0; ch < 3; ++ch) {
                        uint8_t component = (uint8_t)((expected >> (8 - ch * 4)) & 15u);
                        if (rgb8[index][ch] != component * 17u) ok = 0;
                    }
                }
            }
        }
    }
    expect_true(ok, "Amiga F0093 publishes map-owned RGB4 for all six dungeon rows");
}

static void expect_amiga_dungeon_palette(const char *label)
{
    /* The four-bit color registers of G0021. */
    static const uint8_t registers[16][3] = {
        {  0u,  0u,  0u }, {  6u,  6u,  6u }, {  8u,  8u,  8u },
        {  6u,  2u,  0u }, {  0u, 12u, 12u }, {  8u,  4u,  0u },
        {  0u,  8u,  0u }, {  0u, 12u,  0u }, { 15u,  0u,  0u },
        { 15u, 10u,  0u }, { 12u,  8u,  6u }, { 15u, 15u,  0u },
        {  4u,  4u,  4u }, { 10u, 10u, 10u }, {  0u,  0u, 15u },
        { 15u, 15u, 15u }
    };
    uint8_t expected[16][3];
    uint8_t palette[256][3];
    uint8_t presented[256][3];
    int color, part;
    int matches = M11_Render_CopyIndexedPaletteRgb6(palette) &&
                  M11_Render_CopyIndexedPaletteRgb8(presented) ? 1 : 0;

    for (color = 0; color < 16; ++color)
        for (part = 0; part < 3; ++part)
            expected[color][part] =
                (uint8_t)((registers[color][part] * 63u + 7u) / 15u);
    for (color = 0; color < 16 && matches; ++color) {
        if (memcmp(palette[color], expected[color], sizeof(expected[color])) != 0 ||
            ((color != 9 && color != 10) &&
             memcmp(palette[color + 16], expected[color],
                    sizeof(expected[color])) != 0)) {
            matches = 0;
        } else {
            int channel;
            for (channel = 0; channel < 3; ++channel) {
                const uint8_t expected_rgb8 =
                    (uint8_t)(registers[color][channel] * 17u);
                if (presented[color][channel] != expected_rgb8 ||
                    ((color != 9 && color != 10) &&
                     presented[color + 16][channel] != expected_rgb8)) {
                    matches = 0;
                    break;
                }
            }
        }
    }
    /* DATA.C G0021 row 1 color 1 = 0x444; row 5 color 1 = 0x000.
     * Bank 0 is the fixed G0347 UI palette, bank 1 is dungeon row 0. */
    if (matches) {
        const uint8_t row1[3] = {17u, 17u, 17u};
        const uint8_t row5[3] = {0u, 0u, 0u};
        matches = !memcmp(palette[33], row1, 3) &&
                  !memcmp(palette[97], row5, 3);
    }
    expect_true(matches, label);
}

static void expect_amiga_c013_source_frame(M11_GameViewState *view,
                                           const char *label)
{
    unsigned char framebuffer[320 * 200];
    DM1_V1_MovementArrowRectPc34 movement;
    const M11_AssetSlot *c013;
    unsigned short queried_width = 0u;
    unsigned short queried_height = 0u;
    {
        const uint8_t *graphics = view->assetLoader.csbAmigaData;
        const size_t size = view->assetLoader.csbAmigaDataSize > 0
            ? (size_t)view->assetLoader.csbAmigaDataSize : 0u;
        const CSB_V1_BootProfile *profile = view->csbBootProfile;
        CSB_V1_AmigaGraphicsItem item;
        uint16_t type = 0, parent = 0;
        int16_t source_x = -1, source_y = -1;
        int x = -1, y = -1;
        int valid = graphics && profile &&
            csb_v1_amiga_graphics_item(graphics, size, 696u, &item) &&
            item.compressedByteCount == item.decompressedByteCount &&
            (size_t)item.dataOffset <= size &&
            (size_t)item.decompressedByteCount <= size - item.dataOffset &&
            amiga_layout_record(graphics + item.dataOffset,
                item.decompressedByteCount, 7u, &type, &parent,
                &source_x, &source_y) &&
            type == 1u && parent == 3u && source_x == 0 && source_y == 33;
        if (profile) csb_v1_boot_viewport_origin_pc34(profile, &x, &y);
        /* COORD.C F0635 and DRAWVIEW.C F0097 use C007 for the
         * screen blit. Its rightmost pixel is x=223, before the C013 HUD. */
        expect_true(valid && x == source_x && y == source_y,
                    "Amiga native viewport is presented at original C696 C007");
    }

    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    c013 = M11_AssetLoader_Load(&view->assetLoader, 13u);
    expect_true(dm1_v1_movement_arrows_graphic_rect_pc34(&movement) &&
                    M11_AssetLoader_QuerySize(&view->assetLoader, 13u,
                                              &queried_width, &queried_height) &&
                    queried_width == 87u && queried_height == 45u &&
                    c013 && c013->loaded && c013->pixels &&
                    c013->width == 87u && c013->height == 45u &&
                    frame_region_matches_csb_amiga_bitmap(framebuffer, 320,
                                                movement.x, movement.y,
                                                c013->pixels, c013->width,
                                                c013->height) &&
                    count_nonzero_region(framebuffer, 320, movement.x,
                                         movement.y, movement.w,
                                         movement.h) > 0 &&
                    /* ReDMCSB GAMELOOP.C reaches F0128 before MENUDRAW.C
                     * restores C013.  The A31/A35 MEDIA720 M644/M646
                     * records must therefore occupy the live 224x136
                     * aperture; the old blank-page assertion only proved
                     * that the native game had no dungeon surface. */
                    count_nonzero_region(framebuffer, 320, 0, 33,
                                         224, 136) > 0,
                label);
    expect_amiga_dungeon_palette(
        "Amiga C013 publishes the original G0021 dungeon palette");
    expect_amiga_f0093_rgb4(view);
    {
        int palette_index = M11_GameView_GetDungeonPaletteIndex(view);
        int bands_ok = palette_index >= 0 && palette_index < 6;
        for (int y = 0; y < 200 && bands_ok; ++y) {
            unsigned int bank = y >= 31 && y < 170 ?
                (unsigned int)palette_index + 1u : 0u;
            for (int x = 0; x < 320; ++x)
                if ((framebuffer[y * 320 + x] >> 4) != bank) {
                    bands_ok = 0;
                    break;
                }
        }
        expect_true(bands_ok, "Amiga F0508 copper bands cover the full screen");
    }
}

/* ReDMCSB ACTIDRAW.C F0387 replaces C013 with C010 while a champion is
 * acting.  Exercise the native IMG1 records directly: this must not fall
 * back to the PC34 action chrome just because C010 and C013 share 87x45
 * dimensions. */
static void expect_amiga_c010_action_menu_source_frame(M11_GameViewState *view,
                                                        const char *label)
{
    unsigned char framebuffer[320 * 200];
    const M11_AssetSlot *c010;
    const M11_AssetSlot *c013;
    DM1_V1_ActionAreaRectPc34 action;

    if (!view) {
        expect_true(0, label);
        return;
    }
    action = dm1_v1_action_area_rect_pc34();
    view->actingChampionOrdinal = 1u;
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    c010 = M11_AssetLoader_Load(&view->assetLoader, 10u);
    c013 = M11_AssetLoader_Load(&view->assetLoader, 13u);
    expect_true(c010 && c010->loaded && c010->pixels &&
                    c010->width == 87u && c010->height == 45u &&
                    c013 && c013->loaded && c013->pixels &&
                    frame_region_matches_csb_amiga_bitmap(framebuffer, 320,
                                                action.x, action.y,
                                                c010->pixels, c010->width,
                                                c010->height) &&
                    !frame_region_matches_csb_amiga_bitmap(framebuffer, 320,
                                                 action.x, action.y,
                                                 c013->pixels, c013->width,
                                                 c013->height),
                label);
    view->actingChampionOrdinal = 0u;
    {
        CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
        int ok = 0;
        if (profile && view->originalFontAvailable &&
            M11_Font_ResolvedGraphicIndex(&view->originalFont) == 695) {
            CSB_V1_PartyState saved_party = profile->runtime.party_state;
            int saved_valid = profile->runtime.party_state_valid;
            int saved_inventory = view->inventoryPanelActive;
            int saved_candidate = view->candidateMirrorPanelActive;
            int saved_rename = view->candidateMirrorRenameActive;
            int saved_spell = view->spellPanelOpen;
            CSB_V1_Champion *c = &profile->runtime.party_state.Champions[0];
            profile->runtime.party_state_valid = 1;
            if (profile->runtime.party_state.ChampionCount < 1)
                profile->runtime.party_state.ChampionCount = 1;
            c->CurrentHealth = 1;
            memset(c->Name, 0, sizeof(c->Name));
            c->Name[0] = 'A';
            view->inventoryPanelActive = 0;
            view->candidateMirrorPanelActive = 0;
            view->candidateMirrorRenameActive = 0;
            view->spellPanelOpen = 0;
            M11_GameView_Draw(view, framebuffer, 320, 200);
            ok = 1;
            for (int y = 0; y < 6; ++y)
                for (int x = 0; x < 6; ++x) {
                    int pixel = M11_Font_GetPixel(&view->originalFont,
                        'A' * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + x, y);
                    unsigned char got = framebuffer[(1 + y) * 320 + 1 + x] & 15u;
                    if (pixel ? (got != 9u && got != 13u) : got != 1u) ok = 0;
                }
            profile->runtime.party_state = saved_party;
            profile->runtime.party_state_valid = saved_valid;
            view->inventoryPanelActive = saved_inventory;
            view->candidateMirrorPanelActive = saved_candidate;
            view->candidateMirrorRenameActive = saved_rename;
            view->spellPanelOpen = saved_spell;
        }
        expect_true(ok, "Amiga F0292 native status name uses C163 and M653");
    }
}

/* ReDMCSB COORD.C F0638/F0635 resolves Amiga C696 C082..C084 as child
 * action rows. Confirm the selected ADF's native geometry before injecting
 * pointer input; the PC34 helper is only a comparison oracle here. */
static int amiga_native_action_row_center(M11_GameViewState *view, int row,
                                          int *out_x, int *out_y)
{
    static const unsigned int row_zones[3] = { 82u, 83u, 84u };
    const M11_AssetSlot *c010;
    CSB_V1_AmigaGraphicsItem item;
    const uint8_t *graphics, *layout;
    size_t graphics_size;
    uint16_t type, parent;
    int16_t anchor_x, anchor_y, row_x, row_y;
    int16_t width, height;
    int x, y, pc_x, pc_y, pc_w, pc_h;

    if (!view || row < 0 || row >= 3 || !out_x || !out_y ||
        !view->assetLoader.csbAmigaData ||
        view->assetLoader.csbAmigaDataSize <= 0) return 0;
    graphics = view->assetLoader.csbAmigaData;
    graphics_size = (size_t)view->assetLoader.csbAmigaDataSize;
    if (!csb_v1_amiga_graphics_item(graphics, graphics_size, 696u, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        (size_t)item.dataOffset > graphics_size ||
        (size_t)item.decompressedByteCount >
            graphics_size - (size_t)item.dataOffset) return 0;
    layout = graphics + item.dataOffset;
    c010 = M11_AssetLoader_Load(&view->assetLoader, 10u);
    if (!c010 || !c010->loaded || c010->width != 87u ||
        c010->height != 45u ||
        !amiga_layout_record(layout, item.decompressedByteCount, 10u,
                             &type, &parent, &width, &height) ||
        type != 9u || parent != 2u || width != (int16_t)c010->width ||
        height != (int16_t)c010->height ||
        !amiga_layout_record(layout, item.decompressedByteCount, 11u,
                             &type, &parent, &anchor_x, &anchor_y) ||
        type != 2u || parent != 10u || anchor_x != 319 || anchor_y != 77 ||
        !amiga_layout_record(layout, item.decompressedByteCount, 81u,
                             &type, &parent, &width, &height) ||
        type != 9u || parent != 11u || width != 85 || height != 11 ||
        !amiga_layout_record(layout, item.decompressedByteCount,
                             row_zones[row], &type, &parent, &row_x, &row_y) ||
        type != 1u || parent != 81u || row_x != 1 ||
        row_y != (int16_t)(9 + row * 12)) return 0;

    /* F0635 type 2 anchors the native C010 right edge at x=319. The child
     * C082..C084 position and parent size then give the actual click bounds. */
    x = (int)anchor_x - ((int)c010->width - 1) + row_x;
    y = (int)anchor_y + row_y;
    if (!M11_GameView_GetV1ActionMenuRowZone(row, &pc_x, &pc_y,
                                              &pc_w, &pc_h) ||
        pc_x != x || pc_y != y || pc_w != width || pc_h != height) return 0;
    *out_x = x + width / 2;
    *out_y = y + height / 2;
    return 1;
}

static void expect_amiga_native_action_row_geometry(M11_GameViewState *view,
                                                     const char *edition)
{
    static const int expected_x[3] = { 276, 276, 276 };
    static const int expected_y[3] = { 91, 103, 115 };
    int row;
    for (row = 0; row < 3; ++row) {
        int x = -1, y = -1;
        const int valid = amiga_native_action_row_center(view, row, &x, &y) &&
                          x == expected_x[row] && y == expected_y[row];
        char message[128];
        snprintf(message, sizeof(message),
                 "%s C696 C%03d native action hitbox matches resolved center",
                 edition, 82 + row);
        expect_true(valid, message);
    }
}

/* Exercise the selected Amiga program's G0485/G0486/G0487 through
 * production M11 input. The original source tables own both rune debits;
 * F0412 must not charge mana again. C11 runs on the live game clock.
 * Probe the actual queued C70 on an isolated native clock after the cast. */
static void expect_amiga_native_torch(M11_GameViewState *view, const char *edition)
{
    CSB_V1_BootProfile *profile;
    CSB_V1_RuntimeProfile *runtime;
    CSB_V1_Champion *champion;
    const CSB_V1_MagicSpellPc34 *spell;
    uint8_t runes[4] = {0x60, 0x69, 0, 0};
    struct DM1_Event_V1 light_event;
    CSB_V1_RuntimeProfile probe;
    int caster, cost0, cost1, mana, light, power, event_index;
    int have_light = 0, tick;
    uint32_t xp, now;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile)) {
        expect_true(0, "Amiga Torch requires a native boot profile");
        return;
    }
    runtime = &profile->runtime;
    spell = csb_v1_magic_spell_lookup_pc34(&profile->atari_magic_spell_table, runes);
    expect_true(profile->amiga_magic_rune_cost_table.valid && spell &&
                spell->spell_id == 0x00690000u && spell->skill_required == 1 &&
                spell->skill_kind == 16 && spell->descriptor == 0x3c53u,
                "Amiga authenticated G0485/G0486/G0487 owns Torch");
    if (!spell || !profile->amiga_magic_rune_cost_table.valid) return;
    for (tick = 0; tick < 256; ++tick) {
        int pending = 0;
        for (int i = 0; i < runtime->party_state.ChampionCount; ++i)
            pending |= (runtime->party_state.Champions[i].Attributes & 8u) != 0;
        if (!pending) break;
        (void)M11_GameView_AdvanceIdleTick(view);
    }
    if (!view->spellPanelOpen && !M11_GameView_OpenSpellPanel(view)) {
        expect_true(0, "Amiga Torch opens native spell panel");
        return;
    }
    caster = view->dm1SpellCasting.magicCasterIndex;
    expect_true(caster >= 0 && caster < runtime->party_state.ChampionCount,
                "Amiga Torch selects a live source caster");
    if (caster < 0 || caster >= runtime->party_state.ChampionCount) return;
    champion = &runtime->party_state.Champions[caster];
    if (!csb_v1_magic_rune_cost_compute_pc34(&profile->amiga_magic_rune_cost_table,
            0, 0, -1, &cost0) ||
        !csb_v1_magic_rune_cost_compute_pc34(&profile->amiga_magic_rune_cost_table,
            1, 3, 0x60, &cost1)) {
        expect_true(0, "Amiga Torch resolves original rune costs");
        return;
    }
    expect_true(M11_GameView_ClearSpell(view), "Amiga Torch clears prior symbols");
    mana = champion->CurrentMana;
    expect_true(M11_GameView_EnterRune(view, 0) &&
                champion->CurrentMana == mana - cost0 &&
                M11_GameView_EnterRune(view, 3) &&
                champion->CurrentMana == mana - cost0 - cost1 &&
                champion->Incantation[0] == 0x60 && champion->Incantation[1] == 0x69,
                "Amiga F0399 charges both source costs and writes native Torch symbols");
    if (view->spellBuffer.runeCount != 2) return;
    /* F0412: first power ordinal is one; Torch adds two. */
    power = 3;
    xp = champion->SkillExperience[16];
    light = runtime->party_state.MagicalLightAmount;
    now = runtime->game_time;
    mana = champion->CurrentMana;
    /* F0027 seed 3 yields a practice roll of 15, which passes even
     * the minimum valid Wisdom threshold. */
    runtime->csbwin_random_seed = 3;
    expect_true(M11_GameView_CastSpell(view) == 1 &&
                champion->CurrentMana == mana && champion->Incantation[0] == 0 &&
                champion->SymbolStep == 0 && view->spellBuffer.runeCount == 0 &&
                champion->SkillExperience[16] > xp &&
                runtime->party_state.MagicalLightAmount > light,
                "Amiga F0412 grants native XP/light without a second mana debit");
    event_index = champion->EnableActionEventIndex;
    expect_true(event_index >= 0 && event_index < runtime->timeline_queue.maxEvents &&
                runtime->timeline_queue.events[event_index].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                DM1_MAP_TIME_TIME(runtime->timeline_queue.events[event_index].map_time) == now + 15u &&
                view->actionDisabledTicks[caster] > 0,
                "Amiga Torch schedules native C11 and gates the action UI");
    memset(&light_event, 0, sizeof(light_event));
    for (int i = 0; i < runtime->timeline_queue.maxEvents; ++i) {
        const struct DM1_Event_V1 *event = &runtime->timeline_queue.events[i];
        if (event->type == DM1_EVENT_LIGHT &&
            DM1_MAP_TIME_TIME(event->map_time) == now + 2640u) {
            light_event = *event;
            have_light = 1;
            break;
        }
    }
    expect_true(have_light, "Amiga Torch queues C70 for its source duration");
    for (tick = 0; tick < 16; ++tick) (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(champion->EnableActionEventIndex == -1 &&
                !(champion->Attributes & 8u) && !view->actionDisabledTicks[caster],
                "Amiga F0253 releases the live Torch action gate");
    if (have_light && power > 0 && power <= 15) {
        static const int amounts[16] = {0, 5, 12, 24, 33, 40, 46, 51, 59, 68, 76, 82, 89, 94, 97, 100};
        csb_v1_runtime_init(&probe, NULL);
        probe.variant_id = runtime->variant_id;
        probe.party_state_valid = 1;
        probe.party_state.MagicalLightAmount = (int16_t)(light + amounts[power]);
        probe.game_time = now + 2640u;
        probe.current_level = runtime->current_level;
        expect_true(csb_v1_runtime_add_timeline_event(&probe, &light_event) >= 0 &&
                    csb_v1_runtime_tick_v1(&probe) &&
                    probe.party_state.MagicalLightAmount ==
                        light + amounts[power - 1],
                    "Amiga F0257 consumes the original C70 light difference at expiry");
        csb_v1_runtime_cleanup(&probe);
    }
    printf("PASS: %s native Torch rune/cast C70/C11 checked\n", edition);
}

/* Original Amiga G0485/G0486/G0487 through the production rune panel.
 * This also checks the F0412 branch after M11 has paid the native rune costs. */
static void expect_amiga_native_spell_families(M11_GameViewState *view, const char *edition)
{
    static const struct {
        uint8_t rows[4], symbols[4];
        int count, base, skill, descriptor;
        uint32_t id;
    } spells[] = {
        {{0, 3, 3, 0}, {0x60, 0x69, 0x6f, 0}, 3, 3, 16, 0xa802, 0x00696f00u},
        {{0, 2, 3, 4}, {0x60, 0x68, 0x6f, 0x76}, 4, 4, 17, 0x5803, 0x00686f76u},
        {{0, 4, 3, 5}, {0x60, 0x6a, 0x6f, 0x77}, 4, 1, 15, 0x3013, 0x006a6f77u},
        {{0, 2, 2, 4}, {0x60, 0x68, 0x6e, 0x76}, 4, 4, 17, 0x7822, 0x00686e76u},
        {{0, 2, 1, 4}, {0x60, 0x68, 0x6d, 0x76}, 4, 3, 18, 0x8423, 0x00686d76u},
        {{0, 2, 1, 5}, {0x60, 0x68, 0x6d, 0x77}, 4, 3, 17, 0xb433, 0x00686d77u},
        {{0, 4, 1, 0}, {0x60, 0x6a, 0x6d, 0}, 3, 1, 18, 0x5032, 0x006a6d00u},
        {{0, 4, 0, 0}, {0x60, 0x6a, 0x6c, 0}, 3, 1, 19, 0x4062, 0x006a6c00u},
        {{0, 2, 0, 0}, {0x60, 0x68, 0x6c, 0}, 3, 3, 19, 0x6c72, 0x00686c00u}
    };
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    if (!profile || !profile->amiga_magic_rune_cost_table.valid) {
        expect_true(0, "Amiga spell families require native source tables");
        return;
    }
    CSB_V1_RuntimeProfile *runtime = &profile->runtime;
    for (unsigned n = 0; n < sizeof(spells) / sizeof(spells[0]); ++n) {
        int tick, caster, mana, cost_sum = 0, level, before_count, light;
        uint32_t now, seed;
        CSB_V1_Champion *champion;
        const CSB_V1_MagicSpellPc34 *spell =
            csb_v1_magic_spell_lookup_pc34(&profile->atari_magic_spell_table, spells[n].symbols);
        expect_true(spell && spell->spell_id == spells[n].id &&
            spell->skill_required == spells[n].base && spell->skill_kind == spells[n].skill &&
            spell->descriptor == spells[n].descriptor, "Amiga G0487 owns the selected spell");
        if (!spell) return;
        for (tick = 0; tick < 256; ++tick) {
            int pending = 0;
            for (int j = 0; j < runtime->party_state.ChampionCount; ++j)
                pending |= (runtime->party_state.Champions[j].Attributes & 8u) != 0;
            if (!pending) break;
            (void)M11_GameView_AdvanceIdleTick(view);
        }
        if (!view->spellPanelOpen && !M11_GameView_OpenSpellPanel(view)) {
            expect_true(0, "Amiga opens native spell panel"); return;
        }
        caster = view->dm1SpellCasting.magicCasterIndex;
        if (caster < 0 || caster >= runtime->party_state.ChampionCount) {
            expect_true(0, "Amiga selects native caster"); return;
        }
        champion = &runtime->party_state.Champions[caster];
        (void)M11_GameView_ClearSpell(view);
        for (int j = 0; j < spells[n].count; ++j) {
            int cost;
            if (!csb_v1_magic_rune_cost_compute_pc34(&profile->amiga_magic_rune_cost_table,
                    j, spells[n].rows[j], 0x60, &cost)) {
                expect_true(0, "Amiga resolves original rune cost"); return;
            }
            cost_sum += cost;
        }
        /* These independent casts share a single original-media party.
         * Refill the controlled caster for the added poison cases after the
         * preceding source rune costs have been verified. */
        if (n >= 6 && champion->CurrentMana < cost_sum) {
            champion->CurrentMana = (int16_t)(champion->MaximumMana > cost_sum
                ? champion->MaximumMana : cost_sum);
            view->world.party.champions[caster].mana.current =
                (unsigned short)champion->CurrentMana;
        }
        mana = champion->CurrentMana;
        expect_true(mana >= cost_sum, "Amiga source caster has sufficient mana");
        if (mana < cost_sum) return;
        for (int j = 0; j < spells[n].count; ++j)
            expect_true(M11_GameView_EnterRune(view, spells[n].rows[j]), "Amiga accepts original rune");
        expect_true(champion->CurrentMana == mana - cost_sum &&
            memcmp(champion->Incantation, spells[n].symbols, spells[n].count) == 0,
            "Amiga F0399 writes paid native runes");
        level = csb_v1_runtime_get_champion_skill_level(runtime, caster, spells[n].skill);
        /* Select a deterministic seed for which all F0412 practice rolls
         * pass. The first draw determines XP, subsequent draws test wisdom. */
        for (seed = 0; seed < 100000u; ++seed) {
            uint32_t r = seed * UINT32_C(0xbb40e62d) + 11u;
            int missing = spells[n].base + 1 - level;
            int wisdom = champion->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] + 15;
            int ok = 1;
            if (wisdom > 115) wisdom = 115;
            while (missing-- > 0) {
                r = r * UINT32_C(0xbb40e62d) + 11u;
                if (((r >> 8) & 127u) > (unsigned)wisdom) ok = 0;
            }
            if (ok) break;
        }
        runtime->csbwin_random_seed = seed;
        now = runtime->game_time;
        light = runtime->party_state.MagicalLightAmount;
        before_count = runtime->projectiles.count;
        expect_true(M11_GameView_CastSpell(view) && champion->CurrentMana == mana - cost_sum &&
            !champion->Incantation[0] && !champion->SymbolStep,
            "Amiga native cast clears symbols without charging mana twice");
        expect_true(champion->EnableActionEventIndex >= 0 &&
            DM1_MAP_TIME_TIME(runtime->timeline_queue.events[champion->EnableActionEventIndex].map_time)
                == now + (unsigned)(spells[n].descriptor >> 10) &&
            view->actionDisabledTicks[caster] > 0, "Amiga native spell schedules C11 and gates actions");
        if (n == 0 || n == 3 || spells[n].id == UINT32_C(0x006a6d00) ||
            spells[n].id == UINT32_C(0x006a6c00) ||
            spells[n].id == UINT32_C(0x00686c00)) {
            expect_true(runtime->projectiles.count == before_count + 1 &&
                view->world.projectileDisabledMovementTicks == 4 &&
                view->world.lastProjectileDisabledMovementDirection == (runtime->party_dir & 3),
                "Amiga projectile spell creates C14 and gates movement");
            int found = 0;
            for (int j = 0; j < runtime->timeline_queue.maxEvents; ++j)
                if (runtime->timeline_queue.events[j].type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
                    DM1_MAP_TIME_TIME(runtime->timeline_queue.events[j].map_time) == now + 1u) ++found;
            expect_true(found == 1, "Amiga projectile spell queues native first C48");
        } else if (spells[n].id == UINT32_C(0x00686d76) ||
                   spells[n].id == UINT32_C(0x00686d77)) {
            int eye = spells[n].id == UINT32_C(0x00686d76);
            int found = 0;
            for (int j = 0; j < runtime->timeline_queue.maxEvents; ++j)
                if (runtime->timeline_queue.events[j].type ==
                    (eye ? DM1_EVENT_THIEVES_EYE : DM1_EVENT_INVISIBILITY)) ++found;
            expect_true(found == 1 && (eye ?
                runtime->csbwin_character_tail_see_thru_walls == 1 :
                runtime->csbwin_character_tail_invisible == 1),
                "Amiga vision spell queues its native expiry");
            expect_true(eye ? view->world.lifecycle.status.thievesEyeCount == 1 :
                              view->world.lifecycle.status.invisibilityCount == 1,
                "Amiga vision status mirrors the native count");
        } else {
            expect_true(n == 1 ? runtime->party_state.MagicalLightAmount > light :
                                 runtime->party_state.MagicalLightAmount < light,
                "Amiga Light/Darkness applies native light amount");
            int found = 0;
            for (int j = 0; j < runtime->timeline_queue.maxEvents; ++j)
                if (runtime->timeline_queue.events[j].type == DM1_EVENT_LIGHT) ++found;
            expect_true(found > 0, "Amiga Light/Darkness queues native C70");
        }
    }
    printf("PASS: %s native Fireball/Light/Darkness rune casts checked\n", edition);
}

/* F0407 C036 uses F0303(C13_HEAL) on the native CSB champion.
 * Clear the DM1-shaped lifecycle XP so that a query that reads it fails. */
static void expect_amiga_native_heal_skill(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_RuntimeProfile *runtime;
    CSB_V1_Champion *native;
    struct ChampionState_Compat *ui;
    DM1_ActionHealInputPc34 input;
    DM1_ActionHealPlanPc34 plan;
    int caster, skill;
    if (!profile) { expect_true(0, "CSB HEAL requires native party"); return; }
    runtime = &profile->runtime;
    for (int tick = 0; tick < 256; ++tick) {
        int pending = 0;
        for (int j = 0; j < runtime->party_state.ChampionCount; ++j)
            pending |= (runtime->party_state.Champions[j].Attributes & 8u) != 0;
        if (!pending) break;
        (void)M11_GameView_AdvanceIdleTick(view);
    }
    caster = runtime->leader_index;
    if (caster < 0 || caster >= runtime->party_state.ChampionCount) {
        expect_true(0, "CSB HEAL selects native leader"); return;
    }
    native = &runtime->party_state.Champions[caster];
    ui = &view->world.party.champions[caster];
    native->SkillExperienceValid = 1;
    native->SkillExperience[13] = 16000;
    native->SkillExperience[2] = 0;
    native->SkillTemporaryExperience[13] = 0;
    native->SkillTemporaryExperience[2] = 0;
    view->world.lifecycle.champions[caster].skills20[13].experience = 0;
    view->world.lifecycle.champions[caster].skills20[13].temporaryExperience = 0;
    view->world.lifecycle.champions[caster].skills20[2].experience = 0;
    view->world.lifecycle.champions[caster].skills20[2].temporaryExperience = 0;
    skill = csb_v1_runtime_get_champion_skill_level(runtime, caster, 13);
    expect_true(skill > 1 && M11_GameView_GetSkillLevel(view, caster, 13) == skill,
                "CSB HEAL skill query reads the native champion");
    native->MaximumHealth = 100; native->CurrentHealth = 50;
    native->CurrentMana = 20;
    ui->hp.maximum = 100; ui->hp.current = 50; ui->mana.current = 20;
    memset(&input, 0, sizeof(input));
    input.maximumHealth = 100; input.currentHealth = 50;
    input.currentMana = 20; input.healSkillLevel = skill;
    if (!dm1_v1_action_heal_plan_f0407_pc34(&input, &plan)) {
        expect_true(0, "CSB HEAL source plan"); return;
    }
    expect_true(M11_GameView_TriggerNonMeleeActionByIndex(view, caster, 36) &&
                ui->hp.current == 50 + plan.healedAmount &&
                ui->mana.current == 20 - plan.manaCost &&
                native->CurrentHealth == ui->hp.current &&
                native->CurrentMana == ui->mana.current,
                "CSB C036 HEAL uses native F0303 skill and mirrors vitals");
}

/* The native CSB dungeon must own F0225 even when the DM1 world has
 * no dungeon. Probe the actual F0407 boundary on an original map. */
/* Use the loaded original dungeon as a reversible fixture. The source group
 * and four C50 records are temporarily arranged around the party; nothing
 * is written to the original media. Drive the production F0407, F0128 and
 * F0445 owners through the complete native sequence. */
static void expect_amiga_has_no_f0446(M11_GameViewState *view)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    CSB_V1_BootProfile *boot = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_RuntimeProfile *saved = NULL, *p;
    CSB_V1_DungeonData *d, saved_d;
    M11_GameViewState *v = NULL;
    uint8_t *raw = NULL, *group_record = NULL;
    int level = -1, gx = 0, gy = 0, dir = 0, group = -1, caster, old_level, fluxcages = -1;
    int x, y, z, k;
    if (!boot || !(d = boot->runtime.dungeon_handle)) {
        expect_true(0, "F0446 original dungeon available"); return;
    }
    p = &boot->runtime;
    caster = p->leader_index;
    old_level = csb_v1_dungeon_get_current_level();
    for (z = 0; z < d->level_count && group < 0; ++z) {
        for (x = 1; x + 1 < d->level_widths[z] && group < 0; ++x) {
            for (y = 1; y + 1 < d->level_heights[z] && group < 0; ++y) {
                int t = csb_v1_dungeon_get_first_thing(d, z, x, y), kind, size;
                int open = 1;
                for (k = 0; k < 4; ++k) {
                    int sq = csb_v1_dungeon_get_raw_square(d, z, x + dx[k], y + dy[k]);
                    int ty = sq < 0 ? 0 : (sq >> 5) & 7;
                    if (ty == 0 || ty == 3 || (sq & 0x10)) open = 0;
                }
                if (!open) continue;
                for (k = 0; t >= 0 && t != 0xfffe && t != 0xffff && k < 128; ++k) {
                    const uint8_t *r = csb_v1_dungeon_get_thing_record(d, (uint16_t)t, &kind, NULL, &size);
                    if (!r || size < 2) break;
                    if (kind == 4 && size >= 16) {
                        group = t; level = z; gx = x; gy = y; break;
                    }
                    t = d->square_bytes == 1 && (p->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
                        p->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
                        p->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
                        p->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI)
                        ? (r[0] << 8) | r[1] : r[0] | (r[1] << 8);
                }
            }
        }
    }
    if (group < 0 || caster < 0 || caster >= p->party_state.ChampionCount ||
        !(saved = malloc(sizeof(*saved))) || !(v = malloc(sizeof(*v))) ||
        !(raw = malloc((size_t)d->raw_size))) {
        expect_true(0, "F0446 original fixture has a group and four open neighbors");
        free(saved); free(v); free(raw); return;
    }
    *saved = *p; *v = *view; saved_d = *d;
    memcpy(raw, d->raw_data, (size_t)d->raw_size);
    /* The real new-game F0434 pools must already be present. The private
     * copy lets this test rearrange native Things without touching media. */
    expect_true(d->new_game_sft_reserved == 2 && d->thing_type_counts[15] >= 50,
                "F0446 original media has the source C15 reserve");
    d->raw_data = raw;
    csb_v1_dungeon_set_current_level(level);
    p->current_level = level; p->party_dir = dir; p->party_x = gx - dx[dir];
    p->party_y = gy - dy[dir];
    v->world.party.mapIndex = level; v->world.party.mapX = p->party_x;
    v->world.party.mapY = p->party_y; v->world.party.direction = dir;
    memset(p->active_group_state, 0, sizeof(p->active_group_state));
    p->active_group_state_count = 1;
    p->active_group_state[0].valid = 1; p->active_group_state[0].group_thing = (uint16_t)group;
    p->active_group_state[0].map_index = level;
    p->active_group_state[0].map_x = gx; p->active_group_state[0].map_y = gy;
    {
        int kind, size;
        const uint8_t *r = csb_v1_dungeon_get_thing_record(d, (uint16_t)group, &kind, NULL, &size);
        group_record = (uint8_t *)r;
        if (group_record && kind == 4 && size >= 16) group_record[4] = 23;
    }
    k = group_record != NULL;
    for (int i = 0; i < 4 && k; ++i)
        k = csb_v1_runtime_action_fluxcage_f0224_pc34(p, level, gx + dx[i], gy + dy[i]);
    if (k) {
        dm1v1_event_queue_init(&p->timeline_queue, p->game_time);
        v->dm1Pc34F0446Phase = 0; v->gameWon = 0;
        v->active = 1; v->candidateMirrorPanelActive = 0;
        v->actionDisabledTicks[caster] = 0;
        fluxcages = p->explosions.count;
        v->world.party.championCount = p->party_state.ChampionCount;
        v->world.party.champions[caster].present = 1;
        v->world.party.champions[caster].hp.current = p->party_state.Champions[caster].CurrentHealth;
        k = M11_GameView_TriggerNonMeleeActionByIndex(v, caster, 43);
    }
    /* A31..A35 have neither the FUSE case of F0407 (the jump table in
     * KAOS.FTL 3.3 ends at THROW) nor F0446: even with the Grey Lord between
     * four fluxcages the action only costs its time. */
    expect_true(k && v->dm1Pc34F0446Phase == 0 && !v->gameWon && !p->victory &&
                p->explosions.count == fluxcages && group_record[4] == 23,
                "FUSE does nothing on Amiga, not even to the Grey Lord");
    free(v->csbAmigaEndaBytes);
    *p = *saved; *d = saved_d;
    csb_v1_dungeon_set_current_level(old_level);
    free(raw); free(v); free(saved);
}

/* Controlled source scenario: the authenticated A31M map has original C04
 * 0x1003 at (1,10) and the open approach tile at (1,11). The party is placed
 * at that known melee stance after a native champion has been selected; all
 * action selection and combat resolution still run through M11 pointer input
 * and the live original runtime. ReDMCSB MENU.C F0389/F0391/F0407/F0402 and
 * PROJEXPL.C F0231 own the route and the creature HP writeback. */
static void expect_amiga_native_player_melee_damage(M11_GameViewState *view,
                                                     const char *edition)
{
    static const uint16_t target_thing = 0x1003u;
    CSB_V1_BootProfile *profile;
    CSB_V1_RuntimeProfile *runtime;
    CSB_V1_DungeonData *dungeon;
    CSB_V1_RuntimeM11MirrorReceipt_PC34 mirror;
    uint8_t actions[3];
    uint8_t *group;
    const int group_x = 1, group_y = 10;
    int group_type = -1, group_size = 0;
    int action_row = -1, action_x, action_y, action_w, action_h;
    int row_x, row_y, first_thing, linked = 0, creature;
    unsigned int hp_before = 0u, hp_after = 0u;
    uint32_t base_xp_before = 0u;
    int defense_before;
    DM1_ActionXpRoute xp_route;
    unsigned char framebuffer[320u * 200u];

    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->runtime.party_state_valid ||
        !(runtime = &profile->runtime) ||
        !(dungeon = runtime->dungeon_handle) ||
        runtime->party_state.ChampionCount < 1 ||
        runtime->party_state.Champions[0].CurrentHealth <= 0) {
        expect_true(0, "Amiga melee source scenario has a selected live champion");
        return;
    }
    group = (uint8_t *)csb_v1_dungeon_get_thing_record(
        dungeon, target_thing, &group_type, NULL, &group_size);
    if (!group || group_type != CSB_THING_TYPE_GROUP || group_size < 16 ||
        csb_v1_dungeon_get_square_type(dungeon, 1, group_x, group_y) != 1 ||
        csb_v1_dungeon_get_square_type(dungeon, 1, 1, 11) != 1) {
        expect_true(0, "Amiga melee source scenario retains adjacent original C04 and floor tiles");
        return;
    }
    first_thing = csb_v1_dungeon_get_first_thing(dungeon, 1, group_x, group_y);
    for (int guard = 0; guard < 128 && first_thing >= 0 &&
         first_thing != THING_NONE && first_thing != THING_ENDOFLIST; ++guard) {
        int type = -1, size = 0;
        const uint8_t *record = csb_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)first_thing, &type, NULL, &size);
        if (!record || size < 2) break;
        if ((uint16_t)first_thing == target_thing &&
            type == CSB_THING_TYPE_GROUP && size >= 16) {
            linked = 1;
            break;
        }
        first_thing = (int)((uint16_t)record[0] |
                            ((uint16_t)record[1] << 8));
    }
    expect_true(linked, "Amiga melee C04 0x1003 is linked on original map 1");
    if (!linked) return;

    runtime->current_level = 1;
    runtime->party_x = 1;
    runtime->party_y = 11;
    runtime->party_dir = 0;
    runtime->party_state.PartyMapX = 1;
    runtime->party_state.PartyMapY = 11;
    runtime->party_state.PartyDirection = 0;
    /* MENU.C F0407:1268 targets Champion.Direction. The imported A31M
     * champion faces east independently of the party; set the controlled
     * melee stance north so its target is the authenticated C04. */
    runtime->party_state.Champions[0].Direction = 0;
    /* F0145 state is seeded from this authentic record to isolate the
     * F0407/F0402/F0231 player action from off-party C37 scheduling. */
    {
        CSB_V1_RuntimeActiveGroupState *active =
            &runtime->active_group_state[0];
        uint8_t directions = 0u;
        if (!csb_v1_dungeon_get_group_directions_pc34(
                group, group_size, &directions)) {
            expect_true(0, "Amiga original C04 exposes F0145 direction bits");
            return;
        }
        memset(active, 0, sizeof(*active));
        active->valid = 1;
        active->group_thing = target_thing;
        active->map_index = 1;
        active->map_x = group_x;
        active->map_y = group_y;
        active->cells = group[5];
        active->directions = directions;
        active->prior_map_x = group_x;
        active->prior_map_y = group_y;
        active->home_map_x = group_x;
        active->home_map_y = group_y;
        active->target_map_x = group_x;
        active->target_map_y = group_y;
        runtime->active_group_state_count = 1u;
    }
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(1);
    memset(&mirror, 0, sizeof(mirror));
    if (!csb_v1_boot_runtime_m11_mirror_receipt_pc34(profile, &mirror) ||
        !mirror.valid || !mirror.party.valid ||
        mirror.party.party.championCount < 1 ||
        !mirror.party.party.champions[0].present) {
        expect_true(0, "Amiga melee M11 input view mirrors the selected source champion");
        return;
    }
    view->csbState.level_loaded = mirror.view.level_loaded;
    view->csbState.current_level = mirror.view.current_level;
    view->csbState.party_x = mirror.view.party_x;
    view->csbState.party_y = mirror.view.party_y;
    view->csbState.party_dir = mirror.view.party_dir;
    view->world.party = mirror.party.party;
    view->world.gameTick = (uint32_t)runtime->game_time;
    if (view->world.party.activeChampionIndex < 0)
        view->world.party.activeChampionIndex = 0;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    memset(actions, 0xff, sizeof(actions));
    if (!M11_GameView_GetV1ActionIconCellZone(
            0, &action_x, &action_y, &action_w, &action_h)) {
        expect_true(0, "Amiga native C089 pointer bounds are available");
        return;
    }
    if (M11_GameView_HandlePointerButton(
                    view, action_x + action_w / 2,
                    action_y + action_h / 2,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED &&
                M11_GameView_GetActingChampionOrdinal(view) == 1u &&
                M11_GameView_GetActingActionIndices(view, actions)) {
        expect_true(1, "Amiga native C089 pointer selects the source champion action list");
    } else {
        expect_true(0, "Amiga native C089 pointer selects the source champion action list");
        return;
    }
    for (int row = 0; row < 3; ++row) {
        if (actions[row] == DM1_ACTION_PUNCH) {
            action_row = row;
            break;
        }
    }
    expect_true(action_row >= 0 &&
                amiga_native_action_row_center(view, action_row,
                                                &row_x, &row_y),
                "Amiga C696 C082-C084 resolves the original PUNCH action row");
    if (action_row < 0 ||
        !amiga_native_action_row_center(view, action_row, &row_x, &row_y))
        return;
    M11_GameView_ClearActingChampion(view);
    runtime->action_area = CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
    memset(&xp_route, 0, sizeof(xp_route));
    if (!dm1_v1_action_xp_route(DM1_ACTION_PUNCH, &xp_route) ||
        xp_route.baseSkillIndex < 0 || xp_route.baseSkillIndex >= 4) {
        expect_true(0, "Amiga PUNCH resolves its native base skill");
        return;
    }
    base_xp_before = runtime->party_state.Champions[0]
        .SkillExperience[xp_route.baseSkillIndex];
    defense_before = (int16_t)runtime->party_state.Champions[0].ActionDefense;
    for (creature = 0; creature < 4; ++creature)
        hp_before += (unsigned int)group[6 + creature * 2] |
            ((unsigned int)group[7 + creature * 2] << 8);
    expect_true(M11_GameView_HandlePointerButton(
                    view, action_x + action_w / 2,
                    action_y + action_h / 2,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED &&
                M11_GameView_HandlePointerButton(
                    view, row_x, row_y, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_IGNORED,
                "Amiga C696 PUNCH reaches the source action dispatcher");
    for (creature = 0; creature < 4; ++creature)
        hp_after += (unsigned int)group[6 + creature * 2] |
            ((unsigned int)group[7 + creature * 2] << 8);
    expect_true(hp_after < hp_before,
                "Amiga C696 PUNCH pointer input reduces original C04 HP");
    expect_true(runtime->party_state.Champions[0]
                    .SkillExperience[xp_route.baseSkillIndex] != base_xp_before &&
                view->world.party.champions[0]
                    .skillExperience[xp_route.baseSkillIndex] ==
                runtime->party_state.Champions[0]
                    .SkillExperience[xp_route.baseSkillIndex],
                "Amiga PUNCH common F0407 awards native XP and mirrors the base skill");
    /* MENU.C F0391 / F0407 and TIMELINE.C F0253. PUNCH has G0495=-10
     * and G0491=1. The UI must remain disabled through the tick before the
     * native C11 is dispatched, and must not apply its defense twice. */
    {
        CSB_V1_Champion *champion = &runtime->party_state.Champions[0];
        int event_index = champion->EnableActionEventIndex;
        uint32_t deadline = 0;
        int valid_event = event_index >= 0 &&
            event_index < runtime->timeline_queue.maxEvents &&
            event_index < DM1_EVENT_MAX_COUNT &&
            runtime->timeline_queue.events[event_index].type ==
                DM1_EVENT_ENABLE_CHAMPION_ACTION &&
            runtime->timeline_queue.events[event_index].priority == 0;
        expect_true(valid_event && champion->ActionIndex == DM1_ACTION_PUNCH &&
                    (int16_t)champion->ActionDefense == defense_before - 10,
                    "Amiga PUNCH schedules native C11 with signed defense");
        if (valid_event) {
            deadline = DM1_MAP_TIME_TIME(
                runtime->timeline_queue.events[event_index].map_time);
            expect_true(deadline == runtime->game_time + 1u,
                        "Amiga PUNCH C11 uses the source duration");
            (void)M11_GameView_HandlePointerButton(
                view, action_x + action_w / 2, action_y + action_h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34);
            expect_true(M11_GameView_GetActingChampionOrdinal(view) == 0u,
                        "Amiga PUNCH C11 blocks reopening the action menu");
            for (int tick = 0; tick < 8 &&
                 champion->EnableActionEventIndex >= 0; ++tick) {
                (void)M11_GameView_AdvanceIdleTick(view);
                if (runtime->game_time <= deadline &&
                    champion->EnableActionEventIndex >= 0) {
                    expect_true((int16_t)champion->ActionDefense == defense_before - 10,
                                "Amiga PUNCH defense remains until C11 dispatch");
                }
            }
            expect_true(champion->EnableActionEventIndex == -1 &&
                        champion->ActionIndex == CSB_V1_ACTION_NONE &&
                        (int16_t)champion->ActionDefense == defense_before,
                        "Amiga PUNCH C11 restores native defense and action");
            (void)M11_GameView_HandlePointerButton(
                view, action_x + action_w / 2, action_y + action_h / 2,
                DM1_V1_MOUSE_MASK_LEFT_PC34);
            expect_true(M11_GameView_GetActingChampionOrdinal(view) == 1u,
                        "Amiga PUNCH action menu reopens after C11");
            M11_GameView_ClearActingChampion(view);
        }
    }
    if (hp_after < hp_before)
        printf("PASS: %s native Amiga PUNCH damaged original C04 0x%04x (%u -> %u HP)\n",
               edition, (unsigned int)target_thing, hp_before, hp_after);
}

/* CASTER.C F0394 owns C009 independently of ACTIDRAW.C's C010/C013
 * selection.  The A31/A35 runtime must therefore expose the selected ADF's
 * 87x25 spell background at its native (233,50) position whenever C100 has
 * opened the spell area; retaining only C013 made the live C101..C107 cells
 * invisible even though their command routing was active. */
static void expect_amiga_c009_spell_source_frame(M11_GameViewState *view,
                                                 const char *label)
{
    unsigned char framebuffer[320 * 200];
    const M11_AssetSlot *c009;
    CSB_V1_BootProfile *profile;
    CSB_V1_PartyState saved_party;
    int old_caster, old_open, old_inventory, old_candidate, old_rename;
    int old_valid, owner = 0, ok = 1;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !view->originalFontAvailable || !M11_Font_IsLoaded(&view->originalFont) ||
        M11_Font_ResolvedGraphicIndex(&view->originalFont) != 695) {
        expect_true(0, label);
        return;
    }
    saved_party = profile->runtime.party_state;
    old_valid = profile->runtime.party_state_valid;
    old_caster = profile->runtime.magic_caster_index;
    old_open = view->spellPanelOpen;
    old_inventory = view->inventoryPanelActive;
    old_candidate = view->candidateMirrorPanelActive;
    old_rename = view->candidateMirrorRenameActive;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[owner].CurrentHealth = 1;
    profile->runtime.magic_caster_index = owner;
    view->inventoryPanelActive = 0;
    view->candidateMirrorPanelActive = 0;
    view->candidateMirrorRenameActive = 0;
    {
        CSB_V1_Champion *c = &profile->runtime.party_state.Champions[owner];
        memset(c->Name, 0, sizeof(c->Name));
        memcpy(c->Name, "ARI", 3);
        memset(c->Incantation, 0, sizeof(c->Incantation));
        c->Incantation[0] = 96;
        c->SymbolStep = 1;
    }
    view->spellPanelOpen = 1;
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    c009 = M11_AssetLoader_Load(&view->assetLoader, 9u);
    if (!c009 || !c009->loaded || !c009->pixels ||
        c009->width != 87u || c009->height != 25u) ok = 0;
    /* C009's bottom three rows remain untouched at C013 (233,50).
     * C221 is independently cleared and C224..C227 inverted for living
     * champions, before F0393/F0397/F0398 print their source glyphs. */
    if (ok && !frame_region_matches_csb_amiga_bitmap(framebuffer, 320, 233, 72,
                c009->pixels + 22 * 87, 87, 3)) ok = 0;
    if ((framebuffer[42 * 320 + 233] & 15u) !=
        (profile->runtime.party_state.Champions[0].CurrentHealth ? 4u : 0u)) ok = 0;
    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
            int font_x = (102 * M11_FONT_CHAR_CELL_WIDTH) + M11_FONT_X_OFFSET + col;
            unsigned char expected = M11_Font_GetPixel(&view->originalFont, font_x, row)
                ? 4u : 0u; /* F0397: 96 + 6*1, first available rune. */
            if ((framebuffer[(54 + row) * 320 + 239 + col] & 15u) != expected)
                ok = 0;
            font_x = (96 * M11_FONT_CHAR_CELL_WIDTH) + M11_FONT_X_OFFSET + col;
            expected = M11_Font_GetPixel(&view->originalFont, font_x, row) ? 4u : 0u;
            if ((framebuffer[(66 + row) * 320 + 241 + col] & 15u) != expected)
                ok = 0;
        }
    profile->runtime.party_state = saved_party;
    profile->runtime.party_state_valid = old_valid;
    view->inventoryPanelActive = old_inventory;
    view->candidateMirrorPanelActive = old_candidate;
    view->candidateMirrorRenameActive = old_rename;
    profile->runtime.magic_caster_index = old_caster;
    view->spellPanelOpen = old_open;
    expect_true(ok, label);
}

/* DUNVIEW.C F0115 reaches these four native MEDIA720 families after the
 * C03 handoff: M613 projectiles, M614 explosions, M612 objects and M618
 * creatures.  They must remain direct DMCSB2/IMG1 records from the selected
 * ADF.  In particular, do not let the PC34 IMG3 decoder silently become a
 * second owner for this runtime material. */
static void expect_amiga_f0115_native_overlay_families(
    M11_GameViewState *view, const char *label)
{
    static const unsigned int graphics[] = { 454u, 486u, 498u, 584u };
    size_t index;
    int valid = view && view->assetLoader.csbAmiga;

    for (index = 0u; valid && index < sizeof(graphics) / sizeof(graphics[0]);
         ++index) {
        const M11_AssetSlot *asset = M11_AssetLoader_Load(
            &view->assetLoader, graphics[index]);
        valid = asset && asset->loaded && asset->pixels &&
            asset->width > 0u && asset->height > 0u;
    }
    expect_true(valid, label);
}

typedef struct {
    int level;
    int map_x;
    int map_y;
    int party_x;
    int party_y;
    int party_direction;
    uint16_t thing;
} CsbAmigaVisibleGroupPose;

/* Exercise the real Amiga F0115 path with one live source C04. The paired
 * frames differ only by unlinking that original Thing; every changed pixel
 * must lie inside F0115's G0224/C3200 native-bitmap placement. */
static void expect_amiga_f0115_live_group_render(M11_GameViewState *view,
                                                 const char *edition,
                                                 const char *label)
{
    CSB_V1_BootProfile *profile;
    CSB_V1_DungeonData *dungeon;
    const CsbAmigaVisibleGroupPose pose = { 1, 1, 10, 1, 11, 0, 0x1003u };
    CSB_V1_ViewportRuntimeThingOverlay overlays[128];
    CSB_V1_ViewportRuntimeThingOverlay expected_overlays[4];
    unsigned int native_graphics[4];
    unsigned int sprite_graphics[4];
    uint8_t without_group[320u * 200u];
    uint8_t with_group[320u * 200u];
    int old_level, old_x, old_y, old_direction;
    int old_view_level, old_view_x, old_view_y, old_view_direction;
    int expected_left[4], expected_top[4], expected_right[4], expected_bottom[4];
    size_t overlay_count, expected_count = 0u, index;
    unsigned changed = 0u;
    int changed_in_expected_rect = 0;
    int changed_outside_expected_rect = 0;
    int group_draws_without = -1;
    int group_draws_with = -1;
    int group_type = -1, group_size = 0;
    int removed = 0;
    int thing = -1, guard, linked = 0;

    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !(dungeon = profile->runtime.dungeon_handle)) {
        expect_true(0, label);
        return;
    }
    /* The original Amiga campaign DUNGEON.DAT contains C04 0x1003 at map 1
     * (1,10). From open tile (1,11), facing north, it is the live F0115 D1C
     * group. Lock this media route directly instead of searching fixtures. */
    thing = csb_v1_dungeon_get_first_thing(dungeon, pose.level,
                                           pose.map_x, pose.map_y);
    for (guard = 0; guard < 128 && thing >= 0 &&
         thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
        int type = -1, size = 0;
        const uint8_t *record = csb_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)thing, &type, NULL, &size);
        if (!record || size < 2) break;
        if ((uint16_t)thing == pose.thing &&
            type == CSB_THING_TYPE_GROUP && size >= 16) {
            linked = 1;
            break;
        }
        thing = (int)((uint16_t)record[0] | ((uint16_t)record[1] << 8));
    }
    if (!linked || csb_v1_dungeon_get_square_type(
            dungeon, pose.level, pose.map_x, pose.map_y) != 1 ||
        csb_v1_dungeon_get_square_type(
            dungeon, pose.level, pose.party_x, pose.party_y) != 1) {
        expect_true(0, label);
        return;
    }
    old_level = profile->runtime.current_level;
    old_x = profile->runtime.party_x;
    old_y = profile->runtime.party_y;
    old_direction = profile->runtime.party_dir;
    old_view_level = view->world.party.mapIndex;
    old_view_x = view->world.party.mapX;
    old_view_y = view->world.party.mapY;
    old_view_direction = view->world.party.direction;
    profile->runtime.current_level = pose.level;
    profile->runtime.party_x = pose.party_x;
    profile->runtime.party_y = pose.party_y;
    profile->runtime.party_dir = pose.party_direction;
    view->world.party.mapIndex = pose.level;
    view->world.party.mapX = pose.party_x;
    view->world.party.mapY = pose.party_y;
    view->world.party.direction = pose.party_direction;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(pose.level);
    overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
        &profile->runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
    if (overlay_count > sizeof(overlays) / sizeof(overlays[0]))
        overlay_count = sizeof(overlays) / sizeof(overlays[0]);
    for (index = 0; index < overlay_count && expected_count < 4u; ++index) {
        CSB_V1_ViewportRuntimeThingOverlay *overlay = &overlays[index];
        const M11_AssetSlot *native;
        CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;
        unsigned char *decoded = NULL;
        int decoded_width = 0, decoded_height = 0, mirrored = 0;
        unsigned int native_graphic, sprite_graphic;
        if (overlay->kind != CSB_V1_VIEWPORT_RUNTIME_OVERLAY_GROUP ||
            overlay->thing != pose.thing) continue;
        native_graphic = dm1_creature_native_sprite_for_view(
            overlay->group_info.creature_type,
            overlay->group_placement.sprite_direction,
            pose.party_direction, 0);
        sprite_graphic = dm1_creature_sprite_for_view(
            overlay->group_info.creature_type,
            overlay->group_placement.depth_index,
            overlay->group_placement.sprite_direction,
            pose.party_direction, 0, &mirrored);
        memset(&receipt, 0, sizeof(receipt));
        if (native_graphic < 584u || sprite_graphic < 584u ||
            !csb_v1_boot_decode_graphics_dat_asset_pc34(
                profile->graphics_path, native_graphic, &decoded,
                &decoded_width, &decoded_height, &receipt) ||
            !receipt.valid || !receipt.ended_at_record_boundary ||
            receipt.compressed_record_sha256[0] == '\0') {
            free(decoded);
            continue;
        }
        native = M11_AssetLoader_Load(&view->assetLoader, native_graphic);
        if (!native || !native->loaded || !native->pixels ||
            native->width != (unsigned short)decoded_width ||
            native->height != (unsigned short)decoded_height ||
            memcmp(decoded, native->pixels,
                   (size_t)decoded_width * (size_t)decoded_height) != 0) {
            free(decoded);
            continue;
        }
        free(decoded);
        expected_overlays[expected_count] = *overlay;
        native_graphics[expected_count] = native_graphic;
        sprite_graphics[expected_count] = sprite_graphic;
        ++expected_count;
    }
    if (expected_count > 0u &&
        csb_dungeon_move_thing_default(pose.thing, pose.map_x, pose.map_y,
                                       -1, -1) == 0) {
        removed = 1;
        memset(without_group, 0, sizeof(without_group));
        M11_GameView_Draw(view, without_group, 320, 200);
        group_draws_without = view->csbState.runtime_group_sprite_drawn_count;
        if (csb_dungeon_move_thing_default(pose.thing, -1, -1,
                                           pose.map_x, pose.map_y) == 0) {
            removed = 0;
            memset(with_group, 0, sizeof(with_group));
            M11_GameView_Draw(view, with_group, 320, 200);
            group_draws_with = view->csbState.runtime_group_sprite_drawn_count;
            for (index = 0; index < expected_count; ++index) {
                const M11_AssetSlot *sprite = M11_AssetLoader_Load(
                    &view->assetLoader, sprite_graphics[index]);
                const CSB_V1_ViewportRuntimeGroupOverlayPlacement *placement =
                    &expected_overlays[index].group_placement;
                int anchor_x, anchor_y;
                if (!sprite || !sprite->loaded || !sprite->pixels ||
                    sprite->width == 0u || sprite->height == 0u ||
                    (placement->depth_index == 0 &&
                     sprite->graphicIndex != native_graphics[index])) {
                    expected_count = 0u;
                    break;
                }
                anchor_x = placement->sprite_x + placement->sprite_w / 2;
                anchor_y = placement->sprite_y + placement->sprite_h;
                expected_left[index] = anchor_x - ((int)sprite->width + 1) / 2;
                /* sprite_y is already in screen coordinates. F0635 puts the
                 * last row of the image on the zone point itself. */
                expected_top[index] = anchor_y + 1 - (int)sprite->height;
                expected_right[index] = expected_left[index] +
                                        (int)sprite->width - 1;
                expected_bottom[index] = expected_top[index] +
                                         (int)sprite->height - 1;
            }
            for (index = 0; index < sizeof(with_group); ++index) {
                int expected = 0;
                size_t rect;
                if (without_group[index] == with_group[index]) continue;
                ++changed;
                for (rect = 0; rect < expected_count; ++rect) {
                    const int x = (int)(index % 320u);
                    const int y = (int)(index / 320u);
                    if (x >= expected_left[rect] &&
                        x <= expected_right[rect] &&
                        y >= expected_top[rect] &&
                        y <= expected_bottom[rect]) {
                        expected = 1;
                        break;
                    }
                }
                if (expected) ++changed_in_expected_rect;
                else ++changed_outside_expected_rect;
            }
        }
    }
    if (removed && csb_dungeon_move_thing_default(
            pose.thing, -1, -1, pose.map_x, pose.map_y) == 0) {
        removed = 0;
    }
    csb_v1_dungeon_get_thing_record(dungeon, pose.thing, &group_type, NULL,
                                    &group_size);
    if (removed || group_type != CSB_THING_TYPE_GROUP || group_size < 16 ||
        expected_count == 0u || changed == 0u || changed_in_expected_rect == 0 ||
        changed_outside_expected_rect != 0 ||
        view->csbState.runtime_group_sprite_drawn_count <= 0 ||
        view->csbState.runtime_group_marker_drawn_count != 0) {
        fprintf(stderr,
                "Amiga F0115 C04 probe: pose=%d/%d,%d dir=%d thing=%04x "
                "size=%d assets=%lu changed=%u inside=%d outside=%d "
                "draws_without=%d draws_with=%d markers=%d\n",
                pose.level, pose.map_x, pose.map_y, pose.party_direction,
                (unsigned)pose.thing, group_size,
                (unsigned long)expected_count, changed,
                changed_in_expected_rect, changed_outside_expected_rect,
                group_draws_without, group_draws_with,
                view->csbState.runtime_group_marker_drawn_count);
    }
    expect_true(!removed && group_type == CSB_THING_TYPE_GROUP &&
                    group_size >= 16 && expected_count > 0u && changed > 0u &&
                    changed_in_expected_rect > 0 &&
                    changed_outside_expected_rect == 0 &&
                    group_draws_without >= 0 &&
                    group_draws_with - group_draws_without ==
                        (int)expected_count &&
                    view->csbState.runtime_group_marker_drawn_count == 0,
                label);
    if (!removed && group_type == CSB_THING_TYPE_GROUP && group_size >= 16 &&
        expected_count > 0u && changed > 0u && changed_in_expected_rect > 0 &&
        changed_outside_expected_rect == 0 &&
        group_draws_with - group_draws_without == (int)expected_count &&
        view->csbState.runtime_group_marker_drawn_count == 0) {
        printf("PASS: %s F0115 draws C04 0x%04x on map %d at (%d,%d), "
               "%lu source-checked creature sprites change %u native-rect pixels\n",
               edition, (unsigned)pose.thing, pose.level, pose.map_x, pose.map_y,
               (unsigned long)expected_count, changed);
    }
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_direction;
    view->world.party.mapIndex = old_view_level;
    view->world.party.mapX = old_view_x;
    view->world.party.mapY = old_view_y;
    view->world.party.direction = old_view_direction;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(old_level);
}

/* ENTRANCE.C F0442 expands C005 directly and fades to DATA.C G0019.  The
 * A31/A35 runtime intentionally has no PC34 startup session, so exercise
 * the native C005 owner from an authenticated ADF rather than accepting a
 * host-written credits page. */
static void expect_amiga_c005_credits_source_frame(M11_GameViewState *view,
                                                    const char *label)
{
    /* The four-bit color registers of G0019. */
    static const uint8_t registers[16][3] = {
        {  0u,  0u,  0u }, { 12u,  6u,  2u }, {  7u,  4u,  1u },
        { 10u,  5u,  2u }, { 15u,  0u,  0u }, { 11u,  0u,  0u },
        {  0u,  0u, 11u }, {  0u,  0u, 15u }, {  5u,  5u,  5u },
        {  7u,  7u,  7u }, { 11u, 11u, 11u }, { 13u, 13u, 13u },
        {  8u,  6u,  4u }, { 10u,  8u,  5u }, { 12u,  9u,  6u },
        { 14u, 10u,  7u }
    };
    uint8_t expected_palette[16][3];
    unsigned char framebuffer[320 * 200];
    const M11_AssetSlot *c005;
    uint8_t palette[256][3];
    uint8_t presented[256][3];
    int palette_matches;
    int color, part;

    if (!view) {
        expect_true(0, label);
        return;
    }
    view->csbState.startup_entrance_credits_active = 1;
    view->csbState.startup_entrance_credits_remaining_ticks = 1800;
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    c005 = M11_AssetLoader_Load(&view->assetLoader, 5u);
    palette_matches = M11_Render_CopyIndexedPaletteRgb6(palette) &&
                      M11_Render_CopyIndexedPaletteRgb8(presented) ? 1 : 0;
    for (color = 0; color < 16; ++color)
        for (part = 0; part < 3; ++part)
            expected_palette[color][part] =
                (uint8_t)((registers[color][part] * 63u + 7u) / 15u);
    for (color = 0; color < 16 && palette_matches; ++color) {
        if (memcmp(palette[color], expected_palette[color],
                   sizeof(expected_palette[color])) != 0 ||
            memcmp(palette[color + 16], expected_palette[color],
                   sizeof(expected_palette[color])) != 0) {
            palette_matches = 0;
        } else {
            int channel;
            for (channel = 0; channel < 3; ++channel) {
                const uint8_t expected_rgb8 = (uint8_t)(
                    registers[color][channel] * 17u);
                if (presented[color][channel] != expected_rgb8 ||
                    ((color != 9 && color != 10) &&
                     presented[color + 16][channel] != expected_rgb8)) {
                    palette_matches = 0;
                    break;
                }
            }
        }
    }
    expect_true(c005 && c005->loaded && c005->pixels &&
                    c005->width == 320u && c005->height == 200u &&
                    frame_region_matches_bitmap(framebuffer, 320, 0, 0,
                                                c005->pixels, 320u, 200u) &&
                    palette_matches,
                label);
    /* F0442 returns to F0439, whose F0436 fades the credits to black
     * before replacing the page. Dismissal owns input during the fade. */
    expect_true(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
                    M11_GAME_INPUT_REDRAW &&
                    view->csbState.startup_entrance_credits_active &&
                    view->csbEntranceCreditsFadePhase == M11_CSB_ST_FADE_OUT,
                "Amiga C005 consumes dismissal before live C080 input");
    for (int tick = 0; tick < 15; ++tick) (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(!view->csbState.startup_entrance_credits_active &&
                    view->csbState.startup_entrance_credits_remaining_ticks == 0 &&
                    view->csbEntranceCreditsFadePhase == M11_CSB_ST_FADE_IN,
                "Amiga C005 replaces credits at the black curtain");
    for (int tick = 0; tick < 15; ++tick) (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(view->csbEntranceCreditsFadePhase == M11_CSB_ST_FADE_NONE,
                "Amiga C005 restores entrance input after the fade");
}

/* Resolve the original C696 wall zones independently of the production
 * F0635 helper. F0797 draws these native bitmaps at their full dimensions. */
static int test_amiga_entrance_wall_geometry(void *user, int graphic,
    int zone, int width, int height, int *out_x, int *out_y)
{
    M11_GameViewState *view = (M11_GameViewState *)user;
    CSB_V1_AmigaGraphicsItem item;
    uint16_t type, parent;
    int16_t x, y;
    const uint8_t *graphics;
    size_t size;
    static const int wall_graphics[16] = {
        104, 103, 107, 106, 105, 99, 98, 102,
        101, 100, 97, 96, 95, 0, 94, 93
    };
    if (!view || !out_x || !out_y || width <= 0 || height <= 0 ||
        zone < 702 || zone > 717 || !wall_graphics[zone - 702] ||
        wall_graphics[zone - 702] != graphic ||
        !(graphics = view->assetLoader.csbAmigaData) ||
        view->assetLoader.csbAmigaDataSize <= 0) return 0;
    size = (size_t)view->assetLoader.csbAmigaDataSize;
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        (size_t)item.dataOffset > size ||
        (size_t)item.decompressedByteCount > size - (size_t)item.dataOffset ||
        !amiga_layout_record(graphics + item.dataOffset,
            item.decompressedByteCount, (unsigned int)zone,
            &type, &parent, &x, &y) || parent != 4u) return 0;
    if (type == 11u) *out_x = x;
    else if (type == 12u) *out_x = x + 224 - width;
    else if (type == 15u) *out_x = x + 112 - ((width + 1) >> 1);
    else return 0;
    *out_y = y;
    return 1;
}

/* Independent F0797 graphics binding for the source-defined 5x5 map. */
static int test_amiga_entrance_graphic(void *user, int index,
                                       const uint8_t **pixels, int *width,
                                       int *height)
{
    M11_GameViewState *view = (M11_GameViewState *)user;
    unsigned int source;
    const M11_AssetSlot *asset;
    if (index == -1) source = 78u;
    else if (index == -2) source = 79u;
    else if (index >= 86 && index <= 107) source = (unsigned int)index;
    else return 0;
    asset = M11_AssetLoader_Load(&view->assetLoader, source);
    if (!asset || !asset->pixels) return 0;
    *pixels = asset->pixels;
    *width = asset->width;
    *height = asset->height;
    return 1;
}

static void expect_amiga_entrance_micro_map(M11_GameViewState *view,
                                            const M11_AssetSlot *screen)
{
    /* F0797 initializes column 2 and column 1 / row 2 to corridor.
     * Render its row-major equivalent independently through the viewport API. */
    uint8_t grid[25] = {
        0, 0, 32, 0, 0,
        0, 0, 32, 0, 0,
        0, 32, 32, 0, 0,
        0, 0, 32, 0, 0,
        0, 0, 32, 0, 0
    };
    unsigned char actual[320u * 200u], expected[320u * 200u];
    CSB_V1_ViewportConfig cfg;
    static CSB_V1_RuntimeProfile reference_runtime;
    int previous_step, previous_delay;
    int mismatches = 0;
    if (!screen || !screen->pixels) {
        expect_true(0, "Amiga F0797 original entrance screen available");
        return;
    }
    previous_step = view->csbState.startup_entrance_opening_step;
    previous_delay = view->csbState.startup_entrance_opening_delay_ticks;
    view->csbState.startup_entrance_opening_step = 63;
    view->csbState.startup_entrance_opening_delay_ticks = 0;
    M11_GameView_Draw(view, actual, 320, 200);
    memcpy(expected, screen->pixels, sizeof(expected));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = expected + 33 * 320;
    cfg.viewport_stride = 320;
    cfg.dungeon_grid = grid;
    cfg.dungeon_width = cfg.dungeon_height = 5;
    cfg.wall_set_index = 0;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_amiga_entrance_graphic;
    cfg.graphic_provider_user_data = view;
    cfg.floor_pit_geometry_callback = test_amiga_entrance_wall_geometry;
    cfg.floor_pit_geometry_user_data = view;
    /* Select Amiga F0128 independently of the startup-only option.
     * No campaign runtime state participates in this reference view. */
    reference_runtime.variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    cfg.runtime_profile = &reference_runtime;
    csb_v1_viewport_render_frame(&cfg, 2, 2, 0);
    /* F0438 leaves up to two pixels of the wider left door at step 63.
     * Its source columns start at 126, and C430 anchors it at (0,30).
     * The right strip begins beyond the viewport's right edge. */
    {
        const M11_AssetSlot *left = M11_AssetLoader_Load(&view->assetLoader, 2u);
        if (left && left->pixels && left->width > 126u && left->height == 161u) {
            for (int y = 33; y < 169; ++y)
                for (unsigned int x = 0; x < left->width - 126u; ++x)
                    expected[y * 320 + x] =
                        left->pixels[(y - 30) * left->width + 126u + x];
        }
    }
    for (int y = 33; y < 169; ++y)
        for (int x = 0; x < 224; ++x)
            if (actual[y * 320 + x] != expected[y * 320 + x]) ++mismatches;
    view->csbState.startup_entrance_opening_step = previous_step;
    view->csbState.startup_entrance_opening_delay_ticks = previous_delay;
    expect_true(mismatches == 0,
                "Amiga F0797 renders the source side corridor at (1,2)");
}

static void expect_amiga_prison_entrance_handoff(M11_GameViewState *view,
                                                 const char *label)
{
    unsigned char framebuffer[320 * 200];
    const M11_AssetSlot *c004;
    const M11_AssetSlot *c002;
    const M11_AssetSlot *c003;
    const CSB_V1_BootProfile *profile;
    int ticks = 0;

    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    c004 = M11_AssetLoader_Load(&view->assetLoader, 4u);
    c002 = M11_AssetLoader_Load(&view->assetLoader, 2u);
    c003 = M11_AssetLoader_Load(&view->assetLoader, 3u);
    /* The native editions store different widths. F0635 positions the
     * C431 bitmap against the right edge of C429, with an eight-pixel inset. */
    expect_true(view && view->csbState.startup_entrance_active &&
                    !view->csbState.startup_entrance_opening_active &&
                    c004 && c004->width == 320u && c004->height == 200u &&
                    c002 && c002->height == 161u &&
                    c003 && c003->height == 161u &&
                    ((c002->width == 105u && c003->width == 128u) ||
                     (c002->width == 128u && c003->width == 105u)) &&
                    count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 0,
                label);
    if (c002 && c003 && c004) {
        int mismatches = 0;
        const int right_x = 232 - (int)c003->width;
        for (int y = 0; y < 161; ++y) {
            for (int x = 0; x < 240; ++x) {
                unsigned char expected = c004->pixels[(y + 30) * 320 + x];
                if (x < c002->width) expected = c002->pixels[y * c002->width + x];
                if (x >= right_x && x < 232)
                    expected = c003->pixels[y * c003->width + x - right_x];
                if (framebuffer[(y + 30) * 320 + x] != expected) ++mismatches;
            }
        }
        expect_true(mismatches == 0,
                    "Amiga C696 C427/C430/C431 place original door pixels at native anchors");
    }
    expect_true(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACTION) ==
                    M11_GAME_INPUT_IGNORED &&
                    view->csbState.startup_entrance_active &&
                    !view->csbState.startup_entrance_opening_active,
                "Amiga G2195 ignores Space at the entrance");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 10, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_IGNORED &&
                    !view->csbState.startup_entrance_opening_active &&
                    !view->csbState.startup_entrance_credits_active,
                "Amiga Prison ignores pointer input outside native entrance zones");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 250, 80, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_IGNORED &&
                    !view->csbState.startup_entrance_opening_active &&
                    !view->csbState.startup_entrance_credits_active,
                "Amiga C409 Resume stays closed without an authenticated save");
    /* F0439 ignores the mouse until the entrance has faded in. */
    for (int tick = 0; tick < 30; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(M11_GameView_HandlePointerButton(
                    view, 250, 190, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW &&
                    !view->csbState.startup_entrance_credits_active,
                "Amiga C411 starts the entrance fade");
    for (int tick = 0; tick < 30; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(view->csbState.startup_entrance_credits_active &&
                    view->csbState.startup_entrance_credits_remaining_ticks == 1800,
                "Amiga F0442 starts its wait after both fades");
    for (int tick = 0; tick < 1799; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(view->csbState.startup_entrance_credits_active &&
                    view->csbState.startup_entrance_credits_remaining_ticks == 1,
                "Amiga F0442 keeps C005 visible through VBlank 1799");
    (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(view->csbState.startup_entrance_credits_active &&
                    view->csbState.startup_entrance_credits_remaining_ticks == 0,
                "Amiga F0442 begins fading at VBlank 1800");
    for (int tick = 0; tick < 30; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(!view->csbState.startup_entrance_credits_active &&
                    !view->csbState.startup_entrance_opening_active &&
                    view->csbState.startup_entrance_active,
                "Amiga F0439 returns to the entrance after the fades");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 250, 190, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW,
                "Amiga C411 reopens credits");
    for (int tick = 0; tick < 30; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(view->csbState.startup_entrance_credits_active &&
                    view->csbState.startup_entrance_credits_remaining_ticks == 1800,
                "Amiga C411 reopens credits with a fresh timeout");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 0, 0, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_REDRAW,
                "Amiga F0442 accepts right mouse input");
    for (int tick = 0; tick < 30; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(!view->csbState.startup_entrance_credits_active &&
                    view->csbState.startup_entrance_credits_remaining_ticks == 0 &&
                    !view->csbState.startup_entrance_opening_active,
                "Amiga right-button dismissal returns to entrance");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 250, 190, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW,
                "Amiga credits can reopen after right-button dismissal");
    for (int tick = 0; tick < 30; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    {
        M12_MenuInput key_input = M12_MENU_INPUT_ACTION;
        expect_true(m11_csb_amiga_credits_keydown(view, 1, &key_input) &&
                        key_input == M12_MENU_INPUT_NONE &&
                        view->csbState.startup_entrance_credits_active,
                    "Amiga C005 ignores keyboard autorepeat");
        expect_true(m11_csb_amiga_credits_keydown(view, 0, &key_input) &&
                        key_input == M12_MENU_INPUT_ACCEPT &&
                        M11_GameView_HandleInput(view, key_input) ==
                            M11_GAME_INPUT_REDRAW,
                    "Amiga C005 accepts an arbitrary unmapped key");
        for (int tick = 0; tick < 30; ++tick)
            (void)M11_GameView_AdvanceIdleTick(view);
        expect_true(!view->csbState.startup_entrance_credits_active &&
                        !view->csbState.startup_entrance_opening_active &&
                        view->csbState.startup_entrance_active &&
                        !m11_csb_amiga_credits_keydown(view, 0, &key_input),
                    "Amiga entrance resumes normal key handling after C005");
    }
    /* The admitted archive owns GRAPHICS.DAT in memory. An entrance
     * click must use those same bytes even if its backing path is no
     * longer available. Restore the path before any later operation. */
    {
        CSB_V1_BootProfile *mutable_profile =
            (CSB_V1_BootProfile *)view->csbBootProfile;
        char graphics_path[sizeof(mutable_profile->graphics_path)];
        int input_result;
        if (mutable_profile && mutable_profile->media_graphics_bytes &&
            mutable_profile->media_graphics_size) {
            memcpy(graphics_path, mutable_profile->graphics_path,
                   sizeof(graphics_path));
            snprintf(mutable_profile->graphics_path,
                     sizeof(mutable_profile->graphics_path),
                     "/nonexistent/csb-test/GRAPHICS.DAT");
        } else {
            graphics_path[0] = '\0';
        }
        input_result = M11_GameView_HandlePointerButton(
                    view, 250, 50, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (graphics_path[0])
            memcpy(mutable_profile->graphics_path, graphics_path,
                   sizeof(graphics_path));
        expect_true(input_result == M11_GAME_INPUT_REDRAW &&
                    view->csbState.startup_entrance_opening_active &&
                    view->csbState.startup_entrance_opening_step == 0 &&
                    view->csbState.startup_entrance_opening_delay_ticks == 20 &&
                    view->audioState.csbAmigaRuntimeSoundAccepted &&
                    view->audioState.csbAmigaRuntimeSoundByteCount > 0 &&
                    view->audioState.csbAmigaRuntimeSoundPeriod == 112 &&
                    view->audioState.csbAmigaRuntimeSoundHash != 0u &&
                    view->audioState.csbAmigaRuntimeSoundSourceVolume == 64,
                "Amiga C407 Enter starts F0441 and its authenticated F0709 C01 cue");
    }
    /* F0441 delays 20 PAL VBlanks after C01. During the delay the
     * actual closed door strips remain visible, then F0438 starts. */
    {
        unsigned char closed[320u * 200u];
        unsigned char held[320u * 200u];
        M11_GameView_Draw(view, closed, 320, 200);
        for (int tick = 0; tick < 19; ++tick)
            (void)M11_GameView_AdvanceIdleTick(view);
        M11_GameView_Draw(view, held, 320, 200);
        expect_true(view->csbState.startup_entrance_opening_step == 0 &&
                    view->csbState.startup_entrance_opening_delay_ticks == 1 &&
                    memcmp(closed, held, sizeof(closed)) == 0,
                    "Amiga F0441 holds closed source doors for 20 PAL VBlanks");
        (void)M11_GameView_AdvanceIdleTick(view);
        expect_true(view->csbState.startup_entrance_opening_step == 1 &&
                    view->csbState.startup_entrance_opening_delay_ticks == 0,
                    "Amiga F0438 begins after F0441's 20 VBlank delay");
    }
    expect_amiga_entrance_micro_map(view, c004);
    if (c002 && c003 && c004) {
        int changed = 0, mismatches = 0;
        const int gap_left = (int)c002->width - 2;
        const int right_x = 232 - (int)c003->width;
        const int gap_right = right_x + 2;
        M11_GameView_Draw(view, framebuffer, 320, 200);
        /* F0797's C432 viewport replaces C004 before F0438 draws the
         * moving doors. The first opening exposes this narrow central gap. */
        for (int y = 33; y < 169; ++y)
            for (int x = gap_left; x < gap_right; ++x)
                if (framebuffer[y * 320 + x] != c004->pixels[y * 320 + x])
                    ++changed;
        expect_true(changed > 0,
                    "Amiga opening reveals F0797 viewport instead of C004 placeholder");
        for (int y = 0; y < 161; ++y) {
            for (int x = 0; x < (int)c002->width - 2; ++x)
                if (framebuffer[(y + 30) * 320 + x] !=
                    c002->pixels[y * c002->width + x + 2]) ++mismatches;
            for (int x = 0; x < (int)c003->width - 2; ++x)
                if (framebuffer[(y + 30) * 320 + right_x + 2 + x] !=
                    c003->pixels[y * c003->width + x]) ++mismatches;
        }
        expect_true(mismatches == 0,
                    "Amiga F0438 first composite uses native two-pixel shift and source coordinates");
    }
    /* The first composite above and its C03 cue share VBlank 0. */
    expect_true(view->audioState.csbAmigaRuntimeSoundAccepted &&
                    view->audioState.csbAmigaRuntimeSoundPeriod == 79 &&
                    view->audioState.csbAmigaRuntimeSoundHash != 0u &&
                    view->audioState.csbAmigaRuntimeSoundSourceVolume == 64,
                "Amiga F0438 plays authenticated C03 with the first door step");
    view->audioState.csbAmigaRuntimeSoundAccepted = 0;
    while (view->csbState.startup_entrance_active && ticks++ < 128) {
        (void)M11_GameView_AdvanceIdleTick(view);
        if (ticks == 105 && c002 && c003) {
            int mismatches = 0;
            const int step = 53;
            const int left_width = (int)c002->width - 2 * step;
            const int right_width = (int)c003->width - 2 * step;
            const int right_x = 232 - (int)c003->width + 2 * step;
            M11_GameView_Draw(view, framebuffer, 320, 200);
            for (int y = 0; y < 161; ++y) {
                for (int x = 0; x < left_width; ++x)
                    if (framebuffer[(y + 30) * 320 + x] !=
                        c002->pixels[y * c002->width + 2 * step + x])
                        ++mismatches;
                for (int x = 0; x < right_width; ++x)
                    if (framebuffer[(y + 30) * 320 + right_x + x] !=
                        c003->pixels[y * c003->width + x])
                        ++mismatches;
            }
            expect_true(view->csbState.startup_entrance_opening_step == step &&
                            mismatches == 0,
                        "Amiga F0438 clips each native door independently late in opening");
        }
        if (ticks == 40) {
            expect_true(view->audioState.csbAmigaRuntimeSoundAccepted &&
                            view->audioState.csbAmigaRuntimeSoundPeriod == 79 &&
                            view->audioState.csbAmigaRuntimeSoundHash != 0u &&
                            view->audioState.csbAmigaRuntimeSoundSourceVolume == 64,
                        "Amiga F0438 repeats authenticated C03 after 40 VBlanks");
            view->audioState.csbAmigaRuntimeSoundAccepted = 0;
        } else if (ticks == 39) {
            expect_true(!view->audioState.csbAmigaRuntimeSoundAccepted,
                        "Amiga F0438 does not repeat C03 before 40 VBlanks");
        }
        if (ticks == 1) {
            expect_true(view->csbState.startup_entrance_opening_step == 1,
                        "Amiga door holds its first composite for one PAL VBlank");
        } else if (ticks == 2) {
            expect_true(view->csbState.startup_entrance_opening_step == 2,
                        "Amiga door advances after two 20 ms PAL scheduler ticks");
        }
    }
    profile = (const CSB_V1_BootProfile *)view->csbBootProfile;
    expect_true(ticks == 126 && profile && profile->runtime.state == CSB_STATE_GAME &&
                    !view->csbState.startup_entrance_active &&
                    view->csbState.startup_entrance_dismissed,
                "Amiga F0438 completes all native door frames before C03_GAME");
}

/* The authenticated Amiga DUNGEON.DAT has an ordinary map-0 Champion Mirror
 * at (10,7). ReDMCSB DUNGEON.C F0172 assigns its cell-2 sensor to the front
 * face when viewed north from (10,8); F0107 then selects M615 + 43*2 + 1 and
 * the matching G0194/G0205 coordinate set. Exercise that exact original map
 * through the production M11 draw path, with an in-memory empty-ordinal
 * control. */
static void expect_amiga_native_d1c_mirror(M11_GameViewState *view,
                                           const char *label)
{
    CSB_V1_BootProfile *profile;
    CSB_V1_DungeonData *dungeon;
    CSB_V1_AmigaGraphicsItem layout_item;
    const M11_AssetSlot *mirror;
    uint8_t *record;
    unsigned char with_mirror[320u * 200u];
    unsigned char without_mirror[320u * 200u];
    int record_type = -1, record_size = 0;
    int old_level, old_x, old_y, old_direction;
    int old_view_level, old_view_x, old_view_y, old_view_direction;
    int lines = 0, callback_ordinal = -1;
    int viewport_x = -1, viewport_y = -1;
    int scaled_width = 0, scaled_height = 0;
    int source_width, source_height;
    int changed_in_zone = 0;
    int row, column;
    int thing;
    uint16_t sensor_flags, zero_ordinal_flags;
    uint8_t global_ornament = 255u;
    const uint8_t *layout;
    size_t layout_size;

    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !(dungeon = profile->runtime.dungeon_handle) ||
        profile->runtime.current_level != 0 || dungeon->square_bytes != 1) {
        expect_true(0, label);
        return;
    }
    thing = csb_v1_dungeon_get_first_thing(dungeon, 0, 10, 7);
    record = (uint8_t *)csb_v1_dungeon_get_thing_record(
        dungeon, (uint16_t)thing, &record_type, NULL, &record_size);
    if (!record || record_type != CSB_THING_TYPE_SENSOR || record_size < 6 ||
        thing != 0x8c07 ||
        !csb_v1_dungeon_get_wall_ornament_index(
            dungeon, 0, 0, &global_ornament) || global_ornament != 43u) {
        expect_true(0, label);
        return;
    }
    sensor_flags = (uint16_t)record[4] | ((uint16_t)record[5] << 8);
    expect_true((sensor_flags >> 12) == 1u &&
                    csb_v1_dungeon_get_raw_square(dungeon, 0, 10, 7) == 0x10 &&
                    csb_v1_dungeon_get_square_type(dungeon, 0, 10, 8) == 1,
                "A31M original map has the D1C Champion Mirror sensor and open approach square");

    old_level = profile->runtime.current_level;
    old_x = profile->runtime.party_x;
    old_y = profile->runtime.party_y;
    old_direction = profile->runtime.party_dir;
    old_view_level = view->world.party.mapIndex;
    old_view_x = view->world.party.mapX;
    old_view_y = view->world.party.mapY;
    old_view_direction = view->world.party.direction;
    profile->runtime.current_level = 0;
    profile->runtime.party_x = 10;
    profile->runtime.party_y = 8;
    profile->runtime.party_dir = 0;
    view->world.party.mapIndex = 0;
    view->world.party.mapX = 10;
    view->world.party.mapY = 8;
    view->world.party.direction = 0;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(0);
    callback_ordinal = csb_v1_wall_aspect_inscription_ordinal_callback(
        &profile->runtime, 10, 7, 14, &lines);
    expect_true(callback_ordinal == 44,
                "A31M F0172 resolves the authentic D1C Champion Mirror to global ordinal 43");
    callback_ordinal = csb_v1_wall_aspect_inscription_ordinal_callback(
        &profile->runtime, 10, 7, 12, &lines);
    expect_true(callback_ordinal == 0 && lines == 0,
                "A31M F0172 leaves the adjacent face of the Champion Mirror wall empty");

    memset(with_mirror, 0, sizeof(with_mirror));
    M11_GameView_Draw(view, with_mirror, 320, 200);
    mirror = M11_AssetLoader_Load(&view->assetLoader, 346u);
    expect_true(mirror && mirror->loaded && mirror->pixels &&
                    mirror->width == 48u && mirror->height == 43u,
                "A31M original GRAPHICS.DAT 346 matches Greatstone's 48x43 Champion Mirror front");
    layout_size = view->assetLoader.csbAmigaDataSize > 0
        ? (size_t)view->assetLoader.csbAmigaDataSize : 0u;
    layout = view->assetLoader.csbAmigaData;
    if (mirror && mirror->loaded && mirror->pixels &&
        mirror->width > 0u && mirror->height > 0u && layout &&
        csb_v1_amiga_graphics_item(layout, layout_size, 696u, &layout_item) &&
        layout_item.compressedByteCount == layout_item.decompressedByteCount &&
        (size_t)layout_item.dataOffset <= layout_size &&
        (size_t)layout_item.decompressedByteCount <=
            layout_size - (size_t)layout_item.dataOffset) {
        source_width = (int)mirror->width;
        source_height = (int)mirror->height;
        scaled_width = (source_width * 21 + 10) >> 5;
        scaled_height = (source_height * 21 + 10) >> 5;
        if (scaled_width > 0 && scaled_height > 0 &&
            csb_v1_inscription_media720_f0635_wall_ornament_anchor(
                layout + layout_item.dataOffset,
                layout_item.decompressedByteCount, 1, 5, 14,
                scaled_width, scaled_height,
                &viewport_x, &viewport_y)) {
            zero_ordinal_flags = (uint16_t)(sensor_flags & 0x0fffu);
            record[4] = (uint8_t)zero_ordinal_flags;
            record[5] = (uint8_t)(zero_ordinal_flags >> 8);
            memset(without_mirror, 0, sizeof(without_mirror));
            M11_GameView_Draw(view, without_mirror, 320, 200);
            record[4] = (uint8_t)sensor_flags;
            record[5] = (uint8_t)(sensor_flags >> 8);
            for (row = 0; row < scaled_height && row < 136; ++row) {
                const int screen_y = 33 + viewport_y + row;
                if (screen_y < 0 || screen_y >= 200) continue;
                for (column = 0; column < scaled_width && column < 224;
                     ++column) {
                    const int screen_x = viewport_x + column;
                    const size_t offset = (size_t)screen_y * 320u +
                                          (size_t)screen_x;
                    if (screen_x >= 0 && screen_x < 320 &&
                        with_mirror[offset] != without_mirror[offset])
                        ++changed_in_zone;
                }
            }
        }
    }
    expect_true(mirror && mirror->loaded && mirror->pixels &&
                    viewport_x >= 0 && viewport_y >= 0 &&
                    changed_in_zone > 0,
                "A31M M11 draws original M615 graphic 346 inside Amiga C696 zone 1093");

    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_direction;
    view->world.party.mapIndex = old_view_level;
    view->world.party.mapX = old_view_x;
    view->world.party.mapY = old_view_y;
    view->world.party.direction = old_view_direction;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(old_level);
}

/* ReDMCSB DUNGEON.C:F0172:2717 sets M558's high footprint bit, then
 * DUNVIEW.C:F0108:3960-4008 recursively draws MEDIA720 M639/M749-M753. */
static void expect_amiga_native_footprints(M11_GameViewState *view,
                                           const char *label)
{
    static const int forward[11] = { 3, 3, 3, 3, 3, 2, 2, 2, 1, 1, 1 };
    static const int side[11] = { -2, 2, -1, 0, 1, -1, 0, 1, -1, 0, 1 };
    static const int increment[11] = { 0, 0, 0, 1, 0, 2, 3, 2, 4, 5, 4 };
    CSB_V1_BootProfile *profile;
    CSB_V1_DungeonData *dungeon;
    DM1_V1_NeedsScentListPc34Compat saved_scents;
    uint8_t before[320u * 200u], after[320u * 200u];
    int passed = 0;

    if (!view || !view->csbBootProfile) {
        expect_true(0, "Amiga F0108 footprint route has a live profile");
        return;
    }
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    dungeon = profile->runtime.dungeon_handle;
    if (!dungeon) {
        expect_true(0, "Amiga F0108 footprint route uses original dungeon data");
        return;
    }
    saved_scents = profile->runtime.pc34_party_scents;
    for (int slot = 2; slot < 11 && !passed; ++slot) {
        DM1_V1_NeedsScentPc34Compat *scent;
        const M11_AssetSlot *asset;
        CSB_V1_AmigaGraphicsItem layout;
        const uint8_t *layout_bytes;
        int map_x, map_y, graphic, zone, origin_x = 0, origin_y = 0;
        unsigned int changed_in_zone = 0u, changed_elsewhere = 0u;

        if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                profile->runtime.party_dir, forward[slot], side[slot],
                profile->runtime.party_x, profile->runtime.party_y,
                &map_x, &map_y) != 0 ||
            csb_v1_dungeon_get_square_type(dungeon,
                profile->runtime.current_level, map_x, map_y) < 0) continue;
        profile->runtime.pc34_party_scents.count = 1u;
        profile->runtime.pc34_party_scents.firstScentIndex = 0u;
        profile->runtime.pc34_party_scents.lastScentIndex = 1u;
        scent = &profile->runtime.pc34_party_scents.entries[0];
        memset(scent, 0, sizeof(*scent));
        scent->mapX = (uint16_t)map_x;
        scent->mapY = (uint16_t)map_y;
        scent->mapIndex = (uint16_t)profile->runtime.current_level;
        if (!csb_v1_boot_floor_footprints_visible_pc34(
                profile, forward[slot], side[slot])) continue;

        graphic = 379 + increment[slot];
        zone = 1500 + slot;
        asset = M11_AssetLoader_Load(&view->assetLoader, (unsigned)graphic);
        layout_bytes = view->assetLoader.csbAmigaData;
        if (!asset || !asset->loaded || !asset->pixels ||
            !layout_bytes || view->assetLoader.csbAmigaDataSize <= 0 ||
            !csb_v1_amiga_graphics_item(layout_bytes,
                (size_t)view->assetLoader.csbAmigaDataSize, 696u, &layout) ||
            layout.compressedByteCount != layout.decompressedByteCount ||
            (size_t)layout.dataOffset >
                (size_t)view->assetLoader.csbAmigaDataSize ||
            (size_t)layout.decompressedByteCount >
                (size_t)view->assetLoader.csbAmigaDataSize -
                    (size_t)layout.dataOffset ||
            !csb_v1_media720_f0635_amiga_floor_ornament_origin(
                layout_bytes + layout.dataOffset,
                layout.decompressedByteCount, graphic, zone,
                (int)asset->width, (int)asset->height,
                &origin_x, &origin_y)) continue;

        profile->runtime.pc34_party_scents.count = 0u;
        profile->runtime.pc34_party_scents.lastScentIndex = 0u;
        memset(before, 0, sizeof(before));
        M11_GameView_Draw(view, before, 320, 200);
        profile->runtime.pc34_party_scents.count = 1u;
        profile->runtime.pc34_party_scents.lastScentIndex = 1u;
        memset(after, 0, sizeof(after));
        M11_GameView_Draw(view, after, 320, 200);
        for (int y = 0; y < 200; ++y) {
            for (int x = 0; x < 320; ++x) {
                const size_t offset = (size_t)y * 320u + (size_t)x;
                if (before[offset] == after[offset]) continue;
                if (x >= origin_x &&
                    x < origin_x + (int)asset->width &&
                    y >= 33 + origin_y &&
                    y < 33 + origin_y + (int)asset->height) {
                    ++changed_in_zone;
                } else {
                    ++changed_elsewhere;
                }
            }
        }
        passed = changed_in_zone > 0u && changed_elsewhere == 0u;
        if (passed) {
            printf("PASS: %s M11 draws original C15 graphic %d in C696 zone %d "
                   "(%u changed pixels)\n", label, graphic, zone,
                   changed_in_zone);
        }
    }
    profile->runtime.pc34_party_scents = saved_scents;
    expect_true(passed,
        "Amiga M11 F0172 scent window reaches source C15 F0108 pixels only");
}

/* ReDMCSB COMMAND.C maps C070 to C545; Amiga's selected C696 owns its
 * viewport-relative rectangle through C105. Verify both the retail layout
 * record and the ordinary pointer dispatch before treating the shared
 * coordinates as platform parity. */
/* SYMBOL.C F0399 uses the selected Amiga APPB program's G0485/G0486. */
static void expect_amiga_f0399_rune_mana(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_Champion *native;
    struct ChampionState_Compat *ui;
    const CSB_V1_MagicRuneCostTablePc34 *table;
    int caster, first_cost, next_cost, saved_mana, initial;
    uint16_t saved_attributes;

    if (!profile || !profile->runtime.party_state_valid) {
        expect_true(0, "Amiga F0399 has a native party");
        return;
    }
    table = &profile->amiga_magic_rune_cost_table;
    caster = profile->runtime.magic_caster_index;
    if (caster < 0) caster = profile->runtime.leader_index;
    if (!table->valid || caster < 0 ||
        caster >= profile->runtime.party_state.ChampionCount ||
        caster >= view->world.party.championCount || caster >= CHAMPION_MAX_PARTY) {
        expect_true(0, "Amiga F0399 has native G0485/G0486 and a caster");
        return;
    }
    native = &profile->runtime.party_state.Champions[caster];
    ui = &view->world.party.champions[caster];
    first_cost = table->base_cost[0][0];
    next_cost = (table->base_cost[1][1] * table->power_multiplier[0]) >> 3;
    expect_true(first_cost > 0 && next_cost > 0 &&
                    ui->mana.current == native->CurrentMana,
                "Amiga original caster starts with matching UI and native mana");
    if (first_cost <= 0 || next_cost <= 0 ||
        ui->mana.current != native->CurrentMana) return;
    saved_mana = native->CurrentMana;
    saved_attributes = native->Attributes;
    /* Supply only the minimum test mana if the original caster is too low. */
    if (saved_mana < first_cost + next_cost) {
        ui->mana.current = (unsigned short)(first_cost + next_cost);
        native->CurrentMana = (int16_t)(first_cost + next_cost);
    }
    initial = native->CurrentMana;
    expect_true(M11_GameView_OpenSpellPanel(view) == 1 &&
                    M11_GameView_EnterRune(view, 0) == 1 &&
                    view->spellBuffer.runeCount == 1 &&
                    view->spellBuffer.runes[0] == 0x60u &&
                    ui->mana.current == initial - first_cost &&
                    native->CurrentMana == initial - first_cost &&
                    native->Incantation[0] == 0x60 &&
                    native->SymbolStep == 1 &&
                    (native->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_STATISTICS),
                "Amiga F0399 charges G0485 and mirrors mana, symbols and statistics");
    ui->mana.current = (unsigned short)(next_cost - 1);
    native->CurrentMana = (int16_t)(next_cost - 1);
    {
        CSB_V1_Champion before = *native;
        expect_true(M11_GameView_EnterRune(view, 1) == 0 &&
                        ui->mana.current == next_cost - 1 &&
                        memcmp(native, &before, sizeof(before)) == 0 &&
                        view->spellBuffer.runeCount == 1 && view->spellRuneRow == 1,
                    "Amiga F0399 rejects unaffordable rune without changing either owner");
    }
    ui->mana.current = (unsigned short)(initial - first_cost);
    native->CurrentMana = (int16_t)(initial - first_cost);
    expect_true(M11_GameView_EnterRune(view, 1) == 1 &&
                    ui->mana.current == initial - first_cost - next_cost &&
                    native->CurrentMana == initial - first_cost - next_cost &&
                    native->Incantation[1] == 0x67 && native->SymbolStep == 2,
                "Amiga F0399 charges G0485 times G0486 for the second rune");
    (void)M11_GameView_ClearSpell(view);
    {
        int expected = 1000;
        ui->mana.current = (unsigned short)expected;
        native->CurrentMana = (int16_t)expected;
        for (int step = 0; step < 5; ++step) {
            int row = step & 3;
            int cost = table->base_cost[row][0];
            if (row) cost = (cost * table->power_multiplier[0]) >> 3;
            expected -= cost;
            expect_true(M11_GameView_EnterRune(view, 0) == 1 &&
                            ui->mana.current == expected &&
                            native->CurrentMana == expected &&
                            native->SymbolStep == ((row + 1) & 3) &&
                            view->spellRuneRow == ((row + 1) & 3) &&
                            view->spellBuffer.runeCount == row + 1 &&
                            native->Incantation[row] == 0x60 + row * 6 &&
                            native->Incantation[row + 1] == 0,
                        "Amiga F0399 wraps after four symbols and starts a new paid sequence");
        }
    }
    (void)M11_GameView_ClearSpell(view);
    view->spellPanelOpen = 0;
    ui->mana.current = (unsigned short)saved_mana;
    native->CurrentMana = (int16_t)saved_mana;
    native->Attributes = saved_attributes;
}

static int amiga_f0410_text_contains(const M11_GameViewState *view,
                                      const char *needle)
{
    char text[DM1_V1_MESSAGE_AREA_ROW_COUNT * DM1_V1_MESSAGE_MAX_LENGTH + 1];
    size_t used = 0;
    for (int i = 0; i < DM1_V1_MESSAGE_AREA_ROW_COUNT; ++i) {
        const DM1_V1_MessageRow *row = dm1_v1_text_get_row(
            &view->dm1V1TextMessage, i);
        if (!row) continue;
        size_t n = strlen(row->text);
        if (n > sizeof(text) - used - 1) return 0;
        memcpy(text + used, row->text, n);
        used += n;
    }
    text[used] = 0;
    return strstr(text, needle) != NULL;
}

/* Real C03 party and G0487 torch record, with deterministic F0412 failure
 * inputs. F0408 keeps C009 open and clears only the current symbols. */
static void expect_amiga_f0410_failure_feedback(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_Champion *native;
    struct ChampionState_Compat *ui;
    CSB_V1_Champion saved;
    DM1_V1_TextMessageState saved_text;
    uint32_t saved_seed;
    int caster;
    if (!profile || !profile->runtime.party_state_valid ||
        !profile->atari_magic_spell_table.valid) {
        expect_true(0, "Amiga F0410 has original spell table and party");
        return;
    }
    caster = profile->runtime.magic_caster_index;
    if (caster < 0) caster = profile->runtime.leader_index;
    if (caster < 0 || caster >= profile->runtime.party_state.ChampionCount ||
        caster >= view->world.party.championCount || caster >= CHAMPION_MAX_PARTY) {
        expect_true(0, "Amiga F0410 has an original caster");
        return;
    }
    native = &profile->runtime.party_state.Champions[caster];
    ui = &view->world.party.champions[caster];
    saved = *native;
    saved_text = view->dm1V1TextMessage;
    saved_seed = profile->runtime.csbwin_random_seed;
    {
        const uint8_t runes[4] = {0x60, 0x69, 0, 0};
        const CSB_V1_MagicSpellPc34 *torch =
            csb_v1_magic_spell_lookup_pc34(&profile->atari_magic_spell_table, runes);
        expect_true(torch && torch->spell_id == 0x00690000u &&
                        torch->skill_required == 1 && torch->skill_kind == 16 &&
                        torch->descriptor == 0x3c53u,
                    "Amiga original G0487 identifies the Torch spell");
        if (!torch) return;
    }
    ui->mana.current = 1000;
    native->CurrentMana = 1000;
    dm1_v1_text_init(&view->dm1V1TextMessage);
    expect_true(M11_GameView_OpenSpellPanel(view) == 1 &&
                    M11_GameView_EnterRune(view, 0) == 1 &&
                    M11_GameView_CastSpell(view) == 1 &&
                    view->spellPanelOpen && view->spellBuffer.runeCount == 0 &&
                    view->spellRuneRow == 0 && native->Incantation[0] == 0 &&
                    native->SymbolStep == 0 &&
                    amiga_f0410_text_contains(view, "MUMBLES A MEANINGLESS SPELL."),
                "Amiga F0410 meaningless prints native message and clears symbols with C009 open");
    dm1_v1_text_init(&view->dm1V1TextMessage);
    native->SkillExperienceValid = 1;
    native->SkillExperience[16] = 0;
    native->SkillExperience[3] = 0;
    native->SkillTemporaryExperience[16] = 0;
    native->SkillTemporaryExperience[3] = 0;
    native->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] = 0;
    profile->runtime.csbwin_random_seed_valid = 1;
    profile->runtime.csbwin_random_seed = 0;
    {
        int a = M11_GameView_EnterRune(view, 0);
        int b = M11_GameView_EnterRune(view, 3);
        int c = M11_GameView_CastSpell(view);
        int text_ok = amiga_f0410_text_contains(view, "NEEDS MORE PRACTICE WITH THIS");
        int skill_ok = amiga_f0410_text_contains(view, "WIZARD");
        expect_true(a && b && c && view->spellPanelOpen &&
                    view->spellBuffer.runeCount == 0 && view->spellRuneRow == 0 &&
                    native->Incantation[0] == 0 && native->SymbolStep == 0 &&
                    text_ok && skill_ok && native->SkillExperience[16] > 0,
                "Amiga F0410 practice prints skill, awards XP and clears native symbols with C009 open");
    }
    *native = saved;
    ui->mana.current = (unsigned short)saved.CurrentMana;
    profile->runtime.csbwin_random_seed = saved_seed;
    view->dm1V1TextMessage = saved_text;
    (void)M11_GameView_ClearSpell(view);
    view->spellPanelOpen = 0;
}

/* Exercise the actual A35E G0487 Ku record through the M11 cast
 * dispatcher. F0412 must retain paid symbols on a missing hand flask. */
static void expect_amiga_f0412_potion_dispatch(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_Champion *native;
    CSB_V1_Champion saved;
    DM1_V1_TextMessageState saved_text;
    const uint8_t runes[4] = {0x60, 0x69, 0x70, 0x72};
    const CSB_V1_MagicSpellPc34 *spell;
    uint32_t saved_seed;
    int caster, saved_mana;
    if (!profile || !profile->runtime.party_state_valid) {
        expect_true(0, "Amiga potion dispatch has a native party");
        return;
    }
    caster = profile->runtime.magic_caster_index;
    if (caster < 0) caster = profile->runtime.leader_index;
    spell = csb_v1_magic_spell_lookup_pc34(&profile->atari_magic_spell_table, runes);
    if (!spell || spell->spell_id != 0x00697072u || spell->descriptor != 0x3c71u ||
        caster < 0 || caster >= profile->runtime.party_state.ChampionCount ||
        caster >= view->world.party.championCount || caster >= CHAMPION_MAX_PARTY) {
        expect_true(0, "Amiga potion dispatch has original Ku record and caster");
        return;
    }
    native = &profile->runtime.party_state.Champions[caster];
    saved = *native;
    saved_mana = view->world.party.champions[caster].mana.current;
    saved_text = view->dm1V1TextMessage;
    saved_seed = profile->runtime.csbwin_random_seed;
    native->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    native->Slots[CSB_V1_SLOT_READY_HAND] = THING_NONE;
    native->SkillExperienceValid = 1;
    native->SkillExperience[13] = 100000;
    native->SkillTemporaryExperience[13] = 0;
    native->CurrentMana = 1000;
    view->world.party.champions[caster].mana.current = 1000;
    profile->runtime.csbwin_random_seed_valid = 1;
    profile->runtime.csbwin_random_seed = 0;
    dm1_v1_text_init(&view->dm1V1TextMessage);
    expect_true(M11_GameView_OpenSpellPanel(view) == 1 &&
                    M11_GameView_EnterRune(view, 0) == 1 &&
                    M11_GameView_EnterRune(view, 3) == 1 &&
                    M11_GameView_EnterRune(view, 4) == 1 &&
                    M11_GameView_EnterRune(view, 0) == 1 &&
                    M11_GameView_CastSpell(view) == 1 &&
                    view->spellPanelOpen && view->spellBuffer.runeCount == 4 &&
                    native->Incantation[3] == 0x72 && native->SymbolStep == 0 &&
                    amiga_f0410_text_contains(view, "NEEDS AN EMPTY FLASK IN HAND FOR POTION."),
                "Amiga F0412 missing flask prints F0410 and retains paid symbols");
    (void)M11_GameView_ClearSpell(view);
    view->spellPanelOpen = 0;
    *native = saved;
    view->world.party.champions[caster].mana.current = (unsigned short)saved_mana;
    profile->runtime.csbwin_random_seed = saved_seed;
    view->dm1V1TextMessage = saved_text;
}

static void expect_amiga_f0349_empty_hand_route(M11_GameViewState *view,
                                                const char *label)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_AmigaGraphicsItem item;
    const uint8_t *graphics;
    const uint8_t *layout;
    size_t graphics_size;
    uint16_t type, parent;
    int16_t x, y;
    int zone_valid = 0;

    if (view) {
        graphics = view->assetLoader.csbAmigaData;
        graphics_size = view->assetLoader.csbAmigaDataSize > 0
            ? (size_t)view->assetLoader.csbAmigaDataSize : 0u;
        if (graphics && graphics_size > 0u &&
            csb_v1_amiga_graphics_item(graphics, graphics_size, 696u, &item) &&
            item.compressedByteCount == item.decompressedByteCount &&
            (size_t)item.dataOffset <= graphics_size &&
            (size_t)item.decompressedByteCount <=
                graphics_size - (size_t)item.dataOffset) {
            layout = graphics + item.dataOffset;
            zone_valid = amiga_layout_record(
                             layout, item.decompressedByteCount, 3u,
                             &type, &parent, &x, &y) &&
                         type == 9u && parent == 0u && x == 224 && y == 136 &&
                         amiga_layout_record(
                             layout, item.decompressedByteCount, 105u,
                             &type, &parent, &x, &y) &&
                         type == 9u && parent == 4u && x == 16 && y == 16 &&
                         amiga_layout_record(
                             layout, item.decompressedByteCount, 545u,
                             &type, &parent, &x, &y) &&
                         type == 1u && parent == 105u && x == 56 && y == 13;
        }
    }
    expect_true(zone_valid,
                "Amiga retail C696 resolves C545 to viewport x56,y13,16x16");
    expect_true(view && !view->inventoryPanelActive &&
                    M11_GameView_HandlePointerButton(
                        view, 10, 10, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && view->inventoryPanelActive,
                "Amiga native champion panel opens before C070 mouth input");
    /* F0347 already displays food/water for an empty action hand. F0349
     * returns immediately when that panel is current (PANEL.C:1788-1791). */
    expect_true(view && view->v1FoodWaterPanelActive &&
                    M11_GameView_HandlePointerButton(
                        view, 64, 54, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_IGNORED &&
                    view->v1FoodWaterPanelActive && !view->v1FoodCommandPending,
                "Amiga C545 preserves the already displayed food/water panel");
    expect_true(view && M11_GameView_HandlePointerButton(
                             view, 10, 10,
                             DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                         M11_GAME_INPUT_REDRAW &&
                    !view->inventoryPanelActive &&
                    !view->v1FoodWaterPanelActive,
                "Amiga closes C017 and clears the transient F0349 empty-hand page");
    if (profile && profile->runtime.party_state_valid &&
        profile->runtime.dungeon_handle && view && !view->inventoryPanelActive) {
        CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
        const int owner = profile->runtime.leader_index;
        int scroll = THING_NONE;
        for (int i = 0; i < dungeon->thing_type_counts[THING_TYPE_SCROLL]; ++i) {
            const uint16_t candidate = (uint16_t)((THING_TYPE_SCROLL << 10) | i);
            int kind = -1;
            if (csb_v1_dungeon_get_thing_record(dungeon, candidate, &kind, NULL, NULL) &&
                kind == THING_TYPE_SCROLL) {
                scroll = candidate;
                break;
            }
        }
        if (scroll != THING_NONE && owner >= 0 &&
            owner < profile->runtime.party_state.ChampionCount) {
            uint16_t *slot = &profile->runtime.party_state.Champions[owner]
                                  .Slots[CSB_V1_SLOT_ACTION_HAND];
            const uint16_t saved_slot = *slot;
            /* F0347 selects the scroll panel for a real C07 in the action
             * hand. With the leader hand empty, C070 then selects F0345. */
            *slot = (uint16_t)scroll;
            expect_true(M11_GameView_ToggleInventoryPanel(view) == 1 &&
                            !view->v1FoodWaterPanelActive,
                        "Amiga C017 selects the original scroll panel before C545");
            expect_true(view->inventoryPanelActive &&
                            M11_GameView_HandlePointerButton(
                                view, 64, 54, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                                M11_GAME_INPUT_REDRAW &&
                            view->v1FoodWaterPanelActive && !view->v1FoodCommandPending,
                        label);
            if (view->inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(view);
            *slot = saved_slot;
        } else {
            printf("SKIP: Amiga C545 transition requires a native scroll and leader\n");
        }
    } else {
        expect_true(0, "Amiga C545 transition requires a live native party");
    }
}

/* ReDMCSB's Atari C232 carries independent mouth bounds. Exercise the exact
 * decoded rectangle after the original new-game route recruits its leader. */
static void expect_atari_f0349_empty_hand_route(M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile = view
        ? (const CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_CSBWinLayout0232 layout;
    int click_result = M11_GAME_INPUT_IGNORED;
    int center_x = -1;
    int center_y = -1;

    memset(&layout, 0, sizeof(layout));
    if (profile && profile->graphics_path[0] &&
        csb_v1_csbwin_layout_0232_read_graphics_dat(
            profile->graphics_path, &layout) && layout.valid) {
        center_x = (layout.mouth_box.x1 + layout.mouth_box.x2) / 2;
        center_y = 33 + (layout.mouth_box.y1 + layout.mouth_box.y2) / 2;
    }
    expect_true(view && view->inventoryPanelActive &&
                    view->dm1InventoryChampionOrdinal == 2 &&
                    M11_GameView_HandleInput(
                        view, M12_MENU_INPUT_CHAMPION_2_INVENTORY) ==
                        M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                "Atari closes the second inventory before testing C232 C070");
    expect_true(center_x >= 0 && center_y >= 0 && view &&
                    !view->inventoryPanelActive &&
                    M11_GameView_HandleInput(
                        view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                        M11_GAME_INPUT_REDRAW && view->inventoryPanelActive,
                "Atari C232 route opens C017 for the recruited leader");
    /* F0347 already displays food/water for an empty action hand.
     * F0349:1788-1791 returns immediately for that panel content. */
    expect_true(view && view->v1FoodWaterPanelActive &&
                    !view->v1FoodCommandPending,
                "Atari C232 opens with the source food/water panel");
    if (center_x >= 0 && center_y >= 0 && view && view->inventoryPanelActive) {
        click_result = M11_GameView_HandlePointerButton(
            view, center_x, center_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    }
    expect_true(center_x >= 0 && center_y >= 0 &&
                    click_result == M11_GAME_INPUT_IGNORED &&
                    view->inventoryPanelActive && view->v1FoodWaterPanelActive &&
                    !view->v1FoodCommandPending,
                "Atari C232 mouth preserves the already displayed food/water panel");
    expect_true(view && M11_GameView_HandleInput(
                             view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                         M11_GAME_INPUT_REDRAW &&
                    !view->inventoryPanelActive &&
                    !view->v1FoodWaterPanelActive,
                "Atari closes C017 and clears the transient F0349 empty-hand page");
    if (profile && profile->runtime.party_state_valid &&
        profile->runtime.dungeon_handle && view && !view->inventoryPanelActive &&
        center_x >= 0 && center_y >= 0) {
        CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
        const int owner = profile->runtime.leader_index;
        int scroll = THING_NONE;
        for (int i = 0; i < dungeon->thing_type_counts[THING_TYPE_SCROLL]; ++i) {
            const uint16_t candidate = (uint16_t)((THING_TYPE_SCROLL << 10) | i);
            int kind = -1;
            if (csb_v1_dungeon_get_thing_record(dungeon, candidate, &kind, NULL, NULL) &&
                kind == THING_TYPE_SCROLL) {
                scroll = candidate;
                break;
            }
        }
        if (scroll != THING_NONE && owner >= 0 &&
            owner < profile->runtime.party_state.ChampionCount) {
            uint16_t *slot = &((CSB_V1_BootProfile *)profile)->runtime.party_state
                                  .Champions[owner].Slots[CSB_V1_SLOT_ACTION_HAND];
            const uint16_t saved_slot = *slot;
            /* F0347 selects the scroll panel for a native C07. F0349 then
             * changes it to food/water when the leader hand is empty. */
            *slot = (uint16_t)scroll;
            expect_true(M11_GameView_ToggleInventoryPanel(view) == 1 &&
                            !view->v1FoodWaterPanelActive,
                        "Atari C017 selects the original scroll panel before C070");
            expect_true(view->inventoryPanelActive &&
                            M11_GameView_HandlePointerButton(view, center_x, center_y,
                                DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                            view->v1FoodWaterPanelActive && !view->v1FoodCommandPending,
                        "Atari C070 switches the scroll panel to food/water");
            if (view->inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(view);
            *slot = saved_slot;
        } else {
            printf("SKIP: Atari C070 transition requires a native scroll and leader\n");
        }
    }
}

/* A31's supplied Utility dungeon has no open pit cells, so exercise the
 * original F0104/F0105 source-selection path by opening one corridor cell
 * only in the in-memory test dungeon. Compare visible pixels with the native
 * graphic and C696 zone selected by ReDMCSB for each requested viewport cell. */
static void expect_amiga_f0104_original_pit_material(
    M11_GameViewState *view, int depth, int side, int graphic_index,
    int zone_index,
    const char *label)
{
    CSB_V1_BootProfile *profile;
    CSB_V1_DungeonData *dungeon;
    const M11_AssetSlot *pit_graphic;
    AmigaPitGraphicProbe graphic_probe;
    CSB_V1_ViewportRuntimeDrawerBinding binding;
    CSB_V1_ViewportRuntimeDrawCounts draw_counts;
    unsigned char framebuffer[320 * 200];
    unsigned char corridor_frame[320 * 200];
    unsigned char production_corridor_frame[320 * 200];
    unsigned char production_pit_frame[320 * 200];
    unsigned char *graphics_data = NULL;
    size_t graphics_size = 0u;
    int old_level, old_x, old_y, old_direction;
    int old_view_level, old_view_x, old_view_y, old_view_direction;
    int target_level = -1;
    int party_x = -1, party_y = -1, party_direction = -1;
    size_t target_offset = 0u;
    uint8_t original_square = 0u;
    int original_floor_ornament_count = -1;
    int original_random_floor_ornament_count = -1;
    int invisible = graphic_index >= 58 && graphic_index <= 63;
    int corridor_ok = 0;
    int pit_ok = 0;
    int source_x = -1, source_y = -1;
    int screen_x = -1, screen_y = -1;
    unsigned int opaque_pixels = 0u;
    unsigned int changed_source_pixels = 0u;
    unsigned int corridor_graphic_requests = 0u;
    unsigned int production_source_pixels = 0u;
    char production_label[192];
    char material_label[192];

    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !(dungeon = profile->runtime.dungeon_handle) ||
        dungeon->square_bytes != 1) {
        expect_true(0, label);
        return;
    }
    (void)snprintf(material_label, sizeof(material_label),
        "%s: exposes original %s Amiga floor-pit pixels at C696",
        label, side > 0 ? "flipped" : "native");
    (void)snprintf(production_label, sizeof(production_label),
        "%s: M11 production callback draws Amiga graphic %d at C%d",
        label, graphic_index, zone_index);
    pit_graphic = M11_AssetLoader_Load(&view->assetLoader,
                                       (unsigned int)graphic_index);
    old_level = profile->runtime.current_level;
    old_x = profile->runtime.party_x;
    old_y = profile->runtime.party_y;
    old_direction = profile->runtime.party_dir;
    old_view_level = view->world.party.mapIndex;
    old_view_x = view->world.party.mapX;
    old_view_y = view->world.party.mapY;
    old_view_direction = view->world.party.direction;
    for (int level = 0; level < dungeon->level_count && target_level < 0;
         ++level) {
        for (int pit_y = 0; pit_y < dungeon->level_heights[level] &&
                             target_level < 0; ++pit_y) {
            for (int pit_x = 0; pit_x < dungeon->level_widths[level] &&
                                 target_level < 0; ++pit_x) {
                if (csb_v1_dungeon_get_square_type(
                        dungeon, level, pit_x, pit_y) != 1) continue;
                for (int direction = 0; direction < 4 && target_level < 0;
                     ++direction) {
                    for (int view_y = 0;
                         view_y < dungeon->level_heights[level] &&
                             target_level < 0; ++view_y) {
                        for (int view_x = 0;
                             view_x < dungeon->level_widths[level]; ++view_x) {
                            int relative_x, relative_y;
                            int left_wall_x, left_wall_y;
                            if (csb_v1_dungeon_get_square_type(
                                    dungeon, level, view_x, view_y) != 1 ||
                                csb_v1_dungeon_f0150_get_relative_location_pc34(
                                    direction, depth, side, view_x, view_y,
                                    &relative_x, &relative_y) != 0 ||
                                relative_x != pit_x || relative_y != pit_y) {
                                continue;
                            }
                            /* A nearer side cell can cover the far pit zone.
                             * Pick a candidate with an open adjacent square. */
                            if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                                    direction, depth,
                                    side < 0 ? side + 1
                                             : (side > 0 ? side - 1 : 0),
                                    view_x, view_y,
                                    &left_wall_x, &left_wall_y) != 0 ||
                                csb_v1_dungeon_get_square_type(
                                    dungeon, level, left_wall_x,
                                    left_wall_y) == 0) continue;
                            /* So can the D2 wall in front of an outermost cell. */
                            if ((side == 2 || side == -2) &&
                                (csb_v1_dungeon_f0150_get_relative_location_pc34(
                                     direction, depth - 1, side / 2,
                                     view_x, view_y,
                                     &left_wall_x, &left_wall_y) != 0 ||
                                 csb_v1_dungeon_get_square_type(
                                     dungeon, level, left_wall_x,
                                     left_wall_y) != 1)) continue;
                            target_level = level;
                            party_x = view_x;
                            party_y = view_y;
                            party_direction = direction;
                            target_offset = (size_t)dungeon->level_offsets[level] +
                                (size_t)pit_x *
                                    (size_t)dungeon->level_heights[level] +
                                (size_t)pit_y;
                            original_square = dungeon->raw_data[target_offset];
                            break;
                        }
                    }
                }
            }
        }
    }
    if (target_level >= 0 && pit_graphic && pit_graphic->loaded &&
        pit_graphic->pixels && pit_graphic->width > 0u &&
        pit_graphic->height > 0u) {
        profile->runtime.current_level = target_level;
        profile->runtime.party_x = party_x;
        profile->runtime.party_y = party_y;
        profile->runtime.party_dir = party_direction;
        view->world.party.mapIndex = target_level;
        view->world.party.mapX = party_x;
        view->world.party.mapY = party_y;
        view->world.party.direction = party_direction;
        csb_v1_dungeon_set_current(dungeon);
        csb_v1_dungeon_set_current_level(target_level);
        /* Capture the production M11 frame before changing this corridor to
         * a pit. The same pose is drawn again below through its authenticated
         * Amiga provider, checking the actual depth/visibility selection. */
        memset(production_corridor_frame, 0,
               sizeof(production_corridor_frame));
        M11_GameView_Draw(view, production_corridor_frame, 320, 200);
        if (profile->graphics_path[0]) {
            (void)asset_read_path_alloc(profile->graphics_path,
                                        &graphics_data, &graphics_size);
        }
        memset(&graphic_probe, 0, sizeof(graphic_probe));
        graphic_probe.view = view;
        graphic_probe.graphics_data = graphics_data;
        graphic_probe.graphics_size = graphics_size;
        memset(&binding, 0, sizeof(binding));
        binding.real_graphics_session = 1;
        binding.graphic_provider_callback =
            provide_original_amiga_viewport_graphic;
        binding.graphic_provider_user_data = &graphic_probe;
        binding.floor_pit_geometry_callback =
            provide_original_amiga_f0104_pit_geometry;
        binding.floor_pit_geometry_user_data = &graphic_probe;
        memset(framebuffer, 0, sizeof(framebuffer));
        memset(&draw_counts, 0, sizeof(draw_counts));
        corridor_ok = csb_v1_boot_render_viewport_frame_pc34(
            profile, framebuffer, 320, 200, &binding, &draw_counts);
        corridor_graphic_requests =
            graphic_probe.graphic_requests[graphic_index];
        memcpy(corridor_frame, framebuffer, sizeof(corridor_frame));
        original_random_floor_ornament_count =
            dungeon->map_random_floor_ornament_count[target_level];
        original_floor_ornament_count =
            dungeon->map_floor_ornament_count[target_level];
        /* Isolate F0104/F0105 from the later F0108 floor-ornament overlay. */
        dungeon->map_floor_ornament_count[target_level] = 0;
        dungeon->map_random_floor_ornament_count[target_level] = 0;
        dungeon->raw_data[target_offset] = (uint8_t)(0x48u |
            (invisible ? 0x04u : 0u)); /* open pit, optionally invisible */
        memset(production_pit_frame, 0, sizeof(production_pit_frame));
        M11_GameView_Draw(view, production_pit_frame, 320, 200);
        {
            const unsigned int route_bit =
                (unsigned int)(graphic_index - 49) * 14u +
                (unsigned int)(zone_index - 850);
            const uint32_t route_mask = UINT32_C(1) << (route_bit % 32u);
            expect_true(
                (view->csbState.runtime_amiga_floor_pit_requested[
                    route_bit / 32u] & route_mask) != 0u,
                "M11 Amiga F0128 requests the exact source floor-pit route");
            expect_true(
                (view->csbState.runtime_amiga_floor_pit_accepted[
                    route_bit / 32u] & route_mask) != 0u,
                "M11 Amiga F0128 accepts the exact C696 floor-pit geometry");
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        memset(&draw_counts, 0, sizeof(draw_counts));
        pit_ok = csb_v1_boot_render_viewport_frame_pc34(
            profile, framebuffer, 320, 200, &binding, &draw_counts);
        if (graphics_data &&
            amiga_a31_c696_pit_position(graphics_data, graphics_size,
                zone_index, (int)pit_graphic->width,
                (int)pit_graphic->height,
                &source_x, &source_y, &screen_x, &screen_y) &&
            source_x < 224 && source_y < 136 &&
            source_x + (int)pit_graphic->width > 0 &&
            source_y + (int)pit_graphic->height > 0) {
            unsigned int source_y_pixel;
            for (source_y_pixel = 0u;
                 source_y_pixel < pit_graphic->height;
                 ++source_y_pixel) {
                const int destination_y = source_y +
                    (int)source_y_pixel;
                unsigned int source_x_pixel;
                if (destination_y < 0 || destination_y >= 136) continue;
                for (source_x_pixel = 0u;
                     source_x_pixel < pit_graphic->width;
                     ++source_x_pixel) {
                    const int destination_x = source_x +
                        (int)source_x_pixel;
                    const unsigned int expected_source_x = side > 0
                        ? pit_graphic->width - 1u - source_x_pixel
                        : source_x_pixel;
                    const unsigned char source_pixel = pit_graphic->pixels[
                        (size_t)source_y_pixel * pit_graphic->width +
                        expected_source_x];
                    size_t destination;
                    if (destination_x < 0 || destination_x >= 224) continue;
                    destination = (size_t)(screen_y + destination_y) * 320u +
                        (size_t)(screen_x + destination_x);
                    if (source_pixel == 10u) continue; /* F0104 transparent */
                    ++opaque_pixels;
                    if (framebuffer[destination] !=
                        corridor_frame[destination]) {
                        if (framebuffer[destination] == source_pixel)
                            ++changed_source_pixels;
                    }
                    if (production_pit_frame[destination] !=
                        production_corridor_frame[destination]) {
                        if ((production_pit_frame[destination] & 15u) == source_pixel)
                            ++production_source_pixels;
                    }
                }
            }
        }
        dungeon->raw_data[target_offset] = original_square;
        dungeon->map_floor_ornament_count[target_level] =
            original_floor_ornament_count;
        dungeon->map_random_floor_ornament_count[target_level] =
            original_random_floor_ornament_count;
    }
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_direction;
    view->world.party.mapIndex = old_view_level;
    view->world.party.mapX = old_view_x;
    view->world.party.mapY = old_view_y;
    view->world.party.direction = old_view_direction;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(old_level);
    expect_true(target_level >= 0 && corridor_ok && pit_ok && pit_graphic &&
                    pit_graphic->loaded && pit_graphic->pixels &&
                    graphic_probe.graphic_requests[graphic_index] >
                        corridor_graphic_requests,
                label);
    expect_true(opaque_pixels > 0u &&
                    (changed_source_pixels > 0u ||
                     (depth == 3 && side == 1)) &&
                    graphic_probe.geometry_accepted > 0u &&
                    graphic_probe.geometry_accepted ==
                        graphic_probe.geometry_requests,
                material_label);
    /* C863 falls beneath the Atari movement panel in this M11 pose. Its
     * exact C696 pixels and callback geometry are asserted above through the
     * same production viewport core; this final panel pass cannot provide an
     * independent M11 framebuffer pixel receipt for that occluded aperture. */
    if (!(depth == 0 && side == 1)) {
        expect_true(production_source_pixels > 0u, production_label);
    }
    free(graphics_data);
}

static void expect_amiga_floor_pit_matrix(M11_GameViewState *view,
                                          const char *edition)
{
    static const struct {
        int depth;
        int side;
        int graphic;
        int zone;
    } routes[] = {
        { 3, -2, 49, 850 }, { 3,  2, 49, 851 },
        { 3, -1, 50, 852 }, { 3,  1, 50, 854 },
        { 3,  0, 51, 853 },
        { 2, -1, 52, 855 }, { 2,  0, 53, 856 }, { 2,  1, 52, 857 },
        { 2, -1, 58, 855 }, { 2,  0, 59, 856 }, { 2,  1, 58, 857 },
        { 1, -1, 54, 858 }, { 1,  0, 55, 859 }, { 1,  1, 54, 860 },
        { 1, -1, 60, 858 }, { 1,  0, 61, 859 }, { 1,  1, 60, 860 },
        { 0, -1, 56, 861 }, { 0,  0, 57, 862 }, { 0,  1, 56, 863 },
        { 0, -1, 62, 861 }, { 0,  0, 63, 862 }, { 0,  1, 62, 863 }
    };
    size_t index;
    for (index = 0u; index < sizeof(routes) / sizeof(routes[0]); ++index) {
        char label[192];
        const char *orientation = routes[index].side > 0 ? "flipped" : "native";
        const char *visibility = routes[index].graphic >= 58
            ? "invisible" : "visible";
        (void)snprintf(label, sizeof(label),
            "%s F0128 draws %s %s Amiga graphic %d through C%d at D%d side %d",
            edition, visibility, orientation, routes[index].graphic,
            routes[index].zone, routes[index].depth, routes[index].side);
        expect_amiga_f0104_original_pit_material(
            view, routes[index].depth, routes[index].side,
            routes[index].graphic, routes[index].zone, label);
    }
}

/* ReDMCSB PANEL.C F0347 expands C017 into the 224x136 viewport rectangle
 * when the inventory command is active.  Amiga C03 has no PC34 terminal
 * session, so this must come directly from its own big-endian GRAPHICS.DAT. */
/* Exercise the actual native F0351 compositor with original ADF graphics.
 * Synthetic champion values isolate the text path; original C700, M653 and
 * C696 remain the pixel and language authorities. */
static void expect_amiga_language_statistics(M11_GameViewState *view)
{
    static const unsigned int text_indices[] = {700u, 737u, 747u};
    static const char *const names[] = {"STRENGTH", "FORCE", "STAERKE"};
    CSB_V1_BootProfile *profile;
    CSB_V1_Champion old_champion;
    struct ChampionState_Compat old_mirror;
    uint8_t *graphics = NULL, font[768], text[4096], framebuffer[320 * 200];
    char old_text[4096];
    uint16_t old_offsets[256];
    size_t graphics_size = 0u, size = 0u;
    unsigned int old_count;
    int old_count_native, old_valid, old_active, old_mirror_count, old_ordinal;
    int old_inventory, old_eye, old_stats, old_hand_present;
    unsigned short old_hand;
    uint8_t old_language;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !asset_read_path_alloc(profile->graphics_path, &graphics, &graphics_size) ||
        !graphics || csb_v1_graphics_decode_raw_entry_pc34(graphics, graphics_size,
            695u, font, sizeof(font), &size) != 0 || size != sizeof(font)) {
        free(graphics);
        expect_true(0, "Amiga F0351 loads the native M653 font");
        return;
    }
    expect_true(view->originalFontAvailable &&
        M11_Font_ResolvedGraphicIndex(&view->originalFont) == 695 &&
        view->csbAmigaF0351TextOriginsValid &&
        view->csbAmigaF0351TextOrigins[0] == 108 &&
        view->csbAmigaF0351TextOrigins[1] == 58 &&
        view->csbAmigaF0351TextOrigins[2] == 174 &&
        view->csbAmigaF0351TextOrigins[3] == 86,
        "Amiga boot binds native M653 and F0351 geometry once");
    old_champion = profile->runtime.party_state.Champions[0];
    old_mirror = view->world.party.champions[0];
    old_count_native = profile->runtime.party_state.ChampionCount;
    old_valid = profile->runtime.party_state_valid;
    old_count = profile->runtime.language_text_count;
    memcpy(old_text, profile->runtime.language_text_bytes, sizeof(old_text));
    memcpy(old_offsets, profile->runtime.language_text_offsets, sizeof(old_offsets));
    old_language = profile->amiga_language_index;
    old_active = view->world.party.activeChampionIndex;
    old_mirror_count = view->world.party.championCount;
    old_ordinal = view->dm1InventoryChampionOrdinal;
    old_inventory = view->inventoryPanelActive;
    old_eye = view->v1EyePressActive;
    old_stats = view->v1ChampionStatsPanelActive;
    old_hand_present = view->leaderHandObjectPresent;
    old_hand = view->leaderHandThing;
    memset(&profile->runtime.party_state.Champions[0], 0,
           sizeof(profile->runtime.party_state.Champions[0]));
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state_valid = 1;
    {
        CSB_V1_Champion *champ = &profile->runtime.party_state.Champions[0];
        champ->CurrentHealth = 100;
        champ->SkillExperienceValid = 1;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) champ->Slots[i] = THING_NONE;
        for (int i = 0; i < 4; ++i) champ->SkillExperience[i] = 500u;
        for (int i = 0; i < 6; ++i) {
            champ->Statistics[i][CSB_V1_STAT_CUR] = 30;
            champ->Statistics[i][CSB_V1_STAT_MAX] = 30;
        }
    }
    view->world.party.champions[0].present = 1;
    view->world.party.activeChampionIndex = 0;
    view->world.party.championCount = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->inventoryPanelActive = 1;
    view->v1EyePressActive = 1;
    view->v1ChampionStatsPanelActive = 1;
    view->leaderHandObjectPresent = 0;
    view->leaderHandThing = THING_NONE;
    {
    const int english_only = profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
                             profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN;
    for (unsigned int language = 0; language < (english_only ? 1u : 3u); ++language) {
        int matches = 0;
        int loaded = english_only ||
            (csb_v1_graphics_decode_raw_entry_pc34(
                graphics, graphics_size, text_indices[language], text, sizeof(text),
                &size) == 0 &&
             csb_v1_runtime_load_language_texts_c700(&profile->runtime, text, size));
        profile->amiga_language_index = (uint8_t)language;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        if (loaded && (english_only || !strcmp(csb_v1_runtime_language_text_c700(&profile->runtime, 42),
                              names[language]))) {
            M11_GameView_Draw(view, framebuffer, 320, 200);
            /* C557=(108,58), F0644 baseline-4, viewport screen Y=33.
             * Check the actual first statistic's native glyph pixels at
             * C557/C559 row 0 without relying on M11's glyph painter. */
            matches = 1;
            for (size_t c = 0; names[language][c]; ++c) {
                unsigned int ch = (unsigned char)names[language][c];
                for (int y = 0; y < 6; ++y) for (int x = 0; x < 6; ++x) {
                    unsigned int bit = ch * 8u + 3u + (unsigned int)x;
                    unsigned int pixel = (font[y * 128u + bit / 8u] >>
                                          (7u - bit % 8u)) & 1u;
                    if ((framebuffer[(115 + y) * 320 + 108 + (int)c * 6 + x] & 15u)
                        != (pixel ? 13u : 12u)) matches = 0;
                }
            }
            if (english_only) {
                static const char *const ranks[15] = {
                    "NEOPHYTE", "NOVICE", "APPRENTICE", "JOURNEYMAN", "CRAFTSMAN",
                    "ARTISAN", "ADEPT", "EXPERT", "` MASTER", "a MASTER",
                    "b MASTER", "c MASTER", "d MASTER", "e MASTER", "ARCHMASTER"
                };
                char line[40];
                int level = csb_v1_runtime_get_champion_skill_level(
                    &profile->runtime, 0, 0x8000);
                int rank_matches = level >= 2 && level <= 16;
                if (rank_matches) {
                    unsigned int fg = profile->runtime.skill_recently_upgraded[0][0]
                                          ? 7u : 13u;
                    /* LANGUAGE.C F0758 returns the unpadded C700 rank.
                     * PANEL.C F0351 appends exactly one space and the skill. */
                    (void)snprintf(line, sizeof(line), "%s FIGHTER", ranks[level - 2]);
                    for (size_t c = 0; line[c]; ++c)
                        for (int y = 0; y < 6; ++y) for (int x = 0; x < 6; ++x) {
                            unsigned int bit = (unsigned char)line[c] * 8u + 3u + (unsigned)x;
                            unsigned int ink = (font[y * 128u + bit / 8u] >>
                                                (7u - bit % 8u)) & 1u;
                            if ((framebuffer[(87 + y) * 320 + 108 + (int)c * 6 + x] & 15u)
                                != (ink ? fg : 12u)) rank_matches = 0;
                        }
                }
                expect_true(rank_matches, "Amiga English F0351 uses unpadded C700 ranks");
            }
        }
        expect_true(matches, "Amiga F0351 draws the selected C700 statistic label with M653");
    }
    }
    /* F0290/F0292 use the same native font and C696, but the
     * values remain visible outside the eye's C020 statistics panel. */
    {
        CSB_V1_Champion *champ = &profile->runtime.party_state.Champions[0];
        static const char *const values[] = {"100/150", "120/200", " 30/ 40"};
        int x, y, matches = view->csbAmigaLayout696 != NULL;
        champ->CurrentHealth = 100; champ->MaximumHealth = 150;
        champ->CurrentStamina = 1200; champ->MaximumStamina = 2000;
        champ->CurrentMana = 30; champ->MaximumMana = 40;
        snprintf(champ->Name, sizeof(champ->Name), "TEST");
        snprintf(champ->Title, sizeof(champ->Title), "THE BRAVE");
        view->v1EyePressActive = 0;
        view->v1ChampionStatsPanelActive = 0;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(view, framebuffer, 320, 200);
        for (int i = 0; i < 3; ++i) {
            if (!csb_v1_media720_f0290_value_origin(view->csbAmigaLayout696,
                    view->csbAmigaLayout696Size, 1, i, &x, &y)) {
                matches = 0; continue;
            }
            for (int c = 0; values[i][c]; ++c)
                for (int row = 0; row < 6; ++row)
                    for (int col = 0; col < 6; ++col) {
                        unsigned int bit = (unsigned char)values[i][c] * 8u + 3u + col;
                        unsigned int pixel = (font[row * 128u + bit / 8u] >>
                                              (7u - bit % 8u)) & 1u;
                        if ((framebuffer[(33 + y + row) * 320 + x + c * 6 + col] & 15u)
                            != (pixel ? 13u : 12u)) matches = 0;
                    }
        }
        expect_true(matches, "Amiga F0290 draws native health, stamina and mana values");
        matches = csb_v1_media720_f0292_identity_origin(view->csbAmigaLayout696,
            view->csbAmigaLayout696Size, 1, strlen("TEST THE BRAVE"), &x, &y);
        if (matches) for (int c = 0; "TEST THE BRAVE"[c]; ++c)
            for (int row = 0; row < 6; ++row)
                for (int col = 0; col < 6; ++col) {
                    unsigned int bit = (unsigned char)"TEST THE BRAVE"[c] * 8u + 3u + col;
                    unsigned int pixel = (font[row * 128u + bit / 8u] >>
                                          (7u - bit % 8u)) & 1u;
                    if ((framebuffer[(33 + y + row) * 320 + x + c * 6 + col] & 15u)
                        != (pixel ? CSB_ChampionPanel_NameColor(0, profile->runtime.leader_index) : 12u))
                        matches = 0;
                }
        expect_true(matches, "Amiga F0292 draws the selected champion's native name and title");
    }
    profile->runtime.party_state.Champions[0] = old_champion;
    profile->runtime.party_state.ChampionCount = old_count_native;
    profile->runtime.party_state_valid = old_valid;
    profile->runtime.language_text_count = old_count;
    memcpy(profile->runtime.language_text_bytes, old_text, sizeof(old_text));
    memcpy(profile->runtime.language_text_offsets, old_offsets, sizeof(old_offsets));
    profile->amiga_language_index = old_language;
    view->world.party.champions[0] = old_mirror;
    view->world.party.activeChampionIndex = old_active;
    view->world.party.championCount = old_mirror_count;
    view->dm1InventoryChampionOrdinal = old_ordinal;
    view->inventoryPanelActive = old_inventory;
    view->v1EyePressActive = old_eye;
    view->v1ChampionStatsPanelActive = old_stats;
    view->leaderHandObjectPresent = old_hand_present;
    view->leaderHandThing = old_hand;
    free(graphics);
}

/* F0648 uses the bottom-left (type 4) or bottom-right (type 3)
 * anchor. The source font is six pixels wide per character and six
 * pixels high (TEXT.C F0645, COORD.C G2083/G2087). */
typedef struct AmigaC017TextRect {
    int left, right, top, bottom;
} AmigaC017TextRect;

static int amiga_c017_text_rect(const uint8_t *layout, size_t size,
                                unsigned zone, size_t length, AmigaC017TextRect *rect)
{
    uint16_t type, parent;
    int16_t x, y;
    int left, right;
    if (!length || length > 40u ||
        !amiga_layout_record(layout, size, zone, &type, &parent, &x, &y) ||
        parent != 4u || (type != 3u && type != 4u)) return -1;
    if (type == 3u) {
        right = x;
        left = right - (int)(6u * length - 1u) + 1;
    } else {
        left = x;
        right = left + (int)(6u * length - 1u) - 1;
    }
    rect->left = left;
    rect->right = right;
    rect->top = y - 5;
    rect->bottom = y;
    return 1;
}

/* F0347/F0345 and F0291/F0292 draw over C017. Resolve the native
 * C101 panel and C507..C536 slot rectangles from C696 independently of
 * the renderer. Compare the remaining C017 pixels without discarding the
 * entire viewport or relying on a host-generated image. */
static int amiga_c017_background_matches(const M11_GameViewState *view,
                                         const unsigned char *frame,
                                         const M11_AssetSlot *c017)
{
    CSB_V1_AmigaGraphicsItem item;
    const uint8_t *graphics, *layout;
    size_t graphics_size, layout_size;
    uint16_t type, parent;
    int16_t x, y, panel_cx, panel_cy, panel_w, panel_h;
    int slot_x[30], slot_y[30], panel_x, panel_y, compared = 0;
    const CSB_V1_BootProfile *profile;
    size_t text_lengths[9];
    AmigaC017TextRect text_rects[9];
    static const unsigned text_zones[9] = {547, 548, 549, 550, 551, 552, 553, 554, 555};
    if (!view || !frame || !c017 || !c017->loaded || !c017->pixels ||
        c017->width != 224u || c017->height != 136u ||
        !(graphics = view->assetLoader.csbAmigaData) ||
        view->assetLoader.csbAmigaDataSize <= 0) return 0;
    graphics_size = (size_t)view->assetLoader.csbAmigaDataSize;
    if (!csb_v1_amiga_graphics_item(graphics, graphics_size, 696u, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        (size_t)item.dataOffset > graphics_size ||
        (size_t)item.decompressedByteCount > graphics_size - item.dataOffset)
        return 0;
    layout = graphics + item.dataOffset;
    layout_size = item.decompressedByteCount;
    profile = (const CSB_V1_BootProfile *)view->csbBootProfile;
    if (!profile || !profile->runtime.party_state_valid ||
        view->dm1InventoryChampionOrdinal <= 0 ||
        view->dm1InventoryChampionOrdinal > profile->runtime.party_state.ChampionCount)
        return 0;
    {
        const CSB_V1_Champion *champ =
            &profile->runtime.party_state.Champions[view->dm1InventoryChampionOrdinal - 1];
        const int english = profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
                            profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN;
        static const char *const labels[] = {"HEALTH", "STAMINA", "MANA"};
        for (unsigned i = 0; i < 3; ++i) {
            const char *label = english ? labels[i] :
                csb_v1_runtime_language_text_c700(&profile->runtime, 48u + i);
            if (!label || !*label) return 0;
            text_lengths[i] = strlen(label);
            text_lengths[3u + i] = 7u; /* F0289: three digits, slash, three digits */
        }
        text_lengths[6] = strlen(champ->Name) + strlen(champ->Title) +
            (champ->Title[0] != ',' && champ->Title[0] != ';' &&
             champ->Title[0] != '-' ? 1u : 0u);
        {
            const char *load = english ? "LOAD " :
                csb_v1_runtime_language_text_c700(&profile->runtime, 36u);
            if (!load || !*load) return 0;
            text_lengths[7] = strlen(load);
        }
        /* CHAMDRAW.C F0292 formats load, decimal separator, maximum
         * and unit here. Allow at most 16 characters for the localized
         * numeric field, leaving the rest of the backdrop checked. */
        text_lengths[8] = 16u;
    }
    if (!amiga_layout_record(layout, layout_size, 3u, &type, &parent, &x, &y) ||
        type != 9u || parent != 0u || x != 224 || y != 136 ||
        !amiga_layout_record(layout, layout_size, 4u, &type, &parent, &x, &y) ||
        type != 1u || parent != 3u || x != 0 || y != 0 ||
        !amiga_layout_record(layout, layout_size, 100u, &type, &parent,
                             &panel_w, &panel_h) ||
        type != 9u || parent != 4u || panel_w != 144 || panel_h != 73 ||
        !amiga_layout_record(layout, layout_size, 101u, &type, &parent,
                             &panel_cx, &panel_cy) || type != 0u || parent != 100u ||
        !amiga_layout_record(layout, layout_size, 105u, &type, &parent, &x, &y) ||
        type != 9u || parent != 4u || x != 16 || y != 16) return 0;
    panel_x = panel_cx - ((panel_w + 1) >> 1);
    panel_y = panel_cy - ((panel_h + 1) >> 1);
    if (panel_x < 0 || panel_y < 0 || panel_x + panel_w > 224 ||
        panel_y + panel_h > 136) return 0;
    for (int i = 0; i < 30; ++i) {
        if (!amiga_layout_record(layout, layout_size, 507u + (unsigned)i,
                                 &type, &parent, &x, &y) ||
            type != 1u || parent != 105u || x < 0 || y < 0 ||
            x + 16 > 224 || y + 16 > 136) return 0;
        slot_x[i] = x;
        slot_y[i] = y;
    }
    /* Resolve text zones once, then use their source anchors for masking. */
    for (unsigned i = 0; i < 9; ++i) {
        if (amiga_c017_text_rect(layout, layout_size, text_zones[i],
                                text_lengths[i], &text_rects[i]) != 1) return 0;
    }
    for (int row = 0; row < 136; ++row) {
        for (int col = 0; col < 224; ++col) {
            int covered = col >= panel_x && col < panel_x + panel_w &&
                          row >= panel_y && row < panel_y + panel_h;
            for (int i = 0; i < 30 && !covered; ++i) {
                /* F0291's first six slot borders extend one pixel. */
                const int margin = i < 6 ? 1 : 0;
                covered = col >= slot_x[i] - margin &&
                          col < slot_x[i] + 16 + margin &&
                          row >= slot_y[i] - margin &&
                          row < slot_y[i] + 16 + margin;
            }
            for (unsigned i = 0; i < 9 && !covered; ++i) {
                /* Text is drawn over the backdrop by F0347/F0292. */
                covered = col >= text_rects[i].left && col <= text_rects[i].right &&
                          row >= text_rects[i].top && row <= text_rects[i].bottom;
            }
            if (covered) continue;
            ++compared;
            if ((frame[(row + 33) * 320 + col] & 15u) !=
                c017->pixels[row * 224 + col]) return 0;
        }
    }
    /* Reject a corrupt layout that masks nearly the whole source image. */
    return compared >= 8000;
}

static void expect_amiga_c017_inventory_source_frame(M11_GameViewState *view,
                                                      const char *label)
{
    unsigned char framebuffer[320 * 200];
    const M11_AssetSlot *c017;

    expect_true(M11_GameView_ToggleInventoryPanel(view) == 1,
                "Amiga inventory command opens C017 source surface");
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    c017 = M11_AssetLoader_Load(&view->assetLoader, 17u);
    expect_true(c017 && c017->loaded && c017->pixels &&
                    c017->width == 224u && c017->height == 136u &&
                    amiga_c017_background_matches(view, framebuffer, c017),
                label);
    expect_true(M11_GameView_ToggleInventoryPanel(view) == 0,
                "Amiga inventory command restores C013 source surface");


}

/* Test the spell/inventory transition after a live party has been
 * admitted, not during the initial empty-party entrance. */
static void expect_amiga_spell_inventory_transition(M11_GameViewState *view)
{
    /* CASTER.C F0394 draws C009 in screen-relative C013, outside C003.
     * PANEL.C F0355 must leave that independently selected caster visible
     * across both inventory transitions. Compare the actual rendered page. */
    {
        unsigned char spell_before[320 * 200], spell_after[320 * 200];
        int caster, mismatch = 0;
        if (!M11_GameView_OpenSpellPanel(view)) {
            expect_true(0, "Amiga C013 spell area opens before inventory");
            return;
        }
        caster = view->dm1SpellCasting.magicCasterIndex;
        M11_GameView_Draw(view, spell_before, 320, 200);
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(view->inventoryPanelActive && view->spellPanelOpen &&
                    view->dm1SpellCasting.magicCasterIndex == caster,
                    "Amiga C007 retains the selected C013 spell area");
        M11_GameView_Draw(view, spell_after, 320, 200);
        for (int y = 42; y <= 74; ++y)
            for (int x = 224; x < 320; ++x)
                /* The dungeon frame carries scanline palette-bank bits.
                 * Compare native four-bit C013 pixels across the transition. */
                mismatch += (spell_before[y * 320 + x] & 15u) !=
                            (spell_after[y * 320 + x] & 15u);
        expect_true(mismatch == 0, "Amiga C009 remains visible alongside C017");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(!view->inventoryPanelActive && view->spellPanelOpen &&
                    view->dm1SpellCasting.magicCasterIndex == caster,
                    "Amiga C011 retains the selected C013 spell area");
        (void)M11_GameView_CloseSpellPanel(view);
    }
}

/* G0449 searches C507..C536 before C081 delegates to F0378/G0456.
 * Resolve the boxes independently from the original C696 records. Test
 * press and release on a real native weapon, including the two inventory
 * boxes inside C101 while a chest is open. No original data is written. */
static void expect_amiga_inventory_pointer_transactions(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_DungeonData *dungeon = profile ? profile->runtime.dungeon_handle : NULL;
    CSB_V1_AmigaGraphicsItem item;
    M11_GameViewState *saved_view = NULL;
    CSB_V1_RuntimeProfile *saved_runtime = NULL;
    uint8_t *saved_raw = NULL;
    const uint8_t *graphics = view ? view->assetLoader.csbAmigaData : NULL;
    size_t graphics_size = view && view->assetLoader.csbAmigaDataSize > 0
        ? (size_t)view->assetLoader.csbAmigaDataSize : 0u;
    int x[38], y[38], weapon = THING_NONE, chest = THING_NONE;
    int geometry_ok = 1, failures = 0, release_failures = 0;
    uint16_t type, parent;
    int16_t px, py;
    unsigned short chest_slots[8];

    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        !dungeon || !dungeon->raw_data || dungeon->raw_size <= 0 ||
        !graphics || !csb_v1_amiga_graphics_item(graphics, graphics_size, 696u, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        (size_t)item.dataOffset > graphics_size ||
        (size_t)item.decompressedByteCount > graphics_size - (size_t)item.dataOffset) {
        expect_true(0, "Amiga native pointer fixture has original C696 and live party");
        return;
    }
    const uint8_t *layout = graphics + item.dataOffset;
    size_t layout_size = item.decompressedByteCount;
    geometry_ok &= amiga_layout_record(layout, layout_size, 105u, &type, &parent, &px, &py) &&
                   type == 9u && parent == 4u && px == 16 && py == 16;
    geometry_ok &= amiga_layout_record(layout, layout_size, 106u, &type, &parent, &px, &py) &&
                   type == 9u && parent == 101u && px == 16 && py == 16;
    /* C101 is centered on its C100 dimensions. C537..C544 are
     * relative to that panel, unlike C507..C536's viewport positions. */
    int chest_width = 0, chest_height = 0, chest_x = 0, chest_y = 0;
    if (amiga_layout_record(layout, layout_size, 100u, &type, &parent, &px, &py) &&
        type == 9u && parent == 4u) {
        chest_width = px;
        chest_height = py;
    } else geometry_ok = 0;
    if (amiga_layout_record(layout, layout_size, 101u, &type, &parent, &px, &py) &&
        type == 0u && parent == 100u) {
        chest_x = px - ((chest_width + 1) >> 1);
        chest_y = py - ((chest_height + 1) >> 1);
    } else geometry_ok = 0;
    geometry_ok &= chest_x == 80 && chest_y == 52 &&
                   chest_width == 144 && chest_height == 73;
    for (int i = 0; i < 38; ++i) {
        if (!amiga_layout_record(layout, layout_size, 507u + (unsigned)i,
                                &type, &parent, &px, &py) ||
            type != 1u || parent != (i < 30 ? 105u : 106u)) {
            geometry_ok = 0;
            break;
        }
        x[i] = px + (i >= 30 ? chest_x : 0);
        y[i] = 33 + py + (i >= 30 ? chest_y : 0);
    }
    for (int i = 0; i < dungeon->thing_type_counts[THING_TYPE_WEAPON]; ++i) {
        int kind = -1, size = 0;
        uint16_t candidate = (uint16_t)((THING_TYPE_WEAPON << 10) | i);
        const uint8_t *record = csb_v1_dungeon_get_thing_record(
            dungeon, candidate, &kind, NULL, &size);
        if (record && kind == THING_TYPE_WEAPON && size >= 4 &&
            (record[3] & 0x43u) == 0) { weapon = candidate; break; }
    }
    for (int i = 0; i < dungeon->thing_type_counts[THING_TYPE_CONTAINER]; ++i) {
        uint16_t candidate = (uint16_t)((THING_TYPE_CONTAINER << 10) | i);
        if (csb_v1_boot_runtime_read_container_slots_pc34(profile, candidate,
                                                          chest_slots) >= 0) {
            chest = candidate;
            break;
        }
    }
    if (!geometry_ok || weapon == THING_NONE)
        fprintf(stderr, "Amiga pointer fixture: geometry=%d panel=%d,%d %dx%d weapon=%x chest=%x\n",
                geometry_ok, chest_x, chest_y, chest_width, chest_height, weapon, chest);
    expect_true(geometry_ok && weapon != THING_NONE,
                "Amiga pointer fixture resolves C507..C544 and an original weapon");
    if (!geometry_ok || weapon == THING_NONE) return;
    if (chest == THING_NONE)
        printf("SKIP: Amiga native chest clicks and C101 overlap: "
               "this dungeon has no readable container record\n");
    saved_view = malloc(sizeof(*saved_view));
    saved_runtime = malloc(sizeof(*saved_runtime));
    saved_raw = malloc((size_t)dungeon->raw_size);
    if (!saved_view || !saved_runtime || !saved_raw) {
        expect_true(0, "Amiga pointer fixture has isolated state snapshots");
        free(saved_raw); free(saved_runtime); free(saved_view);
        return;
    }
    *saved_view = *view;
    *saved_runtime = profile->runtime;
    memcpy(saved_raw, dungeon->raw_data, (size_t)dungeon->raw_size);
    /* COMMAND.C G0449 omits C141 on Amiga. PC34's music box must
     * not dispatch when native C696 controls miss. */
    {
        CSB_V1_F31InventorySlotRectangle faces[2];
        int native_hit = csb_v1_media720_amiga_inventory_button_command(
            layout, layout_size, 169, 3);
        if (csb_v1_media720_f0635_f31_face_rectangles(
                layout, layout_size, 1, faces)) {
            for (int i = 0; i < 2; ++i)
                native_hit |= 169 >= faces[i].x && 169 < faces[i].x + faces[i].width &&
                              3 >= faces[i].y && 3 < faces[i].y + faces[i].height;
        }
        if (!native_hit) {
            int before_music = M11_GameView_GetMusicEnabled(view);
            view->candidateMirrorPanelActive = 0;
            view->candidateMirrorRenameActive = 0;
            if (!view->inventoryPanelActive)
                (void)M11_GameView_HandlePointerButton(
                    view, 43, 10, DM1_V1_MOUSE_MASK_LEFT_PC34);
            M11_GameInputResult result = M11_GameView_HandlePointerButton(
                view, 169, 36, DM1_V1_MOUSE_MASK_LEFT_PC34);
            expect_true(result == M11_GAME_INPUT_IGNORED &&
                        M11_GameView_GetMusicEnabled(view) == before_music &&
                        view->inventoryPanelActive,
                        "Amiga native control miss cannot toggle PC music");
            if (M11_GameView_GetMusicEnabled(view) != before_music)
                (void)M11_GameView_SetMusicEnabled(view, before_music);
            *view = *saved_view;
            profile->runtime = *saved_runtime;
        }
    }
    /* MEDIA720 G0448 has no C083. G0447 owns the status boxes;
     * G0449 C011 closes inventory anywhere on C002_SCREEN. */
    view->inventoryPanelActive = 0;
    view->candidateMirrorPanelActive = 0;
    view->candidateMirrorRenameActive = 0;
    expect_true(M11_GameView_HandlePointerButton(
                    view, 67, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_IGNORED && !view->inventoryPanelActive,
                "Amiga movement right-click in the status seam is ignored");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 10, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_REDRAW && view->inventoryPanelActive,
                "Amiga right-click in the status box opens inventory");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 67, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                "Amiga inventory right-click in the status seam closes it");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 50, 12, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW && view->inventoryPanelActive,
                "Amiga native status bar opens inventory");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 310, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                "Amiga inventory right-click on the icon grid closes it");
    /* 0..29: inventory closed chest. 30..37: actual chest slots.
     * 38..39: C514 and C516, overlapping C101 with chest open. */
    for (int test = 0; test < (chest == THING_NONE ? 30 : 40); ++test) {
        int slot = test < 38 ? test : (test == 38 ? 7 : 9);
        int chest_open = test >= 30;
        int down, up;
        *view = *saved_view;
        profile->runtime = *saved_runtime;
        memcpy(dungeon->raw_data, saved_raw, (size_t)dungeon->raw_size);
        view->inventoryPanelActive = 1;
        view->candidateMirrorPanelActive = 0;
        view->candidateMirrorRenameActive = 0;
        view->dm1InventoryChampionOrdinal = 1;
        view->v1InventoryDragActive = 0;
        view->v1FoodWaterPanelActive = 0;
        view->v1EyePressActive = 0;
        view->dm1PressingMouth = 0;
        view->leaderHandObjectPresent = 0;
        view->leaderHandThing = THING_NONE;
        view->v1OpenChestThing = chest_open ? chest : THING_NONE;
        view->v1OpenChestSlotsOwner = chest_open ? chest : THING_NONE;
        view->v1OpenChestSlotsValid = chest_open;
        profile->runtime.acting_champion_ordinal = 1;
        profile->runtime.party_state.LeaderHandThing = THING_NONE;
        profile->runtime.party_state.Champions[0].CurrentHealth = 100;
        for (int i = 0; i < 30; ++i)
            profile->runtime.party_state.Champions[0].Slots[i] = THING_NONE;
        for (int i = 0; i < 8; ++i)
            view->v1OpenChestSlots[i] = THING_NONE;
        if (slot < 30)
            profile->runtime.party_state.Champions[0].Slots[slot] = (uint16_t)weapon;
        else
            view->v1OpenChestSlots[slot - 30] = (uint16_t)weapon;

        down = M11_GameView_HandlePointerButton(view, x[slot] + 8, y[slot] + 8,
                                                  DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (down != M11_GAME_INPUT_REDRAW || !view->v1InventoryDragActive ||
            view->v1InventoryDragSourceSlotBox != slot + 8 ||
            profile->runtime.party_state.LeaderHandThing != (uint16_t)weapon ||
            (slot < 30 ? profile->runtime.party_state.Champions[0].Slots[slot]
                       : view->v1OpenChestSlots[slot - 30]) != THING_NONE)
            ++failures;
        up = M11_GameView_HandlePointerButtonRelease(view, x[slot] + 8, y[slot] + 8,
                                                     DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (up != M11_GAME_INPUT_REDRAW || view->v1InventoryDragActive ||
            profile->runtime.party_state.LeaderHandThing != (uint16_t)weapon ||
            (slot < 30 ? profile->runtime.party_state.Champions[0].Slots[slot]
                       : view->v1OpenChestSlots[slot - 30]) != THING_NONE)
            ++release_failures;
    }
    *view = *saved_view;
    profile->runtime = *saved_runtime;
    memcpy(dungeon->raw_data, saved_raw, (size_t)dungeon->raw_size);
    expect_true(failures == 0,
                "Amiga C696 native inventory/chest mouse-down follows G0449 before G0456");
    expect_true(release_failures == 0,
                "Amiga C696 native inventory/chest mouse-up does not exchange twice");
    free(saved_raw); free(saved_runtime); free(saved_view);
}

/* Original C015/C016 and C696, exercised through the native M11
 * presenter. F0623 centers in C155/C171, not the full status box. */
static void expect_amiga_native_damage_popup(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    uint16_t saved_damage[CSB_V1_MAX_CHAMPIONS];
    int saved_inventory = view->inventoryPanelActive;
    int saved_ordinal = view->dm1InventoryChampionOrdinal;
    int saved_candidate = view->candidateMirrorPanelActive;
    int saved_rename = view->candidateMirrorRenameActive;
    unsigned char *actual = malloc(320u * 200u);
    unsigned char *expected = malloc(320u * 200u);
    unsigned int bad = 0;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 || !actual || !expected) {
        expect_true(0, "Amiga F0623 has a native party and framebuffer");
        free(actual); free(expected); return;
    }
    memcpy(saved_damage, profile->runtime.champion_display_damage, sizeof(saved_damage));
    memset(profile->runtime.champion_display_damage, 0, sizeof(saved_damage));
    view->candidateMirrorPanelActive = 0;
    view->candidateMirrorRenameActive = 0;
    for (int big = 0; big <= 1; ++big) {
        const M11_AssetSlot *surface = M11_AssetLoader_Load(&view->assetLoader, big ? 16u : 15u);
        view->inventoryPanelActive = big;
        view->dm1InventoryChampionOrdinal = big ? 1 : 0;
        if (!surface || !surface->pixels || surface->width != (big ? 32 : 45) ||
            surface->height != (big ? 29 : 7)) { ++bad; continue; }
        for (int k = 0; k < 3; ++k) {
            static const unsigned amounts[] = {7u, 42u, 123u};
            char digits[8];
            int x = big ? 7 : 0, y = 0, w = big ? 32 : 43, h = big ? 29 : 7;
            int source_x = big ? 0 : 1;
            memset(expected, 0xff, 320u * 200u);
            profile->runtime.champion_display_damage[0] = 0;
            M11_GameView_Draw(view, expected, 320, 200);
            for (int row = 0; row < h; ++row)
                for (int col = 0; col < w; ++col) {
                    unsigned char pixel = surface->pixels[row * surface->width + source_x + col];
                    if (pixel != 10u) expected[(y + row) * 320 + x + col] = pixel;
                }
            snprintf(digits, sizeof(digits), "%u", amounts[k]);
            for (int c = 0; digits[c]; ++c)
                (void)M11_Font_DrawChar(&view->originalFont, expected, 320, 200,
                    (big ? 7 + 16 : 22) - 3 * (int)strlen(digits) + 6 * c,
                    big ? 12 : 1, (unsigned char)digits[c], 15u, 8, 1);
            profile->runtime.champion_display_damage[0] = (uint16_t)amounts[k];
            memset(actual, 0xff, 320u * 200u);
            M11_GameView_Draw(view, actual, 320, 200);
            for (int row = 0; row < h; ++row)
                for (int col = 0; col < w; ++col)
                    bad += actual[(y + row) * 320 + x + col] !=
                           expected[(y + row) * 320 + x + col];
        }
    }
    memcpy(profile->runtime.champion_display_damage, saved_damage, sizeof(saved_damage));
    view->inventoryPanelActive = saved_inventory;
    view->dm1InventoryChampionOrdinal = saved_ordinal;
    view->candidateMirrorPanelActive = saved_candidate;
    view->candidateMirrorRenameActive = saved_rename;
    free(actual); free(expected);
    expect_true(bad == 0, "Amiga F0623 draws native clipped C015/C016 and centered M653 digits");
}

/* ACTIDRAW.C F0386: the original C201 atlas crop is transformed
 * by MEDIA609 G0498 before the C089 hatch is applied. */
static void expect_amiga_native_action_icons(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_Champion saved;
    unsigned char *atlas = malloc(256u * 32u);
    unsigned char *frame = malloc(320u * 200u);
    uint16_t aw = 0, ah = 0;
    int native_acting, native_candidate, sleeping, resting;
    unsigned int acting, bad = 0;
    const uint8_t *graphics = view->assetLoader.csbAmigaData;
    size_t size = (size_t)view->assetLoader.csbAmigaDataSize;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 || !atlas || !frame ||
        !graphics || !csb_v1_amiga_graphics_decode_item(graphics, size, 48u,
            atlas, 256u * 32u, &aw, &ah) || aw != 256u || ah != 32u) {
        expect_true(0, "Amiga F0386 has native C048 and party");
        free(atlas); free(frame); return;
    }
    saved = profile->runtime.party_state.Champions[0];
    native_acting = profile->runtime.acting_champion_ordinal;
    native_candidate = profile->runtime.candidate_champion_ordinal;
    sleeping = profile->runtime.csbwin_party_sleeping;
    resting = view->resting;
    acting = view->actingChampionOrdinal;
    profile->runtime.acting_champion_ordinal = 0;
    profile->runtime.candidate_champion_ordinal = 0;
    profile->runtime.csbwin_party_sleeping = 0;
    view->resting = 0;
    view->actingChampionOrdinal = 0;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    for (int disabled = 0; disabled <= 1; ++disabled) {
        profile->runtime.party_state.Champions[0].Attributes =
            (saved.Attributes & (uint16_t)~0x0008u) | (disabled ? 0x0008u : 0u);
        memset(frame, 0xff, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        for (int y = 0; y < 35; ++y)
            for (int x = 0; x < 20; ++x) {
                unsigned char pixel = 4;
                int sx = 233 + x, sy = 86 + y;
                if (x >= 2 && x < 18 && y >= 10 && y < 26) {
                    unsigned char source = atlas[(y - 10) * 256 + 144 + x - 2];
                    pixel = source == 12u ? 4u : 0u;
                }
                if (disabled && ((sx ^ sy) & 1) == 0) pixel = 0;
                /* The native Amiga middle scanline band uses palette bank 1. */
                pixel |= 16u;
                bad += frame[sy * 320 + sx] != pixel;
            }
    }
    profile->runtime.party_state.Champions[0] = saved;
    profile->runtime.acting_champion_ordinal = native_acting;
    profile->runtime.candidate_champion_ordinal = native_candidate;
    profile->runtime.csbwin_party_sleeping = sleeping;
    view->resting = resting;
    view->actingChampionOrdinal = acting;
    free(atlas); free(frame);
    expect_true(bad == 0, "Amiga F0386 uses native action icon palette and disabled hatch");
}

extern int m11_csb_clear_amiga_candidate_controls(
    const uint8_t *, size_t, uint8_t *, int, int);
extern int m11_csb_draw_amiga_object_description(
    M11_GameViewState *, const CSB_V1_BootProfile *, uint8_t *, int, int);

/* F0342 calls F0339 after drawing the description. C019 is a separate
 * transparent C503 graphic, not the C203 control at C546. */
static void expect_amiga_native_description_eye(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_DungeonData *dungeon;
    const uint8_t *graphics = view->assetLoader.csbAmigaData;
    size_t size = (size_t)view->assetLoader.csbAmigaDataSize;
    uint8_t eye[16u * 9u], panel[144u * 73u], frame[320u * 200u];
    uint16_t ew = 0, eh = 0, pw = 0, ph = 0, thing = THING_NONE, old_hand;
    int inventory, candidate, rename, mouth, pressing, description, old_thing;
    int bad = 0, opaque = 0;
    if (!profile || !(dungeon = profile->runtime.dungeon_handle) || !graphics ||
        !csb_v1_amiga_graphics_decode_item(graphics, size, 19u, eye, sizeof(eye), &ew, &eh) ||
        !csb_v1_amiga_graphics_decode_item(graphics, size, 20u, panel, sizeof(panel), &pw, &ph) ||
        ew != 16 || eh != 9 || pw != 144 || ph != 73) {
        expect_true(0, "Amiga F0339 has native C019/C020");
        return;
    }
    for (int i = 0; i < dungeon->thing_type_counts[THING_TYPE_JUNK]; ++i) {
        uint16_t candidate_thing = (uint16_t)((THING_TYPE_JUNK << 10) | i);
        if (csb_v1_runtime_object_icon_index(&profile->runtime, candidate_thing) >= 0) {
            thing = candidate_thing;
            break;
        }
    }
    if (thing == THING_NONE) {
        expect_true(0, "Amiga F0339 has a native junk description");
        return;
    }
    old_hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
    inventory = view->inventoryPanelActive; candidate = view->candidateMirrorPanelActive;
    rename = view->candidateMirrorRenameActive; mouth = view->dm1PressingMouth;
    pressing = view->v1EyePressActive; description = view->v1ObjectDescriptionPanelActive;
    old_thing = view->v1ObjectDescriptionThing;
    view->inventoryPanelActive = 1; view->candidateMirrorPanelActive = 0;
    view->candidateMirrorRenameActive = 0; view->dm1PressingMouth = 0;
    view->v1EyePressActive = 1; view->v1ObjectDescriptionPanelActive = 1;
    view->v1ObjectDescriptionThing = thing;
    memset(frame, 0xff, sizeof(frame));
    if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing) ||
        !m11_csb_draw_amiga_object_description(view, profile, frame, 320, 200)) ++bad;
    /* A33 C696 C503 resolves to viewport (83,57), screen (83,90).
     * Transparent C019 pixels retain C020 underneath. */
    for (int y = 0; y < 9; ++y) for (int x = 0; x < 16; ++x) {
        uint8_t pixel = eye[y * 16 + x];
        uint8_t expected = pixel == 8 ? panel[(5 + y) * 144 + 3 + x] : pixel;
        opaque += pixel != 8;
        bad += frame[(90 + y) * 320 + 83 + x] != expected;
    }
    if (old_hand == THING_NONE) DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    else (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, old_hand);
    view->inventoryPanelActive = inventory; view->candidateMirrorPanelActive = candidate;
    view->candidateMirrorRenameActive = rename; view->dm1PressingMouth = mouth;
    view->v1EyePressActive = pressing; view->v1ObjectDescriptionPanelActive = description;
    view->v1ObjectDescriptionThing = old_thing;
    expect_true(opaque > 0 && bad == 0, "Amiga F0339 draws the original C019 eye at C503");
}

/* F0291/F0355: compare the native inventory framebuffer with original assets. */
static void expect_amiga_native_inventory_slots(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_AmigaGraphicsItem layout;
    CSB_V1_F31InventorySlotRectangle rects[30];
    CSB_V1_Champion saved;
    unsigned char *frame = malloc(320u * 200u);
    unsigned char *atlas = malloc(256u * 32u);
    unsigned char *box = malloc(64u * 64u);
    uint16_t aw = 0, ah = 0, bw = 0, bh = 0;
    int inventory, candidate, rename, ordinal, acting;
    unsigned int bad = 0, border_bad = 0;
    const uint8_t *graphics = view->assetLoader.csbAmigaData;
    size_t size = (size_t)view->assetLoader.csbAmigaDataSize;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        !frame || !atlas || !box || !graphics ||
        !csb_v1_amiga_graphics_item(graphics, size, 696u, &layout) ||
        layout.compressedByteCount != layout.decompressedByteCount ||
        (size_t)layout.dataOffset > size ||
        (size_t)layout.decompressedByteCount > size - (size_t)layout.dataOffset ||
        !csb_v1_media720_f0635_f31_inventory_rectangles(
            graphics + layout.dataOffset, layout.decompressedByteCount, 1, rects) ||
        !csb_v1_amiga_graphics_decode_item(graphics, size, 48u,
                                           atlas, 256u * 32u, &aw, &ah) ||
        aw != 256u || ah != 32u ||
        !csb_v1_amiga_graphics_decode_item(graphics, size, 35u,
                                           box, 64u * 64u, &bw, &bh) ||
        bw < 18u || bh < 18u) {
        expect_true(0, "Amiga F0291 has original C696/C048/C035 material");
        free(box); free(atlas); free(frame);
        return;
    }
    {
        const uint8_t *bytes = graphics + layout.dataOffset;
        const size_t length = layout.decompressedByteCount;
        CSB_V1_F31InventorySlotRectangle face[2];
        int face_ok = csb_v1_media720_f0635_f31_face_rectangles(
            bytes, length, 1, face);
        expect_true(face_ok && face[0].x == 56 && face[0].y == 13 &&
                    face[0].width == 16 && face[0].height == 16 &&
                    face[1].x == 12 && face[1].y == 13 &&
                    face[1].width == 16 && face[1].height == 16,
                    "Amiga C696 owns native mouth and eye hit boxes");
        expect_true(csb_v1_media720_amiga_inventory_button_command(bytes, length, 173, 2) == 140 &&
                    csb_v1_media720_amiga_inventory_button_command(bytes, length, 183, 12) == 140 &&
                    csb_v1_media720_amiga_inventory_button_command(bytes, length, 187, 2) == 145 &&
                    csb_v1_media720_amiga_inventory_button_command(bytes, length, 205, 12) == 145 &&
                    csb_v1_media720_amiga_inventory_button_command(bytes, length, 209, 2) == 11 &&
                    csb_v1_media720_amiga_inventory_button_command(bytes, length, 219, 12) == 11 &&
                    !csb_v1_media720_amiga_inventory_button_command(bytes, length, 184, 2) &&
                    !csb_v1_media720_amiga_inventory_button_command(bytes, length, 220, 2),
                    "Amiga G0449 resolves C562/C564/C566 without a C568 music command");
        {
            unsigned int mismatches = 0;
            memset(frame, 7, 320u * 200u);
            expect_true(m11_csb_clear_amiga_candidate_controls(bytes, length,
                            frame, 320, 200),
                        "Amiga F0355 candidate controls resolve from original C696");
            /* F0734 fills C562/C564/C566 with C12 in G0296.
             * C003 starts at screen (0,33); all other pixels survive. */
            for (int y = 0; y < 200; ++y) {
                for (int x = 0; x < 320; ++x) {
                    int in_controls = y >= 35 && y < 46 &&
                        ((x >= 173 && x < 184) ||
                         (x >= 187 && x < 206) ||
                         (x >= 209 && x < 220));
                    if (frame[y * 320 + x] != (in_controls ? 12 : 7))
                        ++mismatches;
                }
            }
            expect_true(!mismatches,
                        "Amiga F0355 clears only candidate C562/C564/C566 pixels");
        }
    }
    saved = profile->runtime.party_state.Champions[0];
    inventory = view->inventoryPanelActive;
    candidate = view->candidateMirrorPanelActive;
    rename = view->candidateMirrorRenameActive;
    ordinal = view->dm1InventoryChampionOrdinal;
    acting = profile->runtime.acting_champion_ordinal;
    view->inventoryPanelActive = 1;
    view->candidateMirrorPanelActive = 0;
    view->candidateMirrorRenameActive = 0;
    view->dm1InventoryChampionOrdinal = 1;
    profile->runtime.acting_champion_ordinal = 1;
    profile->runtime.party_state.Champions[0].Wounds = 1;
    for (int i = 0; i < 30; ++i)
        profile->runtime.party_state.Champions[0].Slots[i] = THING_NONE;
    memset(frame, 0xff, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    /* C048 contains all empty-slot icons 204..223. Compare every
     * complete icon, including its opaque background. */
    for (int i = 0; i < 30; ++i) {
        int icon = i <= 5 ? 212 + 2 * i + (i == 0) :
                   i <= 13 && i >= 10 ? 208 + i - 10 : 204;
        int local = icon - 192;
        int sx = (local & 15) * 16, sy = (local >> 4) * 16;
        int x = rects[i].x, y = 33 + rects[i].y;
        for (int row = 0; row < 16; ++row)
            for (int col = 0; col < 16; ++col)
                bad += frame[(y + row) * 320 + x + col] !=
                       atlas[(sy + row) * aw + sx + col];
    }
    /* The action hand's C035 border remains visible around its icon. */
    for (int row = 0; row < 18; ++row)
        for (int col = 0; col < 18; ++col)
            if ((row == 0 || row == 17 || col == 0 || col == 17) &&
                box[row * bw + col] != 12u)
                border_bad += frame[(33 + rects[1].y - 1 + row) * 320 +
                                    rects[1].x - 1 + col] != box[row * bw + col];
    expect_true(bad == 0, "Amiga F0291 draws all thirty original opaque inventory icons");
    expect_true(border_bad == 0, "Amiga F0291 draws C035 acting-hand frame");
    {
        /* CHAMDRAW.C F0292:910-944 selects C033/C034 independently for
         * mouth and eye. Check the original border pixels outside C545/C546;
         * the interior can be covered by the native control glyph. */
        CSB_V1_F31InventorySlotRectangle face[2];
        uint8_t borders[2][4096];
        uint16_t widths[2] = {0}, heights[2] = {0};
        CSB_V1_Champion *champ = &profile->runtime.party_state.Champions[0];
        int ready = csb_v1_media720_f0635_f31_face_rectangles(
            graphics + layout.dataOffset, layout.decompressedByteCount, 1, face);
        for (int i = 0; i < 2; ++i)
            ready = ready && csb_v1_amiga_graphics_decode_item(graphics, size,
                33u + (unsigned)i, borders[i], sizeof(borders[i]),
                &widths[i], &heights[i]) && widths[i] >= 18 && heights[i] >= 18;
        unsigned int mismatches = 0, compared = 0;
        if (ready) for (int phase = 0; phase < 3; ++phase) {
            champ->Food = phase == 1 ? -1 : 0;
            champ->Water = 0;
            champ->PoisonEventCount = 0;
            for (int s = CSB_V1_STAT_STR; s <= CSB_V1_STAT_ANTIFIRE; ++s) {
                champ->Statistics[s][CSB_V1_STAT_MAX] = 30;
                champ->Statistics[s][CSB_V1_STAT_CUR] = phase == 2 ? 29 : 30;
            }
            memset(frame, 0xff, 320u * 200u);
            M11_GameView_Draw(view, frame, 320, 200);
            for (int i = 0; i < 2; ++i) {
                int wounded = (i == 0 && phase == 1) || (i == 1 && phase == 2);
                for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x) {
                    uint8_t pixel = borders[wounded][y * widths[wounded] + x];
                    if ((x != 0 && x != 17 && y != 0 && y != 17) || pixel == 12u)
                        continue;
                    ++compared;
                    mismatches += frame[(33 + face[i].y - 1 + y) * 320 +
                                        face[i].x - 1 + x] != pixel;
                }
            }
        }
        expect_true(ready && compared > 0 && mismatches == 0,
                    "Amiga F0292 selects original mouth and eye borders independently");
    }
    profile->runtime.party_state.Champions[0] = saved;
    profile->runtime.acting_champion_ordinal = acting;
    view->inventoryPanelActive = inventory;
    view->candidateMirrorPanelActive = candidate;
    view->candidateMirrorRenameActive = rename;
    view->dm1InventoryChampionOrdinal = ordinal;
    free(box); free(atlas); free(frame);
}

/* REVIVE.C F0280 selects one 32x29 cell from C026 before PANEL.C F0354
 * writes it at x=7 + championIndex*69 in C175.  Exercise that native
 * C017/C040 candidate composition using only the selected ADF's data. */
static void expect_amiga_candidate_c026_source_frame(M11_GameViewState *view,
                                                      const char *label)
{
    unsigned char framebuffer[320 * 200];
    unsigned char *bytes = NULL;
    unsigned char *portraits = NULL;
    unsigned char *inventory = NULL;
    unsigned char *resurrection_panel = NULL;
    unsigned char *rename_panel = NULL;
    CSB_V1_BootProfile *profile;
    size_t length = 0u;
    uint16_t width = 0u;
    uint16_t height = 0u;
    int matches = 0;
    int row;

    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->graphics_path[0] ||
        !asset_read_path_alloc(profile->graphics_path, &bytes, &length) ||
        !bytes || length == 0u ||
        !(portraits = (unsigned char *)malloc(256u * 87u)) ||
        !(inventory = (unsigned char *)malloc(224u * 136u)) ||
        !(resurrection_panel = (unsigned char *)malloc(144u * 73u)) ||
        !(rename_panel = (unsigned char *)malloc(144u * 73u)) ||
        !csb_v1_amiga_graphics_decode_item(bytes, length, 26u,
                                            portraits, 256u * 87u,
                                            &width, &height) ||
        width != 256u || height != 87u ||
        !csb_v1_amiga_graphics_decode_item(bytes, length, 17u,
                                            inventory, 224u * 136u,
                                            &width, &height) ||
        width != 224u || height != 136u ||
        !csb_v1_amiga_graphics_decode_item(bytes, length, 40u,
                                            resurrection_panel, 144u * 73u,
                                            &width, &height) ||
        width != 144u || height != 73u ||
        !csb_v1_amiga_graphics_decode_item(bytes, length, 27u,
                                            rename_panel, 144u * 73u,
                                            &width, &height) ||
        width != 144u || height != 73u) {
        expect_true(0, "Amiga candidate route opens authenticated C026 data");
        free(rename_panel);
        free(resurrection_panel);
        free(inventory);
        free(portraits);
        free(bytes);
        return;
    }
    view->candidateMirrorOrdinal = 0;
    view->candidateMirrorPartyIndex = 0;
    view->candidateMirrorPanelActive = 1;
    view->inventoryPanelActive = 1;
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    matches = 1;
    for (row = 0; row < 73; ++row) {
        int column;
        for (column = 0; column < 144; ++column) {
            const unsigned char source = resurrection_panel[
                (size_t)row * 144u + (size_t)column];
            const unsigned char expected = source == 6u
                ? inventory[(size_t)(52 + row) * 224u + (size_t)(80 + column)]
                : source;
            if (framebuffer[(size_t)(85 + row) * 320u +
                            (size_t)(80 + column)] != expected) {
                matches = 0;
                break;
            }
        }
        if (!matches) break;
    }
    expect_true(matches,
                "Amiga candidate panel composes source C040 at C101 without host offset");
    matches = 1;
    for (row = 0; row < 29; ++row) {
        if (memcmp(framebuffer + (size_t)row * 320u + 7u,
                   portraits + (size_t)row * 256u, 32u) != 0) {
            matches = 0;
            break;
        }
    }
    expect_true(matches, label);
    view->candidateMirrorRenameActive = 1;
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    matches = 1;
    for (row = 0; row < 73; ++row) {
        int column;
        for (column = 0; column < 144; ++column) {
            const unsigned char source = rename_panel[(size_t)row * 144u +
                                                       (size_t)column];
            const unsigned char expected = source == 4u
                ? inventory[(size_t)(52 + row) * 224u + (size_t)(80 + column)]
                : source;
            if (framebuffer[(size_t)(85 + row) * 320u +
                            (size_t)(80 + column)] != expected) {
                matches = 0;
                break;
            }
        }
        if (!matches) break;
    }
    expect_true(matches,
                "Amiga candidate rename composes source C027 with C04 transparency");
    view->candidateMirrorRenameActive = 0;
    view->candidateMirrorPanelActive = 0;
    view->candidateMirrorOrdinal = -1;
    view->candidateMirrorPartyIndex = -1;
    view->inventoryPanelActive = 0;
    free(rename_panel);
    free(resurrection_panel);
    free(inventory);
    free(portraits);
    free(bytes);
}

/* The CSB Hall's C127 mirrors are real dungeon poses, not test fixtures.  A
 * native title or ANIM.C handoff that only drew platform material could still
 * substitute a PC34 party before control reaches the dungeon.  ReDMCSB
 * DUNGEON.C F0172 publishes C127's owner, MOVESENS.C:1501-1503 dispatches it
 * to REVIVE.C F0280/F0282, and COMMAND.C F0361 then consumes C002 from that
 * same GAMEBLOCK.  Exercise those boundaries with the selected original
 * package before accepting a native handoff. */
static unsigned short native_handoff_next_thing(
    const struct DungeonThings_Compat *things, unsigned short thing)
{
    const unsigned char *raw;
    int type;
    int index;

    if (!things || thing == THING_NONE || thing == THING_ENDOFLIST) {
        return THING_ENDOFLIST;
    }
    type = (int)THING_GET_TYPE(thing);
    index = (int)THING_GET_INDEX(thing);
    if (type < 0 || type >= DUNGEON_THING_TYPE_COUNT || index < 0 ||
        index >= things->thingCounts[type] || !things->rawThingData[type] ||
        s_thingDataByteCount[type] < 2) {
        return THING_ENDOFLIST;
    }
    raw = things->rawThingData[type] +
        index * (int)s_thingDataByteCount[type];
    return (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
}

static int native_handoff_find_live_c127_pose(M11_GameViewState *view,
                                              int *out_ordinal)
{
    const struct DungeonMapDesc_Compat *map;
    int map_index;
    int x;
    int y;
    int c127_sensor_count = 0;

    if (out_ordinal) *out_ordinal = -1;
    if (!view || !view->world.dungeon || !view->world.things ||
        view->world.dungeon->header.mapCount < 1 ||
        !view->world.things->sensors) {
        return 0;
    }
    for (map_index = 0; map_index < view->world.things->sensorCount;
         ++map_index) {
        if (view->world.things->sensors[map_index].sensorType == 127) {
            ++c127_sensor_count;
        }
    }
    if (c127_sensor_count == 0) {
        return 0;
    }
    for (map_index = 0;
         map_index < (int)view->world.dungeon->header.mapCount;
         ++map_index) {
        map = &view->world.dungeon->maps[map_index];
        for (x = 0; x < (int)map->width; ++x) {
            for (y = 0; y < (int)map->height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    view->world.dungeon, view->world.things, map_index, x, y);
                int safety = 0;

                while (thing != THING_NONE && thing != THING_ENDOFLIST &&
                       safety++ < 64) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                        const int sensor_index = (int)THING_GET_INDEX(thing);
                        const int wall_cell = (int)THING_GET_CELL(thing);
                        const int direction = (wall_cell + 2) & 3;
                        static const int step_x[4] = { 0, 1, 0, -1 };
                        static const int step_y[4] = { -1, 0, 1, 0 };
                        const int party_x = x - step_x[direction];
                        const int party_y = y - step_y[direction];

                        if (sensor_index >= 0 &&
                            sensor_index < view->world.things->sensorCount &&
                            view->world.things->sensors[sensor_index].sensorType == 127 &&
                            view->world.things->sensors[sensor_index].sensorData != 0 &&
                            party_x >= 0 && party_x < (int)map->width &&
                            party_y >= 0 && party_y < (int)map->height) {
                            view->world.party.mapIndex = map_index;
                            view->world.party.mapX = party_x;
                            view->world.party.mapY = party_y;
                            view->world.party.direction = direction;
                            if (out_ordinal) {
                                *out_ordinal = (int)view->world.things
                                    ->sensors[sensor_index].sensorData;
                            }
                            return 1;
                        }
                    }
                    thing = native_handoff_next_thing(view->world.things, thing);
                }
            }
        }
    }
    return 0;
}

/* Source-locked steps from the authentic Atari new-game pose to the first
 * reachable C127 stance. The integration test verifies every movement via
 * M11 input and checks the retail sensor ordinal at the destination. */
static void expect_atari_first_mirror_from_fresh_start(
    M11_GameViewState *view)
{
    static const M12_MenuInput route[] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT
    };
    CSB_V1_BootProfile *profile;
    size_t index;

    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile)) {
        expect_true(0, "authentic Atari campaign starts from a valid boot profile");
        return;
    }
    expect_true(view->world.party.mapIndex == 0 &&
                    view->world.party.mapX == 9 && view->world.party.mapY == 0 &&
                    (view->world.party.direction & 3) == 2 &&
                    view->world.party.championCount == 0 &&
                    profile->runtime.party_x == 9 && profile->runtime.party_y == 0 &&
                    (profile->runtime.party_dir & 3) == 2,
                "authentic Atari route begins at the untouched empty-party spawn");
    for (index = 0u; index < sizeof(route) / sizeof(route[0]); ++index) {
        const int old_x = profile->runtime.party_x;
        const int old_y = profile->runtime.party_y;
        const int old_dir = profile->runtime.party_dir & 3;
        int wait_ticks = 0;
        M11_GameInputResult result;

        if (route[index] <= M12_MENU_INPUT_STRAFE_RIGHT) {
            while (view->world.disabledMovementTicks > 0 && wait_ticks++ < 32)
                (void)M11_GameView_AdvanceIdleTick(view);
        }
        result = M11_GameView_HandleInput(view, route[index]);
        expect_true(result == M11_GAME_INPUT_REDRAW,
                    "Atari C127 route step uses production input and collision handling");
        if (route[index] == M12_MENU_INPUT_TURN_RIGHT) {
            expect_true(profile->runtime.party_x == old_x &&
                            profile->runtime.party_y == old_y &&
                            (profile->runtime.party_dir & 3) == ((old_dir + 1) & 3),
                        "Atari route turn changes direction through source input handling");
        } else {
            expect_true(profile->runtime.party_x != old_x ||
                            profile->runtime.party_y != old_y,
                        "Atari route movement advances through source collision handling");
        }
    }
    expect_true(view->world.party.mapIndex == 0 &&
                    view->world.party.mapX == 10 && view->world.party.mapY == 8 &&
                    (view->world.party.direction & 3) == 0 &&
                    profile->runtime.current_level == 0 &&
                    profile->runtime.party_x == 10 && profile->runtime.party_y == 8 &&
                    (profile->runtime.party_dir & 3) == 0 &&
                    view->world.party.championCount == 0 &&
                    M11_GameView_GetFrontMirrorOrdinal(view) == 4,
                "authentic Atari input reaches retail C127 ordinal 4 from the new-game spawn");
    /* ReDMCSB BASE.C:975-986 copies the Atari viewport to (0,33).
     * The C127 portrait at viewport (96,35), size 32x29, therefore
     * has screen center (112,82). C160 uses screen coordinates.
     * F0107 sets the click box C05 when it draws the mirror. */
    (void)M11_GameView_AdvanceIdleTick(view);
    expect_true(M11_GameView_HandlePointerButton(
                    view, 112, 82, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW && view->candidateMirrorPanelActive &&
                    view->candidateMirrorOrdinal == 4 &&
                    view->world.party.championCount == 1 &&
                    profile->runtime.party_state.ChampionCount == 1 &&
                    profile->runtime.party_state.Champions[0].Name[0] != '\0',
                "Atari source portrait click selects the authentic C127 champion");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 130, 115, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_IGNORED && view->candidateMirrorPanelActive &&
                    profile->runtime.party_state.ChampionCount == 1,
                "Atari C160 ignores secondary mouse input");
    expect_true(M11_GameView_HandlePointerButton(
                    view, 130, 115, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW && !view->candidateMirrorPanelActive &&
                    view->world.party.championCount == 1 &&
                    view->world.party.activeChampionIndex == 0 &&
                    profile->runtime.party_state.ChampionCount == 1 &&
                    profile->runtime.party_state.LeaderIndex == 0 &&
                    profile->runtime.party_state.Champions[0].Name[0] != '\0',
                "Atari source C160 click confirms the first champion as party leader");
    {
        int cooldown_ticks = 0;
        M11_GameInputResult movement_result = M11_GAME_INPUT_IGNORED;
        while (view->world.disabledMovementTicks > 0 && cooldown_ticks++ < 32) {
            (void)M11_GameView_AdvanceIdleTick(view);
        }
        movement_result = M11_GameView_HandleInput(
            view, M12_MENU_INPUT_STRAFE_LEFT);
        expect_true(movement_result == M11_GAME_INPUT_REDRAW &&
                        view->world.party.mapIndex == 0 &&
                        view->world.party.mapX == 9 &&
                        view->world.party.mapY == 8 &&
                        (view->world.party.direction & 3) == 0 &&
                        profile->runtime.current_level == 0 &&
                        profile->runtime.party_x == 9 &&
                        profile->runtime.party_y == 8 &&
                        (profile->runtime.party_dir & 3) == 0 &&
                        profile->runtime.party_state.PartyMapX == 9 &&
                        profile->runtime.party_state.PartyMapY == 8 &&
                        profile->runtime.party_state.PartyDirection == 0 &&
                        view->world.party.championCount == 1 &&
                        profile->runtime.party_state.ChampionCount == 1 &&
                        profile->runtime.party_state.LeaderIndex == 0,
                    "Atari source C160 returns to live movement with synchronized leader pose");
    }
    {
        /* Continue through open retail map-0 squares to the next C127 wall.
         * ReDMCSB COMMAND.C:245-248 maps F1/F2 to C007/C008, while
         * PANEL.C F0355 keeps G0423 inventory owner separate from the
         * CLIKCHAM.C G0411 leader selected by the first C160. */
        static const M12_MenuInput second_route[] = {
            M12_MENU_INPUT_TURN_RIGHT,
            M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
            M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_UP,
            M12_MENU_INPUT_TURN_LEFT
        };
        size_t step;
        for (step = 0u; step < sizeof(second_route) / sizeof(second_route[0]);
             ++step) {
            int cooldown_ticks = 0;
            while (view->world.disabledMovementTicks > 0 &&
                   cooldown_ticks++ < 32) {
                (void)M11_GameView_AdvanceIdleTick(view);
            }
            expect_true(M11_GameView_HandleInput(view, second_route[step]) ==
                            M11_GAME_INPUT_REDRAW,
                        "Atari second C127 corridor uses production input");
        }
        expect_true(view->world.party.mapX == 11 &&
                        view->world.party.mapY == 9 &&
                        (view->world.party.direction & 3) == 1 &&
                        M11_GameView_GetFrontMirrorOrdinal(view) == 5,
                    "Atari corridor reaches the second retail C127 mirror");
        (void)M11_GameView_AdvanceIdleTick(view); /* F0107 draws it */
        expect_true(M11_GameView_HandlePointerButton(
                        view, 112, 82, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        view->candidateMirrorPanelActive &&
                        view->world.party.championCount == 2,
                    "Atari second C127 appends a candidate through C026");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 130, 115, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        !view->candidateMirrorPanelActive &&
                        profile->runtime.party_state.LeaderIndex == 0 &&
                        view->world.party.activeChampionIndex == 0,
                    "Atari second C160 preserves the first champion as leader");
        expect_true(M11_GameView_HandleInput(
                        view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                        M11_GAME_INPUT_REDRAW &&
                        view->inventoryPanelActive &&
                        view->dm1InventoryChampionOrdinal == 1 &&
                        view->world.party.activeChampionIndex == 0,
                    "Atari F1 opens first inventory without changing leader");
        expect_true(M11_GameView_HandleInput(
                        view, M12_MENU_INPUT_CHAMPION_2_INVENTORY) ==
                        M11_GAME_INPUT_REDRAW &&
                        view->inventoryPanelActive &&
                        view->dm1InventoryChampionOrdinal == 2 &&
                        view->world.party.activeChampionIndex == 0 &&
                        profile->runtime.party_state.LeaderIndex == 0,
                    "Atari F2 selects second inventory while first remains leader");
        /* GRAPHICS.DAT item 561 of ST 2.0/2.1 holds these secondary entries:
         * G0447 C007..C010 at y=0..28 up to x=273, G0448 C083 at
         * 0..319/33..199 and G0449 C011 over the whole screen. */
        expect_true(M11_GameView_HandlePointerButton(
                        view, 100, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                    "Atari right-click closes the selected inventory");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 310, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_IGNORED && !view->inventoryPanelActive,
                    "Atari movement icon grid ignores right-click");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 100, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && view->inventoryPanelActive &&
                        view->dm1InventoryChampionOrdinal == 2 &&
                        profile->runtime.party_state.LeaderIndex == 0,
                    "Atari right-click C008 opens the second inventory");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 100, 80, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive &&
                        M11_GameView_HandlePointerButton(
                            view, 100, 80, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && view->inventoryPanelActive &&
                        view->dm1InventoryChampionOrdinal == 1 &&
                        M11_GameView_HandlePointerButton(
                            view, 100, 80, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                    "Atari right-click C083 toggles the leader's inventory");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_2_INVENTORY);
        expect_true(M11_GameView_HandlePointerButton(
                        view, 310, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                    "Atari C011 closes inventory from the icon grid");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_2_INVENTORY);
        expect_true(M11_GameView_HandlePointerButton(
                        view, 100, 80, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                    "Atari C011 closes inventory from the viewport");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_2_INVENTORY);
    }
}

static int m11_handoff_is_amiga(const CSB_V1_BootProfile *profile)
{
    return profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI;
}

static void expect_native_live_mirror_and_command_handoff(
    M11_GameViewState *view, const char *label)
{
    CSB_V1_BootProfile *profile;
    int mirror_ordinal;
    int initial_direction;
    int found_pose;
    int front_ordinal;
    int selection_result;

    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile)) {
        expect_true(0, label);
        return;
    }
    expect_true(view->world.dungeon != NULL && view->world.things != NULL &&
                    view->world.things->sensors != NULL &&
                    view->mirrorCatalogAvailable,
                "native handoff retains a verified M11 dungeon mirror query world");
    if (!view->world.dungeon || !view->world.things ||
        !view->world.things->sensors || !view->mirrorCatalogAvailable) {
        return;
    }
    mirror_ordinal = -1;
    found_pose = native_handoff_find_live_c127_pose(view, &mirror_ordinal);
    if (found_pose) {
        /* The probe deliberately walks to a real C127 square.  Keep the
         * GAMEBLOCK pose aligned with that visible query-world pose so the
         * following C160 confirmation exercises REVIVE.C F0282's native
         * front-square mutation instead of a test-only M11 projection. */
        profile->runtime.current_level = view->world.party.mapIndex;
        profile->runtime.party_x = view->world.party.mapX;
        profile->runtime.party_y = view->world.party.mapY;
        profile->runtime.party_dir = view->world.party.direction & 3;
        if (profile->runtime.party_state_valid) {
            profile->runtime.party_state.PartyMapX = profile->runtime.party_x;
            profile->runtime.party_state.PartyMapY = profile->runtime.party_y;
            profile->runtime.party_state.PartyDirection =
                profile->runtime.party_dir;
        }
    }
    front_ordinal = found_pose ? M11_GameView_GetFrontMirrorOrdinal(view) : -1;
    selection_result = front_ordinal == mirror_ordinal
        ? M11_GameView_SelectFrontMirrorCandidate(view) : 0;
    expect_true(profile->runtime.dungeon_handle != NULL &&
                    profile->runtime.state == CSB_STATE_GAME && found_pose &&
                    mirror_ordinal >= 0,
                "native handoff finds a linked original C127 pose");
    expect_true(front_ordinal == mirror_ordinal,
                "native handoff maps C127 sensor data to its front mirror ordinal");
    expect_true(selection_result == 1 && view->candidateMirrorPanelActive &&
                    view->candidateMirrorOrdinal == mirror_ordinal &&
                    view->candidateMirrorPartyIndex == 0,
                "native handoff selects C127 through the source candidate route");
    expect_true(view->world.party.championCount == 1 &&
                    profile->runtime.party_state_valid &&
                    profile->runtime.party_state.ChampionCount == 1 &&
                    profile->runtime.party_state.Champions[0].Name[0] != '\0',
                "native handoff transfers the selected C127 champion to GAMEBLOCK");
    /* REVIVE.C F0280:281, MEDIA467: not on Atari ST. */
    expect_true(!m11_handoff_is_amiga(profile) ||
                    (profile->runtime.magic_caster_index == 0 && view->spellPanelOpen),
                "Amiga F0280 shows the first candidate's spell area");
    if (!view->candidateMirrorPanelActive ||
        view->candidateMirrorPartyIndex != 0 ||
        view->world.party.championCount != 1 ||
        !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount != 1) {
        return;
    }
    {
        /* F0280 reads the first TEXTSTRING on the party square. C127's
         * SensorData selects C026, independently of text storage order and
         * the appended party index. Check the original live chain. */
        const struct DungeonThings_Compat *things = view->world.things;
        const int head = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(
            view->world.dungeon, view->world.party.mapIndex,
            view->world.party.mapX, view->world.party.mapY);
        int text_index = -1;
        if (head >= 0 && head < things->squareFirstThingCount) {
            unsigned short thing = things->squareFirstThings[head];
            for (int guard = 0; guard < 128 && thing != THING_NONE &&
                 thing != THING_ENDOFLIST; ++guard) {
                if (THING_GET_TYPE(thing) == THING_TYPE_TEXTSTRING) {
                    text_index = (int)THING_GET_INDEX(thing);
                    break;
                }
                thing = native_handoff_next_thing(things, thing);
            }
        }
        struct ChampionState_Compat source;
        char name[CHAMPION_NAME_LENGTH + 1] = {0};
        F0600_CHAMPION_InitEmpty_Compat(&source);
        const int decoded = text_index >= 0 &&
            F0607_CHAMPION_ParseMirrorTextString_Compat(things, text_index,
                                                       &source) &&
            F0628_CHAMPION_UnpackName_Compat(&source, name, sizeof(name));
        expect_true(decoded &&
                    strcmp(name, profile->runtime.party_state.Champions[0].Name) == 0 &&
                    view->candidateMirrorOrdinal == mirror_ordinal &&
                    view->candidateMirrorPartyIndex == 0,
                    "C127 portrait and party-square source text retain distinct identities");
    }
    {
        const CSB_V1_Champion before = profile->runtime.party_state.Champions[0];
        const uint32_t start = profile->runtime.game_time;
        int ticks = 0;
        /* Cross an actual F0331 boundary through M11's idle entry. The
         * candidate is already in M516 but G0299 excludes it from needs. */
        do {
            uint32_t previous = profile->runtime.game_time;
            (void)M11_GameView_AdvanceIdleTick(view);
            if (profile->runtime.game_time == previous) break;
            ++ticks;
        } while ((profile->runtime.game_time & 63u) != 0u && ticks < 64);
        const CSB_V1_Champion *after = &profile->runtime.party_state.Champions[0];
        expect_true(ticks > 0 && profile->runtime.game_time > start &&
                    (profile->runtime.game_time & 63u) == 0u &&
                    view->candidateMirrorPanelActive && view->inventoryPanelActive &&
                    view->dm1InventoryChampionOrdinal == 1 &&
                    profile->runtime.candidate_champion_ordinal == 1 &&
                    profile->runtime.party_state.ChampionCount == 1 &&
                    after->Food == before.Food && after->Water == before.Water &&
                    memcmp(after->Statistics, before.Statistics,
                           sizeof(before.Statistics)) == 0 &&
                    memcmp(after->SkillTemporaryExperience,
                           before.SkillTemporaryExperience,
                           sizeof(before.SkillTemporaryExperience)) == 0,
                    "idle tick preserves G0423/G0299 and F0331 skips the candidate");
    }
    /* C162 removes only the staged last champion and leaves the C127
     * sensor available. Reopening must use the same portrait, not slot 0. */
    expect_true(M11_GameView_CancelMirrorCandidate(view) == 1 &&
                    !view->candidateMirrorPanelActive &&
                    view->world.party.championCount == 0 &&
                    profile->runtime.party_state.ChampionCount == 0 &&
                    profile->runtime.candidate_champion_ordinal == 0 &&
                    view->dm1InventoryChampionOrdinal == 0,
                "C162 removes only the staged native candidate");
    expect_true(!m11_handoff_is_amiga(profile) ||
                    (profile->runtime.magic_caster_index == -1 && !view->spellPanelOpen),
                "Amiga F0282 takes the spell area away with the first candidate");
    expect_true(M11_GameView_SelectFrontMirrorCandidate(view) == 1 &&
                    view->candidateMirrorPanelActive &&
                    view->candidateMirrorOrdinal == mirror_ordinal &&
                    view->candidateMirrorPartyIndex == 0 &&
                    profile->runtime.party_state.ChampionCount == 1,
                "C162 leaves the original C127 available for reselection");
    {
        const int front_x = profile->runtime.party_x +
            (int[]){ 0, 1, 0, -1 }[profile->runtime.party_dir & 3];
        const int front_y = profile->runtime.party_y +
            (int[]){ -1, 0, 1, 0 }[profile->runtime.party_dir & 3];
        const int source_thing = csb_v1_dungeon_get_first_thing(
            profile->runtime.dungeon_handle, profile->runtime.current_level,
            front_x, front_y);

        /* COMMAND.C F0359 checks the actual GAMEBLOCK G4055 leader-hand
         * sentinel before G0457 can scan C160/C161/C162.  Feed a real thing
         * handle from this authenticated C127 square into the live runtime,
         * rather than inventing an object fixture, then prove that an ADF
         * C040 button cannot mutate the pending candidate. */
        expect_true(source_thing >= 0,
                    "native C127 square supplies a real GAMEBLOCK hand sentinel");
        if (source_thing >= 0) {
            profile->runtime.party_state.LeaderHandThing =
                (uint16_t)source_thing;
            expect_true(M11_GameView_HandlePointerButton(
                            view, 130, 115, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                            M11_GAME_INPUT_IGNORED &&
                            view->candidateMirrorPanelActive &&
                            view->world.party.championCount == 1 &&
                            profile->runtime.party_state.LeaderHandThing ==
                                (uint16_t)source_thing,
                        "native Amiga C040 ignores resurrect while GAMEBLOCK leader hand is occupied");
            profile->runtime.party_state.LeaderHandThing = THING_NONE;
            view->leaderHandObjectPresent = 0;
            view->leaderHandThing = THING_NONE;
        }
    }
    if (getenv("FIRESTAFF_CSB_TEST_REINCARNATE")) {
        expect_true(M11_GameView_BeginMirrorCandidateReincarnateRename(view) &&
                    view->candidateMirrorRenameActive,
                    "C161 opens the native candidate rename modal");
        expect_true(M11_GameView_ApplyMirrorCandidateRenameAscii(view, 'T') &&
                    M11_GameView_ApplyMirrorCandidateRenameAscii(view, 'E') &&
                    M11_GameView_ApplyMirrorCandidateRenameAscii(view, 'S') &&
                    M11_GameView_ApplyMirrorCandidateRenameAscii(view, 'T') &&
                    M11_GameView_ApplyMirrorCandidateRenameCommand(view, 166) &&
                    !view->candidateMirrorPanelActive &&
                    !view->candidateMirrorRenameActive &&
                    profile->runtime.party_state.ChampionCount == 1 &&
                    strcmp(profile->runtime.party_state.Champions[0].Name, "TEST") == 0 &&
                    profile->runtime.candidate_champion_ordinal == 0 &&
                    view->dm1InventoryChampionOrdinal == 0,
                    "C161 commits renamed native candidate and clears G0299/G0423");
        return;
    }
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        const int count = profile->runtime.party_state.ChampionCount;
        expect_true(M11_GameView_HandlePointerButton(
                        view, 130, 115, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_IGNORED &&
                    view->candidateMirrorPanelActive &&
                    profile->runtime.party_state.ChampionCount == count,
                    "Amiga C160 ignores secondary mouse input");
    }
    initial_direction = profile->runtime.party_dir;
    /* A31/A35 does not merely share the C026 atlas: its native C040 page
     * reaches COMMAND.C's zone-resolved G0457 route.  Exercise the actual
     * C160 pointer box after the occupied-hand rejection above.  Calling
     * the public confirmation helper here used to leave that final native
     * C026 -> C040 -> C160 handoff untested.  ReDMCSB COMMAND.C:508-511
     * maps C160 through M664; the A31/A35 literal rectangle is
     * x=104..158/y=86..142. */
    expect_true(((profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
                  profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
                  profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
                  profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI)
                     ? M11_GameView_HandlePointerButton(
                           view, 130, 115, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                           M11_GAME_INPUT_REDRAW
                     : M11_GameView_ConfirmMirrorCandidate(view, 0) == 1) &&
                    !view->candidateMirrorPanelActive &&
                    view->world.party.championCount == 1 &&
                    view->world.party.activeChampionIndex == 0 &&
                    profile->runtime.party_state.ChampionCount == 1 &&
                    profile->runtime.party_state.LeaderIndex == 0,
                label);
    if ((profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) &&
        !view->inventoryPanelActive && !view->candidateMirrorPanelActive &&
        view->dm1InventoryChampionOrdinal == 0) {
        expect_true(M11_GameView_HandlePointerButton(
                        view, 20, 8, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_IGNORED,
                    "Amiga G0455 leaves the status tile gap inert");
        if (profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_READY_HAND] == THING_NONE &&
            profile->runtime.party_state.LeaderHandThing == THING_NONE) {
            expect_true(M11_GameView_HandlePointerButton(
                            view, 10, 15, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                            M11_GAME_INPUT_IGNORED &&
                        view->world.party.activeChampionIndex == 0,
                        "Amiga G0455 empty hand does not select the champion");
        }
        expect_true(M11_GameView_HandlePointerButton(
                        view, 20, 3, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW,
                    "Amiga G0455 selects the champion through the name row");
    }
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        /* G0447's right C007..C010 opens the clicked status owner.
         * MEDIA720 omits G0448 C083; G0449 C011 closes C017 globally. */
        expect_true(M11_GameView_HandlePointerButton(
                        view, 10, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        view->inventoryPanelActive,
                    "Amiga status right-click opens C017 for the native champion");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 117, 114, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        !view->inventoryPanelActive,
                    "Amiga C017 right-click dispatch retains G0449 C011 close");
        /* A31/A35 G0447 has a distinct 24x29 C007 bar at x=43..66;
         * this is not the PC34 inherited hit box.  Confirm the native
         * original GRAPHICS.DAT/GAMEBLOCK handoff reaches C017 through the
         * real Amiga left-click command. */
        expect_true(M11_GameView_HandlePointerButton(
                        view, 43, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW && view->inventoryPanelActive &&
                        M11_GameView_HandlePointerButton(
                            view, 43, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW && !view->inventoryPanelActive,
                    "Amiga C007 bar opens and closes C017 through native G0447 geometry");
        /* C696 C113/C115 of the A31M/A35 media are 19x14 cells at x=281 and
         * x=301, not the PC34 C113 zone. Exercise its real F0070 durable
         * GAMEBLOCK transaction on this source-loaded native profile. */
        profile->runtime.party_state.PartyDirection = 0;
        profile->runtime.party_state.Champions[0].Cell = 0;
        profile->runtime.party_state.Champions[0].Direction = 0;
        profile->runtime.party_state.Champions[0].Attributes = 0;
        view->csbAmigaHeldChampionIconOrdinal = 0;
        expect_true(M11_GameView_HandlePointerButton(
                        view, 290, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        view->csbAmigaHeldChampionIconOrdinal == 1 &&
                        profile->runtime.party_state.Champions[0].Cell == 0,
                    "Amiga C125 picks up the source GAMEBLOCK formation icon");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 310, 20, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        view->csbAmigaHeldChampionIconOrdinal == 0 &&
                        profile->runtime.party_state.Champions[0].Cell == 2 &&
                        (profile->runtime.party_state.Champions[0].Attributes &
                         CSB_V1_F0070_ATTRIBUTE_ICON_DIRTY_PC34) != 0,
                    "Amiga C127 releases the picked icon through native F0070");
        /* G0453 C116 enters the source action menu; G0452 C112 then takes
         * the F0371 -> F0391(-1) -> F0388 pass route.  Use the real
         * GAMEBLOCK champion admitted above, rather than a model party. */
        expect_true(M11_GameView_HandlePointerButton(
                        view, 234, 86, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                    M11_GameView_GetActingChampionOrdinal(view) == 1u &&
                    M11_GameView_HandlePointerButton(
                        view, 285, 77, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                    M11_GameView_GetActingChampionOrdinal(view) == 0u,
                    "Amiga C116/C112 uses native action entry and pass closure");
        /* COMMAND.C G0447/G0454 sends C100 to F0370 and then C101/C107 to
         * CASTER.C F0399/F0400.  The latter two mutate GAMEBLOCK's raw
         * Incantation/SymbolStep fields, which is the durable native proof
         * independent of the platform cursor raster. */
        /* F0280 chose the caster when the mirror opened, so F0394 finds
         * the same champion again and the click changes nothing. */
        expect_true(M11_GameView_HandlePointerButton(
                        view, 234, 43, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_IGNORED && view->spellPanelOpen,
                    "Amiga C100 keeps the caster F0280 chose");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 235, 51, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                    profile->runtime.party_state.Champions[0]
                        .Incantation[0] == 0x60 &&
                    profile->runtime.party_state.Champions[0].SymbolStep == 1u,
                    "Amiga C101 writes F0399 incantation fields into GAMEBLOCK");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 306, 64, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                    profile->runtime.party_state.Champions[0]
                        .Incantation[0] == 0 &&
                    profile->runtime.party_state.Champions[0].SymbolStep == 0u,
                    "Amiga C107 deletes F0400 incantation fields in GAMEBLOCK");
    }
    expect_true(M11_GameView_HandleInput(view, M12_MENU_INPUT_TURN_RIGHT) ==
                    M11_GAME_INPUT_REDRAW &&
                    profile->runtime.party_dir ==
                        ((initial_direction + 1) & 3) &&
                    view->csbState.party_dir == profile->runtime.party_dir,
                "native handoff retains source movement after champion confirmation");
    if (found_pose && profile->runtime.dungeon_handle) {
        const CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
        const int front_x = profile->runtime.party_x +
            (int[]){ 0, 1, 0, -1 }[initial_direction & 3];
        const int front_y = profile->runtime.party_y +
            (int[]){ -1, 0, 1, 0 }[initial_direction & 3];
        const int first_thing = csb_v1_dungeon_get_first_thing(
            dungeon, profile->runtime.current_level, front_x, front_y);
        const uint8_t *record = first_thing >= 0
            ? csb_v1_dungeon_get_thing_record(dungeon, (uint16_t)first_thing,
                                               NULL, NULL, NULL)
            : NULL;
        const uint16_t type_data = record
            ? (uint16_t)(record[2] | ((uint16_t)record[3] << 8)) : 0xFFFFu;
        expect_true(record != NULL && (type_data & 0x007Fu) == 0u,
                    "native C160 confirmation disables the real front C127 sensor");
    }
    {
        /* A second real mirror makes G0423/G0299 differ from G0411.
         * Restore the original pose after the probe for subsequent tests. */
        const int old_map = view->world.party.mapIndex;
        const int old_x = view->world.party.mapX;
        const int old_y = view->world.party.mapY;
        const int old_dir = view->world.party.direction;
        const int old_level = profile->runtime.current_level;
        const int old_rx = profile->runtime.party_x;
        const int old_ry = profile->runtime.party_y;
        const int old_rd = profile->runtime.party_dir;
        int second_ordinal = -1;
        const int found = native_handoff_find_live_c127_pose(view, &second_ordinal);
        if (found) {
            profile->runtime.current_level = view->world.party.mapIndex;
            profile->runtime.party_x = view->world.party.mapX;
            profile->runtime.party_y = view->world.party.mapY;
            profile->runtime.party_dir = view->world.party.direction & 3;
            profile->runtime.party_state.PartyMapX = profile->runtime.party_x;
            profile->runtime.party_state.PartyMapY = profile->runtime.party_y;
            profile->runtime.party_state.PartyDirection = profile->runtime.party_dir;
        }
        const int selected = found && M11_GameView_SelectFrontMirrorCandidate(view);
        expect_true(selected && view->candidateMirrorPartyIndex == 1 &&
                    view->dm1InventoryChampionOrdinal == 2 &&
                    profile->runtime.candidate_champion_ordinal == 2 &&
                    profile->runtime.party_state.LeaderIndex == 0,
                    "second C127 uses G0423/G0299 independently of the leader");
        if (selected) {
            const uint32_t before_tick = profile->runtime.game_time;
            (void)M11_GameView_AdvanceIdleTick(view);
            expect_true(profile->runtime.game_time != before_tick &&
                        view->candidateMirrorPanelActive &&
                        view->inventoryPanelActive &&
                        view->dm1InventoryChampionOrdinal == 2 &&
                        profile->runtime.candidate_champion_ordinal == 2 &&
                        profile->runtime.party_state.LeaderIndex == 0,
                        "idle preserves second candidate inventory instead of leader");
            expect_true(M11_GameView_CancelMirrorCandidate(view) &&
                        profile->runtime.party_state.ChampionCount == 1 &&
                        profile->runtime.candidate_champion_ordinal == 0 &&
                        view->dm1InventoryChampionOrdinal == 0,
                        "C162 removes only the second candidate");
        }
        view->world.party.mapIndex = old_map;
        view->world.party.mapX = old_x;
        view->world.party.mapY = old_y;
        view->world.party.direction = old_dir;
        profile->runtime.current_level = old_level;
        profile->runtime.party_x = old_rx;
        profile->runtime.party_y = old_ry;
        profile->runtime.party_dir = old_rd;
        profile->runtime.party_state.PartyMapX = old_rx;
        profile->runtime.party_state.PartyMapY = old_ry;
        profile->runtime.party_state.PartyDirection = old_rd;
        view->csbState.current_level = old_level;
        view->csbState.party_x = old_rx;
        view->csbState.party_y = old_ry;
        view->csbState.party_dir = old_rd;
    }
}

static int frame_matches_source_rect(const unsigned char* frame,
                                     const CSB_V1_StartupRuntimeSurface_PC34* source,
                                     int source_x,
                                     int source_y,
                                     int dest_x,
                                     int dest_y,
                                     int width,
                                     int height) {
    int row;

    if (!frame || !source || !source->valid || !source->pixels ||
        source_x < 0 || source_y < 0 || dest_x < 0 || dest_y < 0 ||
        width <= 0 || height <= 0 || source_x + width > source->width ||
        source_y + height > source->height || dest_x + width > 320 ||
        dest_y + height > 200) {
        return 0;
    }
    for (row = 0; row < height; ++row) {
        if (memcmp(frame + (size_t)(dest_y + row) * 320u + (size_t)dest_x,
                   source->pixels +
                       (size_t)(source_y + row) * (size_t)source->width +
                       (size_t)source_x,
                   (size_t)width) != 0) {
            return 0;
        }
    }
    return 1;
}

static int frame_matches_asset_slot_rect(const unsigned char *frame,
                                         const M11_AssetSlot *source,
                                         int source_x, int source_y,
                                         int dest_x, int dest_y,
                                         int width, int height)
{
    int row;

    if (!frame || !source || !source->loaded || !source->pixels ||
        source_x < 0 || source_y < 0 || dest_x < 0 || dest_y < 0 ||
        width <= 0 || height <= 0 ||
        source_x + width > source->width ||
        source_y + height > source->height || dest_x + width > 320 ||
        dest_y + height > 200) {
        return 0;
    }
    for (row = 0; row < height; ++row) {
        if (memcmp(frame + (size_t)(dest_y + row) * 320u +
                       (size_t)dest_x,
                   source->pixels +
                       (size_t)(source_y + row) * source->width +
                       (size_t)source_x,
                   (size_t)width) != 0) {
            return 0;
        }
    }
    return 1;
}

static int title_capture_hash_matches_real_source(
    const CSB_V1_StartupRuntimeAssetSession_PC34* session,
    int title_frame,
    unsigned int source_tick,
    uint32_t expected_hash)
{
    CSB_V1_StartupRuntimeAssetSession_PC34 candidate;
    CSB_V1_StartupRenderState_PC34 state;
    CSB_V1_StartupRenderPlan_PC34 plan;
    CSB_V1_StartupRuntimeHostSurfaceReceipt_PC34 host;
    int matches;

    if (!session || !expected_hash) return 0;
    candidate = *session;
    memset(&state, 0, sizeof(state));
    memset(&plan, 0, sizeof(plan));
    memset(&host, 0, sizeof(host));
    state.entrance_active = 1;
    state.title_active = 1;
    state.title_frame = title_frame;
    if (!csb_v1_startup_source_render_plan_from_state_pc34(&state, &plan) ||
        !csb_v1_boot_startup_title_capture_plan_admit_pc34(
            &plan, title_frame) ||
        !csb_v1_boot_startup_runtime_host_surface_receipt_from_session_pc34(
            &candidate, &plan, source_tick, &host)) {
        csb_v1_boot_startup_runtime_host_surface_receipt_release_pc34(&host);
        return 0;
    }
    matches = host.valid && host.raster.title_composited &&
        host.raster.pixel_hash == expected_hash;
    csb_v1_boot_startup_runtime_host_surface_receipt_release_pc34(&host);
    return matches;
}

static void capture_csb_opening_sequence(M11_GameViewState *view) {
    CSB_V1_StartupRuntimeAssetSession_PC34 *session;
    const CSB_V1_StartupRuntimeSurface_PC34 *left;
    const CSB_V1_StartupRuntimeSurface_PC34 *right;
    unsigned char frame[320 * 200];
    unsigned int step_count;
    unsigned int step;
    int tick_before;

    if (!view || !view->csbStartupRuntimeAssetSession) {
        expect_true(0, "M11 CSB opening capture has a source session");
        return;
    }
    session = (CSB_V1_StartupRuntimeAssetSession_PC34 *)
        view->csbStartupRuntimeAssetSession;
    left = &session->surfaces.surfaces[
        CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_LEFT_PC34];
    right = &session->surfaces.surfaces[
        CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_RIGHT_PC34];
    step_count = ENTRANCE_Compat_GetDoorAnimationStepCount();
    tick_before = view->csbState.tick_count;

    for (step = 1u; step <= step_count; ++step) {
        const int left_right = 100 - 4 * ((int)step - 1);
        const int right_left = 109 + 4 * ((int)step - 1);
        const int left_w = left_right >= 0 ? left_right + 1 : 0;
        const int right_w = right_left <= 231 ? 232 - right_left : 0;
        const int left_source_x = ((int)step & 0x00fc) << 2;
        const int right_source_x = ((int)step & 0x0003) << 2;

        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(view, frame, 320, 200);
        expect_true(view->csbState.startup_entrance_active == 1 &&
                        view->csbState.startup_entrance_opening_active == 1 &&
                        view->csbState.startup_entrance_opening_step == (int)step,
                    "M11 CSB opening capture retains the source animation step");
        expect_true(left_w <= 0 ||
                        frame_matches_source_rect(frame, left,
                                                  left_source_x, 0,
                                                  0, 30, left_w, 161),
                    "M11 CSB opening capture consumes the exact C002 strip");
        expect_true(right_w <= 0 ||
                        frame_matches_source_rect(frame, right,
                                                  right_source_x, 0,
                                                  right_left, 30, right_w, 161),
                    "M11 CSB opening capture consumes the exact C003 strip");
        record_presented_real_package_frame(
            view, frame,
            "M11 CSB opening capture records a real C002/C003 package frame");

        if (step < step_count) {
            expect_true(M11_GameView_AdvanceIdleTick(view) ==
                            M11_GAME_INPUT_REDRAW,
                        "M11 CSB opening capture advances to the next source door step");
        }
    }
    {
        const uint32_t saved_expected = view->csbStartupExpectedPackageIdentity;

        view->csbStartupExpectedPackageIdentity = 0u;
        expect_true(M11_GameView_AdvanceIdleTick(view) == M11_GAME_INPUT_IGNORED &&
                        view->csbState.startup_entrance_active == 1 &&
                        view->csbState.startup_entrance_dismissed == 0,
                    "M11 CSB door handoff rejects a missing launch-owned package identity");
        view->csbStartupExpectedPackageIdentity = saved_expected;
    }
    expect_true(M11_GameView_AdvanceIdleTick(view) == M11_GAME_INPUT_REDRAW &&
                    view->csbState.startup_entrance_active == 0 &&
                    view->csbState.startup_entrance_dismissed == 1,
                "M11 CSB opening capture hands C002/C003 directly to the live HUD session");
    expect_true(view->csbState.tick_count == tick_before,
                "M11 CSB opening capture blocks gameplay ticks until F0806 completes");
}

static void drive_csb_entrance_to_wait(M11_GameViewState *view,
                                       const char *message) {
    int guard = 96;
    if (!view) {
        expect_true(0, message);
        return;
    }
    while (guard-- > 0 && view->csbState.startup_entrance_source_step < 4) {
        int tick_before = view->csbState.tick_count;
        expect_true(M11_GameView_AdvanceIdleTick(view) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 CSB launcher title/entrance source prelude redraws");
        expect_true(view->csbState.tick_count == tick_before,
                    "M11 CSB launcher title/entrance source prelude blocks runtime ticks");
    }
    expect_true(view->csbState.startup_entrance_active == 1 &&
                    view->csbState.startup_entrance_source_step == 4,
                message);
}

static void make_empty_data_dir(char out[512]) {
    int rc = snprintf(out, 512,
                      "%s%sfirestaff_csb_launcher_empty_%ld",
                      (getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp"),
                      TEST_PATH_SEP, (long)TEST_GETPID());
    if (rc > 0 && rc < 512) {
        (void)TEST_MKDIR(out);
    } else {
        out[0] = '\0';
    }
}

static const char* default_data_root(char fallback[512]) {
    const char* home = getenv("HOME");
    struct stat st;
    if (!home || !home[0]) {
        return NULL;
    }
    snprintf(fallback, 512, "%s/.firestaff/data/csb", home);
    if (stat(fallback, &st) == 0) {
        return fallback;
    }
    snprintf(fallback, 512, "%s/.firestaff/data", home);
    return fallback;
}

static void run_empty_launcher_boundary(void) {
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;
    const M12_MenuEntry* entry;
    char empty_dir[512];

    make_empty_data_dir(empty_dir);
    expect_true(empty_dir[0] != '\0',
                "CSB launcher handoff empty data dir path was created");

    init_menu_without_gallery(&menu, empty_dir, "csb");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 1);
    expect_true(entry != NULL,
                "M12 exposes a CSB menu entry at game slot 1");
    expect_true(entry && entry->gameId && strcmp(entry->gameId, "csb") == 0,
                "M12 game slot 1 gameId is \"csb\"");
    expect_true(entry && entry->available == 0,
                "CSB entry is unavailable when required assets are absent");

    menu.selectedIndex = 1;
    menu.activatedIndex = 1;
    menu.launchRequested = 1;
    menu.settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.gameId && strcmp(intent.gameId, "csb") == 0,
                "CSB launch intent carries gameId=\"csb\"");
    expect_true(intent.valid == 0,
                "CSB launch intent is invalid when assets are absent");
}

static void check_real_csb_intro_audio_preferences(const CSB_V1_BootProfile* profile) {
    M11_AudioState audio;
    M12_StartupMenuState* menu;
    int sourceSamples;
    if (!profile || !profile->swoosh_source_bound) {
        expect_skip("selected CSB profile has no authenticated PC34 swoosh sample");
        return;
    }
    menu = calloc(1, sizeof(*menu));
    expect_true(menu != NULL, "CSB intro volume probe allocates isolated menu preferences");
    if (!menu) return;
    menu->settings.audioMasterVolume = 64;
    menu->settings.audioMusicVolume = 32;
    menu->settings.audioSfxVolume = 16;
    expect_true(M11_Audio_Init(&audio), "CSB temporary intro owner initializes");
    expect_true(M11_ApplyIntroAudioPreferences(&audio, menu) &&
                    audio.masterVolume == 64 && audio.sfxVolume == 16 && audio.musicVolume == 32,
                "CSB temporary intro inherits launcher master/music/SFX");
    if (getenv("SDL_AUDIODRIVER") && strcmp(getenv("SDL_AUDIODRIVER"), "dummy") == 0)
        expect_true(M11_Audio_IsAvailable(&audio), "CSB dummy intro probe requires an SDL stream");
    expect_true(M11_Audio_SetHostPaused(&audio, 1), "CSB intro probe pauses host delivery");
    expect_true(M11_Audio_PlayCsbSwshPcm(&audio, profile->swoosh_source_bytes,
                    (int)sizeof(profile->swoosh_source_bytes), 334,
                    profile->swoosh_source_fnv1a),
                "CSB intro volume probe consumes authenticated package swoosh bytes");
    sourceSamples = audio.csbSwshPcm.sampleCount;
    if (audio.sdlStream)
        expect_true(SDL_GetAudioStreamGain((SDL_AudioStream*)audio.sdlStream) == 0.5f &&
                        SDL_GetAudioStreamQueued((SDL_AudioStream*)audio.sdlStream) > 0,
                    "quiet CSB intro queues original PCM with host master gain");
    menu->settings.audioMuted = 1;
    expect_true(M11_ApplyIntroAudioPreferences(&audio, menu) && audio.masterVolume == 0 &&
                    audio.sfxVolume == 0 && audio.hostPaused,
                "CSB intro mute preserves host pause and mutes source effects");
    expect_true(M11_Audio_PlayCsbSwshPcm(&audio, profile->swoosh_source_bytes,
                    (int)sizeof(profile->swoosh_source_bytes), 334,
                    profile->swoosh_source_fnv1a) &&
                    audio.csbSwshSourceHash == profile->swoosh_source_fnv1a &&
                    audio.csbSwshSourceByteCount == (int)sizeof(profile->swoosh_source_bytes) &&
                    audio.csbSwshPcm.sampleCount == sourceSamples,
                "muting CSB intro preserves authenticated source identity and duration");
    if (audio.sdlStream)
        expect_true(SDL_GetAudioStreamGain((SDL_AudioStream*)audio.sdlStream) == 0.0f &&
                        SDL_AudioStreamDevicePaused((SDL_AudioStream*)audio.sdlStream),
                    "CSB intro mute reaches SDL without releasing pause");
    M11_Audio_Shutdown(&audio);
    free(menu);
}

static void run_real_launcher_handoff_if_available(void) {
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;
    M11_GameViewState view;
    M11_BootProbeReceipt probe;
    CSB_V1_StartupRealReceipt real_package;
    const M12_MenuEntry* entry;
    const M12_AssetVersionStatus* pc34_version;
    char real_dir[512];
    const char* data_dir = default_data_root(real_dir);
    unsigned char framebuffer[320 * 200];
    unsigned char title_presents_frame[320 * 200];
    unsigned char title_chaos_frame[320 * 200];
    unsigned char title_strikes_frame[320 * 200];
    unsigned char entrance_closed_frame[320 * 200];
    unsigned char entrance_opening_frame[320 * 200];
    unsigned char first_live_dungeon_frame[320 * 200];
    unsigned char movement_base_frame[320 * 200];
    int tick_before;
    int entrance_frame_before;

    if (!data_dir || !data_dir[0]) {
        expect_skip("HOME is unset; no default Firestaff data root");
        return;
    }

    /* This is an M12 -> M11 integration route, so admit only the same
     * hash-verified PC34 pair consumed by ReDMCSB/CSBWin.  In particular,
     * an otherwise launchable directory must not promote a fallback surface
     * into the title, door, or terminal HUD assertions below. */
    csb_v1_startup_real_receipt_init(&real_package);
    if (csb_v1_startup_real_scan_and_receipt(data_dir, 4, &real_package) !=
            CSB_V1_STARTUP_REAL_OK ||
        !real_package.matched ||
        real_package.variant_id != CSB_V1_VARIANT_REFERENCE_I34_EN ||
        real_package.graphics_kind != CSB_V1_ASSET_GFX_ARCHIVE_GRAPHICS ||
        real_package.receipt_hash == 0u) {
        expect_skip("no hash-verified PC34 CSB package under default data root");
        return;
    }

    init_menu_without_gallery(&menu, data_dir, "csb");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 1);
    if (!entry || !entry->available ||
        !M12_AssetStatus_GameAvailable(&menu.assetStatus, "csb")) {
        expect_skip("no launchable CSB data under default data root");
        return;
    }

    /* This probe proves the PC34 TITLE.C -> ENTRANCE.C route.  A persisted
     * launcher selection is user state and may legitimately name Atari,
     * Amiga, or FM Towns instead; never let it silently change this
     * PC34-specific assertion set.  ReDMCSB TITLE.C F0437 and ENTRANCE.C
     * F0806 are not the owner of those platform-native startup programs. */
    {
        const int pc34_index =
            M12_AssetStatus_FindVersionIndex("csb", "pc34-en");
        pc34_version = pc34_index >= 0
            ? M12_AssetStatus_GetVersion(&menu.assetStatus, "csb",
                                         (size_t)pc34_index)
            : NULL;
        if (!pc34_version || !pc34_version->matched) {
            expect_skip("no M12-launchable PC34 CSB package at requested data root");
            M12_StartupMenu_Destroy(&menu);
            return;
        }
        menu.gameOptions[1].versionIndex = pc34_index;
    }

    menu.selectedIndex = 1;
    menu.activatedIndex = 1;
    menu.launchRequested = 1;
    {
        CSB_V1_CSBWinSaveCorpusDiscoveryReceipt_PC34 discovery;
        memset(&discovery, 0, sizeof(discovery));
        discovery.valid = 1;
        discovery.admitted_count = 1u;
        discovery.candidate.valid = 1;
        discovery.candidate.candidate_hash = 0x9ac34e71u;
        snprintf(discovery.candidate.source_path,
                 sizeof(discovery.candidate.source_path), "%s", "csb-save");
        snprintf(menu.quickResumeGameId, sizeof(menu.quickResumeGameId), "%s", "csb");
        snprintf(menu.quickResumeSavePath, sizeof(menu.quickResumeSavePath), "%s", "csb-save");
        expect_true(M12_StartupMenu_ConsumeCSBSaveCandidateDiscovery(
                        &menu, &discovery) == 1,
                    "M12 accepts the current CSB discovery identity");
        snprintf(discovery.candidate.source_path,
                 sizeof(discovery.candidate.source_path), "%s", "stale-save");
        expect_true(M12_StartupMenu_ConsumeCSBSaveCandidateDiscovery(
                        &menu, &discovery) == 0 &&
                        menu.csbSaveCandidateIdentity == 0u,
                    "M12 rejects stale CSB discovery identity");
        expect_true(M12_StartupMenu_ConsumeCSBSaveCandidateDiscovery(
                        &menu, NULL) == 0 && menu.csbSaveCandidateIdentity == 0u,
                    "M12 rejects missing CSB discovery identity");
        snprintf(menu.quickResumeGameId, sizeof(menu.quickResumeGameId), "%s", "dm1");
        expect_true(M12_StartupMenu_ConsumeCSBSaveCandidateDiscovery(
                        &menu, &discovery) == 0 &&
                        menu.csbSaveCandidateIdentity == 0u,
                    "M12 rejects non-CSB discovery identity route");
        menu.quickResumeGameId[0] = '\0';
        menu.quickResumeSavePath[0] = '\0';
    }
    M12_StartupMenu_BindCSBSaveCandidateIdentity(&menu, 0x9ac34e71u);
    menu.settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu.gameOptions[1].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu.settings.audioMasterVolume = 83;
    menu.settings.audioMusicVolume = 61;
    menu.settings.audioSfxVolume = 47;
    menu.settings.audioMuted = 0;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.valid == 1,
                "M12 CSB launch intent is valid with real staged data");
    expect_true(intent.presentationMode == M12_PRESENTATION_V1_ORIGINAL,
                "M12 CSB launch intent uses V1 original presentation");
    if (!intent.valid) {
        return;
    }

    M11_GameView_Init(&view);
    if (!M11_GameView_OpenSelectedMenuEntry(&view, &menu)) {
        expect_true(0, "M11 opens the selected PC34 CSB menu entry");
        M11_GameView_Shutdown(&view);
        M12_StartupMenu_Destroy(&menu);
        return;
    }
    check_real_csb_intro_audio_preferences((const CSB_V1_BootProfile*)view.csbBootProfile);
    expect_true(1, "M11 opens the selected PC34 CSB menu entry");
    expect_true(view.startedFromLauncher == 1,
                "M11 marks CSB startup as launcher-started");
    expect_true(view.active == 1,
                "M11 CSB launcher handoff leaves view active");
    expect_true(view.sourceKind == M11_GAME_SOURCE_CSB_BOOT,
                "M11 CSB launcher handoff claims CSB boot source");
    expect_true(view.csbBootProfile != NULL,
                "M11 CSB launcher handoff owns a CSB boot profile");
    {
        int master = -1;
        int sfx = -1;
        int music = -1;
        int ui = -1;
        expect_true(M11_Audio_GetVolumes(&view.audioState, &master, &sfx,
                                         &music, &ui) == 1 &&
                        master == 83 && music == 61 && sfx == 47 && ui == 47,
                    "M11 CSB launcher consumes M12 audio volumes at runtime");
    }
    expect_true(view.csbStartupRuntimeAssetSession != NULL &&
                    ((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                         view.csbStartupRuntimeAssetSession)->valid &&
                    ((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                         view.csbStartupRuntimeAssetSession)
                        ->rejects_legacy_wrappers,
                "M11 CSB launcher handoff owns source-session startup surfaces");
    expect_true(((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                     view.csbStartupRuntimeAssetSession)
                    ->csbSaveCandidateIdentity == 0x9ac34e71u,
                "M11 CSB launcher preserves the M12 CSB candidate identity in its session");
    expect_true(((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                     view.csbStartupRuntimeAssetSession)->real_asset_matched &&
                    real_package.assets_verified &&
                    real_package.graphics_verified &&
                    real_package.dungeon_verified,
                "M11 CSB launcher session is bound to the hash-verified PC34 package");
    expect_true(((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                     view.csbStartupRuntimeAssetSession)->csbStartupPackageIdentity != 0u,
                "M11 CSB ordinary hash-verified boot publishes a startup package identity");
    expect_true(view.csbStartupExpectedPackageIdentity ==
                    ((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                         view.csbStartupRuntimeAssetSession)
                        ->csbStartupPackageIdentity,
                "M11 CSB title session retains the launch-owned package identity");
    expect_true(view.csbState.startup_entrance_active == 1 &&
                    view.csbState.startup_entrance_dismissed == 0,
                "M11 CSB launcher handoff stops at startup title/entrance");
    expect_true(view.csbState.startup_title_active == 1 &&
                    view.csbState.startup_title_source_step == 1 &&
                    view.csbState.startup_entrance_source_step == 0,
                "M11 CSB launcher handoff starts at the source title prelude");
    expect_true(view.csbState.startup_entrance_last_command ==
                    ENTRANCE_COMPAT_RUNTIME_COMMAND_NONE,
                "M11 CSB launcher handoff has no recycled entrance command");
    expect_true(view.csbState.startup_import_available == 0,
                "M11 CSB normal launcher handoff has no import panel armed");
    expect_true(M11_GameView_GetBootProbeReceipt(&view, &probe) == 1,
                "M11 CSB startup exposes boot probe receipt at title prelude");
    expect_true(probe.startupActive == 1 &&
                    probe.startupInputReady == 0 &&
                    probe.startupHudMenuReady == 0,
                "M11 CSB title prelude blocks startup input/HUD through receipt");
    expect_true(probe.startupTitleReady == 0 &&
                    probe.startupHudMenuKind ==
                        CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34,
                "M11 CSB title prelude receipt has no HUD menu route");

    {
        CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        const uint32_t saved_expected = view.csbStartupExpectedPackageIdentity;
        const uint32_t saved_current = session->csbStartupPackageIdentity;

        view.csbStartupExpectedPackageIdentity = 0u;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0 &&
                        M11_GameView_GetPresentationSpecialPalette(&view) < 0,
                    "M11 CSB title rejects a missing launch-owned package identity");
        view.csbStartupExpectedPackageIdentity = saved_expected ^ 1u;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB title rejects a stale launch-owned package identity");
        view.csbStartupExpectedPackageIdentity = saved_expected;
        session->csbStartupPackageIdentity = saved_current ^ 1u;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB title rejects a drifted current package identity");
        session->csbStartupPackageIdentity = saved_current;
    }

    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 0,
                "M11 CSB launcher title prelude draws a visible first frame");
    expect_true(M11_GameView_GetPresentationSpecialPalette(&view) ==
                    VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_PRESENTS,
                "M11 CSB launcher PRESENTS frame keeps C001 special palette");
    memcpy(title_presents_frame, framebuffer, sizeof(title_presents_frame));
    record_presented_real_package_frame(
        &view, title_presents_frame,
        "M11 CSB launcher records the presented C001 PRESENTS package frame");
    expect_true(view.csbStartupReleaseAppCaptureReceipt.valid &&
                    view.csbStartupReleaseLifecycleReceipt.valid &&
                    view.csbStartupReleaseLifecycleReceipt.session_generation ==
                        ((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                             view.csbStartupRuntimeAssetSession)->generation,
                "M11 CSB title delivery owns the boot release capture receipt");
    {
        const CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        uint32_t *hashes =
            view.csbStartupReleaseAppCaptureReceipt.title_runtime_phase_hashes;
        uint32_t saved_presents_hash = hashes[0];

        expect_true(title_capture_hash_matches_real_source(
                        session, 0, 1u, hashes[0]) &&
                        title_capture_hash_matches_real_source(
                        session, 60, 2u, hashes[1]) &&
                        title_capture_hash_matches_real_source(
                        session, 79, 3u, hashes[2]) &&
                        title_capture_hash_matches_real_source(
                        session, 100, 4u, hashes[3]),
                    "M11 title lifecycle captures exact real C001 PRESENTS/CHAOS/STRIKES rasters");
        hashes[0] ^= 1u;
        expect_true(!title_capture_hash_matches_real_source(
                        session, 0, 1u, hashes[0]),
                    "M11 title lifecycle rejects a legacy wrapper-derived PRESENTS hash");
        hashes[0] = saved_presents_hash;
    }
    {
        const uint32_t saved_release_hash =
            view.csbStartupReleaseLifecycleReceipt.release_capture_hash;

        view.csbStartupReleaseLifecycleReceipt.release_capture_hash ^= 1u;
        expect_true(M11_GameView_CSBPresentedFrameMatchesCurrentSource(
                        &view, title_presents_frame, 320, 200,
                        M11_GameView_GetPresentationSpecialPalette(&view)) == 0,
                    "M11 CSB rejects a title capture with stale release receipt identity");
        view.csbStartupReleaseLifecycleReceipt.release_capture_hash =
            saved_release_hash;
    }

    tick_before = view.csbState.tick_count;
    entrance_frame_before = view.csbState.startup_entrance_frame;
    expect_true(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW,
                "M11 CSB launcher entrance idle redraws the startup screen");
    expect_true(view.csbState.tick_count == tick_before,
                "M11 CSB launcher entrance blocks gameplay tick aging");
    expect_true(view.csbState.startup_entrance_frame ==
                    entrance_frame_before + 1,
                "M11 CSB launcher entrance advances only entrance frame time");
    expect_true(view.csbState.startup_title_active == 1 &&
                    view.csbState.startup_title_source_step == 1 &&
                    view.csbState.startup_entrance_source_step == 0,
                "M11 CSB launcher title prelude starts on PRESENTS before entrance");
    for (int i = 0;
         i < csb_v1_startup_title_presents_ticks_pc34() - 1 &&
         view.csbState.startup_title_active;
         ++i) {
        int tick_before_loop = view.csbState.tick_count;
        expect_true(M11_GameView_AdvanceIdleTick(&view) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 CSB launcher title prelude holds PRESENTS before zoom");
        expect_true(view.csbState.tick_count == tick_before_loop,
                    "M11 CSB launcher title prelude blocks runtime ticks");
    }
    expect_true(view.csbState.startup_title_active == 1 &&
                    view.csbState.startup_title_source_step == 2 &&
                    view.csbState.startup_entrance_source_step == 0,
                "M11 CSB launcher title prelude reaches CHAOS zoom before entrance");
    memset(title_chaos_frame, 0, sizeof(title_chaos_frame));
    M11_GameView_Draw(&view, title_chaos_frame, 320, 200);
    expect_true(count_nonzero_pixels(title_chaos_frame,
                                     sizeof(title_chaos_frame)) > 0,
                "M11 CSB launcher CHAOS title phase draws visible pixels");
    expect_true(M11_GameView_GetPresentationSpecialPalette(&view) ==
                    VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_CHAOS,
                "M11 CSB launcher CHAOS frame switches to C001 title palette");
    expect_true(count_changed_pixels(title_presents_frame,
                                     title_chaos_frame,
                                     sizeof(title_chaos_frame)) > 64,
                "M11 CSB title phases are visually distinct");
    record_presented_real_package_frame(
        &view, title_chaos_frame,
        "M11 CSB launcher records the presented C001 CHAOS package frame");
    for (int i = 0;
         i < csb_v1_startup_title_total_ticks_pc34() &&
         view.csbState.startup_title_active &&
         csb_v1_startup_title_stage_for_frame_pc34(
             view.csbState.startup_title_frame) !=
             CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34;
         ++i) {
        expect_true(M11_GameView_AdvanceIdleTick(&view) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 CSB launcher title prelude advances CHAOS before STRIKES BACK");
    }
    expect_true(view.csbState.startup_title_active == 1 &&
                    csb_v1_startup_title_stage_for_frame_pc34(
                        view.csbState.startup_title_frame) ==
                        CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34 &&
                    view.csbState.startup_title_source_step == 22,
                "M11 CSB launcher title prelude reaches the source STRIKES BACK phase");
    memset(title_strikes_frame, 0, sizeof(title_strikes_frame));
    M11_GameView_Draw(&view, title_strikes_frame, 320, 200);
    {
        const CSB_V1_StartupRuntimeSurface_PC34 *strikes =
            &((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                  view.csbStartupRuntimeAssetSession)
                 ->surfaces.surfaces[
                     CSB_V1_STARTUP_RUNTIME_SURFACE_STRIKES_BACK_PC34];
        int row_matches = strikes->valid && strikes->width == 320 &&
            strikes->height == 57 && strikes->transparent_color == 0;
        int row;

        for (row = 0; row_matches && row < strikes->height; ++row) {
            if (memcmp(title_strikes_frame + (size_t)(118 + row) * 320u,
                       strikes->pixels + (size_t)row * strikes->width,
                       (size_t)strikes->width) != 0) {
                row_matches = 0;
            }
        }
        expect_true(row_matches,
                    "M11 CSB launcher STRIKES BACK frame consumes C001 source bytes at C426 geometry");
    }
    expect_true(M11_GameView_GetPresentationSpecialPalette(&view) ==
                    VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_STRIKES,
                "M11 CSB launcher STRIKES BACK frame keeps the C426 special palette");
    expect_true(count_changed_pixels(title_chaos_frame,
                                     title_strikes_frame,
                                     sizeof(title_strikes_frame)) > 64,
                "M11 CSB CHAOS and STRIKES BACK title captures are visually distinct");
    record_presented_real_package_frame(
        &view, title_strikes_frame,
        "M11 CSB launcher records the presented C001 STRIKES BACK package frame");
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                    M11_GAME_INPUT_IGNORED,
                "M11 CSB launcher title/entrance ignores Enter before source wait loop");
    drive_csb_entrance_to_wait(
        &view,
        "M11 CSB launcher entrance reaches source wait loop before commands");
    expect_true(view.csbState.startup_title_active == 0 &&
                    view.csbState.startup_title_source_step == 0,
                "M11 CSB launcher title prelude completed before entrance input");
    expect_true(M11_GameView_GetBootProbeReceipt(&view, &probe) == 1,
                "M11 CSB startup exposes boot probe receipt at entrance wait loop");
    expect_true(probe.startupActive == 1 &&
                    probe.startupInputReady == 1 &&
                    probe.startupHudMenuReady == 1,
                "M11 CSB entrance wait loop is input/HUD-ready through receipt");
    expect_true(probe.startupHudMenuKind ==
                    CSB_V1_BOOT_STARTUP_HUD_MENU_ENTRANCE_PC34,
                "M11 CSB entrance wait loop consumes entrance HUD draw receipt");
    expect_true(probe.startupHudMenuOptionCount >= 3 &&
                    probe.startupSelectedCommandId ==
                        CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
                "M11 CSB entrance wait loop receipt owns menu options and selection");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    expect_true(view.csbStartupF0128EntranceBound &&
                    view.csbStartupF0128EntranceSourceTick ==
                        (uint32_t)csb_v1_startup_title_total_ticks_pc34() +
                            (uint32_t)view.csbState.startup_entrance_frame + 1u &&
                    view.csbStartupF0128EntranceSessionGeneration ==
                        ((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                             view.csbStartupRuntimeAssetSession)->generation &&
                    view.csbStartupF0128EntranceMaterialReceipt.valid &&
                    view.csbStartupF0128EntranceRasterReceipt.valid,
                "M11 CSB retains its self-owned F0128 receipt before C002/C003 composition");
    expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 1000,
                "M11 CSB launcher entrance draws a nonblank wait-loop frame");
    memcpy(entrance_closed_frame, framebuffer, sizeof(entrance_closed_frame));
    record_presented_real_package_frame(
        &view, entrance_closed_frame,
        "M11 CSB launcher records the presented closed-door package frame");

    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                    M11_GAME_INPUT_REDRAW,
                "M11 CSB launcher entrance accepts explicit Enter command");
    expect_true(view.audioState.csbPc34RuntimeSoundAccepted &&
                    view.audioState.csbPc34RuntimeSoundByteCount > 0 &&
                    view.audioState.csbPc34RuntimeSoundTimerDivisor == 112 &&
                    view.audioState.csbPc34RuntimeSoundHash != 0u &&
                    view.audioState.csbPc34RuntimeSoundSourceVolume == 1,
                "M11 CSB Prison Enter plays the authenticated PC34 C01 switch sample before the door delay");
    for (int i = 0;
         i < csb_v1_startup_entrance_pre_open_delay_ticks_pc34() + 1 &&
         view.csbState.startup_entrance_active &&
         view.csbState.startup_entrance_opening_delay_ticks > 0;
         ++i) {
        expect_true(M11_GameView_AdvanceIdleTick(&view) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 CSB launcher entrance advances to visible door opening");
    }
    expect_true(view.csbState.startup_entrance_opening_delay_ticks == 0,
                "M11 CSB launcher entrance leaves pre-open delay");
    expect_true(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW &&
                    view.csbState.startup_entrance_opening_step == 1,
                "M11 CSB launcher publishes the first C002/C003 door step after the source delay");
    memset(entrance_opening_frame, 0, sizeof(entrance_opening_frame));
    M11_GameView_Draw(&view, entrance_opening_frame, 320, 200);
    expect_true(count_changed_pixels(entrance_closed_frame,
                                     entrance_opening_frame,
                                     sizeof(entrance_opening_frame)) > 64,
                "M11 CSB entrance opening visibly changes the door frame");
    record_presented_real_package_frame(
        &view, entrance_opening_frame,
        "M11 CSB launcher records the presented opening-door package frame");
    {
        const CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        const CSB_V1_StartupRuntimeSurface_PC34 *left =
            &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_LEFT_PC34];
        const CSB_V1_StartupRuntimeSurface_PC34 *right =
            &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_RIGHT_PC34];

        /* ReDMCSB ENTRANCE.C F0438/F0807 lines 142-304: the first
         * visible PC34 step draws C002[0..100] and C003[4..126] at y=30.
         * CSBWin Graphics.cpp ReadGraphic is the matching archive-read
         * boundary for those two resident source surfaces. */
        expect_true(view.csbState.startup_entrance_opening_step == 1,
                    "M11 CSB launcher captures the first visible source door step");
        expect_true(left->valid && left->source_asset_id == 2 &&
                        left->width >= 101 && left->height >= 161 &&
                        frame_matches_source_rect(entrance_opening_frame,
                                                  left, 0, 0, 0, 30, 101,
                                                  161),
                    "M11 CSB opening capture consumes C002 first-step bytes at PC34 geometry");
        expect_true(right->valid && right->source_asset_id == 3 &&
                        right->width >= 127 && right->height >= 161 &&
                        frame_matches_source_rect(entrance_opening_frame,
                                                  right, 4, 0, 109, 30, 123,
                                                  161),
                    "M11 CSB opening capture consumes C003 first-step bytes at PC34 geometry");
    }
    {
        CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        CSB_V1_StartupGraphicDecodeReceipt_PC34 saved_receipt;

        saved_receipt = session->surfaces.surfaces[
            CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_LEFT_PC34].decode_receipt;
        session->surfaces.surfaces[
            CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_LEFT_PC34]
            .decode_receipt.ended_at_record_boundary = 0;
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB opening handoff rejects a stale C002 package plan");
        session->surfaces.surfaces[
            CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_LEFT_PC34]
            .decode_receipt = saved_receipt;

        saved_receipt = session->surfaces.surfaces[
            CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_RIGHT_PC34].decode_receipt;
        session->surfaces.surfaces[
            CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_RIGHT_PC34]
            .decode_receipt.ended_at_record_boundary = 0;
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB opening handoff rejects a stale C003 package plan");
        session->surfaces.surfaces[
            CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_RIGHT_PC34]
            .decode_receipt = saved_receipt;
    }
    capture_csb_opening_sequence(&view);
    expect_true(view.csbState.startup_entrance_last_command ==
                    ENTRANCE_COMPAT_RUNTIME_COMMAND_ENTER_DUNGEON,
                "M11 CSB launcher handoff records source enter-dungeon command");
    expect_true(((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                     view.csbStartupRuntimeAssetSession)->playback.stage ==
                    CSB_V1_STARTUP_PLAYBACK_STAGE_HUD_PC34,
                "M11 CSB launcher door completion releases the same source session to HUD");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    expect_true(view.csbState.level_loaded == 1 &&
                    view.csbState.current_level >= 0,
                "M11 CSB post-entrance handoff retains the loaded source dungeon");
    expect_true(view.csbState.runtime_viewport_source_session_ready == 1 &&
                    view.csbState.runtime_viewport_source_session_generation ==
                        ((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                             view.csbStartupRuntimeAssetSession)->generation &&
                    view.csbState.runtime_viewport_pixel_hash != 0u &&
                    view.csbState.runtime_viewport_draw_counts_hash != 0u,
                "M11 CSB first F0128 dungeon frame consumes the terminal PC3.4 session receipt");
    expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 0,
                "M11 CSB first F0128 dungeon frame has visible source pixels");
    {
        int runtime_tick;

        /* The SDL loop continues to advance the CSB runtime after F0806
         * releases the Prison doors.  Keep this integration route alive for
         * several source ticks: a first-frame-only receipt is not enough for
         * the real app, where the next present must still have an F0128 page. */
        for (runtime_tick = 0; runtime_tick < 4; ++runtime_tick) {
            expect_true(M11_GameView_AdvanceIdleTick(&view) ==
                            M11_GAME_INPUT_REDRAW,
                        "M11 CSB runtime tick redraws after Prison handoff");
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            expect_true(view.csbState.runtime_viewport_source_session_ready == 1,
                        "M11 CSB keeps a source-backed viewport after Prison handoff ticks");
            expect_true(count_nonzero_pixels(framebuffer,
                                             sizeof(framebuffer)) > 0,
                        "M11 CSB keeps visible pixels after Prison handoff ticks");
        }
    }
    {
        const uint32_t saved_expected = view.csbStartupExpectedPackageIdentity;

        view.csbStartupExpectedPackageIdentity = 0u;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB live HUD rejects a missing launch-owned package identity");
        view.csbStartupExpectedPackageIdentity = saved_expected ^ 1u;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB live HUD rejects a stale launch-owned package identity");
        view.csbStartupExpectedPackageIdentity = saved_expected;
    }
    {
        const CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        const CSB_V1_BootProfile *profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        CSB_V1_CSBWinDSASaveRuntimeHandoffReceipt_PC34 dsa_receipt;
        CSB_V1_CSBWinDSARestoredTimerExecutionReceipt_PC34 timer_outcome;

        /* Receipt-only lifecycle coverage: M11 names the existing source
         * session and Dungeon.dat, but never provides DSA program bytes or
         * invokes a DSA action. The admission test owns byte structure. */
        memset(&dsa_receipt, 0, sizeof(dsa_receipt));
        dsa_receipt.valid = 1;
        dsa_receipt.source_admission_consumed = 1;
        dsa_receipt.save_handoff_consumed = 1;
        dsa_receipt.dungeon_identity_current = 1;
        dsa_receipt.startup_session_consumed = 1;
        dsa_receipt.runtime_chain_consumed = 1;
        dsa_receipt.save_fnv1a = 0x41u;
        dsa_receipt.gameblock_fnv1a = 0x42u;
        dsa_receipt.source_admission_hash = 0x43u;
        dsa_receipt.startup_session_generation = session->generation;
        dsa_receipt.startup_source_tick = session->source_tick;
        dsa_receipt.runtime_game_time = profile->runtime.game_time;
        dsa_receipt.imported_action_count = 1;
        dsa_receipt.handoff_hash = 0x44u;
        snprintf(dsa_receipt.dungeon_md5, sizeof(dsa_receipt.dungeon_md5),
                 "%s", profile->dungeon_md5);
        expect_true(M11_GameView_BindCSBDSASaveRuntimeHandoff(
                        &view, &dsa_receipt) == 1,
                    "M11 CSB admits a complete receipt-bound DSA runtime route");
        memset(&timer_outcome, 0, sizeof(timer_outcome));
        timer_outcome.valid = 1;
        timer_outcome.handoff_consumed = 1;
        timer_outcome.session_current = 1;
        timer_outcome.save_identity_current = 1;
        timer_outcome.tick_order_current = 1;
        timer_outcome.timer_record_consumed = 1;
        timer_outcome.local_state_consumed = 1;
        timer_outcome.opcode_body_admitted = 1;
        timer_outcome.action_executed = 1;
        timer_outcome.save_fnv1a = dsa_receipt.save_fnv1a;
        timer_outcome.startup_session_generation = session->generation;
        timer_outcome.startup_source_tick = session->source_tick;
        timer_outcome.runtime_game_time = profile->runtime.game_time;
        timer_outcome.bridge_hash = 1u;
        expect_true(!M11_GameView_CommitCSBDSARestoredTimerOutcome(
                        &view, &timer_outcome) &&
                        !view.csbDsaRestoredTimerTransactionRequired,
                    "M11 CSB rejects an unbacked timer outcome without mutating its route");
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(view.csbState.runtime_viewport_source_session_ready == 1,
                    "M11 CSB preserves the live viewport for a current DSA receipt");
        view.csbDsaSaveRuntimeReceipt.startup_source_tick ^= 1u;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(view.csbState.runtime_viewport_source_session_ready == 0 &&
                        count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB rejects a stale DSA receipt before viewport delivery");
        view.csbDsaSaveRuntimeReceipt.startup_source_tick = session->source_tick;
        snprintf(dsa_receipt.dungeon_md5, sizeof(dsa_receipt.dungeon_md5),
                 "%s", "00000000000000000000000000000000");
        expect_true(M11_GameView_BindCSBDSASaveRuntimeHandoff(
                        &view, &dsa_receipt) == 0,
                    "M11 CSB rejects a mixed DSA/Dungeon receipt atomically");
        dsa_receipt.startup_source_tick = session->source_tick;
        snprintf(dsa_receipt.dungeon_md5, sizeof(dsa_receipt.dungeon_md5),
                 "%s", profile->dungeon_md5);
        expect_true(M11_GameView_BindCSBDSASaveRuntimeHandoff(
                        &view, &dsa_receipt) == 1,
                    "M11 CSB accepts the restored current DSA receipt");
        expect_true(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW,
                    "M11 CSB advances the source runtime through the boot tick boundary");
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(view.csbState.runtime_viewport_source_session_ready == 0 &&
                        count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB rejects a pre-tick DSA receipt at the live runtime epoch");
        dsa_receipt.runtime_game_time = profile->runtime.game_time;
        expect_true(M11_GameView_BindCSBDSASaveRuntimeHandoff(
                        &view, &dsa_receipt) == 1,
                    "M11 CSB accepts a receipt rebound at the live runtime epoch");
        /* This launcher fixture continues through non-DSA HUD interactions.
         * End the opt-in DSA route here so those existing interactions retain
         * their normal source-session contract. */
        memset(&view.csbDsaSaveRuntimeReceipt, 0,
               sizeof(view.csbDsaSaveRuntimeReceipt));
        view.csbDsaSaveRuntimeRouteRequired = 0;
    }
    /* F0806 releases C004/C002/C003 before F0128 begins the first live
     * dungeon pass. A caller-provided stale page must not survive above the
     * viewport after this source-owned transition. */
    /* The preceding DSA rejection coverage intentionally cleared the page.
     * Rebuild one current source frame before taking the baseline below; a
     * black rejection page is not the live F0128 presentation contract. */
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    memcpy(first_live_dungeon_frame, framebuffer, sizeof(first_live_dungeon_frame));
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    expect_true(rows_are_color(framebuffer, 0, 30, 0u),
                "M11 CSB first live dungeon frame clears released C004 before F0128");
    expect_true(memcmp(first_live_dungeon_frame, framebuffer,
                       sizeof(first_live_dungeon_frame)) == 0,
                "M11 CSB first live dungeon frame is independent of released C004 host pixels");
    {
        CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        int saved_surface_set_valid = session->surfaces.valid;

        /* The first F0128 page must consume the completed CSB session host
         * receipt, not a stale M11 C017/C040 or C004 surface. */
        session->surfaces.valid = 0;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB rejects first live dungeon draw without the completed source session receipt");
        session->surfaces.valid = saved_surface_set_valid;
    }
    M11_MessageLog_Push(&view.messageLog, "M11 HOST TELEMETRY", 15);
    memset(framebuffer, 0xff, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    expect_true(rows_are_color(framebuffer, 173, 200, 0u),
                "M11 CSB clears C015 but never renders generic host telemetry as CSB text");
    {
        DM1_V1_MovementArrowRectPc34 arrows;
        view.v1MovementArrowVisualTicks = 0;
        view.v1MovementArrowVisualMask = 0;
        memset(movement_base_frame, 0xff, sizeof(movement_base_frame));
        M11_GameView_Draw(&view, movement_base_frame, 320, 200);
        expect_true(dm1_v1_movement_arrows_outer_rect_pc34(&arrows) == 1,
                    "M11 CSB resolves the source C013 movement-arrow box");
        expect_true(!frame_rect_is_color(movement_base_frame,
                                         arrows.x, arrows.y,
                                         arrows.w, arrows.h, 0u),
                    "M11 CSB draws source C013 before a party is available");
        view.v1MovementArrowVisualTicks =
            DM1_V1_MOVEMENT_ARROW_VIS_TICKS_PC34;
        view.v1MovementArrowVisualMask =
            DM1_V1_MOVEMENT_ARROW_VIS_TURN_LEFT_PC34;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(frame_rect_matches(movement_base_frame, framebuffer,
                                       arrows.x, arrows.y,
                                       arrows.w, arrows.h),
                    "M11 CSB preserves source C013 without generic keyboard hatch overlay");
        view.v1MovementArrowVisualTicks = 0;
        view.v1MovementArrowVisualMask = 0;
    }
    {
        M11_AssetSlot *c028 = (M11_AssetSlot *)M11_AssetLoader_Load(
            &view.assetLoader, 28u);
        DM1_V1_LayoutZoneRectPc34 iconRect;
        struct ChampionState_Compat savedChampion = view.world.party.champions[0];
        int savedChampionCount = view.world.party.championCount;
        int savedPartyDirection = view.world.party.direction;
        unsigned short savedWidth = c028 ? c028->width : 0u;

        expect_true(c028 && c028->pixels && c028->loaded &&
                        c028->width == 76u && c028->height == 14u,
                    "M11 CSB exposes the authentic C028 icon strip");
        expect_true(dm1_v1_champion_icon_rect_pc34(0, &iconRect) == 1,
                    "M11 CSB resolves C028 champion icon geometry");
        view.world.party.championCount = 1;
        view.world.party.direction = 0;
        memset(&view.world.party.champions[0], 0,
               sizeof(view.world.party.champions[0]));
        view.world.party.champions[0].present = 1;
        view.world.party.champions[0].direction = 0;
        if (c028) {
            c028->width = 0u;
        }
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(frame_rect_is_color(framebuffer,
                                        iconRect.x, iconRect.y,
                                        iconRect.w, iconRect.h, 0u),
                    "M11 CSB clears C113 rather than rendering a C028-free host icon");
        if (c028) {
            c028->width = savedWidth;
        }
        view.world.party.champions[0] = savedChampion;
        view.world.party.championCount = savedChampionCount;
        view.world.party.direction = savedPartyDirection;
    }
    {
        CSB_V1_BootProfile *boot =
            (CSB_V1_BootProfile *)view.csbBootProfile;
        DM1_V1_LayoutZoneRectPc34 iconRect;
        DM1_V1_ChampionStatusRectPc34 statusRect;
        int saved_party_state_valid = boot ? boot->runtime.party_state_valid : 0;
        struct ChampionState_Compat savedChampion = view.world.party.champions[0];
        int savedChampionCount = view.world.party.championCount;

        expect_true(boot != NULL &&
                        dm1_v1_champion_icon_rect_pc34(0, &iconRect) == 1 &&
                        dm1_v1_champion_status_box_rect_pc34(0, &statusRect) == 1,
                    "M11 CSB resolves party receipt-owned C113/C150 geometry");
        if (boot) {
            /* Deliberately seed the presentation mirror: a missing source
             * GAMEBLOCK party must clear it rather than redraw it. */
            boot->runtime.party_state_valid = 0;
            view.world.party.championCount = 1;
            memset(&view.world.party.champions[0], 0,
                   sizeof(view.world.party.champions[0]));
            view.world.party.champions[0].present = 1;
            view.world.party.champions[0].hp.current = 100;
            view.world.party.champions[0].hp.maximum = 100;
            memset(framebuffer, 0xff, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            expect_true(frame_rect_is_color(framebuffer,
                                            iconRect.x, iconRect.y,
                                            iconRect.w, iconRect.h, 0u) &&
                            frame_rect_is_color(framebuffer,
                                                statusRect.x, statusRect.y,
                                                statusRect.w, statusRect.h, 0u),
                        "M11 CSB clears stale party HUD without a source runtime receipt");
            boot->runtime.party_state_valid = saved_party_state_valid;
            view.world.party.champions[0] = savedChampion;
            view.world.party.championCount = savedChampionCount;
        }
    }
    {
        M11_AssetSlot *c033 = (M11_AssetSlot *)M11_AssetLoader_Load(
            &view.assetLoader, 33u);
        M11_AssetSlot *c020 = (M11_AssetSlot *)M11_AssetLoader_Load(
            &view.assetLoader, 20u);
        DM1_V1_ChampionStatusRectPc34 handRect;
        struct ChampionState_Compat savedChampion = view.world.party.champions[0];
        int savedChampionCount = view.world.party.championCount;
        unsigned short savedC033Width = c033 ? c033->width : 0u;
        unsigned short savedC020Width = c020 ? c020->width : 0u;

        M11_AssetSlot *c015 = (M11_AssetSlot *)M11_AssetLoader_Load(
            &view.assetLoader, 15u);
        DM1_V1_ChampionStatusRectPc34 numberOrigin;
        int savedFontAvailable = view.originalFontAvailable;
        int savedDamageTimer = view.championDamageTimer[0];
        int savedDamageAmount = view.championDamageAmount[0];
        unsigned short savedC015Width = c015 ? c015->width : 0u;

        expect_true(c033 && c033->pixels && c033->loaded &&
                        c033->width == 18u && c033->height == 18u,
                    "M11 CSB exposes the authentic C033 hand-slot surface");
        expect_true(dm1_v1_champion_status_hand_slot_box_rect_pc34(
                        0, 0, &handRect) == 1,
                    "M11 CSB resolves C211 ready-hand geometry");
        expect_true(c015 && c015->pixels && c015->loaded &&
                        c015->width == 45u && c015->height == 7u,
                    "M11 CSB exposes the authentic C015 damage surface");
        expect_true(dm1_v1_champion_damage_number_origin_variant_pc34(
                        0, 42, 0, &numberOrigin) == 1,
                    "M11 CSB resolves F0320 two-digit damage origin");
        view.world.party.championCount = 1;
        memset(&view.world.party.champions[0], 0,
               sizeof(view.world.party.champions[0]));
        view.world.party.champions[0].present = 1;
        view.world.party.champions[0].hp.current = 1;
        view.world.party.champions[0].hp.maximum = 1;
        view.world.party.champions[0].stamina.current = 1;
        view.world.party.champions[0].stamina.maximum = 1;
        view.world.party.champions[0].mana.current = 1;
        view.world.party.champions[0].mana.maximum = 1;
        if (c033) c033->width = 0u;
        if (c020) c020->width = 0u;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(frame_rect_is_color(
                        framebuffer, handRect.x, handRect.y,
                        handRect.w, handRect.h,
                        0u),
                    "M11 CSB leaves C211 black when no source party or C033/C020 is available");
        if (c033) c033->width = savedC033Width;
        if (c020) c020->width = savedC020Width;
        view.originalFontAvailable = 0;
        if (c015) c015->width = 0u;
        view.championDamageTimer[0] = 0;
        view.championDamageAmount[0] = 0;
        memset(movement_base_frame, 0xff, sizeof(movement_base_frame));
        M11_GameView_Draw(&view, movement_base_frame, 320, 200);
        view.championDamageTimer[0] = 1;
        view.championDamageAmount[0] = 42;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(frame_rect_matches(
                        movement_base_frame, framebuffer,
                        numberOrigin.x, numberOrigin.y, 12, 6),
                    "M11 CSB leaves F0053 damage text blank without C015/font bytes");
        if (c015) c015->width = savedC015Width;
        view.championDamageTimer[0] = savedDamageTimer;
        view.championDamageAmount[0] = savedDamageAmount;
        view.originalFontAvailable = savedFontAvailable;
        view.world.party.champions[0] = savedChampion;
        view.world.party.championCount = savedChampionCount;
    }
     {
        CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        const CSB_V1_StartupRuntimeSurface_PC34 *c017 =
            &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_INVENTORY_PC34];
        int row_matches = 1;
        int row;

        expect_true(M11_GameView_ToggleInventoryPanel(&view) == 1,
                    "M11 CSB post-entrance input opens the live inventory surface");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        for (row = 0; row < c017->height; ++row) {
            if (memcmp(framebuffer + (size_t)(33 + row) * 320u,
                       c017->pixels + (size_t)row * c017->width,
                       c017->width) != 0) {
                row_matches = 0;
                break;
            }
        }
        expect_true(row_matches,
                    "M11 CSB inventory consumes the terminal C017 bytes at the source viewport geometry");
        record_presented_real_package_frame(
            &view, framebuffer,
            "M11 CSB launcher records the presented terminal C017 HUD package frame");
        expect_true(M11_GameView_ToggleInventoryPanel(&view) == 0,
                    "M11 CSB post-entrance input closes the live inventory surface");
    }
    {
        CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        const CSB_V1_StartupRuntimeSurface_PC34 *c017 =
            &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_INVENTORY_PC34];
        const CSB_V1_StartupRuntimeSurface_PC34 *c040 =
            &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_RESURRECT_PC34];
        int c040_composed = 1;
        int row;

        expect_true(M11_GameView_ToggleInventoryPanel(&view) == 1,
                    "M11 CSB candidate route opens the terminal inventory base");
        view.candidateMirrorPanelActive = 1;
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        for (row = 0; row < c040->height; ++row) {
            int column;
            for (column = 0; column < c040->width; ++column) {
                unsigned char expected = c040->pixels[
                    (size_t)row * c040->width + (size_t)column];
                unsigned char actual = framebuffer[
                    (size_t)(33 + 52 + row) * 320u +
                    (size_t)(80 + column)];
                if (expected == 6) {
                    expected = c017->pixels[
                        (size_t)(52 + row) * c017->width +
                        (size_t)(80 + column)];
                }
                if (actual != expected) {
                    c040_composed = 0;
                    break;
                }
            }
            if (!c040_composed) break;
        }
        expect_true(c040_composed,
                    "M11 CSB candidate panel composes terminal C040 over C017 with source C06 transparency");
        view.candidateMirrorPanelActive = 0;
        expect_true(M11_GameView_ToggleInventoryPanel(&view) == 0,
                    "M11 CSB candidate route closes the terminal inventory base");
        {
            unsigned int saved_generation = session->generation;
            session->generation = saved_generation + 1u;
            memset(framebuffer, 0xff, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) ==
                            0,
                        "M11 CSB rejects a stale terminal session before clearing C040");
            session->generation = saved_generation;
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            expect_true(view.csbState.c040_panel_session_active == 0 &&
                            rows_are_color(framebuffer, 173, 200, 0u),
                        "M11 CSB clears C040 into source HUD while C015 stays source-cleared");
            {
                unsigned int clear_tick = session->source_tick;
                unsigned int saved_generation = session->generation;
                session->generation = saved_generation + 1u;
                expect_true(M11_GameView_HandleInput(
                                &view, M12_MENU_INPUT_TURN_RIGHT) ==
                                M11_GAME_INPUT_IGNORED &&
                                session->source_tick == clear_tick &&
                                view.csbState.c040_clear_live_hud_ready,
                            "M11 CSB rejects a stale terminal session before first post-C040 turn");
                session->generation = saved_generation;
                expect_true(M11_GameView_HandleInput(
                                &view, M12_MENU_INPUT_TURN_RIGHT) ==
                                M11_GAME_INPUT_REDRAW &&
                                session->source_tick == clear_tick + 1u &&
                                !view.csbState.c040_clear_live_hud_ready,
                            "M11 CSB first post-C040 turn consumes the same terminal session tick");
            }
        }
    }
    {
        void *saved_session = view.csbStartupRuntimeAssetSession;
        memset(framebuffer, 0xff, sizeof(framebuffer));
        view.csbStartupRuntimeAssetSession = NULL;
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) == 0,
                    "M11 CSB live HUD rejects a missing terminal source session");
        view.csbStartupRuntimeAssetSession = saved_session;
    }
    {
        const M11_AssetSlot *loaded_c017 =
            M11_AssetLoader_Load(&view.assetLoader, 17u);
        CSB_V1_StartupRuntimeAssetSession_PC34 *session =
            (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                view.csbStartupRuntimeAssetSession;
        const CSB_V1_StartupRuntimeSurface_PC34 *session_c017 =
            &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_INVENTORY_PC34];
        unsigned char saved_c017_byte = 0;
        int row_matches = 1;
        int row;

        expect_true(loaded_c017 && loaded_c017->pixels,
                    "M11 CSB keeps the generic C017 cache separate from the terminal session");
        if (loaded_c017 && loaded_c017->pixels) {
            saved_c017_byte = loaded_c017->pixels[0];
            loaded_c017->pixels[0] ^= 0x0fu;
            expect_true(M11_GameView_ToggleInventoryPanel(&view) == 1,
                        "M11 CSB opens the terminal C017 panel without consulting the generic cache");
            memset(framebuffer, 0xff, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            for (row = 0; row < session_c017->height; ++row) {
                if (memcmp(framebuffer + (size_t)(33 + row) * 320u,
                           session_c017->pixels +
                               (size_t)row * session_c017->width,
                           session_c017->width) != 0) {
                    row_matches = 0;
                    break;
                }
            }
            expect_true(row_matches,
                        "M11 CSB terminal C017 ignores a mismatched generic cache");
            expect_true(M11_GameView_ToggleInventoryPanel(&view) == 0,
                        "M11 CSB closes the terminal C017 panel after cache-isolation proof");
            loaded_c017->pixels[0] = saved_c017_byte;
        }
    }
    expect_true(view.csbState.runtime_object_marker_drawn_count == 0 &&
                    view.csbState.runtime_group_marker_drawn_count == 0 &&
                    view.csbState.runtime_projectile_marker_drawn_count == 0 &&
                    view.csbState.runtime_explosion_marker_drawn_count == 0,
                "M11 CSB post-entrance runtime frame contains no diagnostic material markers");

    M11_GameView_Shutdown(&view);
    M12_StartupMenu_Destroy(&menu);
}

/* V2 module probes exercise the individual filters, upscaler and material
 * gate. This is deliberately the production counterpart: it proves that the
 * selected M12 mode reaches M11 with the hash-verified CSB package, starts
 * the V2 runtime binding, and still consumes the original title surface.
 * V2.2 may legitimately resolve to V2.1 until a complete provenance-approved
 * art pack is installed. */
static void run_real_v2_launcher_handoffs_if_available(void) {
    static const int requested_modes[] = {
        M12_PRESENTATION_V20_FILTERED,
        M12_PRESENTATION_V21_UPSCALED,
        M12_PRESENTATION_V22_MODERN
    };
    char real_dir[512];
    const char *data_dir = default_data_root(real_dir);
    CSB_V1_StartupRealReceipt real_package;
    int pc34_index;
    size_t i;

    if (!data_dir || !data_dir[0]) {
        expect_skip("HOME is unset; no CSB V2 launcher data root");
        return;
    }
    csb_v1_startup_real_receipt_init(&real_package);
    if (csb_v1_startup_real_scan_and_receipt(data_dir, 4, &real_package) !=
            CSB_V1_STARTUP_REAL_OK ||
        !real_package.matched || !real_package.assets_verified ||
        real_package.variant_id != CSB_V1_VARIANT_REFERENCE_I34_EN ||
        real_package.graphics_kind != CSB_V1_ASSET_GFX_ARCHIVE_GRAPHICS) {
        expect_skip("no hash-verified PC34 CSB package for V2 launcher handoff");
        return;
    }

    for (i = 0u; i < sizeof(requested_modes) / sizeof(requested_modes[0]); ++i) {
        M12_StartupMenuState menu;
        M12_LaunchIntent intent;
        M11_GameViewState view;
        unsigned char framebuffer[320 * 200];
        const int requested = requested_modes[i];
        int expected = requested;
        int runtime_binding_expected;

        init_menu_without_gallery(&menu, data_dir, "csb");
        dismiss_initial_message(&menu);
        if (!M12_AssetStatus_GameAvailable(&menu.assetStatus, "csb")) {
            /* The direct PC34 receipt above may come from an existing
             * materialized cache, while this M12 scan is intentionally
             * rooted at the owner-supplied data directory.  Do not turn an
             * absent PC34 source package into a false V2 failure when this
             * process is exercising another verified CSB edition (such as
             * A31E) through its version-private cache. */
            expect_skip("no M12-launchable PC34 CSB package for V2 launcher handoff");
            M12_StartupMenu_Destroy(&menu);
            return;
        }
        pc34_index = M12_AssetStatus_FindVersionIndex("csb", "pc34-en");
        if (pc34_index < 0 ||
            !M12_AssetStatus_GetVersion(&menu.assetStatus, "csb",
                                        (size_t)pc34_index)->matched) {
            expect_skip("no M12-launchable PC34 CSB package for V2 launcher handoff");
            M12_StartupMenu_Destroy(&menu);
            return;
        }
        menu.selectedIndex = 1;
        menu.activatedIndex = 1;
        menu.launchRequested = 1;
        menu.gameOptions[1].versionIndex = pc34_index;
        menu.settings.graphicsIndex = requested;
        menu.gameOptions[1].presentationModeIndex = requested;
        /* Exercise the same admission decision M11 will consume. */
        csb_v2_presentation_mode_set_m12(requested);
        intent = M12_StartupMenu_GetLaunchIntent(&menu);
        if (requested == M12_PRESENTATION_V22_MODERN &&
            csb_v2_presentation_mode_get() != CSB_V2_PM_V22_MODERN) {
            /* A partial/generated pack must never become a gameplay
             * substitute. M12 refuses the V2.2 launch until the real
             * material gate is complete; V2.1 remains available as a
             * separately selected mode. */
            expect_true(intent.valid == 0,
                        "M12 rejects CSB V2.2 until its real material gate passes");
            M12_StartupMenu_Destroy(&menu);
            continue;
        }
        expect_true(intent.valid == 1 && intent.presentationMode == requested,
                    "M12 preserves the requested CSB V2 presentation mode");
        M11_GameView_Init(&view);
        expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                    "M11 opens the selected CSB V2 menu entry");
        expect_true(view.sourceKind == M11_GAME_SOURCE_CSB_BOOT &&
                    view.presentationMode == expected,
                    "M11 resolves CSB V2 mode only through the material gate");
        {
            M11_BootProbeReceipt probe;
            expect_true(M11_GameView_GetBootProbeReceipt(&view, &probe) == 1 &&
                            probe.presentationMode == expected &&
                            probe.presentationWidth > 0 &&
                            probe.presentationHeight > 0,
                        "CSB V2 boot receipt exposes the resolved presentation mode");
        }
        /* V2.0 is deliberately a source-preserving filter-only path.  It
         * must not bind the smooth runtime because that would alter the
         * source-owned page before the capture boundary. */
        runtime_binding_expected =
            expected == M12_PRESENTATION_V21_UPSCALED ||
            expected == M12_PRESENTATION_V22_MODERN;
        expect_true(csb_v2_runtime_is_bound() == runtime_binding_expected,
                    runtime_binding_expected
                        ? "CSB V2 runtime observes the real V1 runtime profile"
                        : "CSB V2.0 remains filter-only without a smooth-runtime bind");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 0,
                    "CSB V2 title consumes a real source-owned title surface");
        M11_GameView_TickAnimation(&view);
        expect_true(csb_v2_runtime_is_bound() == runtime_binding_expected,
                    runtime_binding_expected
                        ? "CSB V2 binding survives a presented animation frame"
                        : "CSB V2.0 remains filter-only after a presented frame");
        {
            int tick;
            for (tick = 0; tick < 128 && view.csbState.startup_title_active;
                 ++tick) {
                memset(framebuffer, 0, sizeof(framebuffer));
                M11_GameView_Draw(&view, framebuffer, 320, 200);
                (void)M11_GameView_AdvanceIdleTick(&view);
            }
        }
        drive_csb_entrance_to_wait(
            &view,
            "CSB V2 launcher reaches the source-owned Prison wait loop");
        expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                        M11_GAME_INPUT_REDRAW,
                    "CSB V2 launcher accepts the source Enter Dungeon command");
        {
            int tick;
            for (tick = 0; tick < 96 && view.csbState.startup_entrance_active;
                 ++tick) {
                memset(framebuffer, 0, sizeof(framebuffer));
                M11_GameView_Draw(&view, framebuffer, 320, 200);
                (void)M11_GameView_AdvanceIdleTick(&view);
            }
            for (tick = 0; tick < 200; ++tick) {
                memset(framebuffer, 0, sizeof(framebuffer));
                M11_GameView_Draw(&view, framebuffer, 320, 200);
                (void)M11_GameView_AdvanceIdleTick(&view);
            }
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(!view.csbState.startup_entrance_active &&
                        view.csbState.level_loaded &&
                        view.csbState.runtime_viewport_source_session_ready &&
                        view.csbState.runtime_viewport_pixel_hash != 0u &&
                        count_nonzero_pixels(framebuffer,
                                             sizeof(framebuffer)) > 0,
                    "CSB V2 reaches a visible source-backed F0128 runtime frame");
        {
            CSB_V1_StartupRuntimeAssetSession_PC34 *session =
                (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                    view.csbStartupRuntimeAssetSession;
            const CSB_V1_StartupRuntimeSurface_PC34 *c017;
            const CSB_V1_StartupRuntimeSurface_PC34 *c040;
            int row;
            int c017_matches = 1;
            int c040_composed = 1;

            expect_true(session != NULL,
                        "CSB V2 runtime retains the terminal source HUD session");
            if (session == NULL) {
                M11_GameView_Shutdown(&view);
                M12_StartupMenu_Destroy(&menu);
                continue;
            }
            c017 = &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_INVENTORY_PC34];
            c040 = &session->surfaces.surfaces[
                CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_RESURRECT_PC34];
            expect_true(c017->pixels != NULL && c017->width > 0 &&
                            c017->height > 0 && c040->pixels != NULL &&
                            c040->width > 0 && c040->height > 0,
                        "CSB V2 runtime retains C017 and C040 source surfaces");
            expect_true(M11_GameView_ToggleInventoryPanel(&view) == 1,
                        "CSB V2 opens source-owned terminal C017 inventory");
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            for (row = 0; row < (int)c017->height; ++row) {
                if (memcmp(framebuffer + (size_t)(33 + row) * 320u,
                           c017->pixels + (size_t)row * c017->width,
                           c017->width) != 0) {
                    c017_matches = 0;
                    break;
                }
            }
            expect_true(c017_matches,
                        "CSB V2 preserves terminal C017 pixels at source geometry");
            view.candidateMirrorPanelActive = 1;
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            for (row = 0; row < (int)c040->height && c040_composed; ++row) {
                int column;
                for (column = 0; column < (int)c040->width; ++column) {
                    unsigned char expected = c040->pixels[
                        (size_t)row * c040->width + (size_t)column];
                    unsigned char actual = framebuffer[
                        (size_t)(85 + row) * 320u + (size_t)(80 + column)];
                    if (expected == 6u) {
                        expected = c017->pixels[
                            (size_t)(52 + row) * c017->width +
                            (size_t)(80 + column)];
                    }
                    if (actual != expected) {
                        c040_composed = 0;
                        break;
                    }
                }
            }
            expect_true(c040_composed,
                        "CSB V2 preserves C040-over-C017 transparency composition");
            view.candidateMirrorPanelActive = 0;
            expect_true(M11_GameView_ToggleInventoryPanel(&view) == 0,
                        "CSB V2 closes source-owned terminal C017 inventory");
        }
        M11_GameView_Shutdown(&view);
        expect_true(csb_v2_runtime_is_bound() == 0,
                    "CSB V2 binding is released with its M11 game view");
        M12_StartupMenu_Destroy(&menu);
    }
}

/* Atari game launches use C001 from the selected game disk (TITLE.C
 * F0437, MEDIA009_S20E_S21E). ANIMATE.SCR belongs to the utility disk.
 * Keep the native Atari real-data lane separate from PC34 integration. */
static int atari_mini_square_chain_empty(const CSB_V1_DungeonData *dungeon,
                                         int level, int x, int y)
{
    const int first = csb_v1_dungeon_get_first_thing(dungeon, level, x, y);
    return first < 0 || first == (int)CSB_THING_ENDOFLIST ||
           first == (int)CSB_THING_PARTY;
}

extern void M11_GameView_TestPrepareCsbAtariSourceFrame(M11_GameViewState *);

/* PROJEXPL.C F0225 puts an explosion into the wall ahead. Returns how many
 * random numbers F0115 took for it: two flips when it is drawn. */
static int atari_wall_explosion_draws(M11_GameViewState *view, int map_x, int map_y)
{
    CSB_V1_RuntimeProfile *runtime =
        &((CSB_V1_BootProfile *)view->csbBootProfile)->runtime;
    struct ExplosionInstance_Compat *entry = &runtime->explosions.entries[0];
    const struct ExplosionInstance_Compat saved = *entry;
    const uint32_t seed = runtime->csbwin_random_seed;
    int draws[2] = {0, 0};
    for (int with = 0; with < 2; ++with) {
        uint32_t value = seed;
        memset(entry, 0, sizeof(*entry));
        if (with) {
            entry->reserved0 = 1;
            entry->explosionType = 3; /* C003 harm non material */
            entry->attack = 255;
            entry->centered = 1;
            entry->mapIndex = runtime->current_level;
            entry->mapX = map_x;
            entry->mapY = map_y;
        }
        runtime->csbwin_random_seed = seed;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        while (draws[with] < 64 && value != runtime->csbwin_random_seed) {
            value = value * UINT32_C(0xbb40e62d) + UINT32_C(11);
            ++draws[with];
        }
    }
    *entry = saved;
    runtime->csbwin_random_seed = seed;
    return draws[1] - draws[0];
}

/* DUNVIEW.C F0124 C00 with Event73Count_ThievesEye: C041 lies over the wall
 * ahead, whatever ornament it has. Flesh (10) is open to the view behind and
 * gold (9) leaves the wall. Returns 1 when the whole G0106 box is right. */
static int atari_wall_hole_is_drawn(M11_GameViewState *view)
{
    CSB_V1_RuntimeProfile *runtime =
        &((CSB_V1_BootProfile *)view->csbBootProfile)->runtime;
    const uint8_t saved = runtime->party_state.Event73CountThievesEye;
    const uint32_t seed = runtime->csbwin_random_seed;
    static unsigned char wall_frame[320 * 200], frame[320 * 200];
    const M11_AssetSlot *hole;
    unsigned rim = 0u, wrong = 0u, open = 0u;
    for (int eye = 0; eye < 2; ++eye) {
        unsigned char *target = eye ? frame : wall_frame;
        memset(target, 0, sizeof(frame));
        runtime->party_state.Event73CountThievesEye = (uint8_t)eye;
        runtime->csbwin_random_seed = seed;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        M11_GameView_Draw(view, target, 320, 200);
    }
    runtime->party_state.Event73CountThievesEye = saved;
    runtime->csbwin_random_seed = seed;
    hole = M11_AssetLoader_Load(&view->assetLoader, 41u);
    if (!hole || !hole->loaded || !hole->pixels ||
        hole->width != 96u || hole->height != 95u) return 0;
    for (size_t y = 0u; y < 95u; ++y)
        for (size_t x = 0u; x < 96u; ++x) {
            const size_t at = (33u + 19u + y) * 320u + 64u + x;
            const uint8_t pixel = hole->pixels[y * 96u + x];
            if (pixel == 10u) open += (frame[at] & 15u) != (wall_frame[at] & 15u);
            else if (pixel == 9u) wrong += frame[at] != wall_frame[at];
            else { ++rim; wrong += (frame[at] & 15u) != pixel; }
        }
    return rim > 0u && open > 0u && wrong == 0u;
}

/* ReDMCSB DUNGEON.C F0171/F0172: original Utility MINI map 0 has a random
 * wall at (13,18) with a front C03. Change only this loaded in-memory fixture
 * to expose F0171's random path, then verify ordinal zero erases it again. */
static void expect_atari_mini_random_wall_ornament(
    M11_GameViewState *view, CSB_V1_DungeonData *dungeon,
    CSB_V1_BootProfile *profile)
{
    enum { MAP = 0, WALL_X = 13, WALL_Y = 18, PARTY_Y = 19 };
    int fuse_alcove = -1, fuse_plain = -1, hole_alcove = 0, hole_plain = 0;
    unsigned char frame_with_random[320 * 200];
    unsigned char frame_without_random[320 * 200];
    unsigned char frame_sensor_zero[320 * 200];
    uint16_t matching_sensor = 0u;
    uint16_t original_head = 0u;
    uint16_t selected_seed = 0u;
    uint16_t original_seed;
    uint16_t value1, value2, product1, product2;
    uint16_t original_sensor_flags = 0u;
    uint8_t original_square;
    CSB_V1_DungeonData *original_current_dungeon;
    CSB_V1_DungeonData *original_runtime_dungeon;
    uint8_t selected_ornament = 0u;
    uint8_t *sensor_record = NULL;
    const M11_AssetSlot *graphic = NULL;
    const uint8_t *coordinate = NULL;
    unsigned selected_index = 0u;
    unsigned coordinate_set = 0u;
    unsigned width, height;
    unsigned changed = 0u, source_matches = 0u;
    int table_matches = 0;
    int sensor_count = 0;
    int seed_found = 0;
    int head_cell_offset = -1;
    int raw_square;
    int record_size = 0;
    int current_old_level;
    int party_old_level, party_old_x, party_old_y, party_old_dir;
    int inventory_old;

    if (!view || !dungeon || !profile || MAP >= dungeon->level_count ||
        dungeon->square_bytes != 1 ||
        WALL_X >= dungeon->level_widths[MAP] ||
        WALL_Y >= dungeon->level_heights[MAP]) {
        expect_true(0, "Atari Utility MINI original random-wall fixture is available");
        return;
    }
    raw_square = csb_v1_dungeon_get_raw_square(
        dungeon, MAP, WALL_X, WALL_Y);
    original_head = (uint16_t)csb_v1_dungeon_get_first_thing(
        dungeon, MAP, WALL_X, WALL_Y);
    if (raw_square < 0 || ((raw_square >> 5) & 7) != 0 ||
        (raw_square & 0x02) == 0 ||
        csb_v1_dungeon_get_square_type(
            dungeon, MAP, WALL_X, PARTY_Y) != 1 ||
        original_head == CSB_THING_ENDOFLIST ||
        ((original_head >> 10) & 15u) != CSB_THING_TYPE_SENSOR) {
        expect_true(0, "Atari Utility MINI retains its source F0171/F0172 wall fixture");
        return;
    }
    sensor_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
        dungeon, original_head, NULL, NULL, &record_size);
    if (!sensor_record || record_size < 6 || (original_head >> 14) != 2u) {
        expect_true(0, "Atari Utility MINI sensor matches the F1 front wall");
        return;
    }
    matching_sensor = original_head;
    original_sensor_flags = (uint16_t)sensor_record[4] |
        ((uint16_t)sensor_record[5] << 8);

    /* F0161's handles live in the source square-first-thing bank. Identify
     * the unique on-disk fixture entry without duplicating loader offsets. */
    for (int i = 0; i < dungeon->square_first_thing_count; ++i) {
        const int offset = dungeon->square_first_thing_base + i * 2;
        if (offset < 0 || offset + 2 > dungeon->raw_size) break;
        if (((uint16_t)dungeon->raw_data[offset] |
             ((uint16_t)dungeon->raw_data[offset + 1] << 8)) == original_head) {
            head_cell_offset = offset;
            ++table_matches;
        }
    }
    if (table_matches != 1 ||
        dungeon->map_wall_ornament_count[MAP] <= 0 ||
        dungeon->map_random_wall_ornament_count[MAP] <= 0) {
        expect_true(0, "Atari Utility MINI has a unique live F0171 wall fixture");
        return;
    }
    {
        uint16_t thing = (uint16_t)csb_v1_dungeon_get_first_thing(
            dungeon, MAP, WALL_X, WALL_Y);
        int guard = 0;
        while (thing != CSB_THING_ENDOFLIST && thing != CSB_THING_PARTY &&
               guard++ < 128) {
            int type = (thing >> 10) & 15;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                dungeon, thing, &type, NULL, NULL);
            if (!record || type > CSB_THING_TYPE_SENSOR) break;
            if (type == CSB_THING_TYPE_SENSOR && (thing >> 14) == 2u)
                ++sensor_count;
            thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, thing);
        }
    }
    if (sensor_count != 1) {
        expect_true(0, "Atari Utility MINI wall fixture has one front sensor");
        return;
    }

    /* Search the original map's actual G0261 mapping for a seed that selects
     * one of its authentic alcove IDs, using the F0170 16-bit arithmetic. */
    value1 = (uint16_t)(2000u + ((unsigned)WALL_X << 5u) +
                        ((unsigned)WALL_Y + 1u) * 3u);
    value2 = (uint16_t)(3000u + ((unsigned)MAP << 6u) +
                        (unsigned)dungeon->level_widths[MAP] +
                        (unsigned)dungeon->level_heights[MAP]);
    product1 = (uint16_t)((uint32_t)value1 * 31417u);
    product2 = (uint16_t)((uint32_t)value2 * 11u);
    for (unsigned seed = 0u; seed <= UINT16_MAX; ++seed) {
        const uint16_t seeded = (uint16_t)((product1 >> 1u) + product2 + seed);
        const unsigned ordinal = (unsigned)((seeded >> 2u) % 30u);
        uint8_t global;
        if (ordinal >= (unsigned)dungeon->map_random_wall_ornament_count[MAP] ||
            ordinal >= (unsigned)dungeon->map_wall_ornament_count[MAP] ||
            !csb_v1_dungeon_get_wall_ornament_index(
                dungeon, MAP, (int)ordinal, &global) ||
            global < 1u || global > 3u) continue;
        selected_seed = (uint16_t)seed;
        selected_index = ordinal;
        selected_ornament = global;
        seed_found = 1;
        break;
    }
    original_square = dungeon->raw_data[dungeon->level_offsets[MAP] +
        WALL_X * dungeon->level_heights[MAP] + WALL_Y];
    original_seed = dungeon->ornament_random_seed;
    party_old_level = profile->runtime.current_level;
    party_old_x = profile->runtime.party_x;
    party_old_y = profile->runtime.party_y;
    party_old_dir = profile->runtime.party_dir;
    original_runtime_dungeon = profile->runtime.dungeon_handle;
    original_current_dungeon = csb_v1_dungeon_get_current_mutable();
    current_old_level = csb_v1_dungeon_get_current_level();
    inventory_old = view->inventoryPanelActive;
    if (seed_found) {
        const uint16_t non_front_head =
            (uint16_t)((matching_sensor & 0x3fffu) | (1u << 14));
        /* Remove the explicit face assignment by moving its cell handle to
         * another face while keeping its source Thing record and chain. */
        dungeon->raw_data[head_cell_offset] = (uint8_t)non_front_head;
        dungeon->raw_data[head_cell_offset + 1] =
            (uint8_t)(non_front_head >> 8);
    }
    if (seed_found) {
        M11_AssetSlot *expected;
        uint16_t set_raw;
        unsigned expected_graphic = 259u +
            (unsigned)selected_ornament * 2u + 1u;
        set_raw = (uint16_t)(original_square & (uint8_t)~0x02u);
        dungeon->raw_data[dungeon->level_offsets[MAP] +
            WALL_X * dungeon->level_heights[MAP] + WALL_Y] = (uint8_t)set_raw;
        dungeon->ornament_random_seed = selected_seed;
        profile->runtime.dungeon_handle = dungeon;
        profile->runtime.current_level = MAP;
        profile->runtime.party_x = WALL_X;
        profile->runtime.party_y = PARTY_Y;
        profile->runtime.party_dir = 0;
        view->inventoryPanelActive = 0;
        csb_v1_dungeon_set_current(dungeon);
        csb_v1_dungeon_set_current_level(MAP);
        memset(frame_without_random, 0, sizeof(frame_without_random));
        M11_GameView_Draw(view, frame_without_random, 320, 200);
        set_raw = (uint16_t)(set_raw | 0x02u); /* F0151 south-facing wall bit. */
        dungeon->raw_data[dungeon->level_offsets[MAP] +
            WALL_X * dungeon->level_heights[MAP] + WALL_Y] = (uint8_t)set_raw;
        memset(frame_with_random, 0, sizeof(frame_with_random));
        M11_GameView_Draw(view, frame_with_random, 320, 200);
        fuse_alcove = atari_wall_explosion_draws(view, WALL_X, WALL_Y);
        hole_alcove = atari_wall_hole_is_drawn(view);
        coordinate_set = csb_atari_st_g0194[selected_ornament];
        coordinate = csb_atari_st_g0205[coordinate_set][12];
        width = (unsigned)coordinate[1] - coordinate[0] + 1u;
        height = coordinate[5];
        expected = (M11_AssetSlot *)M11_AssetLoader_Load(
            &view->assetLoader, expected_graphic);
        graphic = expected;
        if (expected && expected->loaded && expected->pixels &&
            width > 0u && height > 0u && coordinate[0] + width <= 224u &&
            coordinate[2] + height <= 136u) {
            const unsigned sample_width =
                (unsigned)coordinate[4] * 2u < expected->width
                    ? (unsigned)coordinate[4] * 2u : expected->width;
            const unsigned sample_height = coordinate[5] < expected->height
                    ? coordinate[5] : expected->height;
            for (unsigned y = 0u; y < height; ++y) {
                const unsigned sy = y * sample_height / height;
                for (unsigned x = 0u; x < width; ++x) {
                    const unsigned sx = x * sample_width / width;
                    const uint8_t source = expected->pixels[
                        (size_t)sy * expected->width + sx];
                    const size_t pixel = (size_t)(33u + coordinate[2] + y) *
                        320u + 48u + coordinate[0] + x;
                    if (frame_with_random[pixel] != frame_without_random[pixel])
                        ++changed;
                    if (source != 10u && source < 16u &&
                        frame_with_random[pixel] ==
                            csb_atari_st_g0199_d2[source]) ++source_matches;
                }
            }
        }
        /* Restore a matching face sensor with explicit ordinal zero. The
         * rendered image must equal the same original-media frame with the
         * random permission bit cleared. */
        dungeon->raw_data[head_cell_offset] = (uint8_t)matching_sensor;
        dungeon->raw_data[head_cell_offset + 1] =
            (uint8_t)(matching_sensor >> 8);
        sensor_record[4] = (uint8_t)(original_sensor_flags & 0x00ffu);
        sensor_record[5] = (uint8_t)((original_sensor_flags >> 8) & 0x0fu);
        memset(frame_sensor_zero, 0, sizeof(frame_sensor_zero));
        M11_GameView_Draw(view, frame_sensor_zero, 320, 200);
        /* The baseline still has the random flag; clear it, render, then
         * restore it to isolate the sensor's explicit zero assignment. */
        dungeon->raw_data[dungeon->level_offsets[MAP] +
            WALL_X * dungeon->level_heights[MAP] + WALL_Y] =
            (uint8_t)(set_raw & (uint8_t)~0x02u);
        memset(frame_without_random, 0, sizeof(frame_without_random));
        M11_GameView_Draw(view, frame_without_random, 320, 200);
        fuse_plain = atari_wall_explosion_draws(view, WALL_X, WALL_Y);
        hole_plain = atari_wall_hole_is_drawn(view);
        dungeon->raw_data[dungeon->level_offsets[MAP] +
            WALL_X * dungeon->level_heights[MAP] + WALL_Y] = (uint8_t)set_raw;
    }
    if (sensor_record) {
        sensor_record[4] = (uint8_t)original_sensor_flags;
        sensor_record[5] = (uint8_t)(original_sensor_flags >> 8);
    }
    dungeon->raw_data[dungeon->level_offsets[MAP] +
        WALL_X * dungeon->level_heights[MAP] + WALL_Y] = original_square;
    dungeon->ornament_random_seed = original_seed;
    if (head_cell_offset >= 0) {
        dungeon->raw_data[head_cell_offset] = (uint8_t)original_head;
        dungeon->raw_data[head_cell_offset + 1] = (uint8_t)(original_head >> 8);
    }
    profile->runtime.dungeon_handle = original_runtime_dungeon;
    profile->runtime.current_level = party_old_level;
    profile->runtime.party_x = party_old_x;
    profile->runtime.party_y = party_old_y;
    profile->runtime.party_dir = party_old_dir;
    view->inventoryPanelActive = inventory_old;
    csb_v1_dungeon_set_current(original_current_dungeon);
    csb_v1_dungeon_set_current_level(current_old_level);
    expect_true(seed_found && selected_index <
                    (unsigned)dungeon->map_random_wall_ornament_count[MAP] &&
                    selected_ornament >= 1u && selected_ornament <= 3u &&
                    graphic && graphic->loaded && changed > 0u &&
                    source_matches > 0u,
                "Atari original MINI F0171 random G0192 alcove matches live GRAPHICS pixels");
    expect_true(seed_found &&
                    memcmp(frame_sensor_zero, frame_without_random,
                           sizeof(frame_sensor_zero)) == 0,
                "Atari original MINI F0172 ordinal zero clears the random alcove");
    expect_true(seed_found && fuse_alcove == 2 && fuse_plain == 0,
                "Atari F0115 draws the fuse explosion in an alcove, not on a plain wall");
    expect_true(hole_alcove && hole_plain,
                "Atari F0124 opens the Thieves' Eye hole over a plain wall and an alcove");
}

extern void M11_GameView_TestPrepareCsbAtariSourceFrame(M11_GameViewState *);
static void expect_atari_mini_object_view(
    M11_GameViewState *view, const char *data_dir, const char *label,
    int level, int map_x, int map_y, int party_x, int party_y,
    int party_dir, uint16_t thing_id, const uint16_t *expected_chain,
    size_t expected_chain_count, int expected_type, int expected_info_index,
    int expected_source_aspect)
{
    char save_path[1024];
    uint8_t *save_bytes = NULL;
    size_t save_size = 0u;
    CSB_V1_DungeonData *candidate = NULL;
    CSB_V1_AtariSaveInfo save_info;
    CSB_V1_BootProfile *profile;
    CSB_V1_DungeonData *original;
    CSB_V1_F0141G0209ObjectInfoReceiptPc34 info;
    M11_Dm1FloorItemHostPresentationReceipt receipt;
    unsigned char with_object[320 * 200];
    unsigned char without_object[320 * 200];
    const uint8_t *record;
    const uint8_t *aspect;
    const M11_AssetSlot *native;
    int old_level, old_x, old_y, old_dir, old_inventory, graphic_id;
    unsigned int changed_pixels = 0u;
    unsigned int source_opaque_pixels = 0u;
    unsigned int source_pixel_mismatches = 0u;
    int source_contract = 0;
    int cursor;

    if (!view || !data_dir ||
        snprintf(save_path, sizeof(save_path),
                 "%s/Chaos Strikes Back Utility.stx::MINI.DAT", data_dir) >=
                 (int)sizeof(save_path) ||
        !asset_read_virtual_path_alloc(save_path, &save_bytes, &save_size)) {
        expect_skip("original Atari Utility MINI.DAT is unavailable for object view");
        return;
    }
    candidate = (CSB_V1_DungeonData *)calloc(1u, sizeof(*candidate));
    if (!candidate || csb_v1_atari_save_load_dungeon_pc34_compat(
            save_bytes, save_size, candidate, &save_info) !=
            CSB_V1_ATARI_SAVE_OK) {
        expect_true(0, "original Atari Utility MINI.DAT parses for object view");
        if (candidate) csb_v1_dungeon_free(candidate);
        free(candidate);
        free(save_bytes);
        return;
    }
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    record = csb_v1_dungeon_get_thing_record(candidate, thing_id,
                                              NULL, NULL, NULL);
    cursor = csb_v1_dungeon_get_first_thing(candidate, level, map_x, map_y);
    source_contract = expected_chain && expected_chain_count > 0u;
    for (size_t i = 0u; source_contract && i < expected_chain_count; ++i) {
        if (cursor < 0 || cursor == CSB_THING_ENDOFLIST ||
            cursor == CSB_THING_PARTY ||
            (uint16_t)cursor != expected_chain[i]) {
            source_contract = 0;
            break;
        }
        cursor = csb_v1_dungeon_f0159_get_next_thing_pc34(
            candidate, (uint16_t)cursor);
    }
    source_contract = source_contract && cursor == CSB_THING_ENDOFLIST;
    memset(&info, 0, sizeof(info));
    memset(&receipt, 0, sizeof(receipt));
    source_contract = source_contract && profile &&
        indexed_frame_hash(save_bytes, save_size) == 0x0d225b7bu &&
        record &&
        csb_v1_dungeon_get_square_type(candidate, level, map_x, map_y) == 1 &&
        csb_v1_dungeon_get_square_type(candidate, level, party_x, party_y) == 1 &&
        view->csbAtariStObjectAspectsValid &&
        csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
            candidate, thing_id, &info) && info.valid &&
        info.thing_type == expected_type &&
        info.object_info_index == expected_info_index &&
        view->csbAtariStObjectAspects[info.object_info_index] ==
            expected_source_aspect;
    if (source_contract) {
        aspect = view->dm1NativeObjectAspects + expected_source_aspect * 6;
        graphic_id = 360 + aspect[0];
        native = M11_AssetLoader_Load(&view->assetLoader, (unsigned)graphic_id);
        source_contract = native && native->loaded && native->pixels &&
            native->width == (unsigned)aspect[2] * 2u &&
            native->height == aspect[3];
    } else {
        graphic_id = -1;
        native = NULL;
    }
    if (source_contract) {
        original = profile->runtime.dungeon_handle;
        old_level = profile->runtime.current_level;
        old_x = profile->runtime.party_x;
        old_y = profile->runtime.party_y;
        old_dir = profile->runtime.party_dir;
        old_inventory = view->inventoryPanelActive;
        profile->runtime.dungeon_handle = candidate;
        profile->runtime.current_level = level;
        profile->runtime.party_x = party_x;
        profile->runtime.party_y = party_y;
        profile->runtime.party_dir = party_dir;
        view->inventoryPanelActive = 0;
        csb_v1_dungeon_set_current(candidate);
        csb_v1_dungeon_set_current_level(level);
        /* Preserve the original chain assertion above, then isolate the
         * target in this disposable dungeon copy. F0115's G0217/G0223 pile
         * offsets are tested elsewhere; here the oracle checks the native
         * object's source raster independently of preceding stack members. */
        for (size_t i = 0u; i + 1u < expected_chain_count; ++i) {
            if (expected_chain[i] != thing_id) {
                const int move_status = csb_dungeon_move_thing_default(
                    expected_chain[i], map_x, map_y, -1, -1);
                if (move_status != 0) {
                    source_contract = 0;
                    break;
                }
            }
        }
        memset(with_object, 0, sizeof(with_object));
        if (source_contract) {
            /* The receipt belongs to the source frame; a host repaint of
             * the cached page clears it. */
            M11_GameView_TestPrepareCsbAtariSourceFrame(view);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            M11_GameView_Draw(view, with_object, 320, 200);
        }
        source_contract = receipt.valid && receipt.floorItemLane &&
            receipt.graphicsId == graphic_id &&
            receipt.assetWidth == native->width &&
            receipt.assetHeight == native->height;
        /* DB6/DB7/DB10 must match the admitted Atari source raster, not merely
         * select a plausible G0209 graphic. ReDMCSB F0115 places D1C items
         * from G0218 set=aspect[5], square=6, the map-selected cell and
         * G0217/G0223 pile offset, with G0075 palette 1 and Atari C10
         * transparency. This extends the independent source-pixel oracle
         * used below for the DB8 pile. */
        if (source_contract) {
            const uint8_t *coordinate = NULL;
            const uint8_t *palette = view->dm1NativeObjectPalettes + 16;
            const int byte_width = (aspect[2] * 20 + 10) >> 5;
            const int height = (aspect[3] * 20 + 10) >> 5;
            const int flip = (aspect[4] & 1u) != 0u;
            const int padding = flip
                ? (7 - ((byte_width - 1) & 7)) * 2 : 0;
            const unsigned int xstep =
                ((unsigned int)native->width * 1024u /
                 (unsigned int)(byte_width * 2)) * 64u;
            const unsigned int ystep =
                ((unsigned int)native->height * 1024u /
                 (unsigned int)height) * 64u;
            int pile_shift_x_index = 0, pile_shift_y_index = 0;
            dm1_viewport_3d_object_pile_shift_indices(
                0, &pile_shift_x_index, &pile_shift_y_index);
            const int shift_x = dm1_viewport_3d_object_source_shift_value(
                1, pile_shift_x_index);
            const int shift_y = dm1_viewport_3d_object_source_shift_value(
                1, pile_shift_y_index);
            int matched_cell = -1;
            for (int cell = 0; cell < 4; ++cell) {
                const uint8_t *candidate_coordinate =
                    view->dm1NativeObjectCoordinates +
                    (((size_t)aspect[5] * 10u + 6u) * 5u +
                     (size_t)cell) * 2u;
                const int center = candidate_coordinate[0] + shift_x;
                int bottom = candidate_coordinate[1] + shift_y;
                const int top = bottom - height + 1;
                int left = center - byte_width + 1;
                int right = center + byte_width;
                if (bottom > 135) bottom = 135;
                if (left < 0) left = 0;
                if (right > 223) right = 223;
                if (receipt.destinationX == 48 + left &&
                    receipt.destinationY == 33 + top &&
                    receipt.destinationW == right - left + 1 &&
                    receipt.destinationH == bottom - top + 1) {
                    coordinate = candidate_coordinate;
                    matched_cell = cell;
                }
            }
            source_contract = matched_cell >= 0;
            if (source_contract) {
                const int center = coordinate[0] + shift_x;
                int bottom = coordinate[1] + shift_y;
                const int top = bottom - height + 1;
                int left = center - byte_width + 1;
                int right = center + byte_width;
                const int source_x = left ? padding : byte_width - center - 1;
                if (bottom > 135) bottom = 135;
                if (left < 0) left = 0;
                if (right > 223) right = 223;
                for (int y = top; y <= bottom; ++y) {
                    const unsigned int sy = (ystep / 2u + 32767u +
                        (unsigned int)(y - top) * ystep) >> 16;
                    for (int x = left; x <= right; ++x) {
                        int native_x = source_x + x - left;
                        const unsigned int screen_x = (unsigned int)x;
                        const unsigned int screen_y = (unsigned int)(33 + y);
                        unsigned int sx;
                        uint8_t color;
                        if (flip)
                            native_x = ((byte_width + 7) & ~7) * 2 - 1 - native_x;
                        if (native_x < 0 || native_x >= byte_width * 2 ||
                            sy >= native->height) continue;
                        sx = (xstep / 2u + 32767u +
                              (unsigned int)native_x * xstep) >> 16;
                        if (sx >= native->width || sy >= native->height) continue;
                        color = palette[native->pixels[sy * native->width + sx] & 15u];
                        if (color != 10u) {
                            ++source_opaque_pixels;
                            if (with_object[screen_y * 320u + screen_x] != color)
                                ++source_pixel_mismatches;
                        }
                    }
                }
            }
        }
        if (source_contract && csb_dungeon_move_thing_default(
                thing_id, map_x, map_y, -1, -1) == 0) {
            memset(without_object, 0, sizeof(without_object));
            M11_GameView_TestPrepareCsbAtariSourceFrame(view);
            M11_GameView_Draw(view, without_object, 320, 200);
            for (int y = 0; y < receipt.destinationH; ++y)
                for (int x = 0; x < receipt.destinationW; ++x) {
                    /* The receipt names the working page, whose viewport
                     * starts at x=48; the screen has it at x=0. */
                    const size_t pixel = (size_t)(receipt.destinationY + y) *
                        320u + (size_t)(receipt.destinationX - 48 + x);
                    if (with_object[pixel] != without_object[pixel])
                        ++changed_pixels;
                }
        }
        profile->runtime.dungeon_handle = original;
        profile->runtime.current_level = old_level;
        profile->runtime.party_x = old_x;
        profile->runtime.party_y = old_y;
        profile->runtime.party_dir = old_dir;
        view->inventoryPanelActive = old_inventory;
        csb_v1_dungeon_set_current(original);
        csb_v1_dungeon_set_current_level(old_level);
    }
    expect_true(source_contract && receipt.valid && receipt.floorItemLane &&
                    receipt.graphicsId == graphic_id && changed_pixels > 0u &&
                    source_opaque_pixels > 0u && source_pixel_mismatches == 0u,
                label);
    csb_v1_dungeon_free(candidate);
    free(candidate);
    free(save_bytes);
}

/* Exercise F0113 through the live F0128 renderer using the original
 * Atari MINI dungeon and GRAPHICS.DAT. Select an original corridor with
 * three adjacent corridor squares. Change only its square byte, preserving
 * the original Thing chain. */
extern int M11_GameView_TestPresentCsbAtariCachedViewport(
    M11_GameViewState *, unsigned char *);

/* ReDMCSB DUNVIEW.C F0127 calls F0112 after the current square's
 * geometry and before F0115. Exercise the actual Atari source-frame owner
 * with the same original graphics as the surrounding fixture. Synthetic
 * maps isolate the one upper square without altering original media. */
static void expect_atari_f0c_geometry(M11_GameViewState *view,
                                          CSB_V1_BootProfile *profile,
                                          const CSB_V1_DungeonData *original)
{
    CSB_V1_DungeonData *fixture;
    CSB_V1_RuntimeProfile saved;
    CSB_V1_CSBWinViewportLayout022e layout;
    uint8_t squares[242], closed[224 * 136];
    const CSB_V1_CSBWinViewportProjectionRectangle *rect;
    int changed = 0, old_inventory;

    if (!view || !profile || !original ||
        !csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(
            profile->graphics_path, &layout) || !layout.valid) {
        expect_true(0, "Atari F0C original graphics layout is available");
        return;
    }
    fixture = malloc(sizeof(*fixture));
    if (!fixture) {
        expect_true(0, "Atari F0C fixture allocation");
        return;
    }
    *fixture = *original; /* Borrow metadata; never free its owned members. */
    memset(squares, 0x20, 121);      /* current map: corridor */
    memset(squares + 121, 0x40, 121); /* upper map: closed pit */
    fixture->raw_data = squares;
    fixture->raw_size = sizeof(squares);
    fixture->square_bytes = 1;
    fixture->level_count = 2;
    for (int i = 0; i < 2; ++i) {
        fixture->level_offsets[i] = i * 121;
        fixture->level_widths[i] = fixture->level_heights[i] = 11;
        fixture->map_levels[i] = 1 - i;
        fixture->map_offset_x[i] = fixture->map_offset_y[i] = 0;
        fixture->map_floor_set[i] = original->map_floor_set[0];
        fixture->map_wall_set[i] = original->map_wall_set[0];
        fixture->map_floor_ornament_count[i] = 0;
        fixture->map_random_floor_ornament_count[i] = 0;
        fixture->map_wall_ornament_count[i] = 0;
        fixture->map_random_wall_ornament_count[i] = 0;
    }
    saved = profile->runtime;
    old_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    profile->runtime.dungeon_handle = fixture;
    profile->runtime.current_level = 0;
    profile->runtime.party_x = profile->runtime.party_y = 5;
    profile->runtime.party_dir = 0;
    profile->runtime.party_state.Event73CountThievesEye = 0;
    view->csbAtariStSourceViewportValid = 0;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    if (!view->csbAtariStSourceViewportValid) {
        expect_true(0, "Atari F0C closed source frame is admitted");
        goto done;
    }
    memcpy(closed, view->csbAtariStSourceViewport, sizeof(closed));
    /* One open upper pit directly above the party, no other upper pits. */
    squares[121 + 5 * 11 + 5] = 0x48;
    profile->runtime.csbwin_random_seed = saved.csbwin_random_seed;
    profile->runtime.csbwin_random_seed_valid = saved.csbwin_random_seed_valid;
    view->csbAtariStSourceViewportValid = 0;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    expect_true(view->csbAtariStSourceViewportValid,
                "Atari F0C open source frame is admitted");
    rect = &layout.ceiling_pit_rectangles[1]; /* native C068, F0C */
    if (view->csbAtariStSourceViewportValid) {
        for (int y = rect->y1; y <= rect->y2 && y < 136; ++y)
            for (int x = rect->x1; x <= rect->x2 && x < 224; ++x)
                changed += closed[y * 224 + x] !=
                           view->csbAtariStSourceViewport[y * 224 + x];
    }
    expect_true(changed > 0, "Atari F0C open upper pit paints C068");
    /* The only difference was above F0C; no other view may change. */
    if (changed > 0) {
        for (int y = 0; y < 136; ++y)
            for (int x = 0; x < 224; ++x)
                if (x < rect->x1 || x > rect->x2 ||
                    y < rect->y1 || y > rect->y2)
                    if (closed[y * 224 + x] !=
                        view->csbAtariStSourceViewport[y * 224 + x])
                        changed = -1;
        expect_true(changed > 0, "Atari F0C changes stay inside C068");
    }
    if (changed > 0) {
        int frame_changed = 0, outside = 0;
        squares[121 + 5 * 11 + 5] = 0x40;
        squares[5 * 11 + 5] = 0x80; /* door side, axis matches direction 0 */
        profile->runtime.csbwin_random_seed = saved.csbwin_random_seed;
        profile->runtime.csbwin_random_seed_valid = saved.csbwin_random_seed_valid;
        view->csbAtariStSourceViewportValid = 0;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        expect_true(view->csbAtariStSourceViewportValid,
                    "Atari F0C side-door source frame is admitted");
        if (view->csbAtariStSourceViewportValid) {
            for (int y = 0; y < 136; ++y)
                for (int x = 0; x < 224; ++x)
                    if (closed[y * 224 + x] !=
                        view->csbAtariStSourceViewport[y * 224 + x]) {
                        if (x >= 96 && x <= 127 && y <= 122) ++frame_changed;
                        else ++outside;
                    }
            expect_true(frame_changed > 0 && outside == 0,
                        "Atari F0C side-door paints only G0172");
        }
    }
    squares[5 * 11 + 5] = 0x48; /* open, visible pit under the party */
    profile->runtime.csbwin_random_seed = saved.csbwin_random_seed;
    profile->runtime.csbwin_random_seed_valid = saved.csbwin_random_seed_valid;
    view->csbAtariStSourceViewportValid = 0;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    expect_true(view->csbAtariStSourceViewportValid,
                "Atari F0C floor-pit source frame is admitted");
    if (view->csbAtariStSourceViewportValid) {
        int pit_changed = 0;
        rect = &layout.floor_pit_rectangles[1];
        for (int y = rect->y1; y <= rect->y2 && y < 136; ++y)
            for (int x = rect->x1; x <= rect->x2 && x < 224; ++x)
                pit_changed += closed[y * 224 + x] !=
                               view->csbAtariStSourceViewport[y * 224 + x];
        expect_true(pit_changed > 0, "Atari F0C open pit paints G0150");
    }
    for (int up = 0; up <= 1; ++up) {
        int left_changed = 0, right_changed = 0, outside = 0;
        squares[5 * 11 + 5] = up ? 0x6c : 0x68;
        profile->runtime.csbwin_random_seed = saved.csbwin_random_seed;
        profile->runtime.csbwin_random_seed_valid = saved.csbwin_random_seed_valid;
        view->csbAtariStSourceViewportValid = 0;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        expect_true(view->csbAtariStSourceViewportValid,
                    "Atari F0C front-stair source frame is admitted");
        if (!view->csbAtariStSourceViewportValid) continue;
        for (int y = 0; y < 136; ++y)
            for (int x = 0; x < 224; ++x)
                if (closed[y * 224 + x] !=
                    view->csbAtariStSourceViewport[y * 224 + x]) {
                    if (y >= (up ? 58 : 76) && y <= (up ? 101 : 135) && x < 32)
                        ++left_changed;
                    else if (y >= (up ? 58 : 76) && y <= (up ? 101 : 135) && x >= 192)
                        ++right_changed;
                    else ++outside;
                }
        expect_true(left_changed && right_changed && !outside,
                    "Atari F0C front stairs paint both native halves");
    }
done:
    profile->runtime = saved;
    view->inventoryPanelActive = old_inventory;
    view->csbAtariStSourceViewportValid = 0;
    free(fixture);
}

static void expect_atari_mini_teleporter_field(
    M11_GameViewState *view, CSB_V1_DungeonData *dungeon,
    CSB_V1_BootProfile *profile)
{
    CSB_V1_DungeonData *old_dungeon;
    int old_level, old_x, old_y, old_dir, old_inventory;
    uint32_t old_seed, frame_seed;
    int old_seed_valid;
    unsigned char visible[320 * 200], invisible[320 * 200], closed[320 * 200];
    unsigned char repaint[320 * 200];
    size_t offset;
    uint8_t original;
    unsigned changed = 0u;
    int level = -1, map_x = 0, map_y = 0;
    if (!view || !dungeon || !profile || dungeon->square_bytes != 1) {
        expect_true(0, "Atari MINI F0113 original corridor fixture");
        return;
    }
    for (int l = 0; l < dungeon->level_count && level < 0; ++l)
        for (int x = 1; x + 1 < dungeon->level_widths[l] && level < 0; ++x)
            for (int y = 0; y + 3 < dungeon->level_heights[l]; ++y) {
                int n;
                for (n = 0; n <= 3; ++n) {
                    int raw = csb_v1_dungeon_get_raw_square(dungeon, l, x, y + n);
                    if (raw < 0 || ((raw >> 5) & 7) != 1) break;
                }
                if (n == 4) { level = l; map_x = x; map_y = y; break; }
            }
    if (level < 0) {
        expect_true(0, "Atari MINI F0113 original corridor fixture");
        return;
    }
    offset = (size_t)dungeon->level_offsets[level] +
        (size_t)map_x * (size_t)dungeon->level_heights[level] + (size_t)map_y;
    original = dungeon->raw_data[offset];
    old_dungeon = profile->runtime.dungeon_handle;
    old_level = profile->runtime.current_level;
    old_x = profile->runtime.party_x;
    old_y = profile->runtime.party_y;
    old_dir = profile->runtime.party_dir;
    old_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.current_level = level;
    profile->runtime.party_x = map_x;
    profile->runtime.party_y = map_y + 3;
    profile->runtime.party_dir = 0;
    old_seed = profile->runtime.csbwin_random_seed;
    old_seed_valid = profile->runtime.csbwin_random_seed_valid;
    profile->runtime.csbwin_random_seed = UINT32_C(0x13572468);
    profile->runtime.csbwin_random_seed_valid = 1;
    dungeon->raw_data[offset] = 0xacu; /* open + visible */
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    frame_seed = profile->runtime.csbwin_random_seed;
    expect_true(view->csbAtariStSourceViewportValid &&
                    frame_seed != UINT32_C(0x13572468),
                "Atari F0113 consumes source RNG even without a host repaint");
    memset(visible, 0, sizeof(visible));
    M11_GameView_Draw(view, visible, 320, 200);
    memset(repaint, 0, sizeof(repaint));
    M11_GameView_Draw(view, repaint, 320, 200);
    expect_true(profile->runtime.csbwin_random_seed == frame_seed &&
                    memcmp(visible, repaint, sizeof(visible)) == 0,
                "Atari host repaint reuses the source frame without RNG");
    {
        const uint32_t saved_time = profile->runtime.game_time;
        const int saved_dir = profile->runtime.party_dir;
        uint8_t *page = malloc(sizeof(view->csbAtariStSourceViewport));
        expect_true(page != NULL, "Atari source-page snapshot");
        if (page) {
            memcpy(page, view->csbAtariStSourceViewport,
                   sizeof(view->csbAtariStSourceViewport));
            /* A turn can occur in the input wait after F0128. */
            profile->runtime.party_dir = (saved_dir + 1) & 3;
            memset(repaint, 0, sizeof(repaint));
            expect_true(M11_GameView_TestPresentCsbAtariCachedViewport(view, repaint) &&
                memcmp(repaint + 33 * 320 + 48, page, 224) == 0 &&
                profile->runtime.csbwin_random_seed == frame_seed,
                "Atari input wait presents the last source page");
            profile->runtime.game_time = saved_time + 1u;
            M11_GameView_TestPrepareCsbAtariSourceFrame(view);
            expect_true(view->csbAtariStSourceViewportValid == 1 &&
                view->csbAtariStSourceViewportDirection == profile->runtime.party_dir &&
                view->csbAtariStSourceViewportTime == saved_time + 1u,
                "Atari next source frame commits the changed pose");
            profile->runtime.game_time = saved_time;
            profile->runtime.party_dir = saved_dir;
            view->csbAtariStSourceViewportValid = 0;
            M11_GameView_TestPrepareCsbAtariSourceFrame(view);
            profile->runtime.csbwin_random_seed = frame_seed;
            free(page);
        }
    }
    {
        const uint32_t saved_time = profile->runtime.game_time;
        const int saved_resting = view->resting;
        const int saved_inventory = view->inventoryPanelActive;
        uint8_t *cached = malloc(sizeof(view->csbAtariStSourceViewport));
        CSB_V1_CSBWinLayout0232 layout;
        int layout_valid = csb_v1_csbwin_layout_0232_read_graphics_dat(
            profile->graphics_path, &layout) && layout.valid;
        int retained = cached != NULL, cleared = 1, wake = 1;
        const char *label = "WAKE UP";
        if (cached) memcpy(cached, view->csbAtariStSourceViewport,
                           sizeof(view->csbAtariStSourceViewport));
        view->resting = 1;
        profile->runtime.csbwin_party_sleeping = 1;
        profile->runtime.game_time += 5u;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        memset(repaint, 0, sizeof(repaint));
        M11_GameView_Draw(view, repaint, 320, 200);
        /* F0379 clears the viewport and prints WAKE UP. The source
         * viewport remains cached beneath this presentation. CASTER.C
         * F0394 and MENUDRAW.C F0397/F0398 own C009's spell strip;
         * MENUDRAW.C F0395 owns C013's movement arrows. ACTIDRAW.C
         * F0387 owns the action area.
         * Their overlapping screen surfaces are checked separately. */
        if (!layout_valid) cleared = 0;
        if (cached && memcmp(cached, view->csbAtariStSourceViewport,
                             sizeof(view->csbAtariStSourceViewport))) retained = 0;
        for (int y = 33; y < 169; ++y)
            for (int x = 0; x < 224; ++x) {
                if ((layout_valid &&
                     ((x >= layout.magic_box.x1 && x <= layout.magic_box.x2 &&
                       y >= layout.magic_box.y1 && y <= layout.magic_box.y2) ||
                      (x >= layout.movement_box.x1 && x <= layout.movement_box.x2 &&
                       y >= layout.movement_box.y1 && y <= layout.movement_box.y2))) ||
                    (y >= 77 && y <= 121 && x >= 224) ||
                    (y >= 98 && y < 98 + M11_FONT_CHAR_VISIBLE_H &&
                     x >= 93 && x < 93 + 7 * 6)) continue;
                if (repaint[y * 320 + x] != 0u) cleared = 0;
            }
        if (!view->originalFontAvailable) wake = 0;
        else for (int c = 0; label[c]; ++c)
            for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                    unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)label[c] * M11_FONT_CHAR_CELL_WIDTH +
                        M11_FONT_X_OFFSET + col, row) ? 4u : 0u;
                    if (repaint[(98 + row) * 320 + 93 + c * 6 + col] != expected) wake = 0;
                }
        expect_true(profile->runtime.csbwin_random_seed == frame_seed && retained,
                    "Atari resting retains the source cache without RNG");
        expect_true(cleared && wake, "Atari F0379 clears the viewport and prints WAKE UP");
        free(cached);
        view->resting = 0;
        profile->runtime.csbwin_party_sleeping = 0;
        view->inventoryPanelActive = 1;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        expect_true(profile->runtime.csbwin_random_seed == frame_seed &&
                        view->csbAtariStSourceViewportValid,
                    "Atari inventory skips source viewport RNG");
        profile->runtime.game_time = saved_time;
        view->resting = saved_resting;
        view->inventoryPanelActive = saved_inventory;
    }
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    expect_true(profile->runtime.csbwin_random_seed != frame_seed,
                "Atari unpresented source frame advances F0113 RNG");
    dungeon->raw_data[offset] = 0xa8u; /* open + invisible */
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    memset(invisible, 0, sizeof(invisible));
    M11_GameView_Draw(view, invisible, 320, 200);
    dungeon->raw_data[offset] = 0xa4u; /* closed + visible */
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    memset(closed, 0, sizeof(closed));
    M11_GameView_Draw(view, closed, 320, 200);
    profile->runtime.csbwin_random_seed = old_seed;
    profile->runtime.csbwin_random_seed_valid = old_seed_valid;
    view->csbAtariStSourceViewportValid = 0;
    for (int y = 33 + 25; y <= 33 + 75; ++y)
        for (int x = 74; x <= 149; ++x)
            changed += visible[y * 320 + x] != invisible[y * 320 + x];
    dungeon->raw_data[offset] = original;
    profile->runtime.dungeon_handle = old_dungeon;
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_dir;
    view->inventoryPanelActive = old_inventory;
    expect_true(changed > 0u && memcmp(invisible, closed, sizeof(closed)) == 0,
        "Atari F0113 paints the original D3C field only when open and visible");
}

/* Publish the fixture pose through the source frame before testing input.
 * Keep independent raster comparisons on their original RNG seed. */
static void prepare_atari_mini_click_frame(M11_GameViewState *view)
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

static void expect_atari_mini_native_d1c_weapon(M11_GameViewState *view,
                                                 const char *data_dir)
{
    char save_path[1024];
    uint8_t *save_bytes = NULL;
    size_t save_size = 0u;
    CSB_V1_DungeonData *candidate = NULL;
    CSB_V1_DungeonData *original;
    CSB_V1_AtariSaveInfo save_info;
    CSB_V1_BootProfile *profile;
    M11_AssetSlot *graphic;
    M11_AssetSlot *front_graphic = NULL;
    unsigned char with_weapon[320 * 200];
    unsigned char without_weapon[320 * 200];
    unsigned char d1_with_weapon[320 * 200];
    unsigned char d1_front_with_weapon[320 * 200];
    uint8_t *record;
    int old_level, old_x, old_y, old_dir, old_inventory;
    int type, size, thing, front_thing;
    int matched = 0, changed = 0, d0_matched = 0, d0_changed = 0;
    int d1_front_matched = 0, d1_front_opaque = 0, d1_front_changed = 0;
    int d1_pickup_ok = 0;

    if (!view || !data_dir ||
        snprintf(save_path, sizeof(save_path),
                 "%s/Chaos Strikes Back Utility.stx::MINI.DAT", data_dir) >=
                 (int)sizeof(save_path)) {
        expect_true(0, "original Atari MINI.DAT opens for native D1C item receipt");
        return;
    }
    if (!asset_read_virtual_path_alloc(save_path, &save_bytes, &save_size)) {
        expect_skip("original Atari MINI.DAT is not present for D1C save-route verification");
        return;
    }
    candidate = (CSB_V1_DungeonData *)calloc(1u, sizeof(*candidate));
    if (!candidate || csb_v1_atari_save_load_dungeon_pc34_compat(
                          save_bytes, save_size, candidate, &save_info) !=
                          CSB_V1_ATARI_SAVE_OK) {
        expect_true(0, "original Atari MINI.DAT parses for native D1C item receipt");
        if (candidate) csb_v1_dungeon_free(candidate);
        free(candidate);
        free(save_bytes);
        return;
    }
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    if (profile) {
        expect_atari_f0c_geometry(view, profile, candidate);
        expect_atari_mini_teleporter_field(view, candidate, profile);
        expect_atari_mini_random_wall_ornament(view, candidate, profile);
    } else {
        expect_true(0, "Atari M11 profile is available for Utility MINI F0171 test");
    }
    thing = csb_v1_dungeon_get_first_thing(candidate, 6, 21, 18);
    record = (uint8_t *)csb_v1_dungeon_get_thing_record(
        candidate, (uint16_t)thing, &type, NULL, &size);
    if (!profile || thing != 0x1423 || !record || type != 5 || size != 4 ||
        record[2] != 0xa7u || record[3] != 0u ||
        csb_v1_dungeon_get_raw_square(candidate, 6, 21, 17) != 0x30 ||
        csb_v1_dungeon_get_raw_square(candidate, 6, 21, 18) != 0x30) {
        expect_skip("available Atari MINI.DAT does not match the map-6 D1C weapon fixture");
        csb_v1_dungeon_free(candidate);
        free(candidate);
        free(save_bytes);
        return;
    }
    original = profile->runtime.dungeon_handle;
    old_level = profile->runtime.current_level;
    old_x = profile->runtime.party_x;
    old_y = profile->runtime.party_y;
    old_dir = profile->runtime.party_dir;
    old_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    profile->runtime.dungeon_handle = candidate;
    profile->runtime.current_level = 6;
    profile->runtime.party_x = 21;
    profile->runtime.party_y = 17;
    profile->runtime.party_dir = 2;
    csb_v1_dungeon_set_current(candidate);
    csb_v1_dungeon_set_current_level(6);
    memset(with_weapon, 0, sizeof(with_weapon));
    M11_GameView_Draw(view, with_weapon, 320, 200);
    memcpy(d1_with_weapon, with_weapon, sizeof(d1_with_weapon));
    graphic = (M11_AssetSlot *)M11_AssetLoader_Load(&view->assetLoader, 372u);
    if (graphic && graphic->loaded && graphic->pixels &&
        graphic->width == 64u && graphic->height == 4u) {
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 64; ++col)
                if (graphic->pixels[row * 64 + col] != 10u &&
                    with_weapon[(138 + row) * 320 + 167 + col] ==
                        graphic->pixels[row * 64 + col]) ++matched;
    }
    /* The same genuine map-6 floor square is D0C when the party stands
     * on it facing north. G0218/F0115 places its cell-0 object at x85..148,
     * y158..161 in the 320x200 screen. */
    profile->runtime.party_y = 18;
    profile->runtime.party_dir = 0;
    memset(with_weapon, 0, sizeof(with_weapon));
    M11_GameView_Draw(view, with_weapon, 320, 200);
    if (graphic && graphic->loaded && graphic->pixels &&
        graphic->width == 64u && graphic->height == 4u) {
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 64; ++col)
                if (graphic->pixels[row * 64 + col] != 10u &&
                    with_weapon[(158 + row) * 320 + 85 + col] ==
                        graphic->pixels[row * 64 + col]) ++d0_matched;
    }
    /* ReDMCSB's Atari F0115 box owns this DB5 click zone. Pick it up after
     * both original-state views are captured, then compare both views against
     * the same real post-pickup dungeon state without synthetic restoration. */
    profile->runtime.party_x = 21;
    profile->runtime.party_y = 17;
    profile->runtime.party_dir = 2;
    if (matched > 0) {
        memset(without_weapon, 0, sizeof(without_weapon));
        prepare_atari_mini_click_frame(view);
        M11_GameView_Draw(view, without_weapon, 320, 200);
        const int click_result = M11_GameView_HandlePointerButton(
            view, 198, 140, DM1_V1_MOUSE_MASK_LEFT_PC34);
        d1_pickup_ok = click_result == M11_GAME_INPUT_REDRAW &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view) ==
                (unsigned short)thing &&
            atari_mini_square_chain_empty(candidate, 6, 21, 18);
        view->csbAtariStSourceViewportValid = 0;
    }
    profile->runtime.party_y = 18;
    profile->runtime.party_dir = 0;
    memset(without_weapon, 0, sizeof(without_weapon));
    M11_GameView_Draw(view, without_weapon, 320, 200);
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 64; ++col)
            if (with_weapon[(158 + row) * 320 + 85 + col] !=
                without_weapon[(158 + row) * 320 + 85 + col]) ++d0_changed;
    profile->runtime.party_y = 17;
    profile->runtime.party_dir = 2;
    memset(without_weapon, 0, sizeof(without_weapon));
    M11_GameView_Draw(view, without_weapon, 320, 200);
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 64; ++col)
            if (d1_with_weapon[(138 + row) * 320 + 167 + col] !=
                without_weapon[(138 + row) * 320 + 167 + col]) ++changed;
    /* A second genuine MINI item (map 9, x23,y10) has an open source
     * square immediately south. From (23,11) facing north it occupies
     * D1C front-left. G0209 subtype 29 selects graphic 372 (64x4).
     * Atari F0129 samples x=(85183+104832*x)>>16 and y=1,3;
     * G0214's Atari color-index map gives the table below. The fixed
     * MINI and decoded GRAPHICS.DAT hashes bind this original-media pose. */
    front_thing = csb_v1_dungeon_get_first_thing(candidate, 9, 23, 10);
    record = (uint8_t *)csb_v1_dungeon_get_thing_record(
        candidate, (uint16_t)front_thing, &type, NULL, &size);
    if (front_thing == 0x144e && record && type == 5 && size == 4 &&
        record[2] == 0x9du &&
        indexed_frame_hash(save_bytes, save_size) == 0x0d225b7bu &&
        csb_v1_dungeon_get_square_type(candidate, 9, 23, 10) == 1 &&
        csb_v1_dungeon_get_square_type(candidate, 9, 23, 11) == 1 &&
        csb_v1_dungeon_f0159_get_next_thing_pc34(candidate,
            (uint16_t)front_thing) == 0xfffeu) {
        static const unsigned char d2_palette[16] =
            {0,1,2,3,4,3,6,7,5,9,10,11,12,13,14,15};
        profile->runtime.current_level = 9;
        profile->runtime.party_x = 23;
        profile->runtime.party_y = 11;
        profile->runtime.party_dir = 0;
        csb_v1_dungeon_set_current_level(9);
        memset(d1_front_with_weapon, 0, sizeof(d1_front_with_weapon));
        M11_GameView_Draw(view, d1_front_with_weapon, 320, 200);
        front_graphic = (M11_AssetSlot *)M11_AssetLoader_Load(&view->assetLoader, 372u);
        if (front_graphic && front_graphic->loaded && front_graphic->pixels &&
            front_graphic->width == 64u && front_graphic->height == 4u &&
            indexed_frame_hash(front_graphic->pixels, 64u * 4u) == 0xdffa179eu) {
            for (int row = 0; row < 2; ++row)
                for (int col = 0; col < 40; ++col) {
                    const int sx = (85183 + 104832 * col) >> 16;
                    const int sy = 1 + 2 * row;
                    const unsigned char source = front_graphic->pixels[sy * 64 + sx];
                    const unsigned char pixel = d2_palette[source & 15u];
                    if (pixel != 10u) {
                        ++d1_front_opaque;
                        if (d1_front_with_weapon[(126 + row) * 320 + 113 + col] == pixel)
                            ++d1_front_matched;
                    }
                }
        }
        if (csb_dungeon_move_thing_default((uint16_t)front_thing,
                                           23, 10, -1, -1) == 0 &&
            atari_mini_square_chain_empty(candidate, 9, 23, 10)) {
            memset(without_weapon, 0, sizeof(without_weapon));
            M11_GameView_Draw(view, without_weapon, 320, 200);
            for (int row = 0; row < 2; ++row)
                for (int col = 0; col < 40; ++col)
                    if (d1_front_with_weapon[(126 + row) * 320 + 113 + col] !=
                        without_weapon[(126 + row) * 320 + 113 + col])
                        ++d1_front_changed;
        }
    }
    expect_true(matched > 0 && d1_pickup_ok && changed > 0 &&
                    d0_matched > 0 && d0_changed > 0 &&
                    d1_front_opaque > 0 && d1_front_matched == d1_front_opaque &&
                    d1_front_changed > 0,
                "Atari rendered D1C bounds pick up the authentic MINI DB5 and D1C/D0C weapon graphics match source");
    /* Original MINI map 3 (14,11) is a mixed F0159 chain: DB3 0x0dd1,
     * DB5 0x5427 in absolute cell 1, then DB5 0xd428 in cell 3. From
     * (15,11) facing west both weapons occupy different D1C cells. F0115
     * restarts at 0x0dd1 for each cell and must reach both DB5 records. The
     * Atari G0217/G0223 pile shift moves their source boxes left by 5 and 3
     * pixels, respectively; these are included in the expected blit origins. */
    {
        const int head = csb_v1_dungeon_get_first_thing(candidate, 3, 14, 11);
        const int first = head >= 0 ?
            csb_v1_dungeon_f0159_get_next_thing_pc34(candidate, (uint16_t)head) : -1;
        const int second = first >= 0 ?
            csb_v1_dungeon_f0159_get_next_thing_pc34(candidate, (uint16_t)first) : -1;
        M11_AssetSlot *chain_graphic;
        unsigned char chain_with[320 * 200];
        unsigned char chain_without[320 * 200];
        unsigned char d2_with[320 * 200];
        unsigned char d2_without[320 * 200];
        int back_opaque = 0, back_matched = 0, back_changed = 0;
        int front_opaque = 0, front_matched = 0, front_changed = 0;
        int removed = 0;
        int d2_changed = 0;
        int d2_front_opaque = 0, d2_front_matched = 0;
        int d2_back_opaque = 0, d2_back_matched = 0;
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 d2_first_info;
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 d2_second_info;
        static const unsigned char d2_palette[16] =
            {0,1,2,3,4,3,6,7,5,9,10,11,12,13,14,15};
        if (head == 0x0dd1 && first == 0x5427 && second == 0xd428 &&
            csb_v1_dungeon_f0159_get_next_thing_pc34(
                candidate, (uint16_t)second) == 0xfffeu &&
            csb_v1_dungeon_get_square_type(candidate, 3, 14, 11) == 1 &&
            csb_v1_dungeon_get_square_type(candidate, 3, 15, 11) == 1 &&
            csb_v1_dungeon_get_square_type(candidate, 3, 16, 11) == 1) {
            profile->runtime.current_level = 3;
            profile->runtime.party_x = 15;
            profile->runtime.party_y = 11;
            profile->runtime.party_dir = 3;
            csb_v1_dungeon_set_current_level(3);
            memset(chain_with, 0, sizeof(chain_with));
            M11_GameView_Draw(view, chain_with, 320, 200);
            /* ReDMCSB DUNVIEW.C F0115:4547-5191 and D2C:7315/7368
             * traverse this original DB3/DB5/DB5 chain from the open square
             * at (16,11), facing west. Only visibility is asserted here. */
            profile->runtime.party_x = 16;
            memset(d2_with, 0, sizeof(d2_with));
            M11_GameView_Draw(view, d2_with, 320, 200);
            profile->runtime.party_x = 15;
            chain_graphic = (M11_AssetSlot *)M11_AssetLoader_Load(
                &view->assetLoader, 408u);
            memset(&d2_first_info, 0, sizeof(d2_first_info));
            memset(&d2_second_info, 0, sizeof(d2_second_info));
            /* ReDMCSB DUNVIEW.C:1534-1535,1573-1590,1825-1831 and
             * F0115:4834-4916 provide an independent D2C oracle. Both
             * original DB5s use G0209 aspect 47 / native graphic 408.
             * Facing west gives view cells 2 (D2 scale 20) and 0 (D3 scale
             * 16); odd absolute cells select G0217 row 8. The source
             * G0218 set-1 D2C coordinates are (136,86) and (92,78). */
            if (chain_graphic && chain_graphic->loaded &&
                chain_graphic->pixels && chain_graphic->width == 16u &&
                chain_graphic->height == 7u &&
                csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                    candidate, (uint16_t)first, &d2_first_info) &&
                csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                    candidate, (uint16_t)second, &d2_second_info) &&
                d2_first_info.valid && d2_second_info.valid &&
                d2_first_info.object_info_index == 53 &&
                d2_second_info.object_info_index == 53 &&
                view->csbAtariStObjectAspects[53] == 47 &&
                view->dm1NativeObjectAspects[47 * 6] == 48u &&
                view->dm1NativeObjectAspects[47 * 6 + 2] == 8u &&
                view->dm1NativeObjectAspects[47 * 6 + 3] == 7u &&
                view->dm1NativeObjectAspects[47 * 6 + 5] == 1u &&
                view->dm1NativeObjectCoordinates[((1 * 10 + 3) * 5 + 2) * 2] == 136u &&
                view->dm1NativeObjectCoordinates[((1 * 10 + 3) * 5 + 2) * 2 + 1] == 86u &&
                view->dm1NativeObjectCoordinates[((1 * 10 + 3) * 5) * 2] == 92u &&
                view->dm1NativeObjectCoordinates[((1 * 10 + 3) * 5) * 2 + 1] == 78u) {
                static const unsigned char d3_palette[16] =
                    {0,12,1,3,4,3,0,6,3,9,10,11,0,2,14,13};
                for (int row = 0; row < 4; ++row)
                    for (int col = 0; col < 10; ++col) {
                        const unsigned sx = (85183u + 104832u * (unsigned)col) >> 16;
                        const unsigned sy = (90111u + 114688u * (unsigned)row) >> 16;
                        const unsigned char pixel =
                            d2_palette[chain_graphic->pixels[sy * 16 + sx]];
                        if (pixel != 10u) {
                            ++d2_front_opaque;
                            if (d2_with[(114 + row) * 320 + 178 + col] == pixel)
                                ++d2_front_matched;
                        }
                    }
                for (int row = 0; row < 3; ++row)
                    for (int col = 0; col < 8; ++col) {
                        const unsigned sx = (98303u + 131072u * (unsigned)col) >> 16;
                        const unsigned sy = (109215u + 152896u * (unsigned)row) >> 16;
                        const unsigned char pixel =
                            d3_palette[chain_graphic->pixels[sy * 16 + sx]];
                        if (pixel != 10u) {
                            ++d2_back_opaque;
                            if (d2_with[(108 + row) * 320 + 136 + col] == pixel)
                                ++d2_back_matched;
                        }
                    }
            }
            if (chain_graphic && chain_graphic->loaded &&
                chain_graphic->pixels && chain_graphic->width == 16u &&
                chain_graphic->height == 7u) {
                for (int row = 0; row < 7; ++row)
                    for (int col = 0; col < 16; ++col) {
                        const unsigned char pixel =
                            chain_graphic->pixels[row * 16 + col];
                        if (pixel != 10u) {
                            ++back_opaque;
                            if (chain_with[(135 + row) * 320 + 186 + col] == pixel)
                                ++back_matched;
                        }
                    }
                for (int row = 0; row < 4; ++row)
                    for (int col = 0; col < 10; ++col) {
                        const unsigned sx =
                            (85183u + (1024u * 16u / 10u << 6) * (unsigned)col) >> 16;
                        const unsigned sy =
                            (90111u + (1024u * 7u / 4u << 6) * (unsigned)row) >> 16;
                        const unsigned char pixel =
                            d2_palette[chain_graphic->pixels[sy * 16 + sx]];
                        if (pixel != 10u) {
                            ++front_opaque;
                            if (chain_with[(124 + row) * 320 + 125 + col] == pixel)
                                ++front_matched;
                        }
                    }
            }
            removed = csb_dungeon_move_thing_default((uint16_t)first,
                                                       14, 11, -1, -1) == 0 &&
                      csb_dungeon_move_thing_default((uint16_t)second,
                                                       14, 11, -1, -1) == 0 &&
                      csb_v1_dungeon_f0159_get_next_thing_pc34(
                          candidate, (uint16_t)head) == 0xfffeu;
            profile->runtime.party_x = 16;
            memset(d2_without, 0, sizeof(d2_without));
            M11_GameView_Draw(view, d2_without, 320, 200);
            for (int row = 33; row < 169; ++row)
                for (int col = 0; col < 224; ++col)
                    if (d2_with[row * 320 + col] !=
                        d2_without[row * 320 + col]) ++d2_changed;
            profile->runtime.party_x = 15;
            memset(chain_without, 0, sizeof(chain_without));
            M11_GameView_Draw(view, chain_without, 320, 200);
            for (int row = 0; row < 7; ++row)
                for (int col = 0; col < 16; ++col)
                    if (chain_with[(135 + row) * 320 + 186 + col] !=
                        chain_without[(135 + row) * 320 + 186 + col])
                        ++back_changed;
            for (int row = 0; row < 4; ++row)
                for (int col = 0; col < 10; ++col)
                    if (chain_with[(124 + row) * 320 + 125 + col] !=
                        chain_without[(124 + row) * 320 + 125 + col])
                        ++front_changed;
        }
        expect_true(removed && back_opaque > 0 &&
                        back_matched == back_opaque && back_changed > 0 &&
                        front_opaque > 0 && front_matched > 0 &&
                        front_changed > 0,
                    "Atari D1C traverses authentic MINI DB3/DB5/DB5 chain in source cell order");
        expect_true(removed && d2_changed > 0 &&
                        d2_front_opaque > 0 && d2_front_matched == d2_front_opaque &&
                        d2_back_opaque > 0 && d2_back_matched == d2_back_opaque,
                    "Atari D2C original DB5 pair matches source G0218/F0129/G0214 pixels and vanishes after unlink (original capture parity open)");
    }
    /* ReDMCSB DUNVIEW.C: F0107 (3502), F0115 (4547, 7843), and G0192 (834).
     * Original Utility MINI map 7 (16,13) binds G0192 alcove ornament 3 to
     * three weapon Things in cell 2. Standing south of that wall facing north
     * reaches D1C's F0107 -> zero-order F0115 alcove call. Verify the live
     * original-media graphic receipt, then remove only those real Things and
     * prove their pixels disappear from the same destination rectangle. */
    {
        static const uint16_t alcove_items[] = {0x941au, 0x941du, 0x941fu};
        M11_Dm1FloorItemHostPresentationReceipt alcove_receipt;
        unsigned char alcove_with[320 * 200];
        unsigned char alcove_without[320 * 200];
        unsigned char alcove_missing_ornament[320 * 200];
        int expected_graphics[sizeof(alcove_items) / sizeof(alcove_items[0])];
        int expected_widths[sizeof(alcove_items) / sizeof(alcove_items[0])];
        int expected_heights[sizeof(alcove_items) / sizeof(alcove_items[0])];
        int found_ornament = 0;
        int c05_inside_click = M11_GAME_INPUT_IGNORED;
        int c05_outside_click = M11_GAME_INPUT_REDRAW;
        int removed = 1;
        int changed = 0;
        int y;
        uint16_t cursor = (uint16_t)csb_v1_dungeon_get_first_thing(
            candidate, 7, 16, 13);
        int chain_guard = 0;

        while (cursor != CSB_THING_ENDOFLIST && cursor != CSB_THING_PARTY &&
               chain_guard++ < 128) {
            const int type = (cursor >> 10) & 15;
            int record_size = 0;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                candidate, cursor, NULL, NULL, &record_size);
            if (type == CSB_THING_TYPE_SENSOR && record && record_size >= 6 &&
                ((cursor >> 14) & 3u) == 2u) {
                const unsigned ordinal =
                    ((unsigned)record[4] | ((unsigned)record[5] << 8)) >> 12;
                uint8_t ornament = 0xffu;
                if (ordinal > 0u && ordinal <=
                        (unsigned)candidate->map_wall_ornament_count[7] &&
                    csb_v1_dungeon_get_wall_ornament_index(
                        candidate, 7, (int)ordinal - 1, &ornament) &&
                    ornament == 3u) {
                    found_ornament = 1;
                }
            }
            cursor = csb_v1_dungeon_f0159_get_next_thing_pc34(
                candidate, cursor);
        }
        for (size_t i = 0u; i < sizeof(alcove_items) / sizeof(alcove_items[0]); ++i) {
            CSB_V1_F0141G0209ObjectInfoReceiptPc34 object_info;
            const uint8_t *aspect;
            int record_type = -1;
            int record_size = 0;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                candidate, alcove_items[i], &record_type, NULL, &record_size);
            memset(&object_info, 0, sizeof(object_info));
            if (!record || record_type != CSB_THING_TYPE_WEAPON || record_size < 4 ||
                ((alcove_items[i] >> 14) & 3u) != 2u ||
                !csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                    candidate, alcove_items[i], &object_info) ||
                !object_info.valid || !view->csbAtariStObjectAspectsValid ||
                object_info.object_info_index < 0 ||
                object_info.object_info_index >=
                    (int)sizeof(view->csbAtariStObjectAspects)) {
                expected_graphics[i] = -1;
                expected_widths[i] = expected_heights[i] = 0;
                continue;
            }
            aspect = view->dm1NativeObjectAspects +
                (size_t)view->csbAtariStObjectAspects[
                    object_info.object_info_index] * 6u;
            expected_graphics[i] = 360 + aspect[0] +
                ((aspect[4] & 0x10u) ? 1 : 0);
            expected_widths[i] = (int)aspect[2] * 2;
            expected_heights[i] = aspect[3];
        }
        profile->runtime.current_level = 7;
        profile->runtime.party_x = 16;
        profile->runtime.party_y = 14;
        profile->runtime.party_dir = 0;
        csb_v1_dungeon_set_current(candidate);
        csb_v1_dungeon_set_current_level(7);
        memset(alcove_with, 0, sizeof(alcove_with));
        prepare_atari_mini_click_frame(view);
        /* Draw clears receipts before copying the cached source page. */
        memset(&alcove_receipt, 0, sizeof(alcove_receipt));
        if (view->csbAtariStSourceViewportValid == 1)
            M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&alcove_receipt);
        M11_GameView_Draw(view, alcove_with, 320, 200);
        /* ReDMCSB DUNVIEW.C F0107 publishes G0205's D1C C05 rectangle;
         * CLIKVIEW.C F0377 routes an in-zone click to the wall sensor. Use
         * the authentic G0194/G0205 entry selected by this original sensor,
         * and a one-pixel outside control. */
        {
            const unsigned coordinate_set = csb_atari_st_g0194[3];
            const uint8_t *wall_box =
                csb_atari_st_g0205[coordinate_set][12];
            int viewport_x = -1, viewport_y = -1;
            const int click_x = (int)wall_box[0] +
                ((int)wall_box[1] - (int)wall_box[0]) / 2;
            const int click_y = (int)wall_box[2] +
                (int)wall_box[5] / 2;
            if (profile) {
                csb_v1_boot_viewport_origin_pc34(
                    profile, &viewport_x, &viewport_y);
                c05_outside_click = M11_GameView_HandlePointerButton(
                    view, viewport_x + (int)wall_box[1] + 1,
                    viewport_y + click_y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34);
                c05_inside_click = M11_GameView_HandlePointerButton(
                    view, viewport_x + click_x, viewport_y + click_y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34);
            }
            view->csbAtariStSourceViewportValid = 0;
        }
        expect_true(found_ornament &&
                        c05_outside_click == M11_GAME_INPUT_IGNORED &&
                        c05_inside_click == M11_GAME_INPUT_REDRAW,
                    "Atari F0107 original G0205 C05 hit box dispatches the authentic alcove sensor and rejects a one-pixel outside click");
        {
            int source_graphic = 0;
            for (size_t i = 0u; i < sizeof(alcove_items) / sizeof(alcove_items[0]); ++i) {
                if (alcove_receipt.graphicsId == expected_graphics[i] &&
                    alcove_receipt.assetWidth == expected_widths[i] &&
                    alcove_receipt.assetHeight == expected_heights[i]) {
                    source_graphic = 1;
                    break;
                }
            }
            expect_true(found_ornament &&
                            alcove_receipt.valid && !alcove_receipt.floorItemLane &&
                            alcove_receipt.transparentColor == 10 &&
                            alcove_receipt.sourceZone == -1 && source_graphic &&
                            alcove_receipt.destinationPixelsChanged,
                        "Atari original MINI D1C alcove selects its G0192/G0209 graphic and changes the live frame");
        }
        /* ReDMCSB DUNVIEW.C F0107 selects G0192 ornament 3 at the D1C
         * front wall, then draws its native bitmap before the F0115 alcove
         * contents. For MEDIA009's view index 12, G0194/G0205 select graphic
         * 266 (259 + 3*2 + one bitmap increment). Force that exact source
         * graphic down the rejected-material path and require M11 to discard
         * the candidate frame instead of committing a bare wall. */
        {
            const unsigned graphic = 266u;
            const unsigned word = graphic / 64u;
            const uint64_t mask = UINT64_C(1) << (graphic % 64u);
            const uint64_t saved_bound =
                view->csbRuntimeSourceGraphicsBound[word];
            const uint64_t saved_rejected =
                view->csbRuntimeSourceGraphicsRejected[word];
            view->csbRuntimeSourceGraphicsBound[word] &= ~mask;
            view->csbRuntimeSourceGraphicsRejected[word] |= mask;
            memset(alcove_missing_ornament, 0xff,
                   sizeof(alcove_missing_ornament));
            M11_GameView_Draw(view, alcove_missing_ornament, 320, 200);
            view->csbRuntimeSourceGraphicsBound[word] = saved_bound;
            view->csbRuntimeSourceGraphicsRejected[word] = saved_rejected;
            expect_true(found_ornament &&
                            count_nonzero_pixels(alcove_missing_ornament,
                                sizeof(alcove_missing_ornament)) == 0,
                        "Atari F0107 rejects an incomplete candidate when its selected original ornament is unavailable");
        }
        if (alcove_receipt.valid && alcove_receipt.destinationW > 0 &&
            alcove_receipt.destinationH > 0 &&
            alcove_receipt.destinationX >= 0 && alcove_receipt.destinationY >= 0 &&
            alcove_receipt.destinationX + alcove_receipt.destinationW <= 224 &&
            alcove_receipt.destinationY + alcove_receipt.destinationH <= 136 &&
            alcove_receipt.destinationX + alcove_receipt.destinationW <= 320 &&
            alcove_receipt.destinationY + 33 + alcove_receipt.destinationH <= 200) {
            csb_v1_dungeon_set_current(candidate);
            csb_v1_dungeon_set_current_level(7);
            for (size_t i = 0u; i < sizeof(alcove_items) / sizeof(alcove_items[0]); ++i) {
                const int move_status = csb_dungeon_move_thing_default(
                    alcove_items[i], 16, 13, -1, -1);
                if (expected_graphics[i] < 0 ||
                    move_status != 0) {
                    removed = 0;
                }
            }
            memset(alcove_without, 0, sizeof(alcove_without));
            M11_GameView_Draw(view, alcove_without, 320, 200);
            for (y = 0; y < alcove_receipt.destinationH; ++y) {
                int x;
                for (x = 0; x < alcove_receipt.destinationW; ++x) {
                    const size_t index =
                        (size_t)(alcove_receipt.destinationY + 33 + y) * 320u +
                        (size_t)(alcove_receipt.destinationX + x);
                    if (alcove_with[index] != alcove_without[index]) ++changed;
                }
            }
        }
        expect_true(removed && changed > 0,
                    "Atari original MINI alcove item pixels disappear when its authentic Things leave the map chain");
    }
    /* Original Utility MINI map 0 has a DB8 potion pile after its leading
     * non-potion record: 0x0ca4 -> 0x200a -> 0x200b. From (13,30) facing
     * west both potions enter D1C F0115 cell 1. Check both source mappings
     * and prove each live pile member changes the original-media frame. */
    {
        const int map_x = 12, map_y = 30, level = 0;
        const uint16_t potions[2] = {0x200au, 0x200bu};
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 info[2];
        M11_Dm1FloorItemHostPresentationReceipt receipt;
        unsigned char frame_a[320 * 200];
        unsigned char frame_b[320 * 200];
        const M11_AssetSlot *native = NULL;
        int graphics_id = -1;
        unsigned int first_unlink_changes = 0u;
        unsigned int second_unlink_changes = 0u;
        unsigned int opaque_pixels = 0u;
        unsigned int mismatched_pixels = 0u;
        int source_contract = 0;
        const int head = csb_v1_dungeon_get_first_thing(
            candidate, level, map_x, map_y);
        memset(info, 0, sizeof(info));
        memset(&receipt, 0, sizeof(receipt));
        source_contract = profile && head == 0x0ca4 &&
            csb_v1_dungeon_f0159_get_next_thing_pc34(candidate,
                (uint16_t)head) == potions[0] &&
            csb_v1_dungeon_f0159_get_next_thing_pc34(candidate, potions[0]) ==
                potions[1] &&
            csb_v1_dungeon_f0159_get_next_thing_pc34(candidate, potions[1]) ==
                CSB_THING_ENDOFLIST &&
            ((potions[0] >> 10) & 15u) == 8u &&
            ((potions[1] >> 10) & 15u) == 8u &&
            csb_v1_dungeon_get_square_type(candidate, level, map_x, map_y) == 1 &&
            csb_v1_dungeon_get_square_type(candidate, level, map_x + 1, map_y) == 1 &&
            indexed_frame_hash(save_bytes, save_size) == 0x0d225b7bu &&
            view->csbAtariStObjectAspectsValid;
        for (size_t i = 0u; source_contract && i < 2u; ++i) {
            source_contract = csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                    candidate, potions[i], &info[i]) && info[i].valid &&
                info[i].thing_type == 8 && info[i].object_info_index == 21 &&
                view->csbAtariStObjectAspects[info[i].object_info_index] == 68;
        }
        if (source_contract) {
            const uint8_t *aspect = view->dm1NativeObjectAspects + 68 * 6;
            graphics_id = 360 + aspect[0];
            native = M11_AssetLoader_Load(&view->assetLoader,
                                           (unsigned)graphics_id);
            source_contract = native && native->loaded && native->pixels &&
                native->width == (unsigned)aspect[2] * 2u &&
                native->height == aspect[3];
        }
        if (source_contract) {
            profile->runtime.current_level = level;
            profile->runtime.party_x = map_x + 1;
            profile->runtime.party_y = map_y;
            profile->runtime.party_dir = 3;
            csb_v1_dungeon_set_current(candidate);
            csb_v1_dungeon_set_current_level(level);
            memset(frame_a, 0, sizeof(frame_a));
            M11_GameView_Draw(view, frame_a, 320, 200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            source_contract = receipt.valid && receipt.floorItemLane &&
                receipt.graphicsId == graphics_id &&
                receipt.assetWidth == native->width &&
                receipt.assetHeight == native->height;
            if (source_contract &&
                csb_dungeon_move_thing_default(potions[0], map_x, map_y,
                                               -1, -1) == 0) {
                memset(frame_b, 0, sizeof(frame_b));
                M11_GameView_Draw(view, frame_b, 320, 200);
                M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
                for (size_t pixel = 0u; pixel < sizeof(frame_a); ++pixel)
                    if (frame_a[pixel] != frame_b[pixel])
                        ++first_unlink_changes;
                {
                    const uint8_t *aspect = view->dm1NativeObjectAspects + 68 * 6;
                    const uint8_t *coordinate = view->dm1NativeObjectCoordinates +
                        (((size_t)aspect[5] * 10u + 6u) * 5u + 1u) * 2u;
                    const uint8_t *palette = view->dm1NativeObjectPalettes + 16;
                    const int byte_width = (aspect[2] * 20 + 10) >> 5;
                    const int height = (aspect[3] * 20 + 10) >> 5;
                    const int center = coordinate[0] + 1; /* G0217 index 2, set 1. */
                    int bottom = coordinate[1] - 2; /* G0217 index 5, set 1. */
                    const int top = bottom - height + 1;
                    int left = center - byte_width + 1;
                    int right = center + byte_width;
                    const int flip = (aspect[4] & 1u) != 0u;
                    const int padding = flip
                        ? (7 - ((byte_width - 1) & 7)) * 2 : 0;
                    const int source_x = left ? padding : byte_width - center - 1;
                    const unsigned int xstep =
                        ((unsigned int)native->width * 1024u /
                         (unsigned int)(byte_width * 2)) * 64u;
                    const unsigned int ystep =
                        ((unsigned int)native->height * 1024u /
                         (unsigned int)height) * 64u;
                    if (bottom > 135) bottom = 135;
                    if (left < 0) left = 0;
                    if (right > 223) right = 223;
                    source_contract = source_contract && receipt.valid &&
                        receipt.floorItemLane && receipt.graphicsId == graphics_id &&
                        receipt.destinationX == 48 + left &&
                        receipt.destinationY == 33 + top &&
                        receipt.destinationW == right - left + 1 &&
                        receipt.destinationH == bottom - top + 1;
                    for (int y = top; source_contract && y <= bottom; ++y) {
                        const unsigned int sy = (ystep / 2u + 32767u +
                            (unsigned int)(y - top) * ystep) >> 16;
                        for (int x = left; x <= right; ++x) {
                            int native_x = source_x + x - left;
                            const unsigned int screen_x = (unsigned int)x;
                            const unsigned int screen_y = (unsigned int)(33 + y);
                            unsigned int sx;
                            uint8_t color;
                            if (flip)
                                native_x = ((byte_width + 7) & ~7) * 2 - 1 - native_x;
                            if (native_x < 0 || native_x >= byte_width * 2 ||
                                sy >= native->height) continue;
                            sx = (xstep / 2u + 32767u +
                                  (unsigned int)native_x * xstep) >> 16;
                            if (sx >= native->width || sy >= native->height) continue;
                            color = palette[native->pixels[sy * native->width + sx] & 15u];
                            if (color != 10u) {
                                ++opaque_pixels;
                                if (frame_b[screen_y * 320u + screen_x] != color)
                                    ++mismatched_pixels;
                            }
                        }
                    }
                }
                memcpy(frame_a, frame_b, sizeof(frame_a));
                if (csb_dungeon_move_thing_default(potions[1], map_x, map_y,
                                                   -1, -1) == 0) {
                    memset(frame_b, 0, sizeof(frame_b));
                    M11_GameView_Draw(view, frame_b, 320, 200);
                    for (size_t pixel = 0u; pixel < sizeof(frame_a); ++pixel)
                        if (frame_a[pixel] != frame_b[pixel])
                            ++second_unlink_changes;
                }
            }
        }
        expect_true(source_contract && first_unlink_changes > 0u &&
                        second_unlink_changes > 0u && opaque_pixels > 0u &&
                        mismatched_pixels == 0u,
                    "Atari original MINI DB8 potion pile matches G0209 source pixels and both items affect the frame");
    }
    /* Original Utility MINI map 4 has an open DB9 container at (22,14).
     * From (22,13) facing south it occupies D1C view cell 2. Require the
     * authentic ObjectInfo -> G0237 -> G0209 selection in the live frame,
     * then unlink the Thing and prove its rendered pixels disappear.
     * ReDMCSB DUNVIEW.C F0115:4852-4860. */
    {
        const int map_x = 22, map_y = 14, level = 4;
        const uint16_t container = (uint16_t)csb_v1_dungeon_get_first_thing(
            candidate, level, map_x, map_y);
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 info;
        M11_Dm1FloorItemHostPresentationReceipt receipt;
        unsigned char container_with[320 * 200];
        unsigned char container_without[320 * 200];
        const uint8_t *record = csb_v1_dungeon_get_thing_record(
            candidate, container, NULL, NULL, NULL);
        const uint8_t *object_aspect = NULL;
        const M11_AssetSlot *native = NULL;
        int source_aspect = -1, graphic_id = -1;
        unsigned int disappeared_pixels = 0u;
        int source_contract = 0;
        memset(&info, 0, sizeof(info));
        memset(&receipt, 0, sizeof(receipt));
        if (profile && container == 0x240bu && record &&
            csb_v1_dungeon_get_square_type(candidate, level, map_x, map_y) == 1 &&
            csb_v1_dungeon_get_square_type(candidate, level, map_x, map_y - 1) == 1 &&
            csb_v1_dungeon_get_raw_square(candidate, level, map_x, map_y) == 0x30u &&
            indexed_frame_hash(save_bytes, save_size) == 0x0d225b7bu &&
            csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                candidate, container, &info) && info.valid &&
            info.thing_type == 9 && info.object_info_index == 1 &&
            view->csbAtariStObjectAspectsValid) {
            source_aspect = view->csbAtariStObjectAspects[info.object_info_index];
            if (source_aspect >= 0 && source_aspect < 85) {
                object_aspect = view->dm1NativeObjectAspects + source_aspect * 6;
                graphic_id = 360 + object_aspect[0];
                native = M11_AssetLoader_Load(&view->assetLoader,
                                                (unsigned)graphic_id);
                source_contract = native && native->loaded && native->pixels &&
                    native->width == (unsigned)object_aspect[2] * 2u &&
                    native->height == object_aspect[3];
            }
        }
        if (source_contract) {
            profile->runtime.current_level = level;
            profile->runtime.party_x = map_x;
            profile->runtime.party_y = map_y - 1;
            profile->runtime.party_dir = 2;
            csb_v1_dungeon_set_current(candidate);
            csb_v1_dungeon_set_current_level(level);
            memset(container_with, 0, sizeof(container_with));
            M11_GameView_Draw(view, container_with, 320, 200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            if (receipt.valid && receipt.floorItemLane &&
                receipt.graphicsId == graphic_id &&
                receipt.assetWidth == native->width &&
                receipt.assetHeight == native->height &&
                csb_dungeon_move_thing_default(container, map_x, map_y,
                                               -1, -1) == 0) {
                memset(container_without, 0, sizeof(container_without));
                M11_GameView_Draw(view, container_without, 320, 200);
                for (int y = 0; y < receipt.destinationH; ++y)
                    for (int x = 0; x < receipt.destinationW; ++x) {
                        const size_t pixel =
                            (size_t)(receipt.destinationY + y) * 320u +
                            (size_t)(receipt.destinationX + x);
                        if (container_with[pixel] != container_without[pixel])
                            ++disappeared_pixels;
                    }
            }
        }
        expect_true(source_contract && receipt.valid && receipt.floorItemLane &&
                        receipt.graphicsId == graphic_id &&
                        receipt.assetWidth == native->width &&
                        receipt.assetHeight == native->height &&
                        disappeared_pixels > 0u,
                    "Atari original MINI DB9 container uses its G0209 graphic and its live pixels disappear after unlink");
    }
    profile->runtime.dungeon_handle = original;
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_dir;
    view->inventoryPanelActive = old_inventory;
    csb_v1_dungeon_set_current(original);
    csb_v1_dungeon_set_current_level(old_level);
    csb_v1_dungeon_free(candidate);
    free(candidate);
    free(save_bytes);
}

/* CHAMDRAW.C F0292 draws C037/C038/C039 from the live party and
 * champion shield fields. Simulate a native loaded state with stale M11
 * magic to check the actual Atari framebuffer against the decoded assets. */
static void expect_atari_native_shield_borders(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    unsigned char *baseline = malloc(320u * 200u);
    unsigned char *frame = malloc(320u * 200u);
    int16_t fire, spell, party, old_fire, old_spell, old_party, old_champion;
    uint16_t champion;
    int graphic;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        profile->runtime.party_state.Champions[0].CurrentHealth <= 0) {
        expect_true(0, "Atari shield test has a living native champion");
        free(baseline);
        free(frame);
        return;
    }
    if (!baseline || !frame) {
        expect_true(0, "Atari shield test allocates framebuffers");
        free(baseline);
        free(frame);
        return;
    }
    fire = profile->runtime.party_state.FireShieldDefense;
    spell = profile->runtime.party_state.SpellShieldDefense;
    party = profile->runtime.party_state.ShieldDefense;
    champion = profile->runtime.party_state.Champions[0].ShieldStrength;
    profile->runtime.party_state.FireShieldDefense = 0;
    profile->runtime.party_state.SpellShieldDefense = 0;
    profile->runtime.party_state.ShieldDefense = 0;
    profile->runtime.party_state.Champions[0].ShieldStrength = 0;
    old_fire = view->world.magic.fireShieldDefense;
    old_spell = view->world.magic.spellShieldDefense;
    old_party = view->world.magic.partyShieldDefense;
    old_champion = view->world.lifecycle.champions[0].shieldDefense;
    view->world.magic.fireShieldDefense = 0;
    view->world.magic.spellShieldDefense = 0;
    view->world.magic.partyShieldDefense = 0;
    view->world.lifecycle.champions[0].shieldDefense = 0;
    memset(baseline, 0, 320u * 200u);
    M11_GameView_Draw(view, baseline, 320, 200);
    for (graphic = 37; graphic <= 39; ++graphic) {
        const M11_AssetSlot *asset;
        unsigned int matching = 0, changed = 0, transparent = 0, damaged = 0;
        int x, y;
        profile->runtime.party_state.ShieldDefense = graphic == 37 ? 30 : 0;
        profile->runtime.party_state.FireShieldDefense = graphic == 38 ? 30 : 0;
        profile->runtime.party_state.SpellShieldDefense = graphic == 39 ? 30 : 0;
        memset(frame, 0, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        asset = M11_AssetLoader_Load(&view->assetLoader, (unsigned int)graphic);
        if (asset && asset->loaded && asset->pixels &&
            asset->width == 80 && asset->height == 29) {
            for (y = 0; y < 29; ++y) {
                for (x = 0; x < 67; ++x) {
                    unsigned char source = asset->pixels[y * asset->width + x];
                    size_t pixel = (size_t)y * 320u + (size_t)x;
                    if (source != 10 && frame[pixel] == source &&
                        baseline[pixel] != frame[pixel]) {
                        ++matching;
                    }
                    if (source == 10 && baseline[pixel] != 10) {
                        ++transparent;
                        if (frame[pixel] != baseline[pixel]) ++damaged;
                    }
                    if (frame[pixel] != baseline[pixel]) ++changed;
                }
            }
        }
        expect_true(matching > 0 && changed > 0,
                    "Atari F0292 native shield paints original C037/C038/C039 pixels");
        expect_true(transparent > 0 && damaged == 0,
                    "Atari F0659 preserves pixels under C10 flesh transparency");
    }
    profile->runtime.party_state.FireShieldDefense = 0;
    profile->runtime.party_state.SpellShieldDefense = 0;
    profile->runtime.party_state.ShieldDefense = 0;
    profile->runtime.party_state.Champions[0].ShieldStrength = 1;
    memset(frame, 0, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    expect_true(memcmp(frame, baseline, 67u) != 0,
                "Atari F0292 individual native champion shield reaches the status box");
    profile->runtime.party_state.FireShieldDefense = fire;
    profile->runtime.party_state.SpellShieldDefense = spell;
    profile->runtime.party_state.ShieldDefense = party;
    profile->runtime.party_state.Champions[0].ShieldStrength = champion;
    view->world.magic.fireShieldDefense = old_fire;
    view->world.magic.spellShieldDefense = old_spell;
    view->world.magic.partyShieldDefense = old_party;
    view->world.lifecycle.champions[0].shieldDefense = old_champion;
    free(baseline);
    free(frame);
}

/* CASTER.C F0394 and MENU.C F0392: native C011 rows and M653
 * glyphs complete the static C009 background on the Atari HUD. */
/* S20/S21 PANEL.C F0354 copies M516.Portrait opaquely. The later
 * MEDIA720-only C175 hatch does not compile for these Atari editions. */
static void expect_atari_native_invisible_portrait(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    unsigned char *plain = malloc(320u * 200u);
    unsigned char *hidden = malloc(320u * 200u);
    int active = view->inventoryPanelActive;
    int ordinal = view->dm1InventoryChampionOrdinal;
    unsigned char count;
    int mismatches = 0, source_matches = 0;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        !profile->runtime.party_state.Champions[0].CurrentHealth ||
        !plain || !hidden) {
        expect_true(0, "Atari F0354 has native champion and framebuffers");
        free(plain); free(hidden);
        return;
    }
    count = profile->runtime.csbwin_character_tail_invisible;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    profile->runtime.csbwin_character_tail_invisible = 0;
    memset(plain, 0, 320u * 200u);
    M11_GameView_Draw(view, plain, 320, 200);
    profile->runtime.csbwin_character_tail_invisible = 2;
    memset(hidden, 0, 320u * 200u);
    M11_GameView_Draw(view, hidden, 320, 200);
    for (int y = 0; y < 29; ++y) {
        for (int x = 7; x < 39; ++x) {
            int local_x = x - 7;
            unsigned char pair = profile->runtime.party_state.Champions[0]
                                     .Portrait[y * 16 + local_x / 2];
            unsigned char expected = (local_x & 1) ? pair & 15u : pair >> 4;
            if (plain[y * 320 + x] == expected) ++source_matches;
            if (hidden[y * 320 + x] != expected) ++mismatches;
        }
    }
    expect_true(source_matches == 32 * 29 && mismatches == 0,
                "Atari F0354 copies the native portrait without the later invisibility hatch");
    profile->runtime.csbwin_character_tail_invisible = count;
    view->inventoryPanelActive = active;
    view->dm1InventoryChampionOrdinal = ordinal;
    free(plain); free(hidden);
}

/* PANEL.C F0352:2151 blits C203 at (12,13) after the eye delay.
 * Check the original atlas crop, independently of C019's object indicator. */
static void expect_atari_native_pressed_eye(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_CSBWinLayout0232 layout;
    CSB_V1_CSBWinInventoryIconMaterial0232 eye;
    unsigned char frame[320 * 200];
    const M11_AssetSlot *atlas;
    int old_active, old_ordinal, old_eye, old_eye_icon, bad = 0;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        !csb_v1_csbwin_layout_0232_read_graphics_dat(profile->graphics_path, &layout) ||
        !csb_v1_csbwin_layout_0232_build_inventory_icon_material(&layout, 0u, 203u, &eye)) {
        expect_true(0, "Atari F0352 resolves the original C203 atlas");
        return;
    }
    old_active = view->inventoryPanelActive;
    old_ordinal = view->dm1InventoryChampionOrdinal;
    old_eye = view->v1EyePressActive;
    old_eye_icon = view->dm1EyeLookingIcon;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->v1EyePressActive = 1;
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(view, frame, 320, 200);
    atlas = M11_AssetLoader_Load(&view->assetLoader, eye.graphic_index);
    if (!atlas || !atlas->loaded || !atlas->pixels ||
        eye.source_x + 16 > atlas->width || eye.source_y + 16 > atlas->height) {
        ++bad;
    } else {
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x)
                if (frame[(33 + 13 + y) * 320 + 12 + x] !=
                    atlas->pixels[(eye.source_y + y) * atlas->width + eye.source_x + x])
                    ++bad;
    }
    expect_true(bad == 0, "Atari F0352 paints the opaque native C203 eye");
    /* F0353 retains C202 over C017 until F0355 expands a new page. */
    view->v1EyePressActive = 0;
    view->dm1EyeLookingIcon = 2;
    bad = 0;
    if (!csb_v1_csbwin_layout_0232_build_inventory_icon_material(
            &layout, 0u, 202u, &eye)) {
        ++bad;
    } else {
        M11_GameView_Draw(view, frame, 320, 200);
        atlas = M11_AssetLoader_Load(&view->assetLoader, eye.graphic_index);
        if (!atlas || !atlas->loaded || !atlas->pixels ||
            eye.source_x + 16 > atlas->width || eye.source_y + 16 > atlas->height) {
            ++bad;
        } else {
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    if (frame[(33 + 13 + y) * 320 + 12 + x] !=
                        atlas->pixels[(eye.source_y + y) * atlas->width + eye.source_x + x])
                        ++bad;
        }
    }
    expect_true(bad == 0, "Atari F0353 retains the native C202 eye after release");
    view->inventoryPanelActive = old_active;
    view->dm1InventoryChampionOrdinal = old_ordinal;
    view->v1EyePressActive = old_eye;
    view->dm1EyeLookingIcon = old_eye_icon;
}

/* C015 is a bottom-left anchor within the C014 message container.
 * COORD.C F0635/F0638 resolves its 27px height from the parent. */
static void expect_amiga_native_message_layout(const M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile = (const CSB_V1_BootProfile *)view->csbBootProfile;
    const uint8_t *graphics = profile ? profile->media_graphics_bytes : NULL;
    size_t graphics_size = profile ? profile->media_graphics_size : 0;
    uint8_t *owned = NULL;
    CSB_V1_AmigaGraphicsItem font;
    int bound = 0;
    if (profile && !graphics && asset_read_path_alloc(profile->graphics_path,
                                                      &owned, &graphics_size))
        graphics = owned;
    if (profile && graphics &&
        csb_v1_amiga_graphics_item(graphics, graphics_size, 695u, &font) &&
        font.compressedByteCount == 768u && font.decompressedByteCount == 768u &&
        (size_t)font.dataOffset <= graphics_size &&
        768u <= graphics_size - (size_t)font.dataOffset) {
        bound = profile->runtime.csb_party_text_rows_receipt.amiga_bound &&
            memcmp(profile->runtime.csb_amiga_message_font,
                   graphics + font.dataOffset, 768u) == 0;
    }
    free(owned);
    expect_true(bound, "Amiga C015 owns the selected original M653 font");
    uint16_t type, parent;
    int16_t x, y;
    const uint8_t *layout = view->csbAmigaLayout696;
    size_t size = view->csbAmigaLayout696Size;
    int container = amiga_layout_record(layout, size, 14u, &type, &parent, &x, &y) &&
        type == 9u && parent == 2u && x == 320 && y == 27;
    expect_true(container, "Amiga C014 defines the native message container");
    int anchor = amiga_layout_record(layout, size, 15u, &type, &parent, &x, &y) &&
        type == 4u && parent == 14u && x == 0 && y == 199;
    expect_true(anchor && container && y - 27 + 1 == 173 &&
                    (y - 27 + 1) + 6 - 1 - 1 - 4 == 173 &&
                    (y - 27 + 1) + 6 - 1 - 4 == 174,
                "Amiga F0046 direct and staged glyphs have distinct origins");
}

/* COMMAND.C C147 clears G0296, prints C006, and calls F0097(C2).
 * The previous palette-switching mode survives both dungeon and inventory
 * freezes. Check the actual font raster and encoded palette bank. */
static void expect_amiga_native_frozen_page(M11_GameViewState *view,
                                           const char *edition)
{
    CSB_V1_BootProfile *profile;
    const char *text = "GAME FROZEN";
    unsigned char frame[320 * 200], replay[320 * 200];
    int x, y, level, opened = 0;
    (void)edition;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !view->originalFontAvailable || view->csbGameFrozen ||
        view->inventoryPanelActive ||
        M11_Font_ResolvedGraphicIndex(&view->originalFont) != 695) {
        expect_true(0, "Amiga C147 has a native font and active dungeon");
        return;
    }
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI)
        text = csb_v1_runtime_language_text_c700(&profile->runtime, 20u);
    if (!text || !csb_v1_media720_f0379_rest_text_origin(
            view->csbAmigaLayout696, view->csbAmigaLayout696Size, 1,
            strlen(text), &x, &y)) {
        expect_true(0, "Amiga C147 has a native C006 text origin");
        return;
    }
    level = M11_GameView_GetDungeonPaletteIndex(view);
    if (level < 0) level = 0;
    if (level > 5) level = 5;
    for (int inventory = 0; inventory < 2; ++inventory) {
        int bad = 0, ink = 0;
        if (inventory) {
            opened = M11_GameView_ToggleInventoryPanel(view);
            if (!opened) {
                expect_true(0, "Amiga C147 can open the native inventory");
                break;
            }
        }
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
        memset(frame, 0xee, sizeof(frame));
        M11_GameView_Draw(view, frame, 320, 200);
        for (int py = 0; py < 136; ++py) {
            for (int px = 0; px < 224; ++px) {
                unsigned char expected = 0;
                if (py >= y && py < y + 6 && px >= x &&
                    px < x + (int)strlen(text) * 6) {
                    int col = px - x;
                    int ch = (unsigned char)text[col / 6];
                    if (M11_Font_GetPixel(&view->originalFont,
                            ch * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col % 6,
                            py - y)) {
                        expected = 4;
                        ++ink;
                    }
                }
                expected |= (unsigned char)((inventory ? 0 : level + 1) << 4);
                if (frame[(py + 33) * 320 + px] != expected) ++bad;
            }
        }
        expect_true(view->csbGameFrozen && !!view->inventoryPanelActive == inventory &&
                    ink > 0 && bad == 0,
            inventory ? "Amiga frozen inventory retains its palette and C006 raster" :
                        "Amiga frozen dungeon retains its palette and C006 raster");
        memset(replay, 0xee, sizeof(replay));
        M11_GameView_Draw(view, replay, 320, 200);
        expect_true(memcmp(frame, replay, sizeof(frame)) == 0,
                    "Amiga frozen page survives a host repaint");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
        M11_GameView_Draw(view, replay, 320, 200);
        expect_true(!view->csbGameFrozen && !!view->inventoryPanelActive == inventory &&
                    memcmp(frame, replay, sizeof(frame)) != 0,
                    "Amiga unfreeze restores the prior viewport mode");
        if (inventory) (void)M11_GameView_ToggleInventoryPanel(view);
    }
}

/* COMMAND.C C147 prints at viewport (81,69); TEXT.C F0040
 * starts four pixels above the baseline. Check the original font raster,
 * black viewport, and replay of the frozen page on a host repaint. */
static void expect_atari_native_frozen_page(M11_GameViewState *view)
{
    static const char text[] = "GAME FROZEN";
    unsigned char frame[320 * 200], replay[320 * 200];
    int bad = 0, ink = 0;
    if (!view || !view->originalFontAvailable || view->csbGameFrozen ||
        M11_Font_ResolvedGraphicIndex(&view->originalFont) !=
            M11_FONT_GRAPHIC_INDEX_LEGACY) {
        expect_true(0, "Atari C147 has its original font and active game");
        return;
    }
    (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
    memset(frame, 0xee, sizeof(frame));
    M11_GameView_Draw(view, frame, 320, 200);
    for (int y = 33; y < 169; ++y) {
        for (int x = 0; x < 224; ++x) {
            unsigned char expected = 0;
            if (y >= 98 && y < 104 && x >= 81 && x < 81 + 6 * 11) {
                int col = x - 81;
                int ch = (unsigned char)text[col / 6];
                if (M11_Font_GetPixel(&view->originalFont,
                        ch * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col % 6,
                        y - 98)) {
                    expected = 4;
                    ++ink;
                }
            }
            if (frame[y * 320 + x] != expected) ++bad;
        }
    }
    expect_true(view->csbGameFrozen && ink > 0 && bad == 0,
        "Atari C147 clears the viewport and prints the native cyan GAME FROZEN");
    memset(replay, 0xee, sizeof(replay));
    M11_GameView_Draw(view, replay, 320, 200);
    expect_true(memcmp(frame, replay, sizeof(frame)) == 0,
        "Atari frozen page is unchanged by a host repaint");
    (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
}

/* CHAMDRAW.C F0292 draws the load label at viewport (104,132)
 * and the padded decimal value at (148,132), using M653 and C12. */
static void expect_atari_native_inventory_load(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    unsigned char frame[320 * 200];
    int old_active, old_ordinal;
    unsigned short old_load;
    unsigned int maximum;
    unsigned mismatches = 0u;
    char max_text[4], value[16];
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        !profile->runtime.party_state.Champions[0].CurrentHealth ||
        !M11_Font_IsLoaded(&view->originalFont)) {
        expect_true(0, "Atari native load has a living champion and M653");
        return;
    }
    old_active = view->inventoryPanelActive;
    old_ordinal = view->dm1InventoryChampionOrdinal;
    old_load = profile->runtime.party_state.Champions[0].Load;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    profile->runtime.party_state.Champions[0].Load = 123;
    maximum = csb_v1_runtime_champion_maximum_load_pc34_compat(&profile->runtime, 0);
    snprintf(max_text, sizeof(max_text), "%3u", (maximum + 5u) / 10u);
    snprintf(value, sizeof(value), " 12.3/%s", max_text);
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(view, frame, 320, 200);
    {
        const char *strings[2] = {"LOAD ", value};
        const int xs[2] = {104, 148};
        unsigned color = 123u > maximum ? 8u :
            (123u * 8u > maximum * 5u ? 11u : 13u);
        for (int k = 0; k < 2; ++k)
            for (int i = 0; strings[k][i]; ++i)
                for (int row = 0; row < 6; ++row)
                    for (int col = 0; col < 6; ++col) {
                        unsigned bits = view->originalFont.bitmap[row * 128 +
                            (unsigned char)strings[k][i]];
                        unsigned expected = col < 5 && (bits & (0x10u >> col))
                            ? color : 12u;
                        if (frame[(161 + row) * 320 + xs[k] + i * 6 + col] != expected)
                            ++mismatches;
                    }
    }
    expect_true(mismatches == 0, "Atari F0292 draws native load label and value");
    profile->runtime.party_state.Champions[0].Load = old_load;
    view->inventoryPanelActive = old_active;
    view->dm1InventoryChampionOrdinal = old_ordinal;
}

/* CHAMDRAW.C F0292:1000-1028 selects C033/C034 for the
 * inventory mouth and eye. G0048/G0049 are viewport-relative boxes. */
static void expect_atari_native_inventory_borders(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_Champion saved;
    unsigned char frame[320 * 200];
    int old_active, old_ordinal, old_animation;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        !profile->runtime.party_state.Champions[0].CurrentHealth) {
        expect_true(0, "Atari native borders have a living champion");
        return;
    }
    saved = profile->runtime.party_state.Champions[0];
    old_active = view->inventoryPanelActive;
    old_ordinal = view->dm1InventoryChampionOrdinal;
    old_animation = view->v1MouthAnimationFrameCount;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->v1MouthAnimationFrameCount = 0;
    for (int scenario = 0; scenario < 4; ++scenario) {
        CSB_V1_Champion *champion = &profile->runtime.party_state.Champions[0];
        unsigned mismatches = 0;
        champion->Food = scenario == 1 ? -1 : 0;
        champion->Water = scenario == 2 ? -1 : 0;
        champion->PoisonEventCount = scenario == 3 ? 1 : 0;
        for (int stat = 0; stat < CSB_V1_STAT_COUNT; ++stat) {
            champion->Statistics[stat][CSB_V1_STAT_MAX] = 50;
            champion->Statistics[stat][CSB_V1_STAT_CUR] =
                (scenario == 2 && stat == CSB_V1_STAT_ANTIFIRE) ||
                stat == CSB_V1_STAT_LUCK ? 49 : 50;
        }
        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(view, frame, 320, 200);
        for (int which = 0; which < 2; ++which) {
            int wounded = which == 0 ? scenario != 0 : scenario == 2;
            const M11_AssetSlot *asset = M11_AssetLoader_Load(
                &view->assetLoader, wounded ? 34u : 33u);
            /* Item 561 boxes: mouth 56..71, eye 12..27; border one outside. */
            int x = which == 0 ? 55 : 11;
            if (!asset || !asset->loaded || !asset->pixels ||
                asset->width != 32 || asset->height != 18) {
                ++mismatches;
                continue;
            }
            for (int y = 0; y < 18; ++y)
                for (int col = 0; col < 18; ++col) {
                    unsigned char source = asset->pixels[y * 32 + col];
                    if (source != 12 && frame[(45 + y) * 320 + x + col] != source)
                        ++mismatches;
                }
        }
        expect_true(mismatches == 0, "Atari F0292 uses native mouth and eye borders");
    }
    profile->runtime.party_state.Champions[0] = saved;
    view->inventoryPanelActive = old_active;
    view->dm1InventoryChampionOrdinal = old_ordinal;
    view->v1MouthAnimationFrameCount = old_animation;
}

/* CHAMDRAW.C F0291:643-655 uses G0506 for the action-hand
 * frame, including a champion whose inventory is closed. */
/* ACTIDRAW.C F0386 uses the original C201 atlas crop and G0498
 * palette mapping on the idle action cell. Check the actual Atari page. */
static void expect_atari_native_idle_action_area(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    DM1_V1_ObjectIconSourceZonePc34 zone;
    CSB_V1_Champion saved;
    const M11_AssetSlot *atlas;
    unsigned char *frame = malloc(320u * 200u);
    int count, acting, inventory, candidate, resting, sleeping;
    unsigned int bad = 0;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 || !frame ||
        !dm1_v1_object_icon_source_zone_pc34(201, &zone)) {
        expect_true(0, "Atari F0386 has a native party and C201 source");
        free(frame);
        return;
    }
    saved = profile->runtime.party_state.Champions[0];
    count = profile->runtime.party_state.ChampionCount;
    acting = profile->runtime.acting_champion_ordinal;
    inventory = view->inventoryPanelActive;
    candidate = view->candidateMirrorPanelActive;
    resting = view->resting;
    sleeping = profile->runtime.csbwin_party_sleeping;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.acting_champion_ordinal = 0;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Attributes &= (uint16_t)~0x0008u;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    view->inventoryPanelActive = 0;
    view->candidateMirrorPanelActive = 0;
    view->resting = 0;
    profile->runtime.csbwin_party_sleeping = 0;
    memset(frame, 0xff, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    atlas = M11_AssetLoader_Load(&view->assetLoader, (unsigned)zone.graphic_index);
    if (!atlas || !atlas->pixels || atlas->width != 256 ||
        zone.x + 16 > atlas->width || zone.y + 16 > atlas->height) ++bad;
    else {
        for (int y = 86; y <= 120; ++y)
            for (int x = 233; x <= 252; ++x) {
                unsigned char expected = 4;
                if (y >= 95 && y < 111 && x >= 235 && x < 251) {
                    unsigned char source = atlas->pixels[
                        (zone.y + y - 95) * atlas->width + zone.x + x - 235];
                    expected = source == 12u ? 4u : 0u;
                }
                bad += frame[y * 320 + x] != expected;
            }
        for (int y = 77; y <= 121; ++y)
            for (int x = 224; x < 233; ++x) bad += frame[y * 320 + x] != 0;
    }
    /* F0135 hatches every other pixel in screen coordinates. F0386
     * applies it for disabled champions, recruitment and party rest. */
    {
        unsigned char *idle = malloc(320u * 200u);
        int candidate_ordinal = profile->runtime.candidate_champion_ordinal;
        if (!idle) {
            ++bad;
        } else {
            memcpy(idle, frame, 320u * 200u);
            for (int mode = 0; mode < 3; ++mode) {
                profile->runtime.party_state.Champions[0].Attributes =
                    (uint16_t)((saved.Attributes & ~0x0008u) |
                               (mode == 0 ? 0x0008u : 0u));
                profile->runtime.candidate_champion_ordinal = mode == 1 ? 1 : 0;
                view->resting = mode == 2;
                profile->runtime.csbwin_party_sleeping = mode == 2;
                M11_GameView_Draw(view, frame, 320, 200);
                for (int y = 86; y <= 120; ++y)
                    for (int x = 233; x <= 252; ++x) {
                        /* F0456 hatches the whole action area again during
                         * rest. VIDEO.S F135 takes its phase from the
                         * screen row, so both passes hit the same pixels. */
                        int hatch = (x ^ y) & 1;
                        unsigned char expected = hatch ?
                            0 : idle[y * 320 + x];
                        bad += frame[y * 320 + x] != expected;
                    }
            }
            free(idle);
        }
        profile->runtime.candidate_champion_ordinal = candidate_ordinal;
    }
    profile->runtime.party_state.Champions[0] = saved;
    profile->runtime.party_state.ChampionCount = count;
    profile->runtime.acting_champion_ordinal = acting;
    profile->runtime.csbwin_party_sleeping = sleeping;
    view->inventoryPanelActive = inventory;
    view->candidateMirrorPanelActive = candidate;
    view->resting = resting;
    free(frame);
    expect_true(bad == 0, "Atari F0386 draws the source C201 idle action cell");
}

/* F0387 selects original C010 and the C560 box before printing F0041.
 * Empty action hand selects the source set 2, with three rows. */
static void expect_atari_native_active_action_menu(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    struct ChampionState_Compat saved;
    const M11_AssetSlot *panel;
    unsigned char *frame = malloc(320u * 200u);
    unsigned int acting, bad = 0;
    int count, inventory, candidate, resting, native_acting;
    CSB_V1_Champion native_saved;
    DM1_V1_ActionListPc34 saved_list = view->dm1ActingActionList;
    unsigned int saved_owner = view->dm1ActingActionListOwnerOrdinal;
    int saved_count = view->dm1ActingActionCount;
    int saved_box[4];
    unsigned char actions[3];
    memcpy(saved_box, view->dm1ActingNativeMenuBox, sizeof(saved_box));
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        view->world.party.championCount < 1 || !frame) {
        expect_true(0, "Atari F0387 has a native party");
        free(frame);
        return;
    }
    saved = view->world.party.champions[0];
    native_saved = profile->runtime.party_state.Champions[0];
    native_acting = profile->runtime.acting_champion_ordinal;
    count = view->world.party.championCount;
    acting = view->actingChampionOrdinal;
    inventory = view->inventoryPanelActive;
    candidate = view->candidateMirrorPanelActive;
    resting = view->resting;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 100;
    /* Deliberately leave the M11 owner and hand stale. G0506 and the
     * native CHAMPION must select the menu independently of the mirror. */
    view->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = 0;
    view->actingChampionOrdinal = 0;
    profile->runtime.acting_champion_ordinal = 0;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Attributes &= (uint16_t)~0x0008u;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    view->inventoryPanelActive = 0;
    view->candidateMirrorPanelActive = 0;
    view->resting = 0;
    if (!M11_GameView_SetActingChampion(view, 0) ||
        profile->runtime.acting_champion_ordinal != 1) ++bad;
    /* The native owner is authoritative even when the M11 mirror lags. */
    view->actingChampionOrdinal = 0;
    if (!M11_GameView_GetActingActionIndices(view, actions) ||
        actions[0] == 0xffu) ++bad;
    memset(frame, 0xff, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    panel = M11_AssetLoader_Load(&view->assetLoader, 10u);
    if (!panel || !panel->pixels || panel->width != 96 || panel->height != 45)
        ++bad;
    else {
        /* The left margin is untouched by either text run. Check its
         * complete native source column range and the last two rows. */
        for (int y = 0; y < 45; ++y)
            for (int x = 0; x < 10; ++x)
                bad += frame[(77 + y) * 320 + 224 + x] != panel->pixels[y * 96 + x];
        for (int y = 42; y < 45; ++y)
            for (int x = 0; x < 96; ++x)
                bad += frame[(77 + y) * 320 + 224 + x] != panel->pixels[y * 96 + x];
        /* CHAMPION.C F0319 clears G0506 only from MEDIA485 on: the menu of
         * a champion who dies stays on show in the Atari ST editions. */
        profile->runtime.party_state.Champions[0].CurrentHealth = 0;
        memset(frame, 0xff, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        for (int y = 42; y < 45; ++y)
            for (int x = 0; x < 96; ++x)
                bad += frame[(77 + y) * 320 + 224 + x] != panel->pixels[y * 96 + x];
    }
    profile->runtime.party_state.Champions[0] = native_saved;
    profile->runtime.acting_champion_ordinal = native_acting;
    view->world.party.champions[0] = saved;
    view->world.party.championCount = count;
    view->actingChampionOrdinal = acting;
    view->dm1ActingActionList = saved_list;
    view->dm1ActingActionListOwnerOrdinal = saved_owner;
    view->dm1ActingActionCount = saved_count;
    memcpy(view->dm1ActingNativeMenuBox, saved_box, sizeof(saved_box));
    view->inventoryPanelActive = inventory;
    view->candidateMirrorPanelActive = candidate;
    view->resting = resting;
    free(frame);
    expect_true(bad == 0, "Atari F0387 presents the native C010 action menu");
}

static void expect_atari_native_acting_status_hand(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    const M11_AssetSlot *acting, *normal;
    DM1_V1_ChampionStatusRectPc34 rect;
    unsigned char *frame = malloc(320u * 200u);
    CSB_V1_Champion saved;
    unsigned int old_acting_view;
    int old_acting, old_inventory;
    unsigned int bad = 0, distinct = 0;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 || !frame ||
        !dm1_v1_champion_status_hand_slot_box_rect_pc34(0, 1, &rect)) {
        expect_true(0, "Atari F0291 acting-hand fixture has a native party");
        free(frame);
        return;
    }
    /* CHAMDRAW.C F0291:558-559: the 18x18 frame starts one pixel up and left
     * of the 16x16 slot box. */
    --rect.x;
    --rect.y;
    saved = profile->runtime.party_state.Champions[0];
    old_acting = profile->runtime.acting_champion_ordinal;
    old_acting_view = view->actingChampionOrdinal;
    old_inventory = view->inventoryPanelActive;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Wounds = 0;
    profile->runtime.party_state.Champions[0].Slots[1] = THING_NONE;
    profile->runtime.acting_champion_ordinal = 1;
    view->actingChampionOrdinal = 0;
    view->inventoryPanelActive = 0;
    memset(frame, 0xff, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    acting = M11_AssetLoader_Load(&view->assetLoader, 35u);
    normal = M11_AssetLoader_Load(&view->assetLoader, 33u);
    if (!acting || !normal || !acting->pixels || !normal->pixels ||
        acting->width != 32u || normal->width != 32u ||
        acting->height != 18u || normal->height != 18u) ++bad;
    else for (int y = 0; y < 18; ++y)
        for (int x = 0; x < 18; ++x) {
            unsigned char a = acting->pixels[y * 32 + x];
            unsigned char n = normal->pixels[y * 32 + x];
            if (x != 0 && x != 17 && y != 0 && y != 17) continue;
            if (a == 12u) continue;
            if (a != n) ++distinct;
            if (rect.x + x < 0 || rect.x + x >= 320 ||
                rect.y + y < 0 || rect.y + y >= 200) { ++bad; continue; }
            /* The Atari screen palette encoder puts the top HUD in the
             * separate palette bank at indices 16..31. C035 supplies the
             * native four-bit color, so verify both color and bank. */
            bad += frame[(rect.y + y) * 320 + rect.x + x] != a + 16u;
        }
    profile->runtime.party_state.Champions[0] = saved;
    profile->runtime.acting_champion_ordinal = old_acting;
    view->actingChampionOrdinal = old_acting_view;
    view->inventoryPanelActive = old_inventory;
    free(frame);
    if (bad || !distinct) fprintf(stderr, "Atari F0291 mismatch: bad=%u distinct=%u acting=%ux%u normal=%ux%u\n",
        bad, distinct, acting ? acting->width : 0u, acting ? acting->height : 0u,
        normal ? normal->width : 0u, normal ? normal->height : 0u);
    expect_true(distinct > 0 && bad == 0,
        "Atari F0291 draws the native acting-hand frame on the status box");
}

/* CHAMDRAW.C F0291/F0355 use the inventory champion, not the
 * leader. Keep their distinct owners in this controlled native-party fixture
 * and compare the selected slots with the original Atari graphics. */
static void expect_atari_native_selected_inventory_slots(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_CSBWinLayout0232 layout;
    CSB_V1_CSBWinInventoryIconMaterial0232 material;
    CSB_V1_Champion saved[2];
    struct ChampionState_Compat saved_m11;
    const M11_AssetSlot *atlas, *border;
    unsigned char *frame = malloc(320u * 200u);
    int count, active, inventory, ordinal, acting, food, eye, candidate;
    unsigned int bad = 0, border_bad = 0;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 || !frame ||
        !csb_v1_csbwin_layout_0232_read_graphics_dat(profile->graphics_path, &layout) ||
        !csb_v1_csbwin_layout_0232_build_inventory_icon_material(
            &layout, 0u, 213u, &material) || !material.valid) {
        expect_true(0, "Atari selected-inventory fixture has native party and C232");
        free(frame);
        return;
    }
    count = profile->runtime.party_state.ChampionCount;
    active = view->world.party.activeChampionIndex;
    inventory = view->inventoryPanelActive;
    ordinal = view->dm1InventoryChampionOrdinal;
    acting = profile->runtime.acting_champion_ordinal;
    food = view->v1FoodWaterPanelActive;
    eye = view->v1EyePressActive;
    candidate = view->candidateMirrorPanelActive;
    saved[0] = profile->runtime.party_state.Champions[0];
    saved[1] = profile->runtime.party_state.Champions[1];
    saved_m11 = view->world.party.champions[1];
    profile->runtime.party_state.Champions[1] = saved[0];
    profile->runtime.party_state.ChampionCount = 2;
    profile->runtime.party_state.Champions[0].Wounds = 0;
    profile->runtime.party_state.Champions[1].Wounds = 1;
    for (int i = 0; i < 30; ++i)
        profile->runtime.party_state.Champions[1].Slots[i] = THING_NONE;
    view->world.party.champions[1] = view->world.party.champions[0];
    view->world.party.championCount = 2;
    view->world.party.activeChampionIndex = 0;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 2;
    view->v1FoodWaterPanelActive = 0;
    view->v1EyePressActive = 0;
    view->candidateMirrorPanelActive = 0;
    profile->runtime.acting_champion_ordinal = 2;
    memset(frame, 0xff, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    atlas = M11_AssetLoader_Load(&view->assetLoader, material.graphic_index);
    border = M11_AssetLoader_Load(&view->assetLoader, 35u);
    if (!atlas || !atlas->pixels || !border || !border->pixels ||
        material.source_x + 16 > atlas->width || material.source_y + 16 > atlas->height ||
        border->width < 18 || border->height < 18) {
        expect_true(0, "Atari selected-inventory fixture has native atlas and C035");
    } else {
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x)
                bad += frame[(33 + material.destination.pixel_y + y) * 320 +
                             material.destination.pixel_x + x] !=
                       atlas->pixels[(material.source_y + y) * atlas->width + material.source_x + x];
        {
            int x = layout.icon_display[CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_FIRST + 1].pixel_x - 1;
            int y = 33 + layout.icon_display[CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_FIRST + 1].pixel_y - 1;
            for (int row = 0; row < 18; ++row)
                for (int col = 0; col < 18; ++col)
                    if ((row == 0 || row == 17 || col == 0 || col == 17) &&
                        border->pixels[row * border->width + col] != 12u)
                        border_bad += frame[(y + row) * 320 + x + col] !=
                                      border->pixels[row * border->width + col];
        }
        expect_true(bad == 0, "Atari F0291 uses selected champion wounds instead of leader wounds");
        expect_true(border_bad == 0, "Atari F0291 uses C035 for the selected acting hand");
    }
    profile->runtime.party_state.Champions[0] = saved[0];
    profile->runtime.party_state.Champions[1] = saved[1];
    profile->runtime.party_state.ChampionCount = count;
    profile->runtime.acting_champion_ordinal = acting;
    view->world.party.champions[1] = saved_m11;
    view->world.party.championCount = count;
    view->world.party.activeChampionIndex = active;
    view->inventoryPanelActive = inventory;
    view->dm1InventoryChampionOrdinal = ordinal;
    view->v1FoodWaterPanelActive = food;
    view->v1EyePressActive = eye;
    view->candidateMirrorPanelActive = candidate;
    free(frame);
}

/* ReDMCSB PANEL.C F0345/F0344 and DATA.C G0032/G0035..37.
 * The selected champion, not the party's active hand owner, owns these bars. */
static void expect_csb_native_eye_vblank_wait(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_CSBWinLayout0232 layout;
    int x = -1, y = -1;
    if (profile && (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
                    profile->variant_id == CSB_V1_VARIANT_ST21_EN) &&
        csb_v1_csbwin_layout_0232_read_graphics_dat(profile->graphics_path, &layout) &&
        layout.valid) {
        x = (layout.eye_box.x1 + layout.eye_box.x2) / 2;
        y = 33 + (layout.eye_box.y1 + layout.eye_box.y2) / 2;
    } else if (view->csbAmigaLayout696) {
        uint16_t type, parent;
        int16_t zx, zy, w, h;
        /* Amiga C696 C546 is a type-1 child of the 16x16 C105.
         * Its GRAPHICS.DAT may be inside an ADF, so read the retained
         * native layout rather than treating graphics_path as a file. */
        if (amiga_layout_record(view->csbAmigaLayout696, view->csbAmigaLayout696Size,
                546u, &type, &parent, &zx, &zy) && type == 1u && parent == 105u &&
            amiga_layout_record(view->csbAmigaLayout696, view->csbAmigaLayout696Size,
                105u, &type, &parent, &w, &h) && type == 9u && parent == 4u &&
            w == 16 && h == 16) {
            x = zx + w / 2;
            y = 33 + zy + h / 2;
        }
    }
    if (x < 0 || y < 0 || !view->world.party.champions[0].present) {
        expect_true(0, "CSB native F0352 has a native eye box and champion");
        return;
    }
    (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
    (void)M11_GameView_HandlePointerButton(view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    expect_true(view->dm1EyeDelayPending && view->dm1EyeDelayRemaining == 8 &&
                !view->v1EyePressActive && view->dm1SourcePointerHidden,
                "CSB native F0352 hides the pointer before the eight VBlank wait");
    M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 140);
    expect_true(view->dm1EyeDelayPending && view->dm1EyeDelayRemaining == 1 &&
                !view->v1EyePressActive,
                "CSB native F0352 does not open the panel after seven VBlanks");
    (void)M11_GameView_HandlePointerButtonRelease(view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 20);
    expect_true(!view->dm1EyeDelayPending && !view->v1EyePressActive &&
                !view->dm1SourcePointerHidden && !view->dm1IgnoreMouseMovements &&
                !view->dialogOverlayActive,
                "CSB native F0352 processes early release after the source wait");
    (void)M11_GameView_HandlePointerButton(view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 160);
    expect_true(!view->dm1EyeDelayPending && view->v1EyePressActive &&
                !view->dialogOverlayActive,
                "CSB native F0352 opens the held panel on the eighth VBlank");
    (void)M11_GameView_HandlePointerButtonRelease(view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
}

static void expect_atari_native_food_panel(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    unsigned char *frame = malloc(320u * 200u);
    CSB_V1_Champion saved;
    int inventory, food_panel, ordinal;
    unsigned int red_bad = 0, water_bad = 0, shadow_bad = 0, labels_bad = 0;
    const unsigned int ids[] = {30u, 31u, 32u};
    /* DATA.C G0035..37 are viewport-local. BASE.C presents the viewport
     * at screen (0,33), without the host's internal working-page X offset. */
    const int xs[] = {112, 112, 112}, ys[] = {93, 116, 138};
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 || !frame ||
        !view->world.party.champions[0].present) {
        expect_true(0, "Atari food panel has a native champion and framebuffer");
        free(frame);
        return;
    }
    saved = profile->runtime.party_state.Champions[0];
    inventory = view->inventoryPanelActive;
    food_panel = view->v1FoodWaterPanelActive;
    ordinal = view->dm1InventoryChampionOrdinal;
    view->inventoryPanelActive = 1;
    view->v1FoodWaterPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    profile->runtime.party_state.Champions[0].Food = -513;
    profile->runtime.party_state.Champions[0].Water = 0;
    profile->runtime.party_state.Champions[0].PoisonEventCount = 1;
    memset(frame, 0, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    for (int y = 102; y <= 108; ++y)
        for (int x = 113; x <= 128; ++x)
            red_bad += frame[y * 320 + x] != 8u;
    for (int y = 125; y <= 131; ++y)
        for (int x = 113; x <= 145; ++x)
            water_bad += frame[y * 320 + x] != 14u;
    for (int y = 109; y <= 110; ++y)
        for (int x = 115; x <= 130; ++x)
            shadow_bad += frame[y * 320 + x] != 0u;
    expect_true(red_bad == 0, "Atari F0344 food bar uses viewport coordinates and red threshold");
    expect_true(water_bad == 0, "Atari F0344 water bar uses viewport coordinates");
    expect_true(shadow_bad == 0, "Atari F0344 shadow uses source black and inclusive bounds");
    for (int i = 0; i < 3; ++i) {
        const M11_AssetSlot *asset = M11_AssetLoader_Load(&view->assetLoader, ids[i]);
        int w = i == 2 ? 96 : 48, h = i == 2 ? 15 : 9;
        if (!asset || !asset->loaded || !asset->pixels ||
            asset->width != w || asset->height != h) { ++labels_bad; continue; }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                unsigned char color = asset->pixels[y * w + x];
                if (color != 12u && frame[(ys[i] + y) * 320 + xs[i] + x] != color)
                    ++labels_bad;
            }
    }
    expect_true(labels_bad == 0, "Atari F0345 copies original transparent food, water and poison labels");
    /* F0292 gives F0345 priority while the mouth is held, even when
     * the action hand contains an object. F0342/F0339 must not paint
     * the object's arrow over the food panel. */
    {
        unsigned char reference[9 * 16];
        int eye = view->v1EyePressActive;
        unsigned short hand = profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND];
        unsigned int changed = 0;
        view->v1EyePressActive = 0;
        profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
        memset(frame, 0, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        for (int y = 0; y < 9; ++y)
            memcpy(reference + y * 16, frame + (90 + y) * 320 + 83, 16);
        profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            (unsigned short)(THING_TYPE_WEAPON << 10);
        memset(frame, 0, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        for (int y = 0; y < 9; ++y)
            for (int x = 0; x < 16; ++x)
                changed += reference[y * 16 + x] != frame[(90 + y) * 320 + 83 + x];
        expect_true(changed == 0, "Atari F0345 mouth panel suppresses F0339 action-hand indicator");
        profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = hand;
        view->v1EyePressActive = eye;
    }

    profile->runtime.party_state.Champions[0] = saved;
    view->inventoryPanelActive = inventory;
    view->v1FoodWaterPanelActive = food_panel;
    view->dm1InventoryChampionOrdinal = ordinal;
    free(frame);
}

/* Verify F0342 material on the held water fixture independently of its
 * text. DATA.C G0032/G0033/G0034 and PANEL.C F0342/F0339 own these boxes. */
static void expect_atari_water_description_material(M11_GameViewState *view,
    const CSB_V1_BootProfile *profile, uint16_t water, const unsigned char *frame)
{
    CSB_V1_CSBWinLayout0232 layout;
    CSB_V1_CSBWinInventoryIconMaterial0232 material;
    const M11_AssetSlot *panel = M11_AssetLoader_Load(&view->assetLoader, 20u);
    const M11_AssetSlot *circle = M11_AssetLoader_Load(&view->assetLoader, 29u);
    const M11_AssetSlot *atlas = NULL;
    int icon = csb_v1_boot_runtime_object_icon_index_pc34(profile, water);
    unsigned int checked = 0, wrong = 0;
    if (!panel || !panel->pixels || panel->width != 144 || panel->height != 73 ||
        !circle || !circle->pixels || circle->width != 32 || circle->height != 27 ||
        icon < 0 || !csb_v1_csbwin_layout_0232_read_graphics_dat(profile->graphics_path, &layout) ||
        !csb_v1_csbwin_layout_0232_build_inventory_icon_material(&layout, 0u,
            (uint16_t)icon, &material) || !material.valid ||
        !(atlas = M11_AssetLoader_Load(&view->assetLoader, material.graphic_index)) ||
        !atlas->pixels || material.source_x + 16 > atlas->width ||
        material.source_y + 16 > atlas->height) {
        expect_true(0, "Atari water F0342 resolves native panel, circle and icon");
        return;
    }
    for (int y = 0; y < 73; ++y) for (int x = 0; x < 144; ++x) {
        int px = x + 80, py = y + 85;
        unsigned char c = panel->pixels[y * 144 + x];
        if (c == 8u || (px >= 83 && px <= 98 && py >= 90 && py <= 98) ||
            (px >= 105 && px <= 136 && py >= 86 && py <= 112) ||
            (py >= 97 && py <= 102 && px >= 134) ||
            (px >= 108 && ((py >= 116 && py <= 121) ||
                           (py >= 123 && py <= 128)))) continue;
        ++checked;
        wrong += frame[py * 320 + px] != c;
    }
    for (int y = 0; y < 27; ++y) for (int x = 0; x < 32; ++x) {
        int px = x + 105, py = y + 86;
        unsigned char c = circle->pixels[y * 32 + x];
        if (c == 12u || (px >= 111 && px < 127 && py >= 92 && py < 108) ||
            (px >= 134 && py >= 97 && py <= 102)) continue;
        ++checked;
        wrong += frame[py * 320 + px] != c;
    }
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
        ++checked;
        wrong += frame[(92 + y) * 320 + 111 + x] !=
            atlas->pixels[(material.source_y + y) * atlas->width + material.source_x + x];
    }
    expect_true(checked > 100 && !wrong,
        "Atari water F0342 composes native panel, circle and opaque icon");
}

/* PANEL.C F0342/F0339: source arrow/eye is transparent C08 at
 * G0033, independently of the C202/C203 eye button. */
static void expect_atari_native_formation(M11_GameViewState *view)
{
    unsigned char *frame = malloc(320u * 200u);
    if (!view || !frame) {
        expect_true(0, "Atari formation has a framebuffer");
        free(frame);
        return;
    }
    {
        CSB_V1_BootProfile *boot = (CSB_V1_BootProfile *)view->csbBootProfile;
        if (boot && boot->runtime.party_state_valid &&
            (boot->variant_id == CSB_V1_VARIANT_ST20_EN ||
             boot->variant_id == CSB_V1_VARIANT_ST21_EN) &&
            boot->runtime.party_state.ChampionCount > 0) {
            CSB_V1_Champion saved = boot->runtime.party_state.Champions[0];
            int old_count = boot->runtime.party_state.ChampionCount;
            int old_dir = boot->runtime.party_state.PartyDirection;
            int old_runtime_dir = boot->runtime.party_dir;
            unsigned int old_held = view->csbAtariStHeldChampionIconOrdinal;
            DM1_V1_LayoutZoneRectPc34 first, second;
            unsigned char *atlas = NULL;
            int atlas_width = 0, atlas_height = 0;
            CSB_V1_StartupGraphicDecodeReceipt_PC34 atlas_receipt;
            unsigned int bad = 0;
            unsigned int first_bad = 0, icon_bad = 0, held_bad = 0;
            boot->runtime.party_state.ChampionCount = 1;
            boot->runtime.party_state.PartyDirection = 0;
            boot->runtime.party_dir = 0;
            boot->runtime.party_state.Champions[0].Cell = 1;
            boot->runtime.party_state.Champions[0].Direction = 2;
            boot->runtime.party_state.Champions[0].CurrentHealth = 100;
            view->csbAtariStHeldChampionIconOrdinal = 0;
            memset(frame, 0xff, 320u * 200u);
            M11_GameView_Draw(view, frame, 320, 200);
            memset(&atlas_receipt, 0, sizeof(atlas_receipt));
            if (!csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                    boot->graphics_path, 28u, &atlas, &atlas_width, &atlas_height,
                    &atlas_receipt) || !atlas_receipt.valid || !atlas ||
                atlas_width != 80 || atlas_height != 14 ||
                !dm1_v1_champion_icon_rect_pc34(0, &first) ||
                !dm1_v1_champion_icon_rect_pc34(1, &second)) ++bad;
            else {
                memset(frame, 0xff, 320u * 200u);
                M11_GameView_Draw(view, frame, 320, 200);
                if (!frame_rect_is_color(frame, first.x, first.y, first.w, first.h, 0u))
                    ++first_bad;
                for (int y = 0; y < 14; ++y)
                    for (int x = 0; x < 19; ++x) {
                        unsigned char c = atlas[y * atlas_width + 38 + x];
                        if (c == 12u) c = 7u;
                        if (frame[(second.y + y) * 320 + second.x + x] != c) ++icon_bad;
                    }
                view->csbAtariStHeldChampionIconOrdinal = 2;
                M11_GameView_Draw(view, frame, 320, 200);
                if (!frame_rect_is_color(frame, second.x, second.y, second.w, second.h, 0u))
                    ++held_bad;
            }
            bad += first_bad + icon_bad + held_bad;
            if (bad) fprintf(stderr, "Atari formation mismatch: setup=%u first=%u icon=%u held=%u atlas=%p size=%dx%d valid=%d\n",
                             bad - first_bad - icon_bad - held_bad, first_bad, icon_bad, held_bad,
                             (void *)atlas, atlas_width, atlas_height, atlas_receipt.valid);
            boot->runtime.party_state.Champions[0] = saved;
            boot->runtime.party_state.ChampionCount = old_count;
            boot->runtime.party_state.PartyDirection = old_dir;
            boot->runtime.party_dir = old_runtime_dir;
            view->csbAtariStHeldChampionIconOrdinal = old_held;
            free(atlas);
            expect_true(bad == 0, "Atari F0292 places C028 by relative cell and suppresses the held icon");
        }
    }
    free(frame);
}

static void expect_atari_native_object_indicator(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    const CSB_V1_DungeonData *d;
    unsigned char *frame = malloc(320u * 200u);
    uint16_t saved_slot, saved_hand, thing = THING_NONE;
    int inventory, food, eye, mouth, ordinal, hand_present;
    unsigned int mismatch = 0, opaque = 0, material_bad = 0, material_count = 0;
    unsigned int glyph_bad = 0, glyph_count = 0, weight_bad = 0, attribute_bad = 0;
    char name[CSB_V1_OBJECT_NAME_MAX_CHARS + 1u] = {0};
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 ||
        !(d = profile->runtime.dungeon_handle) || !frame ||
        !view->world.party.champions[0].present) {
        expect_true(0, "Atari object indicator has native dungeon and champion");
        free(frame);
        return;
    }
    for (int i = 0; i < d->thing_type_counts[THING_TYPE_WEAPON]; ++i) {
        int type = -1, size = 0;
        uint16_t candidate = (uint16_t)((THING_TYPE_WEAPON << 10) | i);
        const uint8_t *record = csb_v1_dungeon_get_thing_record(d, candidate, &type, NULL, &size);
        if (record && type == THING_TYPE_WEAPON && size >= 4 &&
            (record[3] & 0x43u) == 0 &&
            csb_v1_boot_runtime_object_icon_index_pc34(profile, candidate) >= 8 &&
            csb_v1_boot_runtime_object_name_pc34(profile, candidate, name, sizeof(name)) &&
            name[0] && strlen(name) <= 12u) {
            thing = candidate;
            break;
        }
    }
    expect_true(thing != THING_NONE, "Atari F0339 fixture uses an original weapon record");
    if (thing == THING_NONE) { free(frame); return; }
    saved_slot = profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND];
    saved_hand = view->leaderHandThing;
    hand_present = view->leaderHandObjectPresent;
    inventory = view->inventoryPanelActive;
    food = view->v1FoodWaterPanelActive;
    eye = view->v1EyePressActive;
    mouth = view->dm1PressingMouth;
    ordinal = view->dm1InventoryChampionOrdinal;
    view->inventoryPanelActive = 1;
    view->v1FoodWaterPanelActive = 0;
    view->dm1PressingMouth = 0;
    view->dm1InventoryChampionOrdinal = 1;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = thing;
    {
        /* F0347 calls F0342 for a scroll or a chest only: without the eye an
         * ordinary object in the action hand leaves no trace in the panel. */
        unsigned char *empty = malloc(320u * 200u);
        unsigned int panel_bad = !empty;
        view->v1EyePressActive = 0;
        view->leaderHandThing = THING_NONE;
        view->leaderHandObjectPresent = 0;
        for (int held = 0; empty && held < 2; ++held) {
            profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
                held ? thing : THING_NONE;
            memset(held ? frame : empty, 0, 320u * 200u);
            M11_GameView_Draw(view, held ? frame : empty, 320, 200);
        }
        for (int y = 85; empty && y < 158; ++y)
            panel_bad += memcmp(frame + y * 320 + 80, empty + y * 320 + 80, 144u) != 0;
        expect_true(panel_bad == 0,
            "Atari F0347 shows no panel for an ordinary object in the action hand");
        free(empty);
    }
    for (int mode = 1; mode < 2; ++mode) {
        const M11_AssetSlot *asset;
        view->v1EyePressActive = mode;
        view->leaderHandThing = thing;
        view->leaderHandObjectPresent = 1;
        memset(frame, 0, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        {
            CSB_V1_CSBWinLayout0232 layout;
            CSB_V1_CSBWinInventoryIconMaterial0232 material;
            const M11_AssetSlot *panel = M11_AssetLoader_Load(&view->assetLoader, 20u);
            const M11_AssetSlot *circle = M11_AssetLoader_Load(&view->assetLoader, 29u);
            const M11_AssetSlot *atlas = NULL;
            int icon = csb_v1_boot_runtime_object_icon_index_pc34(profile, thing);
            if (!panel || !panel->pixels || panel->width != 144 || panel->height != 73 ||
                !circle || !circle->pixels || circle->width != 32 || circle->height != 27 ||
                !csb_v1_csbwin_layout_0232_read_graphics_dat(profile->graphics_path, &layout) ||
                icon < 0 || !csb_v1_csbwin_layout_0232_build_inventory_icon_material(
                    &layout, 0u, (uint16_t)icon, &material) || !material.valid ||
                !(atlas = M11_AssetLoader_Load(&view->assetLoader, material.graphic_index)) ||
                !atlas->pixels || material.source_x + 16 > atlas->width ||
                material.source_y + 16 > atlas->height) {
                ++material_bad;
            } else {
                for (int y = 0; y < 73; ++y)
                    for (int x = 82; x < 144; ++x) {
                        unsigned char c = panel->pixels[y * 144 + x];
                        if ((85 + y >= 97 && 85 + y <= 102) ||
                            (85 + y >= 116 && 85 + y <= 127)) continue; /* F0342/F0335 text. */
                        if (c != 8u) {
                            ++material_count;
                            material_bad += frame[(85 + y) * 320 + 80 + x] != c;
                        }
                    }
                for (int y = 0; y < 27; ++y)
                    for (int x = 0; x < 32; ++x) {
                        unsigned char c = circle->pixels[y * 32 + x];
                        if (86 + y >= 97 && 86 + y <= 102 && 105 + x >= 134) continue;
                        if (105 + x >= 111 && 105 + x < 127 &&
                            86 + y >= 92 && 86 + y < 108) continue;
                        if (c != 12u) {
                            ++material_count;
                            material_bad += frame[(86 + y) * 320 + 105 + x] != c;
                        }
                    }
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {

                        ++material_count;
                        material_bad += frame[(92 + y) * 320 + 111 + x] !=
                            atlas->pixels[(material.source_y + y) * atlas->width + material.source_x + x];
                    }
            }
        }
        if (M11_Font_IsLoaded(&view->originalFont)) {
            int weight = csb_v1_runtime_get_object_weight_pc34_compat(&profile->runtime, thing);
            char expected_text[40];
            snprintf(expected_text, sizeof(expected_text), "WEIGHS %u.%u KG.",
                     (unsigned)weight / 10u, (unsigned)weight % 10u);
            for (int i = 0; expected_text[i]; ++i)
                for (int y = 0; y < M11_FONT_CHAR_VISIBLE_H; ++y)
                    for (int x = 0; x < M11_FONT_CHAR_VISIBLE_W; ++x) {
                        unsigned char c = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)expected_text[i] * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + x, y) ? 13u : 12u;
                        weight_bad += frame[(116 + y) * 320 + 108 + i * 6 + x] != c;
                    }
        }
        if (M11_Font_IsLoaded(&view->originalFont) && name[0]) {
            for (int y = 0; y < M11_FONT_CHAR_VISIBLE_H; ++y)
                for (int x = 0; x < M11_FONT_CHAR_VISIBLE_W; ++x) {
                    unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)name[0] * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + x, y)
                        ? 13u : 12u;
                    ++glyph_count;
                    glyph_bad += frame[(97 + y) * 320 + 134 + x] != expected;
                    expected = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)'W' * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + x, y)
                        ? 13u : 12u;
                    weight_bad += frame[(116 + y) * 320 + 108 + x] != expected;
                }
        }
        asset = M11_AssetLoader_Load(&view->assetLoader, mode ? 19u : 18u);
        if (!asset || !asset->loaded || !asset->pixels || asset->width != 16 || asset->height != 9) {
            ++mismatch;
            continue;
        }
        for (int y = 0; y < 9; ++y)
            for (int x = 0; x < 16; ++x) {
                unsigned char color = asset->pixels[y * 16 + x];
                if (color != 8u) {
                    ++opaque;
                    mismatch += frame[(90 + y) * 320 + 83 + x] != color;
                }
            }
    }
    {
        int type = -1, size = 0;
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(d, thing, &type, NULL, &size);
        if (!record || size < 4 || type != THING_TYPE_WEAPON) ++attribute_bad;
        else {
            unsigned char old = record[3];
            record[3] |= 0x43u; /* poisoned, broken and cursed */
            view->v1EyePressActive = 1;
            memset(frame, 0, 320u * 200u);
            M11_GameView_Draw(view, frame, 320, 200);
            for (int y = 0; y < M11_FONT_CHAR_VISIBLE_H; ++y)
                for (int x = 0; x < M11_FONT_CHAR_VISIBLE_W; ++x) {
                    unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)'(' * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + x, y)
                        ? 13u : 12u;
                    attribute_bad += frame[(116 + y) * 320 + 108 + x] != expected;
                    expected = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)'W' * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + x, y)
                        ? 13u : 12u;
                    weight_bad += frame[(130 + y) * 320 + 108 + x] != expected;
                }
            record[3] = old;
        }
    }
    {
        uint8_t *record;
        int type = -1, size = 0;
        unsigned int torch_bad = 0, samples = 0;
        record = (uint8_t *)csb_v1_dungeon_get_thing_record(d, thing, &type, NULL, &size);
        if (record && type == THING_TYPE_WEAPON && size >= 4 &&
            M11_Font_IsLoaded(&view->originalFont)) {
            unsigned char old_low = record[2], old = record[3];
            /* CSB's available original dungeon has no torch record.
             * Use an original weapon record with the source torch subtype. */
            record[2] = (unsigned char)((record[2] & 0x80u) | 2u);
            profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = thing;
            view->v1EyePressActive = 1;
            for (int charged = 0; charged <= 1; ++charged) {
                record[3] = charged ? 0x04u : 0u; /* one charge, no attributes */
                {
                    int icon = csb_v1_boot_runtime_object_icon_index_pc34(profile, thing);
                    if (icon < 4 || icon > 7) { ++torch_bad; continue; }
                }
                memset(frame, 0, 320u * 200u);
                M11_GameView_Draw(view, frame, 320, 200);
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        unsigned char first = charged ? 'W' : '(';
                        unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                            first * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row)
                            ? 13u : 12u;
                        ++samples;
                        torch_bad += frame[(116 + row) * 320 + 108 + col] != expected;
                        if (!charged) {
                            expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)'W' * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                            ++samples;
                            torch_bad += frame[(123 + row) * 320 + 108 + col] != expected;
                        }
                    }
            }
            record[2] = old_low;
            record[3] = old;
        }
        expect_true(samples > 0 && torch_bad == 0,
            "Atari F0342 marks an uncharged torch burnt out before weight");
    }
    {
        CSB_V1_Champion saved = profile->runtime.party_state.Champions[0];
        int sleeping = profile->runtime.csbwin_party_sleeping;
        unsigned short old_hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
        int old_eye = view->v1EyePressActive, old_food = view->v1FoodWaterPanelActive;
        uint16_t potion = THING_NONE;
        uint8_t *record = NULL;
        unsigned int bad = 0, samples = 0;
        for (int i = 0; i < d->thing_type_counts[THING_TYPE_POTION]; ++i) {
            uint16_t candidate = (uint16_t)((THING_TYPE_POTION << 10) | i);
            int type = -1, size = 0;
            record = (uint8_t *)csb_v1_dungeon_get_thing_record(d, candidate, &type, NULL, &size);
            if (record && type == THING_TYPE_POTION && size >= 4) {
                potion = candidate;
                break;
            }
        }
        if (potion != THING_NONE && M11_Font_IsLoaded(&view->originalFont)) {
            unsigned char power = record[2], subtype = record[3];
            /* The available original records have subtype zero. Use a
             * source Ros potion subtype for the consumable branch. */
            record[3] = 6u;
            char potion_name[CSB_V1_OBJECT_NAME_MAX_CHARS + 1u];
            if (!csb_v1_boot_runtime_object_name_pc34(profile, potion, potion_name, sizeof(potion_name)))
                ++bad;
            else {
                CSB_V1_Champion *champ = &profile->runtime.party_state.Champions[0];
                if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, potion)) ++bad;
                champ->SkillExperienceValid = 1;
                champ->SkillTemporaryExperience[2] = 0;
                profile->runtime.csbwin_party_sleeping = 0;
                record[2] = 120;
                view->v1EyePressActive = 1;
                for (int skilled = 0; skilled <= 1; ++skilled) {
                    champ->SkillExperience[2] = skilled ? 500u : 0u;
                    if (csb_v1_runtime_get_champion_skill_level(&profile->runtime, 0, 2) != 1 + skilled) {
                        ++bad;
                        continue;
                    }
                    memset(frame, 0, 320u * 200u);
                    M11_GameView_Draw(view, frame, 320, 200);
                    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            unsigned char ch = skilled ? 'b' : (unsigned char)potion_name[0];
                            unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                                ch * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row)
                                ? 13u : 12u;
                            ++samples;
                            bad += frame[(97 + row) * 320 + 134 + col] != expected;
                            expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)'(' * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                            bad += frame[(116 + row) * 320 + 108 + col] != expected;
                        }
                }
            }
            record[2] = power;
            record[3] = subtype;
        }
        if (old_hand == THING_NONE) DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
        else (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, old_hand);
        view->v1EyePressActive = old_eye;
        view->v1FoodWaterPanelActive = old_food;
        profile->runtime.party_state.Champions[0] = saved;
        profile->runtime.csbwin_party_sleeping = sleeping;
        expect_true(samples > 0 && bad == 0,
            "Atari F0342 potion power glyph and consumable label follow priest skill");
    }
    {
        CSB_V1_Champion saved = profile->runtime.party_state.Champions[0];
        unsigned short old_hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
        int old_eye = view->v1EyePressActive, old_food = view->v1FoodWaterPanelActive;
        uint16_t junk = THING_NONE;
        uint8_t *record = NULL;
        unsigned int bad = 0, samples = 0;
        for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
            uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
            int type = -1, size = 0;
            record = (uint8_t *)csb_v1_dungeon_get_thing_record(d, candidate, &type, NULL, &size);
            if (record && type == THING_TYPE_JUNK && size >= 4) {
                junk = candidate;
                break;
            }
        }
        if (junk != THING_NONE && M11_Font_IsLoaded(&view->originalFont)) {
            unsigned char low = record[2], high = record[3];
            if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, junk)) ++bad;
            view->v1EyePressActive = 1;
            for (int food = 0; food <= 1; ++food) {
                char name_text[CSB_V1_OBJECT_NAME_MAX_CHARS + 1u];
                record[2] = food ? 29u : 9u; /* APPLE or IRON KEY */
                record[3] = 0u;
                if (!csb_v1_boot_runtime_object_name_pc34(profile, junk, name_text, sizeof(name_text)) ||
                    (csb_v1_runtime_object_allowed_slots(&profile->runtime, junk) & 1u) != (unsigned)food) {
                    ++bad;
                    continue;
                }
                memset(frame, 0, 320u * 200u);
                M11_GameView_Draw(view, frame, 320, 200);
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)name_text[0] * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                        ++samples;
                        bad += frame[(97 + row) * 320 + 134 + col] != expected;
                        expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)(food ? '(' : 'W') * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                        bad += frame[(116 + row) * 320 + 108 + col] != expected;
                        if (food) {
                            expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)'W' * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                            bad += frame[(123 + row) * 320 + 108 + col] != expected;
                        }
                    }
            }
            record[2] = low;
            record[3] = high;
        }
        if (old_hand == THING_NONE) DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
        else (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, old_hand);
        view->v1EyePressActive = old_eye;
        view->v1FoodWaterPanelActive = old_food;
        profile->runtime.party_state.Champions[0] = saved;
        expect_true(samples > 0 && bad == 0,
            "Atari F0342 ordinary junk uses the source mouth mask and weight");
    }
    {
        static const char *const labels[] = {"(EMPTY)", "(ALMOST EMPTY)", "(ALMOST FULL)", "(FULL)"};
        CSB_V1_Champion saved = profile->runtime.party_state.Champions[0];
        unsigned short old_hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
        int old_eye = view->v1EyePressActive, old_food = view->v1FoodWaterPanelActive;
        uint16_t water = THING_NONE;
        uint8_t *record = NULL;
        unsigned int bad = 0, samples = 0;
        for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
            uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
            int type = -1, size = 0;
            record = (uint8_t *)csb_v1_dungeon_get_thing_record(d, candidate, &type, NULL, &size);
            if (record && type == THING_TYPE_JUNK && size >= 4) {
                water = candidate;
                break;
            }
        }
        if (water != THING_NONE && M11_Font_IsLoaded(&view->originalFont)) {
            unsigned char low = record[2], high = record[3];
            /* F0347 shows F0345 for ordinary action-hand items. F0352
             * reaches F0342 with G4055 while the eye is held. */
            if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, water)) ++bad;
            view->v1EyePressActive = 1;
            record[2] = 1u; /* JUNK.WATERSKIN */
            for (int charge = 0; charge < 4; ++charge) {
                int icon;
                record[3] = (unsigned char)(charge << 6);
                icon = csb_v1_boot_runtime_object_icon_index_pc34(profile, water);
                if (icon < 8 || icon > 9) { ++bad; continue; }
                memset(frame, 0, 320u * 200u);
                M11_GameView_Draw(view, frame, 320, 200);
                if (charge == 0) expect_atari_water_description_material(view, profile, water, frame);
                for (int i = 0; labels[charge][i]; ++i)
                    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)labels[charge][i] * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                            ++samples;
                            bad += frame[(116 + row) * 320 + 108 + i * 6 + col] != expected;
                        }
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)'W' * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                        bad += frame[(123 + row) * 320 + 108 + col] != expected;
                    }
            }
            record[2] = low;
            record[3] = high;
        }
        if (old_hand == THING_NONE) DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
        else (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, old_hand);
        view->v1EyePressActive = old_eye;
        view->v1FoodWaterPanelActive = old_food;
        profile->runtime.party_state.Champions[0] = saved;
        expect_true(samples > 0 && bad == 0,
            "Atari F0342 water states precede weight without a consumable label");
    }
    {
        static const char *const labels[] = {
            "PARTY FACING NORTH", "PARTY FACING EAST", "PARTY FACING SOUTH", "PARTY FACING WEST"
        };
        CSB_V1_Champion saved = profile->runtime.party_state.Champions[0];
        int old_direction = profile->runtime.party_dir;
        unsigned short old_hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
        int old_eye = view->v1EyePressActive, old_food = view->v1FoodWaterPanelActive;
        uint16_t compass = THING_NONE;
        uint8_t *record = NULL;
        unsigned int bad = 0, samples = 0;
        for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
            uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
            int type = -1, size = 0;
            record = (uint8_t *)csb_v1_dungeon_get_thing_record(d, candidate, &type, NULL, &size);
            if (record && type == THING_TYPE_JUNK && size >= 4) {
                compass = candidate;
                break;
            }
        }
        if (compass != THING_NONE && M11_Font_IsLoaded(&view->originalFont)) {
            unsigned char low = record[2], high = record[3];
            /* F0352 calls F0342 for G4055, not the action-hand slot. */
            if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, compass)) ++bad;
            view->v1EyePressActive = 1;
            record[2] = 0u; /* JUNK.COMPASS */
            record[3] = 0u;
            for (int dir = 0; dir < 4; ++dir) {
                profile->runtime.party_dir = dir;
                if (csb_v1_boot_runtime_object_icon_index_pc34(profile, compass) != dir) {
                    ++bad;
                    continue;
                }
                memset(frame, 0, 320u * 200u);
                M11_GameView_Draw(view, frame, 320, 200);
                for (int i = 0; labels[dir][i]; ++i)
                    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)labels[dir][i] * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                            ++samples;
                            bad += frame[(116 + row) * 320 + 108 + i * 6 + col] != expected;
                        }
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)'W' * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                        bad += frame[(123 + row) * 320 + 108 + col] != expected;
                    }
            }
            record[2] = low;
            record[3] = high;
        }
        if (old_hand == THING_NONE) DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
        else (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, old_hand);
        view->v1EyePressActive = old_eye;
        view->v1FoodWaterPanelActive = old_food;
        profile->runtime.party_dir = old_direction;
        profile->runtime.party_state.Champions[0] = saved;
        expect_true(samples > 0 && bad == 0,
            "Atari F0342 compass reports all four party directions before weight");
    }
    {
        static const char *const names[4] = {"ALPHA", "BRAVO", "CHARLIE", "DELTA"};
        char saved_names[4][sizeof(profile->runtime.party_state.Champions[0].Name)];
        unsigned short old_hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view);
        int old_eye = view->v1EyePressActive, old_food = view->v1FoodWaterPanelActive;
        uint16_t bones = THING_NONE;
        uint8_t *record = NULL;
        unsigned int bad = 0, samples = 0;
        for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
            uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
            int type = -1, size = 0;
            record = (uint8_t *)csb_v1_dungeon_get_thing_record(d, candidate, &type, NULL, &size);
            if (record && type == THING_TYPE_JUNK && size >= 4) {
                bones = candidate;
                break;
            }
        }
        if (bones != THING_NONE && M11_Font_IsLoaded(&view->originalFont)) {
            unsigned char low = record[2], high = record[3];
            for (int i = 0; i < 4; ++i) {
                memcpy(saved_names[i], profile->runtime.party_state.Champions[i].Name,
                       sizeof(saved_names[i]));
                memset(profile->runtime.party_state.Champions[i].Name, 0,
                       sizeof(saved_names[i]));
                memcpy(profile->runtime.party_state.Champions[i].Name, names[i], strlen(names[i]));
            }
            if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, bones)) ++bad;
            view->v1EyePressActive = 1;
            for (int i = 0; i < 4; ++i) {
                char object_name[CSB_V1_OBJECT_NAME_MAX_CHARS + 1u];
                char expected_name[CSB_V1_OBJECT_NAME_MAX_CHARS + 11u];
                record[2] = 5u; /* JUNK.BONES */
                record[3] = (uint8_t)(i << 6); /* JUNK.ChargeCount */
                if (csb_v1_boot_runtime_object_icon_index_pc34(profile, bones) != 147 ||
                    !csb_v1_boot_runtime_object_name_pc34(profile, bones, object_name, sizeof(object_name))) {
                    ++bad;
                    continue;
                }
                (void)snprintf(expected_name, sizeof(expected_name), "%s %s", names[i], object_name);
                memset(frame, 0, 320u * 200u);
                M11_GameView_Draw(view, frame, 320, 200);
                for (int j = 0; expected_name[j]; ++j)
                    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)expected_name[j] * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                            ++samples;
                            bad += frame[(97 + row) * 320 + 134 + j * 6 + col] != expected;
                        }
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)'W' * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                        bad += frame[(116 + row) * 320 + 108 + col] != expected;
                    }
            }
            record[2] = low;
            record[3] = high;
            for (int i = 0; i < 4; ++i)
                memcpy(profile->runtime.party_state.Champions[i].Name, saved_names[i], sizeof(saved_names[i]));
        }
        if (old_hand == THING_NONE) DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
        else (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, old_hand);
        view->v1EyePressActive = old_eye;
        view->v1FoodWaterPanelActive = old_food;
        expect_true(samples > 0 && bad == 0,
            "Atari F0342 champion bones identify the owner before the object name");
    }
    {
        CSB_V1_DungeonData *original_dungeon = profile->runtime.dungeon_handle;
        CSB_V1_DungeonData fixture = *d;
        uint8_t *raw = malloc((size_t)d->raw_size + 4u);
        uint16_t scroll = THING_NONE;
        char text[DM1_V1_SCROLL_TEXT_MAX_LENGTH];
        unsigned int bad = 0, samples = 0, panel_samples = 0;
        /* Atari CSB's fresh dungeon has no scroll records. Bind a
         * controlled C07 record to an authentic C02 text record instead. */
        if (raw && (d->raw_size & 1) == 0) {
            memcpy(raw, d->raw_data, (size_t)d->raw_size);
            memset(raw + d->raw_size, 0, 4u);
            fixture.raw_data = raw;
            fixture.raw_size += 4;
            fixture.thing_data_bases[THING_TYPE_SCROLL] = d->raw_size;
            fixture.thing_type_counts[THING_TYPE_SCROLL] = 1;
            profile->runtime.dungeon_handle = &fixture;
            for (int i = 0; i < d->thing_type_counts[THING_TYPE_TEXTSTRING] && i < 1024; ++i) {
                uint16_t candidate = (uint16_t)(THING_TYPE_SCROLL << 10);
                raw[d->raw_size + 2] = (uint8_t)i;
                raw[d->raw_size + 3] = (uint8_t)(i >> 8);
                if (csb_v1_runtime_decode_scroll_text_pc34(&profile->runtime, candidate,
                                                           text, sizeof(text)) &&
                    strcmp(text, "MAGICMAP") && strncmp(text, "MAGICMAP\n", 9) &&
                    !strstr(text, "CREANAME") && strchr(text, '\n')) {
                    scroll = candidate;
                    break;
                }
            }
        }
        if (scroll != THING_NONE && M11_Font_IsLoaded(&view->originalFont)) {
            const M11_AssetSlot *panel = M11_AssetLoader_Load(&view->assetLoader, 23u);
            int lines = 1, len = 0, y;
            char *tail = strchr(text, '\n') + 1, *end = tail;
            for (; *end; ++end) if (*end == '\n') ++lines;
            if (end > tail) {
                if (end[-1] != '\n') ++lines;
                else if (end - tail >= 2 && end[-2] == '\n') --lines;
            }
            while (text[len] && text[len] != '\n') ++len;
            y = 33 + 92 - 7 * lines / 2 - 4;
            profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = scroll;
            view->v1EyePressActive = 0;
            memset(frame, 0, 320u * 200u);
            M11_GameView_Draw(view, frame, 320, 200);
            /* PANEL.C F0341 blits C023 at viewport (80,52).
             * BASE.C places the Atari viewport at screen (0,33). */
            if (!panel || !panel->pixels || panel->width != 144 || panel->height != 73) ++bad;
            else {
                for (int row = 0; row < 4; ++row)
                    for (int col = 0; col < 144; ++col) {
                        unsigned char v = panel->pixels[row * 144 + col];
                        if (v == 8u) continue;
                        ++panel_samples;
                        bad += frame[(85 + row) * 320 + 80 + col] != v;
                    }
            }
            for (int i = 0; i < len; ++i) {
                unsigned char ch = (unsigned char)text[i];
                if (ch >= 'A' && ch <= 'Z') ch -= 64u;
                else if (ch >= '{') ch -= 96u;
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        unsigned char v = M11_Font_GetPixel(&view->originalFont,
                            ch * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row) ? 0u : 15u;
                        int x = 162 - 3 * len + 6 * i + col;
                        ++samples;
                        if (x >= 0 && x < 320 && y + row >= 0 && y + row < 200)
                            bad += frame[(y + row) * 320 + x] != v;
                    }
            }
        }
        profile->runtime.dungeon_handle = original_dungeon;
        free(raw);
        expect_true(samples > 0 && panel_samples > 0 && bad == 0,
            "Atari F0341 draws original scroll panel and centered special alphabet");
    }
    {
        /* Atari F0340 centers each eight-character line at x=162-24.
         * Atari S20E/S21E do not compile PANEL.C F0805/F0802's
         * substitutions. A controlled C07/C02 stream exercises both literals
         * with the original Atari panel and font. */
        CSB_V1_DungeonData *original_dungeon = profile->runtime.dungeon_handle;
        CSB_V1_DungeonData fixture = *d;
        uint8_t *raw = malloc((size_t)d->raw_size + 20u);
        const char *literal = "CREANAME\nMAGICMAP";
        unsigned int samples = 0, bad = 0;
        if (raw && (d->raw_size & 1) == 0) {
            uint8_t *tail = raw + d->raw_size;
            memcpy(raw, d->raw_data, (size_t)d->raw_size);
            memset(tail, 0, 20u);
            fixture.raw_data = raw;
            fixture.raw_size += 20;
            fixture.thing_data_bases[THING_TYPE_SCROLL] = d->raw_size;
            fixture.thing_type_counts[THING_TYPE_SCROLL] = 1;
            fixture.thing_data_bases[THING_TYPE_TEXTSTRING] = d->raw_size + 4;
            fixture.thing_type_counts[THING_TYPE_TEXTSTRING] = 1;
            fixture.text_data_base = d->raw_size + 8;
            fixture.text_word_count = 6;
            for (int i = 0; i < 18; ++i) {
                unsigned char ch = i < 17 ? (unsigned char)literal[i] : 0u;
                unsigned int code = ch >= 'A' && ch <= 'Z' ? ch - 'A' :
                                    ch == '\n' ? 28u : 31u;
                unsigned int word = (unsigned int)(i / 3) * 2u + 8u;
                unsigned int shift = 10u - 5u * (unsigned int)(i % 3);
                unsigned int value = (unsigned int)tail[word] | ((unsigned int)tail[word + 1] << 8);
                value |= code << shift;
                tail[word] = (uint8_t)value;
                tail[word + 1] = (uint8_t)(value >> 8);
            }
            profile->runtime.dungeon_handle = &fixture;
            profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
                (uint16_t)(THING_TYPE_SCROLL << 10);
            view->v1EyePressActive = 0;
            memset(frame, 0, 320u * 200u);
            M11_GameView_Draw(view, frame, 320, 200);
            for (int line = 0; line < 2; ++line) {
                const char *expected = line ? "MAGICMAP" : "CREANAME";
                int y = 33 + 92 - 7 * 2 / 2 - 4 + line * 7;
                for (int i = 0; expected[i]; ++i) {
                    unsigned char ch = (unsigned char)(expected[i] - 'A' + 1);
                    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            unsigned char v = M11_Font_GetPixel(&view->originalFont,
                                ch * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row) ? 0u : 15u;
                            ++samples;
                            bad += frame[(y + row) * 320 + 138 + i * 6 + col] != v;
                        }
                }
            }
        }
        profile->runtime.dungeon_handle = original_dungeon;
        free(raw);
        expect_true(samples > 0 && bad == 0,
            "Atari F0341 prints CREANAME and MAGICMAP literally without later-platform substitutions");
    }
    {
        static const char *const labels[6] = {
            "STRENGTH", "DEXTERITY", "WISDOM", "VITALITY", "ANTI-MAGIC", "ANTI-FIRE"
        };
        static const char *const ranks[15] = {
            "NEOPHYTE", "NOVICE", "APPRENTICE", "JOURNEYMAN", "CRAFTSMAN",
            "ARTISAN", "ADEPT", "EXPERT", "` MASTER", "a MASTER",
            "b MASTER", "c MASTER", "d MASTER", "e MASTER", "ARCHMASTER"
        };
        CSB_V1_Champion saved = profile->runtime.party_state.Champions[0];
        CSB_V1_Champion *champ = &profile->runtime.party_state.Champions[0];
        int old_stats = view->v1ChampionStatsPanelActive;
        unsigned char old_upgrade = profile->runtime.skill_recently_upgraded[0][0];
        unsigned int samples = 0, bad = 0;
        int level;
        champ->SkillExperienceValid = 1;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) champ->Slots[i] = THING_NONE;
        for (int i = 0; i < CSB_V1_FULL_SKILL_COUNT; ++i) {
            champ->SkillExperience[i] = 0;
            champ->SkillTemporaryExperience[i] = 0;
        }
        profile->runtime.skill_recently_upgraded[0][0] = 1;
        champ->SkillExperience[0] = 64000;
        champ->SkillTemporaryExperience[1] = 10000;
        for (int i = 0; i < 6; ++i) {
            champ->Statistics[i][CSB_V1_STAT_CUR] = i == 0 ? 10 : i == 1 ? 30 : 20;
            champ->Statistics[i][CSB_V1_STAT_MAX] = 20;
        }
        view->v1ChampionStatsPanelActive = 1;
        view->v1EyePressActive = 1;
        view->leaderHandObjectPresent = 0;
        level = csb_v1_runtime_get_champion_skill_level(&profile->runtime, 0, 0x8000);
        if (csb_v1_runtime_get_champion_skill_level(&profile->runtime, 0, 1 | 0x8000) != 1 ||
            csb_v1_runtime_get_champion_skill_level(&profile->runtime, 0, 1) <= 1) ++bad;
        memset(frame, 0, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
            for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                unsigned char v = M11_Font_GetPixel(&view->originalFont,
                    (unsigned char)'H' * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                ++samples;
                /* PANEL.C F0355:2397 prints HEALTH at viewport x=5.
                 * BASE.C presents the Atari viewport at screen x=0. */
                bad += frame[(145 + row) * 320 + 5 + col] != v;
            }
        for (int i = 0; i < 6; ++i) {
            char current[4], maximum[5] = "/ 20";
            int value = i == 0 ? 10 : i == 1 ? 30 : 20;
            unsigned char color = i == 0 ? 8u : i == 1 ? 7u : 13u;
            const char *runs[3] = {labels[i], current, maximum};
            int xs[3] = {108, 174, 192};
            (void)snprintf(current, sizeof(current), "%3d", value);
            for (int run = 0; run < 3; ++run)
                for (int c = 0; runs[run][c]; ++c)
                    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            unsigned char v = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)runs[run][c] * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? (run == 1 ? color : 13u) : 12u;
                            ++samples;
                            bad += frame[(115 + i * 7 + row) * 320 + xs[run] + c * 6 + col] != v;
                        }
        }
        if (level >= 2 && level <= 16) {
            char rank[40];
            /* PANEL.C F0351:2052 uses C13 on Atari. The upgraded C07
             * color is restricted to the later MEDIA593 branch. */
            /* S20/S21 PANEL.C G0428 strings have no field padding. */
            (void)snprintf(rank, sizeof(rank), "%s FIGHTER", ranks[level - 2]);
            for (int c = 0; rank[c]; ++c)
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        unsigned char v = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)rank[c] * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13u : 12u;
                        ++samples;
                        bad += frame[(87 + row) * 320 + 108 + c * 6 + col] != v;
                    }
        } else ++bad;
        {
            const M11_AssetSlot *panel = M11_AssetLoader_Load(&view->assetLoader, 20u);
            unsigned int empty_samples = 0;
            if (!panel || !panel->pixels || panel->width != 144 || panel->height != 73) ++bad;
            else for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                for (int col = 0; col < 80; ++col) {
                    unsigned char v = panel->pixels[(94 - 85 + row) * 144 + 28 + col];
                    if (v == 8u) continue;
                    ++empty_samples;
                    bad += frame[(94 + row) * 320 + 108 + col] != v;
                }
            if (!empty_samples) ++bad;
        }
        profile->runtime.skill_recently_upgraded[0][0] = old_upgrade;
        profile->runtime.party_state.Champions[0] = saved;
        view->v1ChampionStatsPanelActive = old_stats;
        view->leaderHandObjectPresent = hand_present;
        expect_true(samples > 0 && bad == 0,
            "Atari F0351 prints permanent ranks and colored native statistic rows");
    }
    expect_true(attribute_bad == 0, "Atari F0336 attributes follow the object name");
    expect_true(weight_bad == 0, "Atari F0342 weight follows attributes in source line order");
    expect_true(glyph_count > 0 && glyph_bad == 0,
        "Atari F0342 prints original object name at its direct F0052 baseline");
    expect_true(material_count > 0 && material_bad == 0,
        "Atari F0342 uses native panel, circle and opaque object atlas crop");
    expect_true(opaque > 0 && mismatch == 0,
        "Atari F0339 uses the original transparent eye at G0033");
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = saved_slot;
    view->leaderHandThing = saved_hand;
    view->leaderHandObjectPresent = hand_present;
    view->inventoryPanelActive = inventory;
    view->v1FoodWaterPanelActive = food;
    view->v1EyePressActive = eye;
    view->dm1PressingMouth = mouth;
    view->dm1InventoryChampionOrdinal = ordinal;
    free(frame);
}

static void expect_atari_native_spell_strip(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    unsigned char *frame = malloc(320u * 200u);
    int old_caster, old_inventory;
    unsigned char old_step, old_symbols[sizeof(profile->runtime.party_state.Champions[0].Incantation)];
    const M11_AssetSlot *lines;
    unsigned int nonzero = 0, mismatches = 0;
    if (!profile || !profile->runtime.party_state_valid ||
        profile->runtime.party_state.ChampionCount < 1 || !frame) {
        expect_true(0, "Atari spell strip has a native champion and framebuffer");
        free(frame);
        return;
    }
    old_caster = profile->runtime.magic_caster_index;
    old_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    old_step = profile->runtime.party_state.Champions[0].SymbolStep;
    memcpy(old_symbols, profile->runtime.party_state.Champions[0].Incantation,
           sizeof(old_symbols));
    profile->runtime.magic_caster_index = -1;
    memset(frame, 0, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    for (int y = 42; y <= 74; ++y)
        for (int x = 224; x < 320; ++x)
            nonzero += frame[y * 320 + x] != 0;
    expect_true(nonzero == 0, "Atari F0394 clears the spell strip with no caster");
    profile->runtime.magic_caster_index = 0;
    profile->runtime.party_state.Champions[0].SymbolStep = 1;
    memset(profile->runtime.party_state.Champions[0].Incantation, 0, sizeof(old_symbols));
    profile->runtime.party_state.Champions[0].Incantation[0] = 96;
    memset(frame, 0, 320u * 200u);
    M11_GameView_Draw(view, frame, 320, 200);
    lines = M11_AssetLoader_Load(&view->assetLoader, 11u);
    if (!lines || !lines->loaded || !lines->pixels ||
        lines->width != 96 || lines->height != 36 ||
        !M11_Font_IsLoaded(&view->originalFont)) {
        expect_true(0, "Atari spell strip uses authentic C011 and M653");
    } else {
        for (int y = 0; y < 24; ++y)
            for (int x = 0; x < 7; ++x)
                if (frame[(50 + y) * 320 + 224 + x] !=
                    lines->pixels[(12 + y) * 96 + x]) ++mismatches;
        expect_true(mismatches == 0, "Atari F0394 copies C011's second and third rows");
        mismatches = 0;
        for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row) {
            for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                unsigned char expected = M11_Font_GetPixel(&view->originalFont,
                    102 * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row) ? 4 : 0;
                if (frame[(54 + row) * 320 + 239 + col] != expected) ++mismatches;
                expected = M11_Font_GetPixel(&view->originalFont,
                    96 * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row) ? 4 : 0;
                if (frame[(66 + row) * 320 + 241 + col] != expected) ++mismatches;
            }
        }
        expect_true(mismatches == 0, "Atari F0397/F0398 use native rune rows and M653 glyphs");
    }
    profile->runtime.magic_caster_index = old_caster;
    view->inventoryPanelActive = old_inventory;
    profile->runtime.party_state.Champions[0].SymbolStep = old_step;
    memcpy(profile->runtime.party_state.Champions[0].Incantation, old_symbols,
           sizeof(old_symbols));
    free(frame);
}

/* Original CSB ST DUNGEON map 0, (19,2) has DOOR word 0x0023.
 * Close the originally open door in the test. From (19,3) north F0111
 * draws its local ornament 1 (global 0). Clearing the ordinal isolates
 * the ornament in the real M11 frame. */
static void expect_atari_native_door_ornament(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_DungeonData *dungeon;
    const uint8_t *record;
    uint8_t original_byte, original_square;
    size_t square_offset;
    unsigned char with_ornament[320 * 200], without_ornament[320 * 200];
    int type = -1, size = 0, thing, old_level, old_x, old_y, old_dir, old_inventory;
    unsigned changed = 0u;
    if (!profile || !(dungeon = (CSB_V1_DungeonData *)profile->runtime.dungeon_handle)) {
        expect_true(0, "Atari native door ornament has a live dungeon");
        return;
    }
    thing = csb_v1_dungeon_get_first_thing(dungeon, 0, 19, 2);
    record = csb_v1_dungeon_get_thing_record(dungeon, (uint16_t)thing,
                                            &type, NULL, &size);
    if (!record || type != 0 || size < 4 ||
        (uint16_t)(record[2] | ((uint16_t)record[3] << 8)) != 0x0023u) {
        expect_true(0, "Atari original map 0 door 19,2 has ornament ordinal 1");
        return;
    }
    square_offset = (size_t)dungeon->level_offsets[0] +
        19u * (size_t)dungeon->level_heights[0] + 2u;
    if (square_offset >= (size_t)dungeon->raw_size ||
        dungeon->raw_data[square_offset] != 0x98u) {
        expect_true(0, "Atari original door square has the expected open state");
        return;
    }
    original_square = dungeon->raw_data[square_offset];
    dungeon->raw_data[square_offset] = (uint8_t)((original_square & ~7u) | 4u);
    old_level = profile->runtime.current_level;
    old_x = profile->runtime.party_x;
    old_y = profile->runtime.party_y;
    old_dir = profile->runtime.party_dir;
    old_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    profile->runtime.current_level = 0;
    profile->runtime.party_x = 19;
    profile->runtime.party_y = 3;
    profile->runtime.party_dir = 0;
    memset(with_ornament, 0, sizeof(with_ornament));
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    M11_GameView_Draw(view, with_ornament, 320, 200);
    original_byte = record[2];
    ((uint8_t *)record)[2] = (uint8_t)(original_byte & ~0x1eu);
    memset(without_ornament, 0, sizeof(without_ornament));
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    M11_GameView_Draw(view, without_ornament, 320, 200);
    ((uint8_t *)record)[2] = original_byte;
    /* F0111 flips the ornamented animated panel first, then applies C16
     * (Thieves Eye) to D1C. Check the actual M11 frame against the native
     * mask at its unflipped destination for several source random seeds. */
    {
        CSB_V1_CSBWinViewportLayout022e layout;
        const CSB_V1_CSBWinViewportProjectionRectangle *projection, *unused;
        const M11_AssetSlot *eye = M11_AssetLoader_Load(&view->assetLoader, 302u);
        uint32_t old_seed = profile->runtime.csbwin_random_seed;
        int old_seed_valid = profile->runtime.csbwin_random_seed_valid;
        unsigned old_eye = profile->runtime.party_state.Event73CountThievesEye;
        uint8_t eye_pixels[96u * 88u];
        unsigned tested = 0u, mismatches = 0u, door_pixels = 0u;
        static unsigned char open_frame[320 * 200];
        int ready = eye && eye->pixels && eye->width == 96u && eye->height == 88u &&
            csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(
                profile->graphics_path, &layout) &&
            csb_v1_csbwin_viewport_door_panel_projections(
                &layout, CSB_V1_CSBWIN_DOOR_PANEL_F1, 4u, 1,
                &projection, &unused) && projection &&
            projection->x2 - projection->x1 + 1 == 96 &&
            /* DATA.C D1C door frame shows 86 of the bitmap's 88 rows. */
            projection->y2 - projection->y1 + 1 == 86 &&
            projection->source_x == 0u && projection->source_y == 0u;
        expect_true(ready, "Atari native D1C eye has source geometry");
        if (ready) {
            /* Drawing can replace the cached decoded asset. */
            memcpy(eye_pixels, eye->pixels, sizeof(eye_pixels));
            profile->runtime.party_state.Event73CountThievesEye = 1u;
            profile->runtime.csbwin_random_seed_valid = 1;
            /* G0302 is a mask: C09 keeps the door, C10 cuts a hole
             * (DUNVIEW.C F0109/F0111). Behind the hole stands whatever an
             * open door shows. */
            dungeon->raw_data[square_offset] = (uint8_t)(original_square & ~7u);
            M11_GameView_TestPrepareCsbAtariSourceFrame(view);
            memset(open_frame, 0, sizeof(open_frame));
            M11_GameView_Draw(view, open_frame, 320, 200);
            dungeon->raw_data[square_offset] =
                (uint8_t)((original_square & ~7u) | 4u);
            for (unsigned seed = 0u; seed < 8u; ++seed) {
                profile->runtime.csbwin_random_seed = seed;
                memset(with_ornament, 0, sizeof(with_ornament));
                M11_GameView_TestPrepareCsbAtariSourceFrame(view);
                M11_GameView_Draw(view, with_ornament, 320, 200);
                for (unsigned y = 0u; y < 86u; ++y) {
                    for (unsigned x = 0u; x < 96u; ++x) {
                        const size_t at = (33u + projection->y1 + y) * 320u +
                            projection->x1 + x;
                        const int hole = eye_pixels[y * 96u + x] == 10u;
                        tested += hole;
                        if (hole && with_ornament[at] != open_frame[at])
                            ++mismatches;
                        if (!hole && with_ornament[at] != open_frame[at])
                            ++door_pixels;
                    }
                }
            }
            expect_true(tested > 0u && door_pixels > 0u && mismatches == 0u,
                        "Atari F0111 cuts the D1C eye hole after animated flips");
        }
        profile->runtime.csbwin_random_seed = old_seed;
        profile->runtime.csbwin_random_seed_valid = old_seed_valid;
        profile->runtime.party_state.Event73CountThievesEye = old_eye;
    }
    dungeon->raw_data[square_offset] = original_square;
    for (int y = 33; y < 169; ++y)
        for (int x = 0; x < 224; ++x)
            if (with_ornament[y * 320 + x] != without_ornament[y * 320 + x])
                ++changed;
    expect_true(changed > 0u, "Atari original F0109 door ornament reaches the live viewport");
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_dir;
    view->inventoryPanelActive = old_inventory;
}

/* GRAPHICS.DAT item 561 binds C201 to 244..298/76..93. STARTUP2.C F0441 plays
 * C01, waits 20 VBlanks, skips the doors and lets F0435 load the game. */
static void expect_atari_entrance_resume(M11_GameViewState *view)
{
    static const char save_path[] = "csb-st-entrance-resume-test.sav";
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    int saved_x, saved_y, ticks;

    setenv("FIRESTAFF_QUICKSAVE_PATH", save_path, 1);
    saved_x = profile->runtime.party_x;
    saved_y = profile->runtime.party_y;
    if (!M11_GameView_QuickSave(view)) {
        expect_true(0, "Atari entrance resume fixture writes a saved game");
    } else {
        view->csbState.startup_entrance_active = 1;
        view->csbState.startup_entrance_dismissed = 0;
        profile->runtime.party_x = saved_x + 1;
        profile->runtime.party_y = saved_y + 1;
        expect_true(M11_GameView_HandlePointerButton(
                        view, 270, 83, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        view->csbEntranceResumeDelay == 20 &&
                        !view->csbState.startup_entrance_opening_active,
                    "Atari Resume starts F0022's delay without opening the doors");
        expect_true(M11_GameView_HandlePointerButton(
                        view, 270, 51, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_IGNORED,
                    "Atari entrance takes no second command after Resume");
        for (ticks = 0; ticks < 19; ++ticks)
            (void)M11_GameView_AdvanceIdleTick(view);
        expect_true(view->csbState.startup_entrance_active,
                    "Atari entrance waits 20 VBlanks before F0435");
        (void)M11_GameView_AdvanceIdleTick(view);
        expect_true(!view->csbState.startup_entrance_active &&
                        view->csbState.startup_entrance_dismissed &&
                        profile->runtime.party_x == saved_x &&
                        profile->runtime.party_y == saved_y,
                    "Atari Resume returns the party to the saved square");
    }
    remove(save_path);
    unsetenv("FIRESTAFF_QUICKSAVE_PATH");
}

static void run_real_atari_st_launcher_handoffs_if_available(void) {
    static const int requested_modes[] = {
        M12_PRESENTATION_V1_ORIGINAL,
        M12_PRESENTATION_V20_FILTERED,
        M12_PRESENTATION_V21_UPSCALED,
        M12_PRESENTATION_V22_MODERN
    };
    const char *data_dir = getenv("FIRESTAFF_CSB_ATARI_ST_ROOT");
    const char *mode_text = getenv("FIRESTAFF_CSB_ATARI_ST_PRESENTATION_MODE");
    int requested_only = -1;
    size_t mode_index;

    if (!data_dir || !data_dir[0]) {
        expect_skip("FIRESTAFF_CSB_ATARI_ST_ROOT is unset; no Atari ST package");
        return;
    }
    if (mode_text && mode_text[0]) {
        requested_only = atoi(mode_text);
        if (requested_only < M12_PRESENTATION_V1_ORIGINAL ||
            requested_only > M12_PRESENTATION_V22_MODERN) {
            expect_skip("FIRESTAFF_CSB_ATARI_ST_PRESENTATION_MODE is invalid");
            return;
        }
    }
    for (mode_index = 0u;
         mode_index < sizeof(requested_modes) / sizeof(requested_modes[0]);
         ++mode_index) {
        M12_StartupMenuState menu;
        M11_GameViewState view;
        M12_LaunchIntent intent;
        M12_StartupLaunchGate launch_gate;
        unsigned char framebuffer[320 * 200];
        unsigned char closed_entrance_frame[320 * 200];
        const M12_AssetVersionStatus *selected_version;
        char selected_cache_marker[80];
        const int requested = requested_modes[mode_index];
        unsigned int tick;
        size_t startup_input_index;
        int animation_pixels_visible = 0;
        int entrance_pixels_visible = 0;
        int runtime_hud_pixels_visible = 0;
        int runtime_viewport_pixels_visible = 0;

        if (requested_only >= 0 && requested != requested_only) continue;

        init_menu_without_gallery(&menu, data_dir, "csb");
        dismiss_initial_message(&menu);
        /* This integration lane is specifically the Atari ST package, even
         * when the shared CSB corpus also contains Amiga/FM Towns editions. */
        menu.gameOptions[1].architectureIndex = M12_ARCH_ATARI_ST;
        expect_true(menu.gameOptions[1].architectureIndex == M12_ARCH_ATARI_ST,
                    "an explicit Atari ST image selects Atari ST before AUTO policy");
        if (!M12_AssetStatus_GameAvailable(&menu.assetStatus, "csb")) {
            expect_true(0, "M12 admits the real Atari ST CSB package");
            M12_StartupMenu_Destroy(&menu);
            continue;
        }
        menu.selectedIndex = 1;
        menu.activatedIndex = 1;
        menu.launchRequested = 1;
        {
            const int atari_version = M12_AssetStatus_FindVersionIndex(
                "csb", "st20-21-en");
            expect_true(atari_version >= 0,
                        "M12 exposes the Atari ST 2.0/2.1 version picker entry");
            if (atari_version < 0) {
                M12_StartupMenu_Destroy(&menu);
                continue;
            }
            menu.gameOptions[1].versionIndex = atari_version;
        }
        menu.settings.graphicsIndex = requested;
        menu.gameOptions[1].presentationModeIndex = requested;
        /* Bind the effective Atari ST package manifest before querying the
         * global resolver, just as production menu rendering does before a
         * launch click. */
        memset(&launch_gate, 0, sizeof(launch_gate));
        (void)M12_StartupMenu_GetLaunchGate(&menu, menu.activatedIndex,
                                             &launch_gate);
        csb_v2_presentation_mode_set_m12(requested);
        intent = M12_StartupMenu_GetLaunchIntent(&menu);
        if (requested == M12_PRESENTATION_V22_MODERN &&
            launch_gate.presentationFallback) {
            expect_true(intent.valid == 1 &&
                            intent.presentationMode ==
                                M12_PRESENTATION_V21_UPSCALED &&
                            csb_v2_presentation_mode_get() ==
                                CSB_V2_PM_V21_UPSCALED,
                        "Atari ST V2.2 falls back to the admitted V2.1 mode");
        } else if (requested == M12_PRESENTATION_V22_MODERN) {
            expect_true(launch_gate.presentationReady &&
                            launch_gate.resolvedPresentationMode ==
                                M12_PRESENTATION_V22_MODERN &&
                            csb_v2_presentation_mode_get() ==
                                CSB_V2_PM_V22_MODERN,
                        "Atari ST V2.2 launches only with its finished material gate");
        }
        expect_true(intent.valid == 1 &&
                        intent.presentationMode ==
                            launch_gate.resolvedPresentationMode,
                    "M12 binds the launch gate's resolved Atari ST presentation mode");
        selected_cache_marker[0] = '\0';
        selected_version = intent.options.versionIndex >= 0
            ? M12_AssetStatus_GetVersion(&menu.assetStatus, "csb",
                                         (size_t)intent.options.versionIndex)
            : NULL;
        expect_true(selected_version && selected_version->matched &&
                        selected_version->versionId && intent.versionId &&
                        strcmp(selected_version->versionId, intent.versionId) == 0 &&
                        snprintf(selected_cache_marker,
                                 sizeof(selected_cache_marker),
                                 "csb-%s/GRAPHICS.DAT",
                                 selected_version->versionId) > 0,
                    "M12 binds the available Atari ST version into its launch intent");
        M11_GameView_Init(&view);
        /* A reused host view must not carry the previous Atari F0353
         * release blit into a newly admitted source session. */
        view.dm1EyeLookingIcon = 2;
        if (requested == M12_PRESENTATION_V20_FILTERED)
            view.debugMovementTraceEnabled = 1;
        if (!M11_GameView_OpenSelectedMenuEntry(&view, &menu)) {
            /* Do not turn a rejected native package into hundreds of
             * renderer-cadence failures.  The failed open is the actual
             * handoff defect; there is no M11 state to draw or inspect. */
            expect_true(0, "M11 opens the Atari ST CSB package through M12");
            M11_GameView_Shutdown(&view);
            M12_StartupMenu_Destroy(&menu);
            continue;
        }
        expect_true(view.dm1EyeLookingIcon == 0,
                    "Atari CSB session handoff clears the prior eye release blit");
        {
            const CSB_V1_BootProfile *profile =
                (const CSB_V1_BootProfile *)view.csbBootProfile;
            const uint8_t fireball[4] = {0x68, 0x69, 0x6f, 0x00};
            const uint8_t invalid[4] = {0x60, 0x60, 0x60, 0x00};
            expect_true(profile && profile->atari_magic_spell_table.valid &&
                csb_v1_magic_spell_lookup_pc34(
                    &profile->atari_magic_spell_table, fireball) &&
                !csb_v1_magic_spell_lookup_pc34(
                    &profile->atari_magic_spell_table, invalid),
                "Atari startup binds the native C560 spell table");
        }
        if (requested == M12_PRESENTATION_V20_FILTERED)
            expect_true(view.debugMovementTraceEnabled == 1,
                        "CSB startup preserves the requested debug movement trace");
        {
            const CSB_V1_BootProfile *profile =
                (const CSB_V1_BootProfile *)view.csbBootProfile;
            if (!(profile != NULL &&
                  (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
                   profile->variant_id == CSB_V1_VARIANT_ST21_EN) &&
                  selected_version && selected_version->versionId &&
                  (strstr(profile->graphics_path,
                          selected_cache_marker) != NULL ||
                   /* STX is a selected native disk source, not a cacheable
                    * directory.  Its verified GRAPHICS.DAT member must keep
                    * both the exact source image and virtual-member identity. */
                   (strncmp(profile->graphics_path, data_dir,
                            strlen(data_dir)) == 0 &&
                    strstr(profile->graphics_path, "::GRAPHICS.DAT") != NULL)))) {
                /* A broad root can contain several authentic CSB editions.
                 * Once M11 opens a sibling profile, stop here: subsequent
                 * Atari VBlank/palette checks would only describe that wrong
                 * platform and obscure the source-selection regression. */
                expect_true(0,
                            "M11 uses the effective M12-selected Atari ST package cache");
                M11_GameView_Shutdown(&view);
                M12_StartupMenu_Destroy(&menu);
                continue;
            }
        }
        {
            const CSB_V1_StartupRuntimeAssetSession_PC34 *session =
                (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                    view.csbStartupRuntimeAssetSession;
            expect_true(session && session->valid &&
                            session->real_asset_matched &&
                            session->csbStartupPackageIdentity != 0u &&
                            session->csbStartupPackageIdentity ==
                                view.csbStartupExpectedPackageIdentity,
                        "Atari ST game title is bound to the selected C001 package");
        }
        for (tick = 0;
             tick < (unsigned int)csb_v1_startup_title_total_ticks_pc34() + 32u &&
                 view.csbState.startup_title_active;
             ++tick) {
            const int source_step = view.csbState.startup_title_source_step;
            if (tick == 0u) {
                static const M12_MenuInput startup_inputs[] = {
                    M12_MENU_INPUT_UP, M12_MENU_INPUT_ACCEPT,
                    M12_MENU_INPUT_ACTION, M12_MENU_INPUT_BACK
                };
                for (startup_input_index = 0u;
                     startup_input_index < sizeof(startup_inputs) /
                         sizeof(startup_inputs[0]);
                     ++startup_input_index) {
                    expect_true(M11_GameView_HandleInput(
                                    &view, startup_inputs[startup_input_index]) ==
                                    M11_GAME_INPUT_IGNORED &&
                                    view.csbState.startup_title_active &&
                                    view.csbState.startup_title_source_step == source_step,
                                "Atari ST ignores host input during the C001 title");
                }
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            if (count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 0)
                animation_pixels_visible = 1;
            (void)M11_GameView_AdvanceIdleTick(&view);
            expect_true(!view.csbState.startup_title_active ||
                            view.csbState.startup_title_source_step >= source_step,
                        "Atari ST C001 title source step never regresses");
        }
        expect_true(animation_pixels_visible,
                    "Atari ST game-disk C001 presents source-backed title frames");
        expect_true(!view.csbState.startup_title_active &&
                        view.csbState.startup_entrance_active &&
                        !view.csbState.startup_entrance_opening_active &&
                        !view.csbState.startup_entrance_dismissed,
                    "Atari ST game-disk C001 reaches the closed Prison entrance");
        for (tick = 0; tick < M11_CSB_ST_FADE_VBLANKS &&
                       view.csbAtariStTitleEntranceFadePhase != M11_CSB_ST_FADE_NONE;
             ++tick)
            (void)M11_GameView_AdvanceIdleTick(&view);
        expect_true(view.csbAtariStTitleEntranceFadePhase == M11_CSB_ST_FADE_NONE,
                    "Atari ST entrance is ready after any source fade-in");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        entrance_pixels_visible =
            count_nonzero_pixels(framebuffer, sizeof(framebuffer));
        memcpy(closed_entrance_frame, framebuffer, sizeof(framebuffer));
        expect_true(entrance_pixels_visible > 0,
                    "Atari ST entrance draws decoded C004 and closed C002/C003 source art");
        expect_true(M11_GameView_GetPresentationSpecialPalette(&view) < 0,
                    "Atari ST entrance keeps its native source palette at presentation");
        expect_true(M11_GameView_HandlePointerButton(
                        &view, 270, 83, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_IGNORED &&
                        view.csbState.startup_entrance_active &&
                        !view.csbState.startup_entrance_opening_active,
                    "Atari ST Resume click cannot start a new game without an admitted save");
        expect_true(M11_GameView_HandlePointerButton(
                        &view, 270, 51, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        view.csbState.startup_entrance_opening_active &&
                        view.csbState.startup_entrance_opening_step == 0 &&
                        view.csbState.startup_entrance_opening_delay_ticks ==
                            csb_v1_startup_entrance_pre_open_delay_ticks_pc34(),
                    "Atari ST G0445 C200 plays the switch cue before F0022's delay");
        for (tick = 0;
             tick + 1u < (unsigned int)
                 csb_v1_startup_entrance_pre_open_delay_ticks_pc34();
             ++tick) {
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        expect_true(view.csbState.startup_entrance_opening_step == 0 &&
                        view.csbState.startup_entrance_opening_delay_ticks == 1,
                    "Atari ST entrance stays closed through the first 19 delay ticks");
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(memcmp(framebuffer, closed_entrance_frame,
                           sizeof(framebuffer)) == 0,
                    "Atari ST entrance pixels stay closed during F0022's delay");
        (void)M11_GameView_AdvanceIdleTick(&view);
        expect_true(view.csbState.startup_entrance_opening_step == 1 &&
                        view.csbState.startup_entrance_opening_delay_ticks == 0,
                    "Atari ST F0438 starts on the first frame after F0022 delay");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        {
            const M11_AssetSlot *left =
                M11_AssetLoader_Load(&view.assetLoader, 2u);
            const M11_AssetSlot *right =
                M11_AssetLoader_Load(&view.assetLoader, 3u);
            /* DATA.C G0007/G0008 start at 0..100 and 109..231.
             * STARTND2.C pre-shifts C002 by four pixels in bitmap [1]
             * and places C003 at x=4 in bitmap [5]. F0438 reads [1]
             * at x=0 and [5] at x=4 on its first iteration, and moves G0008
             * only after that blit: C003 pixel 0 lands on x=109. */
            expect_true(frame_matches_asset_slot_rect(
                            framebuffer, left, 4, 0, 0, 30, 97, 161),
                        "Atari ST F0438 first step blits C002's source-owned crop");
            expect_true(frame_matches_asset_slot_rect(
                            framebuffer, right, 0, 0, 109, 30, 123, 161),
                        "Atari ST F0438 first step shifts and crops C003 at G0008");
        }
        for (tick = 0; tick < 130; ++tick) {
            (void)M11_GameView_AdvanceIdleTick(&view);
            M11_GameView_Draw(&view, framebuffer, 320, 200);
        }
        expect_true(!view.csbState.startup_entrance_active &&
                        !view.csbState.startup_entrance_opening_active &&
                        view.csbState.startup_entrance_dismissed,
                    "Atari ST F0438 door sequence reaches its live-runtime handoff");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        runtime_hud_pixels_visible =
            count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 0;
        runtime_viewport_pixels_visible =
            count_nonzero_region(framebuffer, 320, 0, 33, 224, 136) > 0;
        expect_true(runtime_hud_pixels_visible,
                    "Atari ST C232 HUD material reaches the first FTLCODE frame");
        expect_true(runtime_viewport_pixels_visible,
                    "Atari ST floor/ceiling and wall source pixels reach the FTLCODE aperture");
        expect_true(view.csbState.runtime_v22_cells_painted == 0,
                    "Atari ST TAG0088b2 page bypasses the PC3.4 V2.2 compositor");
        expect_true(expect_atari_st_initial_palette(
                        ((const CSB_V1_BootProfile *)view.csbBootProfile)
                            ->graphics_path),
                    "Atari ST page receives every source C232 Palette552[0] register");
        expect_true(strcmp(view.lastOutcome,
                           "CSBWIN SOURCE FRAME - EXTENDED CELLS REQUIRED") != 0,
                    "Atari ST source frame does not publish diagnostic chrome");
        expect_true(view.presentationMode == intent.presentationMode,
                    "Atari ST runtime retains M12's resolved presentation mode");
        if (requested == M12_PRESENTATION_V1_ORIGINAL) {
            expect_atari_first_mirror_from_fresh_start(&view);
            expect_atari_entrance_resume(&view);
            expect_atari_native_door_ornament(&view);
            expect_atari_native_food_panel(&view);
            expect_atari_native_formation(&view);
            expect_atari_native_object_indicator(&view);
            expect_atari_native_spell_strip(&view);
            expect_atari_native_invisible_portrait(&view);
            expect_atari_native_idle_action_area(&view);
            expect_atari_native_active_action_menu(&view);
            expect_atari_native_acting_status_hand(&view);
            expect_atari_native_selected_inventory_slots(&view);
            expect_atari_native_inventory_borders(&view);
            expect_atari_native_inventory_load(&view);
            expect_atari_native_pressed_eye(&view);
            expect_atari_native_shield_borders(&view);
            expect_atari_f0349_empty_hand_route(&view);
            expect_csb_native_eye_vblank_wait(&view);
        } else {
            expect_native_live_mirror_and_command_handoff(
                &view,
                "Atari ST ANIM.C handoff reaches a live native C127 mirror");
        }
        if (requested == M12_PRESENTATION_V1_ORIGINAL) {
            static const uint16_t db7_chain[] = {0x0d95u, 0x1c02u};
            static const uint16_t db6_chain[] = {0xd82au, 0x145bu, 0x182bu};
            static const uint16_t db10_chain[] = {
                0x1806u, 0x180cu, 0x1836u, 0x284au
            };
            expect_atari_mini_native_d1c_weapon(&view, data_dir);
            expect_atari_mini_object_view(&view, data_dir,
                "Atari original MINI DB7 clothing selects its G0209 graphic in D1C and changes the live frame",
                5, 25, 11, 25, 12, 0, 0x1c02u, db7_chain,
                sizeof(db7_chain) / sizeof(db7_chain[0]), 7, 0, 1);
            expect_atari_mini_object_view(&view, data_dir,
                "Atari original MINI DB6 armour selects its G0209 graphic in D1C and changes the live frame",
                6, 15, 22, 16, 22, 3, 0x182bu, db6_chain,
                sizeof(db6_chain) / sizeof(db6_chain[0]), 6, 91, 24);
            expect_atari_mini_object_view(&view, data_dir,
                "Atari original MINI DB10 bones select their G0209 graphic after the DB6 chain in D1C",
                6, 23, 9, 23, 10, 0, 0x284au, db10_chain,
                sizeof(db10_chain) / sizeof(db10_chain[0]), 10, 179, 41);
        }
        if (requested == M12_PRESENTATION_V1_ORIGINAL)
            expect_atari_native_frozen_page(&view);
        M11_GameView_Shutdown(&view);
        M12_StartupMenu_Destroy(&menu);
    }
}

/* A31M has the PC34 GRAPHICS.DAT digest, but its paired TITL.DAT and APPA.C
 * program family are different source owners. Its native M11 route must
 * expose TITL.DAT, never a PC3.4 TITLE.C/ENTRANCE.C replacement.  ReDMCSB
 * APPA.C:51-68, ANIM.C F1205 and COMPILE.H:246-269. */
/* Original GRAPHICS.DAT, MEMORY.C G2004 / LANGUAGE.C F0757.
 * The two multilingual Amiga editions share these decoded text rows. */
static void expect_amiga_language_graphics(const CSB_V1_BootProfile *profile,
                                           unsigned int language)
{
    static const char *const compass[] = {"COMPASS", "BOUSSOLE", "KOMPASS"};
    static const char *const torch[] = {"TORCH", "TORCHE", "FACKEL"};
    static const char *const block[] = {"BLOCK", "FENDRE", "BLOCKIEREN"};
    static const char *const health[] = {"HEALTH", "SANTE", "GESUND"};
    static const char *const stamina[] = {"STAMINA", "VIGUEUR", "KRAFT"};
    const CSB_V1_RuntimeProfile *runtime = profile ? &profile->runtime : NULL;
    int valid = runtime && language < 3u && runtime->object_name_table_valid &&
                runtime->action_name_table_valid;
    if (valid) {
        valid = strcmp(runtime->object_names[0], compass[language]) == 0 &&
                strcmp(runtime->object_names[4], torch[language]) == 0 &&
                strcmp(csb_v1_runtime_action_name_c699(runtime, 1u),
                       block[language]) == 0 &&
                strcmp(csb_v1_runtime_language_text_c700(runtime, 48u),
                       health[language]) == 0 &&
                strcmp(csb_v1_runtime_language_text_c700(runtime, 49u),
                       stamina[language]) == 0 &&
                strcmp(csb_v1_runtime_language_text_c700(runtime, 50u),
                       "MANA") == 0 &&
                csb_v1_runtime_language_text_c700(runtime, 256u)[0] == '\0';
    }
    expect_true(valid, "Amiga selects original M564, C699 and C700 for APPB language");
    if (valid) {
        CSB_V1_RuntimeProfile *scratch = calloc(1u, sizeof(*scratch));
        const unsigned int expected =
            profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI ? 136u : 135u;
        int valid_bounds = scratch && runtime->language_text_count == expected;
        if (valid_bounds) {
            size_t end = (size_t)runtime->language_text_offsets[expected - 1u] +
                strlen(csb_v1_runtime_language_text_c700(runtime, expected - 1u)) + 1u;
            const uint8_t empty[] = {0u};
            scratch->variant_id = runtime->variant_id;
            valid_bounds = end <= sizeof(runtime->language_text_bytes) &&
                !csb_v1_runtime_load_language_texts_c700(scratch, empty, sizeof(empty)) &&
                !csb_v1_runtime_load_language_texts_c700(scratch,
                    (const uint8_t *)runtime->language_text_bytes,
                    runtime->language_text_offsets[expected - 1u]) &&
                !csb_v1_runtime_load_language_texts_c700(scratch,
                    (const uint8_t *)runtime->language_text_bytes, end - 1u) &&
                csb_v1_runtime_load_language_texts_c700(scratch,
                    (const uint8_t *)runtime->language_text_bytes, end) &&
                scratch->language_text_count == expected &&
                csb_v1_runtime_language_text_c700(scratch, 51u)[0] == '\0' &&
                csb_v1_runtime_language_text_c700(scratch, 52u)[0] != '\0';
        }
        free(scratch);
        expect_true(valid_bounds, "Amiga C700 rejects truncated streams and retains empty rows");
    }
}

/* Reject only the French C700 record in a private copy. The English
 * original remains valid, so the failed APPB handoff must restore it. */
static void check_amiga_language_graphics_rollback(CSB_V1_BootProfile *profile)
{
    uint8_t *copy, *original;
    size_t size, original_size;
    char dungeon_md5[sizeof(profile->dungeon_md5)];
    if (!profile || profile->amiga_language_index != 0u) {
        expect_true(0, "Amiga rollback test has the selected original graphics");
        return;
    }
    original = profile->media_graphics_bytes;
    original_size = size = profile->media_graphics_size;
    copy = NULL;
    /* Loose A33 packages load GRAPHICS.DAT from graphics_path. Archive
     * packages retain the same source in media_graphics_bytes. */
    if (original && size <= 32u * 1024u * 1024u) {
        copy = (uint8_t *)malloc(size);
        if (copy) memcpy(copy, original, size);
    } else if (!original) {
        (void)asset_read_path_alloc(profile->graphics_path, &copy, &size);
    }
    if (!copy || size < 4u + 2u * 738u || size > 32u * 1024u * 1024u) {
        free(copy);
        expect_true(0, "Amiga rollback test has the selected original graphics");
        return;
    }
    memcpy(dungeon_md5, profile->dungeon_md5, sizeof(dungeon_md5));
    /* MEMORY.C G2004 French C700 is record 737. Zero its compressed
     * length without modifying any original data or the English record. */
    copy[4u + 2u * 737u] = copy[5u + 2u * 737u] = 0u;
    profile->media_graphics_bytes = copy;
    profile->media_graphics_size = size;
    {
        int bound = csb_v1_boot_bind_amiga_startup_language(profile, 1u);
        expect_true(!bound && profile->amiga_language_index == 0u &&
                    profile->runtime.dungeon_handle &&
                    strcmp(profile->dungeon_md5, dungeon_md5) == 0 &&
                    strcmp(csb_v1_runtime_language_text_c700(&profile->runtime, 48u),
                           "HEALTH") == 0,
                    "Invalid French C700 restores the English Amiga world and text");
    }
    profile->media_graphics_bytes = original;
    profile->media_graphics_size = original_size;
    free(copy);
}

static void expect_amiga_appb_choice_frame(M11_GameViewState *view);

static void run_real_amiga31_selected_package_handoff_if_available(void) {
    const char *data_dir = getenv("FIRESTAFF_CSB_AMIGA_DATA_DIR");
    if (!data_dir || !data_dir[0]) {
        data_dir = getenv("FIRESTAFF_CSB_AMIGA31_DATA_DIR");
    }
    char runtime_dir[M12_ASSET_DATA_DIR_CAPACITY];
    M12_StartupMenuState menu;
    M11_GameViewState view;
    const M12_MenuEntry *entry;
    const M12_AssetVersionStatus *amiga_version;
    const CSB_V1_BootProfile *profile;
    unsigned char title_frame[320u * 200u];
    uint8_t title_rgb8[256][3];
    int version_index;

    if (!data_dir || !data_dir[0]) {
        expect_skip("FIRESTAFF_CSB_AMIGA31_DATA_DIR not set");
        return;
    }
    init_menu_without_gallery(&menu, data_dir, "csb");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 1);
    version_index = M12_AssetStatus_FindVersionIndex("csb", "amiga31-multi");
    amiga_version = version_index >= 0
        ? M12_AssetStatus_GetVersion(&menu.assetStatus, "csb",
                                     (size_t)version_index)
        : NULL;
    if (!entry || !entry->available || version_index < 0 ||
        !amiga_version || !amiga_version->matched) {
        expect_skip("no verified Amiga 3.1 CSB package at requested data root");
        M12_StartupMenu_Destroy(&menu);
        return;
    }

    menu.selectedIndex = 1;
    menu.activatedIndex = 1;
    menu.launchRequested = 1;
    menu.gameOptions[1].versionIndex = version_index;
    /* Setting the version through the menu also selects its architecture.
     * Keep this direct test setup independent of a user's persisted platform
     * preference, which may otherwise reject the authenticated A31M row. */
    menu.gameOptions[1].architectureIndex =
        M12_AssetStatus_GetVersionArchitecture("csb",
                                               (size_t)version_index);
    /* The selected A31M path is archive.7z -> ADF -> graphics.dat.  Its
     * launch receipt must retain that original owner; M11 reads it through
     * the native container reader rather than creating a copied package. */
    memset(runtime_dir, 0, sizeof(runtime_dir));
    expect_true(M12_AssetStatus_MaterializeCSBRuntimeVersion(
                    &menu.assetStatus, "amiga31-multi", runtime_dir,
                    sizeof(runtime_dir)) == 1 && runtime_dir[0] != '\0' &&
                    strstr(runtime_dir, "asset-cache") == NULL,
                "A31M retains its original archive/ADF owner without a cache");
    M11_GameView_Init(&view);
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                "M11 opens Amiga 3.1 through its native TITL.DAT route");
    profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
    expect_true(view.active == 1 && profile != NULL &&
                view.csbStartupRuntimeAssetSession == NULL &&
                view.assetsAvailable && view.assetLoader.fileState == NULL &&
                view.assetLoader.runtimeState == NULL &&
                view.csbState.startup_title_active &&
                view.csbAmigaTitlBytes != NULL &&
                view.csbAmigaTitlAppliedDeltaCount == 0u &&
                view.csbAmigaTitlPixels[89u * 320u + 186u] == 7u,
                "M11 binds real Amiga title pixels without a mixed-platform session");
    memset(title_frame, 0, sizeof(title_frame));
    M11_GameView_Draw(&view, title_frame, 320, 200);
    {
        int color;
        int exact_rgb4 = M11_Render_CopyIndexedPaletteRgb8(title_rgb8) ? 1 : 0;
        for (color = 0; color < 256 && exact_rgb4; ++color) {
            int channel;
            for (channel = 0; channel < 3; ++channel) {
                const uint8_t nibble = view.csbAmigaTitlPalette[color & 15][channel];
                if (title_rgb8[color][channel] !=
                    (uint8_t)((nibble << 4u) | nibble)) {
                    exact_rgb4 = 0;
                    break;
                }
            }
        }
        expect_true(exact_rgb4,
                    "A31M TITL.DAT RGB4 registers reach host pixels without VGA quantization");
    }
    /* ANIM.C F1204 presents EN before F1227 waits for its duration.
     * The first 20 ms idle is therefore the first elapsed PAL VBlank. */
    expect_true(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW &&
                M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW &&
                M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW &&
                view.csbAmigaTitlClockStarted &&
                view.csbAmigaTitlVbl == 3u &&
                view.csbAmigaTitlVblRemainder == 0u &&
                view.csbAmigaTitlAppliedDeltaCount == 0u,
                "A31M TITL.DAT advances at one 50 Hz VBlank cadence");
    while (view.csbState.startup_title_active &&
           view.csbAmigaTitlVbl < 125u)
        (void)M11_GameView_AdvanceIdleTick(&view);
    expect_true(view.csbAmigaTitlVbl == 125u &&
                view.csbAmigaTitlAppliedDeltaCount == 0u,
                "A31M TITL retains EN before its 126th VBL");
    (void)M11_GameView_AdvanceIdleTick(&view);
    expect_true(view.csbAmigaTitlVbl == 126u &&
                view.csbAmigaTitlAppliedDeltaCount == 1u,
                "A31M TITL presents the first DL at VBL 126");
    /* The final DL is displayed from VBL 324 through 605. Its
     * source-backed pixel at 48535 changes from 0 to 1 on this step. */
    while (view.csbState.startup_title_active &&
           view.csbAmigaTitlVbl < 323u) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect_true(view.csbAmigaTitlVbl == 323u &&
                view.csbAmigaTitlAppliedDeltaCount == 30u &&
                view.csbAmigaTitlPixels[48535u] == 0u,
                "A31M TITL keeps the penultimate frame through VBL 323");
    (void)M11_GameView_AdvanceIdleTick(&view);
    expect_true(view.csbAmigaTitlVbl == 324u &&
                view.csbAmigaTitlAppliedDeltaCount == 31u &&
                view.csbAmigaTitlPixels[48535u] == 1u,
                "A31M TITL presents the final DL at VBL 324");
    while (view.csbState.startup_title_active &&
           view.csbAmigaTitlVbl < 606u) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect_true(view.csbState.startup_title_active &&
                view.csbAmigaTitlVbl >= 606u &&
                view.csbAmigaAppbSelectionActive &&
                profile->runtime.state != CSB_STATE_GAME,
                "A31M presents its original APPB language selector after TITL.DAT");
    {
        /* DEFS.H MEDIA723: source zones use width/height, with inclusive
         * right/bottom at origin + extent - 1. These points are just outside. */
        static const int outside[][2] = {{130, 50}, {99, 72}, {130, 100}, {99, 123}, {130, 150}, {99, 174}};
        for (size_t i = 0; i < sizeof(outside) / sizeof(outside[0]); ++i) {
            expect_true(M11_GameView_HandlePointerButton(
                            &view, outside[i][0], outside[i][1],
                            DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_IGNORED &&
                            view.csbAmigaAppbSelectionActive,
                        "A31M APPB rejects points just outside native zones");
        }
    }
    expect_true(M11_GameView_HandlePointerButton(
                    &view, 99, 100, DM1_V1_MOUSE_MASK_LEFT_PC34 |
                                   DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_IGNORED && view.csbAmigaAppbSelectionActive,
                "A31M APPB ignores simultaneous left/right buttons");
    {
        static const char *const language_hashes[2] = {
            "5ece6270669693f7f48bd2e1e350cdb6",
            "7926a41466c7113c082a8d766b2e5a16"
        };
        unsigned int language;
        CSB_V1_BootProfile *mutable_profile = (CSB_V1_BootProfile *)profile;
        check_amiga_language_graphics_rollback(mutable_profile);
        for (language = 1u; language <= 2u; ++language) {
            int bound = csb_v1_boot_bind_amiga_startup_language(
                mutable_profile, (uint8_t)language);
            expect_true(bound && mutable_profile->amiga_language_index == language &&
                        mutable_profile->runtime.dungeon_handle &&
                        asset_memory_matches_md5(mutable_profile->media_dungeon_bytes,
                            mutable_profile->media_dungeon_size,
                            language_hashes[language - 1u]) &&
                        strcmp(mutable_profile->dungeon_md5,
                               language_hashes[language - 1u]) == 0,
                        "A31M APPB binds authenticated native language dungeon");
            if (bound) expect_amiga_language_graphics(mutable_profile, language);
        }
    }
    expect_true(M11_GameView_HandlePointerButtonRelease(
                    &view, 99, 100, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_IGNORED && view.csbAmigaAppbSelectionActive,
                "A31M APPB ignores release without a preceding press");
    expect_true(M11_GameView_HandlePointerButton(
                    &view, 99, 100, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW &&
                !view.csbState.startup_title_active &&
                !view.csbAmigaAppbSelectionActive &&
                view.csbState.startup_entrance_active &&
                profile->amiga_language_index == 0u &&
                profile->runtime.state == CSB_STATE_GAME,
                "A31M English APPB press hands off through KAOS.FTL to C03_GAME");
    expect_amiga_appb_choice_frame(&view);
    expect_amiga_language_graphics(profile, 0u);
    profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
    expect_true(profile != NULL &&
                    profile->runtime.object_name_table_valid &&
                    profile->runtime.action_name_table_valid &&
                    profile->runtime.object_names[0][0] != '\0' &&
                    strcmp(profile->runtime.action_names[1], "BLOCK") == 0 &&
                    strcmp(profile->runtime.action_names[2], "CHOP") == 0 &&
                    strcmp(profile->runtime.action_names[43], "FUSE") == 0,
                "A31M M11 binds M564/C699 directly from its retained big-endian DMCSB2 media");
    expect_true(profile != NULL && real_runtime_contains_db2_text(
                    &profile->runtime,
                    "THERE IS ONLY ONE\nLEVEL HERE.      \n                 \n"
                    "FIRST CHOOSE YOUR\nCHAMPIONS...THEN\nSAVE THE GAME...\n"
                    "THEN RESTART WITH\nTHE UTILITY DISK."),
                "A31M M11 retains the authentic DUNGEON.DAT DB2 utility instruction for CSB PO presentation");
    {
        const char *sv_po = getenv("FIRESTAFF_CSB_SV_PO");
        const char *source =
            "THERE IS ONLY ONE\nLEVEL HERE.      \n                 \n"
            "FIRST CHOOSE YOUR\nCHAMPIONS...THEN\nSAVE THE GAME...\n"
            "THEN RESTART WITH\nTHE UTILITY DISK.";
        expect_true(strcmp(fs_po_gettext_in_domain("csb", source), source) == 0,
                    "A31M utility DB2 keeps its source text when no CSB locale is loaded");
        expect_true(sv_po && fs_po_load(sv_po) > 0 &&
                        strcmp(fs_po_gettext_in_domain("csb", source),
                               "DET FINNS BARA EN\nNIVÅ HÄR.         \n"
                               "                  \nVÄLJ FÖRST DINA\n"
                               "HJÄLTAR... SPARA\nSEDAN SPELET...\n"
                               "STARTA DÄREFTER OM\nMED VERKTYGSDISKEN.") == 0,
                    "A31M authentic utility DB2 reaches Swedish CSB-domain final presentation");
    }
    expect_amiga_prison_entrance_handoff(
        &view, "A31M enters native C004 Prison after KAOS.FTL");
    expect_amiga_native_d1c_mirror(
        &view, "A31M renders the authentic D1C Champion Mirror from M615 through C696");
    expect_amiga_native_footprints(&view, "A31M");
    expect_amiga_f0115_live_group_render(
        &view, "A31M",
        "A31M F0115 draws a live original C04 group from native M618 media");
    expect_amiga_floor_pit_matrix(&view, "A31M");
    expect_amiga_c013_source_frame(
        &view, "A31M C03 presents original Amiga C013 without a PC34 runtime page");
    expect_amiga_f0115_native_overlay_families(
        &view, "A31M F0115 overlay families decode directly from native IMG1");
    expect_amiga_c010_action_menu_source_frame(
        &view, "A31M action menu presents original Amiga C010 without PC34 chrome");
    expect_amiga_native_action_row_geometry(&view, "A31M");
    expect_amiga_c005_credits_source_frame(
        &view, "A31M presents original C005 credits with the Amiga G0019 palette");
    expect_amiga_language_statistics(&view);
    expect_amiga_candidate_c026_source_frame(
        &view, "A31M candidate route presents original Amiga C026 without a PC34 portrait");
    expect_native_live_mirror_and_command_handoff(
        &view, "A31M APPB handoff reaches a live native C127 mirror");
    /* F0355 requires a recruited, living champion. */
    expect_amiga_c017_inventory_source_frame(
        &view, "A31M inventory presents original Amiga C017 without a PC34 panel");
    expect_amiga_native_message_layout(&view);
    expect_amiga_native_frozen_page(&view, "A31M");
    expect_amiga_native_damage_popup(&view);
    expect_amiga_native_action_icons(&view);
    expect_amiga_native_inventory_slots(&view);
    expect_amiga_native_description_eye(&view);
    expect_amiga_native_player_melee_damage(&view, "A31M");
    expect_amiga_native_torch(&view, "A31M");
    expect_amiga_native_spell_families(&view, "A31M");
    expect_amiga_has_no_f0446(&view);
    expect_amiga_native_heal_skill(&view);
    expect_amiga_spell_inventory_transition(&view);
    expect_amiga_inventory_pointer_transactions(&view);
    expect_amiga_f0349_empty_hand_route(
        &view, "A31M C545 pointer opens the source food/water panel");
    expect_csb_native_eye_vblank_wait(&view);
    {
        uint8_t ending_frame[320u * 200u];
        uint8_t ending_palette_rgb8[256][3];
        uint32_t vbl;
        int palette_matches = 1;

        /* Drive the production state-derived game-won guard with this
         * selected A31M package's sibling ENDA.DAT. This covers the actual
         * loader, M11 frame/palette presenter, sound transport, and source
         * VBlank schedule without patching original media or game state. */
        view.gameWon = 1;
        for (vbl = 0u; vbl < 5500u && !view.csbAmigaEndaFinished; ++vbl) {
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        expect_true(view.csbAmigaEndaActive &&
                        view.csbAmigaEndaFinished &&
                        view.csbAmigaEndaByteCount == 91420u &&
                        view.csbAmigaEndaRuntime.base_frame_count == 2u &&
                        view.csbAmigaEndaRuntime.delta_frame_count == 424u &&
                        view.csbAmigaEndaRuntime.palette_event_count == 3u &&
                        view.csbAmigaEndaRuntime.sound_event_count == 3u,
                    "A31M game-won handoff plays authentic ENDA through DO");
        expect_true(view.audioState.csbAmigaEndaSoundAccepted &&
                        view.audioState.csbAmigaEndaSoundByteCount == 3107 &&
                        view.audioState.csbAmigaEndaSoundLeftVolume == 17 &&
                        view.audioState.csbAmigaEndaSoundRightVolume == 19 &&
                        view.audioState.csbAmigaEndaSoundDevicePeriod == 650,
                    "A31M ENDA SO events reach the Paula stereo transport");
        memset(ending_frame, 0, sizeof(ending_frame));
        M11_GameView_Draw(&view, ending_frame, 320, 200);
        expect_true(memcmp(ending_frame, view.csbAmigaEndaRuntime.pixels,
                           sizeof(ending_frame)) == 0,
                    "A31M ENDA's final source raster reaches the M11 framebuffer");
        if (!M11_Render_CopyIndexedPaletteRgb8(ending_palette_rgb8)) {
            palette_matches = 0;
        } else {
            int color;
            for (color = 0; color < 256 && palette_matches; ++color) {
                int channel;
                for (channel = 0; channel < 3; ++channel) {
                    const uint8_t nibble =
                        view.csbAmigaEndaRuntime.palette_rgb4[color & 15]
                                                            [channel];
                    if (ending_palette_rgb8[color][channel] !=
                        (uint8_t)((nibble << 4u) | nibble)) {
                        palette_matches = 0;
                        break;
                    }
                }
            }
        }
        expect_true(palette_matches,
                    "A31M ENDA RGB4 registers reach the rendered palette");
    }
    M11_GameView_Shutdown(&view);
    {
        static const struct {
            int x;
            int y;
            unsigned int language_index;
        } language_choices[] = {
            { 99, 50, 1u },
            { 99, 150, 2u }
        };
        size_t language_choice;

        for (language_choice = 0u;
             language_choice < sizeof(language_choices) /
                 sizeof(language_choices[0]);
             ++language_choice) {
            M11_GameView_Init(&view);
            expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                        "A31M reopens its authentic APPA/TITL chain for each language");
            while (view.csbState.startup_title_active &&
                   view.csbAmigaTitlVbl < 606u) {
                (void)M11_GameView_AdvanceIdleTick(&view);
            }
            profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
            expect_true(M11_GameView_HandlePointerButton(
                            &view, language_choices[language_choice].x,
                            language_choices[language_choice].y,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                        profile != NULL &&
                        profile->amiga_language_index ==
                            language_choices[language_choice].language_index &&
                        profile->runtime.state == CSB_STATE_GAME,
                        "A31M APPB passes the selected native language to KAOS.FTL");
            M11_GameView_Shutdown(&view);
        }
    }
    M12_StartupMenu_Destroy(&menu);
}

/* A native APPB option is displayed once before the entrance. The source
 * does not wait after SWITCH.C F1288's blit. */
static void expect_amiga_appb_choice_frame(M11_GameViewState *view)
{
    uint8_t framebuffer[320u * 200u];
    expect_true(view->csbAmigaAppbChoicePending,
                "APPB choice is pending presentation");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(view, framebuffer, 320, 200);
    expect_true(!view->csbAmigaAppbChoicePending &&
                    memcmp(framebuffer, view->csbAmigaTitlPixels,
                           sizeof(framebuffer)) == 0,
                "APPB presents the selected source raster once");
}

/* A35M starts in APPB's C08_LANG program, not A31M's APPA/TITL chain.
 * ReDMCSB COMPILE.H:287-298; SWITCH.C F1288; SWITCHDA.C:1111-1127. */
static void run_real_amiga35_selected_package_handoff_if_available(void) {
    const char *data_dir = getenv("FIRESTAFF_CSB_AMIGA35_DATA_DIR");
    M12_StartupMenuState menu;
    M11_GameViewState view;
    const M12_MenuEntry *entry;
    const M12_AssetVersionStatus *amiga_version;
    const CSB_V1_BootProfile *profile;
    M11_BootProbeReceipt probe;
    M12_LaunchIntent intent;
    int version_index;
    char config_path[128], config_tmp[144];
    const char *old_config;
    char *saved_config = NULL;
    SDL_Keymod saved_mod = SDL_GetModState();

    if (!data_dir || !data_dir[0]) {
        expect_skip("FIRESTAFF_CSB_AMIGA35_DATA_DIR not set");
        return;
    }
    init_menu_without_gallery(&menu, data_dir, "csb");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 1);
    version_index = M12_AssetStatus_FindVersionIndex("csb", "amiga35-multi");
    amiga_version = version_index >= 0
        ? M12_AssetStatus_GetVersion(&menu.assetStatus, "csb",
                                     (size_t)version_index)
        : NULL;
    if (!entry || !entry->available || version_index < 0 ||
        !amiga_version || !amiga_version->matched) {
        expect_skip("no verified Amiga 3.5 multilingual CSB package at requested data root");
        M12_StartupMenu_Destroy(&menu);
        return;
    }
    menu.selectedIndex = 1;
    menu.activatedIndex = 1;
    menu.launchRequested = 1;
    /* The version-row handler binds a concrete edition to its source
     * architecture.  Model that forced A35 selection here so M12 -> M11
     * cannot silently reopen the earlier A31 cache. */
    menu.gameOptions[1].architectureIndex = M12_ARCH_AMIGA;
    menu.gameOptions[1].versionIndex = version_index;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.valid && intent.versionId != NULL &&
                    strcmp(intent.versionId, "amiga35-multi") == 0 &&
                    intent.options.versionIndex == version_index,
                "forced A35M version choice survives handoff without A31 fallback");
    /* Keep this opt-in integration test away from the user's settings. */
    old_config = getenv("FIRESTAFF_CONFIG_PATH");
    if (old_config) {
        saved_config = malloc(strlen(old_config) + 1u);
        if (!saved_config) { M12_StartupMenu_Destroy(&menu); return; }
        strcpy(saved_config, old_config);
    }
    snprintf(config_path, sizeof(config_path), "csb-a35m-test-%llu.toml",
             (unsigned long long)SDL_GetTicksNS());
    snprintf(config_tmp, sizeof(config_tmp), "%s.tmp", config_path);
    if (FSP_PathExists(config_path) || FSP_PathExists(config_tmp) ||
        FSP_SetEnv("FIRESTAFF_CONFIG_PATH", config_path, 1) != 0) {
        expect_true(0, "A35M uses an isolated configuration path");
        free(saved_config);
        M12_StartupMenu_Destroy(&menu);
        return;
    }
    M11_GameView_Init(&view);
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                "M11 opens Amiga 3.5 multilingual through native APPB");
    profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
    expect_true(view.active == 1 && profile != NULL &&
                profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI &&
                view.csbStartupRuntimeAssetSession == NULL &&
                view.assetsAvailable && view.assetLoader.fileState == NULL &&
                view.assetLoader.runtimeState == NULL &&
                view.csbState.startup_title_active &&
                view.csbAmigaAppbSelectionActive &&
                view.csbAmigaTitlBytes == NULL &&
                view.csbAmigaTitlPixels[0] == 10u,
                "A35M binds its authenticated variant and original APPB pixels without A31 or PC34 startup");
    expect_true(M11_GameView_GetBootProbeReceipt(&view, &probe) == 1 &&
                strcmp(probe.startupPhase, "csb-amiga-a35m-appb") == 0 &&
                strcmp(probe.startupAnimation, "appb-language") == 0 &&
                probe.startupActive == 1 && probe.startupTitleReady == 1 &&
                probe.mapIndex == -1 && probe.partyX == -1 &&
                probe.partyY == -1 && probe.runtimeTick == 0,
                "A35M APPB selection has a native probe phase, not PC34 startup state");
    {
        /* DEFS.H MEDIA723: source zones use width/height, with inclusive
         * right/bottom at origin + extent - 1. These points are just outside. */
        static const int outside[][2] = {{154, 70}, {138, 85}, {170, 147}, {154, 159}, {226, 102}, {210, 114}};
        for (size_t i = 0; i < sizeof(outside) / sizeof(outside[0]); ++i) {
            expect_true(M11_GameView_HandlePointerButton(
                            &view, outside[i][0], outside[i][1],
                            DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_IGNORED &&
                            view.csbAmigaAppbSelectionActive,
                        "A35M APPB rejects points just outside native zones");
        }
    }
    expect_true(M11_GameView_HandlePointerButton(
                    &view, 138, 70, DM1_V1_MOUSE_MASK_LEFT_PC34 |
                                   DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                    M11_GAME_INPUT_IGNORED && view.csbAmigaAppbSelectionActive,
                "A35M APPB ignores simultaneous left/right buttons");
    {
        static const char *const language_hashes[2] = {
            "5ece6270669693f7f48bd2e1e350cdb6",
            "7926a41466c7113c082a8d766b2e5a16"
        };
        unsigned int language;
        CSB_V1_BootProfile *mutable_profile = (CSB_V1_BootProfile *)profile;
        for (language = 1u; language <= 2u; ++language) {
            int bound = csb_v1_boot_bind_amiga_startup_language(
                mutable_profile, (uint8_t)language);
            expect_true(bound && mutable_profile->amiga_language_index == language &&
                        mutable_profile->runtime.dungeon_handle &&
                        asset_memory_matches_md5(mutable_profile->media_dungeon_bytes,
                            mutable_profile->media_dungeon_size,
                            language_hashes[language - 1u]) &&
                        strcmp(mutable_profile->dungeon_md5,
                               language_hashes[language - 1u]) == 0,
                        "A35M APPB binds authenticated native language dungeon");
            if (bound) expect_amiga_language_graphics(mutable_profile, language);
        }
    }
    expect_true(M11_GameView_HandlePointerButtonRelease(
                    &view, 138, 70, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_IGNORED && view.csbAmigaAppbSelectionActive,
                "A35M APPB ignores release without a preceding press");
    expect_true(M11_GameView_HandlePointerButton(
                    &view, 138, 70, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                    M11_GAME_INPUT_REDRAW &&
                !view.csbState.startup_title_active &&
                !view.csbAmigaAppbSelectionActive &&
                view.csbState.startup_entrance_active &&
                profile->amiga_language_index == 0u &&
                profile->runtime.state == CSB_STATE_GAME,
                "A35M English APPB press hands off through KAOS.FTL to C03_GAME");
    expect_amiga_appb_choice_frame(&view);
    expect_amiga_language_graphics(profile, 0u);
    {
        CSB_V1_AmigaGraphicsItem item;
        uint16_t type = 0u, parent = 0u;
        int16_t x = 0, y = 0;
        const uint8_t *graphics = view.assetLoader.csbAmigaData;
        const size_t size = (size_t)view.assetLoader.csbAmigaDataSize;
        const uint8_t *layout = NULL;
        size_t layout_size = 0u;
        if (csb_v1_amiga_graphics_item(graphics, size, 696u, &item) &&
            item.compressedByteCount == item.decompressedByteCount &&
            (size_t)item.dataOffset <= size &&
            (size_t)item.decompressedByteCount <= size - item.dataOffset) {
            layout = graphics + item.dataOffset;
            layout_size = item.decompressedByteCount;
        }
        expect_true(amiga_layout_record(layout, layout_size, 433u,
                        &type, &parent, &x, &y) &&
                    type == 9u && parent == 2u && x == 50 && y == 15 &&
                    amiga_layout_record(layout, layout_size, 434u,
                        &type, &parent, &x, &y) &&
                    type == 1u && parent == 433u && x == 243 && y == 110,
                    "A35M original C696 defines C434 quit bounds");
    }
    /* COMMAND.C G0445 includes C216/C434 only in A35M among these
     * Amiga editions. Its native C433/C434 zone is 50x15 at (243,110). */
    expect_true(M11_GameView_HandlePointerButton(&view, 242, 110, 2) ==
                    M11_GAME_INPUT_IGNORED &&
                M11_GameView_HandlePointerButton(&view, 293, 124, 2) ==
                    M11_GAME_INPUT_IGNORED &&
                M11_GameView_HandlePointerButton(&view, 243, 110, 1) ==
                    M11_GAME_INPUT_IGNORED,
                "A35M entrance quit rejects outside and non-left clicks");
    /* F0439 ignores the mouse until the entrance has faded in. */
    for (int tick = 0; tick < 30; ++tick)
        (void)M11_GameView_AdvanceIdleTick(&view);
    expect_true(M11_GameView_HandlePointerButton(&view, 243, 110, 2) ==
                    M11_GAME_INPUT_RETURN_TO_MENU &&
                M11_GameView_HandlePointerButton(&view, 292, 124, 2) ==
                    M11_GAME_INPUT_RETURN_TO_MENU,
                "A35M C216 quit accepts both native C434 corners");
    expect_amiga_prison_entrance_handoff(
        &view, "A35M enters native C004 Prison after APPB/KAOS.FTL");
    expect_amiga_native_footprints(&view, "A35M");
    expect_amiga_f0115_live_group_render(
        &view, "A35M",
        "A35M F0115 draws a live original C04 group from native M618 media");
    expect_amiga_floor_pit_matrix(&view, "A35M");
    expect_amiga_c013_source_frame(
        &view, "A35M C03 presents original Amiga C013 without a PC34 runtime page");
    expect_amiga_f0115_native_overlay_families(
        &view, "A35M F0115 overlay families decode directly from native IMG1");
    expect_amiga_c010_action_menu_source_frame(
        &view, "A35M action menu presents original Amiga C010 without PC34 chrome");
    expect_amiga_native_action_row_geometry(&view, "A35M");
    expect_amiga_c005_credits_source_frame(
        &view, "A35M presents original C005 credits with the Amiga G0019 palette");
    expect_amiga_language_statistics(&view);
    expect_amiga_candidate_c026_source_frame(
        &view, "A35M candidate route presents original Amiga C026 without a PC34 portrait");
    expect_native_live_mirror_and_command_handoff(
        &view, "A35M APPB handoff reaches a live native C127 mirror");
    /* F0355 requires a recruited, living champion. */
    expect_amiga_c017_inventory_source_frame(
        &view, "A35M inventory presents original Amiga C017 without a PC34 panel");
    expect_amiga_native_message_layout(&view);
    expect_amiga_native_frozen_page(&view, "A35M");
    expect_amiga_native_damage_popup(&view);
    expect_amiga_native_action_icons(&view);
    expect_amiga_native_torch(&view, "A35M");
    expect_amiga_native_spell_families(&view, "A35M");
    expect_amiga_native_heal_skill(&view);
    expect_amiga_spell_inventory_transition(&view);
    expect_amiga_inventory_pointer_transactions(&view);
    expect_amiga_f0349_empty_hand_route(
        &view, "A35M C545 pointer opens the source food/water panel");
    expect_csb_native_eye_vblank_wait(&view);
    M11_GameView_Shutdown(&view);
    {
        M12_Config config;
        M12_Config_Load(&config, NULL);
        expect_true(config.csbAmiga35LanguageIndex == 0,
                    "A35M stores the selected language in Firestaff settings");
        SDL_SetModState(SDL_KMOD_NONE);
        M11_GameView_Init(&view);
        expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1 &&
                    !view.csbAmigaAppbSelectionActive &&
                    view.csbState.startup_entrance_active &&
                    ((const CSB_V1_BootProfile *)view.csbBootProfile)->amiga_language_index == 0u,
                    "A35M starts with the remembered language");
        M11_GameView_Shutdown(&view);
    }
    {
        static const struct {
            int x;
            int y;
            unsigned int language_index;
        } language_choices[] = {
            { 154, 147, 1u }, /* FNCH */
            { 210, 102, 2u } /* GRMN */
        };
        size_t language_choice;

        for (language_choice = 0u;
             language_choice < sizeof(language_choices) /
                 sizeof(language_choices[0]);
             ++language_choice) {
            SDL_SetModState(SDL_KMOD_ALT);
            M11_GameView_Init(&view);
            expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1 &&
                        view.csbAmigaAppbSelectionActive,
                        "Alt reopens the A35M language selector");
            SDL_SetModState(SDL_KMOD_NONE);
            profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
            expect_true(M11_GameView_HandlePointerButton(
                            &view, language_choices[language_choice].x,
                            language_choices[language_choice].y,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                        profile != NULL &&
                        profile->amiga_language_index ==
                            language_choices[language_choice].language_index &&
                        profile->runtime.state == CSB_STATE_GAME,
                        "A35M APPB passes the selected native language to KAOS.FTL");
            M11_GameView_Shutdown(&view);
        }
    }
    SDL_SetModState(saved_mod);
    if (saved_config) FSP_SetEnv("FIRESTAFF_CONFIG_PATH", saved_config, 1);
    else FSP_UnsetEnv("FIRESTAFF_CONFIG_PATH");
    free(saved_config);
    remove(config_path);
    remove(config_tmp);
    M12_StartupMenu_Destroy(&menu);
}

/* A35E is not an A35M language-screen alias: APPB.FTL itself is C03_GAME
 * and BJELoad_R is C02_LAUNCHER (ReDMCSB COMPILE.H:274-280).  The direct
 * route must therefore enter the verified game runtime without presenting
 * A31 TITL.DAT, A35M's C08 selector, or the incompatible PC34 title. */
static void run_real_amiga35_english_direct_handoff_if_available(void) {
    const char *data_dir = getenv("FIRESTAFF_CSB_AMIGA35_EN_DATA_DIR");
    M12_StartupMenuState menu;
    M11_GameViewState view;
    const M12_MenuEntry *entry;
    const M12_AssetVersionStatus *amiga_version;
    const CSB_V1_BootProfile *profile;
    char runtime_dir[M12_ASSET_DATA_DIR_CAPACITY];
    M12_LaunchIntent intent;
    int version_index;

    if (!data_dir || !data_dir[0]) {
        expect_skip("FIRESTAFF_CSB_AMIGA35_EN_DATA_DIR not set");
        return;
    }
    init_menu_without_gallery(&menu, data_dir, "csb");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 1);
    version_index = M12_AssetStatus_FindVersionIndex("csb", "amiga35-en");
    amiga_version = version_index >= 0
        ? M12_AssetStatus_GetVersion(&menu.assetStatus, "csb",
                                     (size_t)version_index)
        : NULL;
    if (!entry || !entry->available || version_index < 0 ||
        !amiga_version || !amiga_version->matched) {
        expect_skip("no verified Amiga 3.5 English CSB package at requested data root");
        M12_StartupMenu_Destroy(&menu);
        return;
    }
    memset(runtime_dir, 0, sizeof(runtime_dir));
    expect_true(M12_AssetStatus_MaterializeCSBRuntimeVersion(
                    &menu.assetStatus, "amiga35-en", runtime_dir,
                    sizeof(runtime_dir)) == 1 &&
                    runtime_dir[0] != '\0' &&
                    strstr(runtime_dir, "asset-cache") == NULL,
                "A35E retains its original package without a cache");
    menu.selectedIndex = 1;
    menu.activatedIndex = 1;
    menu.launchRequested = 1;
    /* A35E is likewise a concrete title/program package.  Keep the forced
     * source architecture and check against the actual original ADF corpus. */
    menu.gameOptions[1].architectureIndex = M12_ARCH_AMIGA;
    menu.gameOptions[1].versionIndex = version_index;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.valid && intent.versionId != NULL &&
                    strcmp(intent.versionId, "amiga35-en") == 0 &&
                    intent.options.versionIndex == version_index,
                "forced A35E version choice survives handoff without A31 fallback");
    M11_GameView_Init(&view);
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                "M11 opens Amiga 3.5 English through direct APPB C03");
    profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
    expect_true(view.active == 1 && profile != NULL &&
                    profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN &&
                    view.assetsAvailable && view.assetLoader.fileState == NULL &&
                    view.assetLoader.runtimeState == NULL &&
                    profile->runtime.dungeon_handle != NULL &&
                    profile->runtime.state == CSB_STATE_GAME &&
                    !view.csbState.startup_title_active &&
                    view.csbState.startup_entrance_active &&
                    !view.csbAmigaAppbSelectionActive &&
                    view.csbAmigaTitlBytes == NULL,
                "A35E reaches C03_GAME without an A31/A35M/PC34 replacement screen");
    expect_true(M11_GameView_HandlePointerButton(&view, 243, 110, 2) ==
                    M11_GAME_INPUT_IGNORED,
                "A35E has no C216 entrance quit command");
    expect_amiga_prison_entrance_handoff(
        &view, "A35E enters native C004 Prison after its direct C03 handoff");
    expect_amiga_native_footprints(&view, "A35E");
    expect_amiga_language_statistics(&view);
    expect_amiga_f0115_live_group_render(
        &view, "A35E",
        "A35E F0115 draws a live original C04 group from native M618 media");
    expect_amiga_floor_pit_matrix(&view, "A35E");
    expect_amiga_c013_source_frame(
        &view, "A35E C03 presents original Amiga C013 without a PC34 runtime page");
    expect_amiga_f0115_native_overlay_families(
        &view, "A35E F0115 overlay families decode directly from native IMG1");
    expect_amiga_c010_action_menu_source_frame(
        &view, "A35E action menu presents original Amiga C010 without PC34 chrome");
    expect_amiga_native_action_row_geometry(&view, "A35E");
    expect_amiga_c009_spell_source_frame(
        &view, "A35E spell panel presents original Amiga C009 without PC34 chrome");
    expect_amiga_c005_credits_source_frame(
        &view, "A35E presents original C005 credits with the Amiga G0019 palette");
    expect_amiga_candidate_c026_source_frame(
        &view, "A35E candidate route presents original Amiga C026 without a PC34 portrait");
    expect_native_live_mirror_and_command_handoff(
        &view, "A35E direct APPB handoff reaches a live native C127 mirror");
    /* F0355 requires a recruited, living champion. */
    expect_amiga_c017_inventory_source_frame(
        &view, "A35E inventory presents original Amiga C017 without a PC34 panel");
    expect_amiga_native_message_layout(&view);
    expect_amiga_native_frozen_page(&view, "A35E");
    expect_amiga_native_damage_popup(&view);
    expect_amiga_native_action_icons(&view);
    expect_amiga_f0410_failure_feedback(&view);
    expect_amiga_f0412_potion_dispatch(&view);
    expect_amiga_f0399_rune_mana(&view);
    expect_amiga_spell_inventory_transition(&view);
    expect_amiga_inventory_pointer_transactions(&view);
    expect_amiga_f0349_empty_hand_route(
        &view, "A35E C545 pointer opens the source food/water panel");
    expect_csb_native_eye_vblank_wait(&view);
    M11_GameView_Shutdown(&view);
    M12_StartupMenu_Destroy(&menu);
}

/* A31E is a direct APPB C03 program, unlike the separate A31M TITL/APPA/
 * C08/KAOS sequence. ReDMCSB COMPILE.H EXEID 20-21, lines 199-213. */
static void run_real_amiga31_english_direct_handoff_if_available(void) {
    const char *data_dir = getenv("FIRESTAFF_CSB_AMIGA31_EN_DATA_DIR");
    M12_StartupMenuState menu;
    M11_GameViewState view;
    const M12_MenuEntry *entry;
    const M12_AssetVersionStatus *amiga_version;
    const CSB_V1_BootProfile *profile;
    char runtime_dir[M12_ASSET_DATA_DIR_CAPACITY];
    int version_index;
    M12_LaunchIntent intent;

    if (!data_dir || !data_dir[0]) {
        expect_skip("FIRESTAFF_CSB_AMIGA31_EN_DATA_DIR not set");
        return;
    }
    init_menu_without_gallery(&menu, data_dir, "csb");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 1);
    version_index = M12_AssetStatus_FindVersionIndex("csb", "amiga31-en");
    amiga_version = version_index >= 0
        ? M12_AssetStatus_GetVersion(&menu.assetStatus, "csb",
                                     (size_t)version_index)
        : NULL;
    if (!entry || !entry->available || version_index < 0 ||
        !amiga_version || !amiga_version->matched) {
        expect_skip("no verified Amiga 3.1 English CSB package at requested data root");
        M12_StartupMenu_Destroy(&menu);
        return;
    }
    memset(runtime_dir, 0, sizeof(runtime_dir));
    expect_true(M12_AssetStatus_MaterializeCSBRuntimeVersion(
                    &menu.assetStatus, "amiga31-en", runtime_dir,
                    sizeof(runtime_dir)) == 1 &&
                    runtime_dir[0] != '\0' &&
                    strstr(runtime_dir, "asset-cache") == NULL,
                "A31E retains its original package without a cache");
    menu.selectedIndex = 1;
    menu.activatedIndex = 1;
    menu.launchRequested = 1;
    /* AUTO resolves the first matched platform, even if a version row was
     * assigned. A concrete edition selection also binds its architecture. */
    menu.gameOptions[1].architectureIndex = M12_ARCH_AUTO;
    menu.gameOptions[1].versionIndex = version_index;
    {
        int auto_index = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            &menu.assetStatus, "csb", M12_ARCH_AUTO);
        intent = M12_StartupMenu_GetLaunchIntent(&menu);
        expect_true(auto_index >= 0 && intent.valid &&
                        intent.options.versionIndex == auto_index,
                    "CSB AUTO selects the first matched edition");
    }
    menu.gameOptions[1].architectureIndex = M12_ARCH_AMIGA;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.valid && intent.versionId &&
                    strcmp(intent.versionId, "amiga31-en") == 0 &&
                    intent.options.versionIndex == version_index,
                "A31E explicit Amiga selection owns the launch");
    menu.gameOptions[1].cheatsEnabled = 1;
    menu.gameOptions[1].gameSpeed = 0;
    M11_QolRuntime_SetSpeedMultiplier(200);
    menu.settings.autoMapEnabled = 0;
    menu.settings.minimapEnabled = 1;
    menu.settings.minimapSize = 96;
    menu.settings.minimapCorner = 3;
    menu.settings.combatLogEnabled = 1;
    menu.settings.combatLogMaxLines = 100;
    M11_QolRuntime_SetAutoMapEnabled(1);
    M11_QolRuntime_SetMinimapEnabled(0);
    M11_QolRuntime_SetMinimapLayout(256, 0);
    M11_QolRuntime_SetCombatLogEnabled(0);
    M11_QolRuntime_SetCombatLogMaxLines(500);
    M11_GameView_Init(&view);
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                "M11 opens Amiga 3.1 English through direct APPB C03");
    expect_true(M11_QolRuntime_GetSpeedMultiplier() == 50,
                "real CSB launch applies selected speed to live timing");
    expect_true(!M11_QolRuntime_GetAutoMapEnabled() &&
                    M11_QolRuntime_GetMinimapEnabled() &&
                    M11_QolRuntime_GetMinimapSize() == 96 &&
                    M11_QolRuntime_GetMinimapCorner() == 3 &&
                    M11_QolRuntime_GetCombatLogEnabled() &&
                    M11_QolRuntime_GetCombatLogMaxLines() == 100,
                "real launch applies current map and combat log preferences");
    profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
    expect_true(view.active == 1 && profile != NULL &&
                    profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN &&
                    view.assetsAvailable && view.assetLoader.fileState == NULL &&
                    view.assetLoader.runtimeState == NULL &&
                    profile->runtime.dungeon_handle != NULL &&
                    profile->runtime.state == CSB_STATE_GAME &&
                    !view.csbState.startup_title_active &&
                    view.csbState.startup_entrance_active &&
                    !view.csbState.startup_entrance_dismissed &&
                    !view.csbAmigaAppbSelectionActive &&
                    view.csbAmigaTitlBytes == NULL,
                "A31E reaches C03_GAME and its native F0441 entrance without an A31M/A35M/PC34 replacement screen");
    expect_true(profile != NULL &&
                    profile->runtime.object_name_table_valid &&
                    profile->runtime.action_name_table_valid &&
                    profile->runtime.object_names[0][0] != '\0' &&
                    strcmp(profile->runtime.action_names[1], "BLOCK") == 0 &&
                    strcmp(profile->runtime.action_names[2], "CHOP") == 0 &&
                    strcmp(profile->runtime.action_names[43], "FUSE") == 0,
                "A31E M11 binds M564 from DMCSB2 and G0490 from its hash-locked APPB without another platform fallback");
    expect_amiga_prison_entrance_handoff(
        &view, "A31E enters native C004 Prison after its direct C03 handoff");
    expect_amiga_native_footprints(&view, "A31E");
    expect_amiga_language_statistics(&view);
    expect_amiga_f0115_live_group_render(
        &view, "A31E",
        "A31E F0115 draws a live original C04 group from native M618 media");
    expect_amiga_c013_source_frame(
        &view, "A31E C03 presents original Amiga C013 without a PC34 runtime page");
    expect_amiga_f0115_native_overlay_families(
        &view, "A31E F0115 overlay families decode directly from native IMG1");
    expect_amiga_c010_action_menu_source_frame(
        &view, "A31E action menu presents original Amiga C010 without PC34 chrome");
    expect_amiga_native_action_row_geometry(&view, "A31E");
    expect_amiga_c009_spell_source_frame(
        &view, "A31E spell panel presents original Amiga C009 without PC34 chrome");
    expect_amiga_candidate_c026_source_frame(
        &view, "A31E candidate route presents original Amiga C026 without a PC34 portrait");
    expect_native_live_mirror_and_command_handoff(
        &view, "A31E direct APPB handoff reaches a live native C127 mirror");
    /* F0355 requires a recruited, living champion. */
    expect_amiga_c017_inventory_source_frame(
        &view, "A31E inventory presents original Amiga C017 without a PC34 panel");
    expect_amiga_native_message_layout(&view);
    expect_amiga_native_frozen_page(&view, "A31E");
    expect_amiga_f0399_rune_mana(&view);
    expect_amiga_spell_inventory_transition(&view);
    expect_amiga_inventory_pointer_transactions(&view);
    expect_amiga_f0349_empty_hand_route(
        &view, "A31E C545 pointer opens the source food/water panel");
    expect_csb_native_eye_vblank_wait(&view);
    {
        unsigned char timerFrame[320 * 200];
        unsigned char pausedFrame[320 * 200];
        M11_ForcedPauseDialogLayout layout;
        unsigned int tick = view.world.gameTick;
        menu.settings.sessionTimerIndex = 1;
        M11_GameView_InitFromMenuSessionTimer(&view, &menu);
        (void)M11_GameView_TickSessionTimerMs(&view, 900000);
        expect_true(view.sessionTimerForcedPauseDialogActive &&
                        M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_IGNORED &&
                        view.world.gameTick == tick,
                    "real-media timer deadline blocks source idle simulation");
        memset(timerFrame, 0, sizeof(timerFrame));
        M11_GameView_GetForcedPauseDialogLayout(&view, 320, 200, &layout);
        M11_GameView_Draw(&view, timerFrame, 320, 200);
        expect_true(timerFrame[layout.boxY * 320 + layout.boxX] == 2,
                    "real-media source frame receives the forced pause dialog");
        memcpy(pausedFrame, timerFrame, sizeof(timerFrame));
        M11_GameView_Draw(&view, timerFrame, 320, 200);
        expect_true(memcmp(pausedFrame, timerFrame, sizeof(timerFrame)) == 0,
                    "repeated paused CSB redraw preserves the same source frame and overlay");
    }
    M11_GameView_Shutdown(&view);
    M12_StartupMenu_Destroy(&menu);
}

/* PANEL.C F0355:2267-2284 checks the requested champion and held
 * controls before changing G0423 on each native edition. */
static void test_csb_amiga_title_keyboard_without_media(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_AMIGA31_MULTI, CSB_V1_VARIANT_AMIGA35_MULTI
    };
    static const M12_MenuInput inputs[] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_LEFT,
        M12_MENU_INPUT_RIGHT, M12_MENU_INPUT_ACCEPT, M12_MENU_INPUT_ACTION
    };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "allocate CSB Amiga title input fixture");
        free(view);
        free(profile);
        return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->csbState.startup_title_active = 1;
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        for (int appb = 0; appb <= 1; ++appb) {
            view->csbAmigaAppbSelectionActive = appb;
            for (size_t j = 0; j < sizeof(inputs) / sizeof(inputs[0]); ++j) {
                expect_true(M11_GameView_HandleInput(view, inputs[j]) ==
                                M11_GAME_INPUT_IGNORED &&
                            view->csbState.startup_title_active &&
                            view->csbAmigaAppbSelectionActive == appb &&
                            !view->v1MovementArrowVisualMask &&
                            !view->v1MovementArrowVisualTicks,
                            "CSB Amiga TITL/APPB ignores gameplay keys without visual changes");
            }
        }
    }
    free(profile);
    free(view);
}

/* COMMAND.C G0458/C140: Atari Ctrl-S opens F0433 only with a party
 * and no candidate. Exercise the public SDL SAVE_GAME command. */
static void test_csb_atari_ctrl_s_without_media(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN};
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "allocate Atari Ctrl-S fixture");
        free(view); free(profile); return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    for (unsigned int i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        profile->runtime.party_state_valid = 1;
        profile->runtime.party_state.ChampionCount = 0;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_SAVE_GAME);
        expect_true(!view->csbDiskMenuActive, "Atari C140 rejects an empty party");
        profile->runtime.party_state.ChampionCount = 1;
        profile->runtime.candidate_champion_ordinal = 1;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_SAVE_GAME);
        expect_true(!view->csbDiskMenuActive, "Atari C140 rejects a candidate");
        profile->runtime.candidate_champion_ordinal = 0;
        view->resting = 1;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_SAVE_GAME);
        expect_true(!view->csbDiskMenuActive, "Atari C140 rejects resting input");
        view->resting = 0;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_SAVE_GAME);
        expect_true(view->csbDiskMenuActive, "Atari C140 opens the existing disk dialog");
        (void)M11_GameView_DismissDialogOverlay(view);
        view->csbDiskMenuActive = 0;
    }
    free(profile); free(view);
}

/* COMMAND.C G0447 right status boxes precede G0448 C083 and
 * G0449 C011. Exercise the public pointer path for both ST editions. */
/* COMMAND.C:390-392,2302-2306 keeps C100 in G0447 while PANEL.C
 * switches only G0449. Native C696 C013 is 233,42..319,74 on
 * Amiga/F31E and 233,50..319,82 on F31J. Atari COMMAND.C:101
 * ends the C100 box at y=73, one row above its C232 bitmap. */
static void test_csb_native_spell_area_with_inventory_without_media(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA,
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN
    };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "allocate native spell inventory fixture");
        free(view); free(profile); return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    for (unsigned int i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        int y = variants[i] == CSB_V1_VARIANT_FMTOWNS_JA ? 50 : 42;
        profile->variant_id = variants[i];
        profile->runtime.magic_caster_index = 0;
        profile->runtime.party_state.MagicCasterIndex = 0;
        view->inventoryPanelActive = 1;
        view->dm1InventoryChampionOrdinal = 1;
        view->spellPanelOpen = 0;
        expect_true(M11_GameView_HandlePointerButton(view, 234, y + 1,
                        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                    view->spellPanelOpen && view->inventoryPanelActive &&
                    profile->runtime.magic_caster_index == 0,
                    "native C100 opens alongside C017 without changing caster");
        if (variants[i] == CSB_V1_VARIANT_ST20_EN ||
            variants[i] == CSB_V1_VARIANT_ST21_EN) {
            view->spellPanelOpen = 0;
            (void)M11_GameView_HandlePointerButton(view, 319, 73,
                                                   DM1_V1_MOUSE_MASK_LEFT_PC34);
            expect_true(view->spellPanelOpen, "Atari C100 includes y=73");
            view->spellPanelOpen = 0;
            (void)M11_GameView_HandlePointerButton(view, 319, 74,
                                                   DM1_V1_MOUSE_MASK_LEFT_PC34);
            expect_true(!view->spellPanelOpen, "Atari C100 excludes painted y=74");
        }
        view->spellPanelOpen = 0;
        profile->runtime.magic_caster_index = -1;
        profile->runtime.party_state.MagicCasterIndex = -1;
        (void)M11_GameView_HandlePointerButton(view, 234, y + 1,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
        expect_true(!view->spellPanelOpen && profile->runtime.magic_caster_index == -1,
                    "native C100 cannot select a missing caster");
    }
    free(profile); free(view);
}

static void test_csb_atari_right_inventory_without_media(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN};
    static const int status_right[] = {66, 135, 204, 273};
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "allocate Atari right inventory fixture");
        free(view); free(profile); return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 4;
    for (int slot = 0; slot < 4; ++slot)
        profile->runtime.party_state.Champions[slot].CurrentHealth = 100;
    profile->runtime.leader_index = 0;
    for (unsigned int i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        view->inventoryPanelActive = 0;
        view->dm1InventoryChampionOrdinal = 0;
        (void)M11_GameView_HandlePointerButton(view, 100, 100, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        expect_true(view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 1,
                    "Atari C083 opens the leader inventory");
        (void)M11_GameView_HandlePointerButton(view, 70, 5, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        expect_true(view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 2,
                    "Atari right status C008 switches inventory");
        (void)M11_GameView_HandlePointerButton(view, 100, 100, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        expect_true(!view->inventoryPanelActive, "Atari C011 closes inventory");
        /* COMMAND.C:97-100 includes the status bar's rightmost pixel in
         * each C007..C010 box. The two-pixel seams belong to C011 instead. */
        for (int slot = 0; slot < 4; ++slot) {
            (void)M11_GameView_HandlePointerButton(view, 0, 0, DM1_V1_MOUSE_MASK_RIGHT_PC34);
            expect_true(view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 1,
                        "Atari C007 opens first inventory");
            (void)M11_GameView_HandlePointerButton(view, status_right[slot], 28,
                                                   DM1_V1_MOUSE_MASK_RIGHT_PC34);
            if (slot == 0) {
                expect_true(!view->inventoryPanelActive, "Atari C007 bar closes same inventory");
            } else {
                expect_true(view->inventoryPanelActive &&
                            view->dm1InventoryChampionOrdinal == slot + 1,
                            "Atari C008..010 bar switches inventory owner");
                (void)M11_GameView_HandlePointerButton(view, status_right[slot], 28,
                                                       DM1_V1_MOUSE_MASK_RIGHT_PC34);
                expect_true(!view->inventoryPanelActive, "Atari bar closes same inventory");
            }
        }
        (void)M11_GameView_HandlePointerButton(view, 0, 0, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        (void)M11_GameView_HandlePointerButton(view, 67, 28, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        expect_true(!view->inventoryPanelActive, "Atari status seam uses C011");
    }
    free(profile); free(view);
}

/* COMMAND.C C145 closes G0423 via F0355 before resting. */
static void test_csb_atari_rest_closes_inventory_without_media(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN};
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "allocate Atari rest fixture");
        free(view); free(profile); return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    for (unsigned int i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        view->resting = 0;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 1,
                    "Atari C007 opens inventory before rest");
        (void)M11_GameView_HandlePointerButton(view, 195, 40, DM1_V1_MOUSE_MASK_LEFT_PC34);
        expect_true(view->resting && !view->inventoryPanelActive &&
                    !view->dm1InventoryChampionOrdinal,
                    "Atari C145 closes the native inventory owner before rest");
    }
    free(profile); free(view);
}

/* STARTUP2.C F0456 closes G0426 on freeze. F0457 redraws
 * G0423 through F0355/F0347, reopening only the action-hand container.
 * Use synthetic DB9/DB8 records to exercise the real close/write/reopen
 * path. A separate eye-open chest must stay closed after unfreeze. */
static void test_csb_atari_freeze_chest_without_media(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN};
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData dungeon = {0};
    uint8_t records[16] = {0};
    const uint16_t chest = 9u << 10, item = 8u << 10;
    if (!view || !profile) {
        expect_true(0, "allocate Atari freeze chest fixture");
        free(view); free(profile); return;
    }
    dungeon.raw_data = records;
    dungeon.raw_size = sizeof(records);
    dungeon.thing_type_counts[9] = dungeon.thing_type_counts[8] = 1;
    dungeon.thing_data_bases[9] = 0;
    dungeon.thing_data_bases[8] = 8;
    records[2] = (uint8_t)item;
    records[3] = (uint8_t)(item >> 8);
    records[8] = 0xfe; records[9] = 0xff;
    profile->runtime.dungeon_handle = &dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = chest;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    for (unsigned i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        view->csbGameFrozen = 0;
        view->inventoryPanelActive = 0;
        view->dm1InventoryChampionOrdinal = 0;
        view->v1OpenChestThing = THING_NONE;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(view->inventoryPanelActive && view->v1OpenChestThing == chest,
                    "Atari action-hand chest opens before freeze");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
        expect_true(view->csbGameFrozen && view->inventoryPanelActive &&
                    view->v1OpenChestThing == THING_NONE &&
                    records[2] == (uint8_t)item && records[3] == (uint8_t)(item >> 8),
                    "Atari F0456 closes and writes back the chest without closing inventory");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
        expect_true(!view->csbGameFrozen && view->v1OpenChestThing == chest &&
                    view->v1OpenChestSlotsValid && view->v1OpenChestSlots[0] == item,
                    "Atari F0457 reopens the action-hand chest");
        /* F0352/F0342 can overlay a leader-hand chest on a normal
         * FOOD panel without changing S20 G0424. Model that reachable
         * state explicitly; S21 closes regardless of G0424. */
        profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
        view->v1EyePressActive = 1;
        view->v1OpenChestOpenedByEye = 1;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
        expect_true(view->csbGameFrozen &&
                    view->v1OpenChestThing ==
                        (variants[i] == CSB_V1_VARIANT_ST20_EN ? chest : THING_NONE),
                    "Atari F0456 respects the edition's normal-panel chest guard");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_FREEZE_TOGGLE);
        expect_true(!view->csbGameFrozen &&
                    view->v1OpenChestThing ==
                        (variants[i] == CSB_V1_VARIANT_ST20_EN ? chest : THING_NONE),
                    "Atari F0457 does not reopen a closed eye-only chest");
        DM1_V1_M11Runtime_CloseOpenChestPc34Compat(view);
        view->v1EyePressActive = 0;
        view->v1OpenChestOpenedByEye = 0;
        profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = chest;
    }
    free(view); free(profile);
}

static void test_csb_inventory_source_guards_without_media(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA};
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "allocate CSB inventory guard fixture");
        free(view); free(profile); return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    for (unsigned int i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        profile->runtime.party_state.Champions[0].CurrentHealth = 0;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(!view->inventoryPanelActive && !view->dm1InventoryChampionOrdinal,
                    "CSB F0355 rejects a dead champion on every edition");
        profile->runtime.party_state.Champions[0].CurrentHealth = 100;
        view->v1EyePressActive = 1;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(!view->inventoryPanelActive && !view->dm1InventoryChampionOrdinal,
                    "CSB F0355 preserves held eye control on every edition");
        view->v1EyePressActive = 0;
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 1,
                    "CSB F0355 opens a living champion on every edition");
        (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        expect_true(!view->inventoryPanelActive, "CSB F0355 closes the same inventory");
        profile->runtime.party_state.Champions[0].CurrentHealth = 0;
        expect_true(M11_GameView_ToggleInventoryPanel(view) == 0 && !view->inventoryPanelActive,
                    "CSB direct inventory toggle rejects a dead champion");
        profile->runtime.party_state.Champions[0].CurrentHealth = 100;
        view->v1EyePressActive = 1;
        expect_true(M11_GameView_ToggleInventoryPanel(view) == 0 && !view->inventoryPanelActive,
                    "CSB direct inventory toggle respects held eye");
        view->v1EyePressActive = 0;
        expect_true(M11_GameView_ToggleInventoryPanel(view) == 1 &&
                    view->dm1InventoryChampionOrdinal == 1,
                    "CSB direct inventory toggle uses the native owner");
        expect_true(M11_GameView_ToggleInventoryPanel(view) == 0,
                    "CSB direct inventory toggle closes through the native owner");
    }
    free(profile); free(view);
}

/* MENU.C F0412 rejects a dead caster before lookup. F0408 clears
 * symbols even on this failure, without spending RNG or scheduling work. */
static void expect_csb_dead_caster_clears_symbols(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_Champion *champion;
    if (!view || !profile) {
        expect_true(0, "allocate dead caster fixture");
        free(view);
        free(profile);
        return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->spellPanelOpen = 1;
    view->dm1SpellCasting.magicCasterIndex = 0;
    view->spellBuffer.runeCount = 2;
    view->spellBuffer.runes[0] = 0x60;
    view->spellBuffer.runes[1] = 0x69;
    view->spellRuneRow = 1;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.csbwin_random_seed = 12345;
    champion = &profile->runtime.party_state.Champions[0];
    profile->atari_magic_spell_table.valid = 1;
    profile->atari_magic_spell_table.spell_count = 1;
    profile->atari_magic_spell_table.spells[0] =
        (CSB_V1_MagicSpellPc34){0x00690000u, 1, 16, 0x3c53u};
    champion->CurrentHealth = 0;
    champion->CurrentMana = 17;
    champion->Incantation[0] = 0x60;
    champion->Incantation[1] = 0x69;
    champion->SymbolStep = 1;
    expect_true(M11_GameView_CastSpell(view) == 1 &&
                !champion->Incantation[0] && !champion->SymbolStep &&
                !view->spellBuffer.runeCount && !view->spellRuneRow &&
                view->spellPanelOpen && champion->CurrentMana == 17 &&
                profile->runtime.csbwin_random_seed == 12345,
                "CSB F0412 dead caster clears symbols without RNG or mana");
    free(profile);
    free(view);
}

/* CHAMDRAW.C F0292 draws opaque C008 for a dead champion, then
 * F0650 prints only the name in C163. Unlike the living C159 clear,
 * pixels beyond the name must retain the original C008 artwork. */
static void run_real_fmtowns_dead_status_if_available(void)
{
    const char *root = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    if (!root || !root[0]) {
        expect_skip("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR not set for C008");
        return;
    }
    for (int japanese = 0; japanese < 2; ++japanese) {
        M11_GameViewState *view = calloc(1, sizeof(*view));
        M11_GameLaunchSpec spec;
        CSB_V1_BootProfile *profile;
        const M11_AssetSlot *dead;
        unsigned char *frame = malloc(320u * 200u);
        CSB_V1_Champion saved;
        unsigned int tick;
        int ok = 1, saved_count;
        if (!view || !frame) {
            expect_true(0, "F31 C008 fixture allocated");
            free(frame); free(view); continue;
        }
        memset(&spec, 0, sizeof(spec));
        spec.gameId = "csb";
        spec.sourceId = "csb";
        spec.title = "CHAOS STRIKES BACK";
        spec.dataDir = root;
        spec.verifiedAssetMd5 = japanese
            ? "761d6fc588b31aeaaa9caf3725e111b9"
            : "405b757038eea3c263e60f240854d6de";
        spec.csbFmtownsJapanese = japanese;
        spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
        spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        spec.presentationWidth = 320;
        spec.presentationHeight = 200;
        M11_GameView_Init(view);
        if (!M11_GameView_Start(view, &spec)) {
            expect_true(0, "F31 C008 starts verified original media");
            M11_GameView_Shutdown(view);
            free(frame); free(view); continue;
        }
        M11_GameView_SetBootProbeMode(view, 1);
        for (tick = 0; tick < 12000u &&
             (!view->csbFmtownsSwitchBound || view->csbFmtownsSwitchVblanksRemaining); ++tick)
            (void)M11_GameView_AdvanceIdleTick(view);
        M11_GameView_SetBootProbeMode(view, 0);
        if (!view->csbFmtownsSwitchBound || view->csbFmtownsSwitchVblanksRemaining ||
            M11_GameView_HandlePointerButton(view, 52, 110, DM1_V1_MOUSE_MASK_LEFT_PC34)
                != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandlePointerButton(view, 250, 50, DM1_V1_MOUSE_MASK_LEFT_PC34)
                != M11_GAME_INPUT_REDRAW) {
            expect_true(0, "F31 C008 reaches the native Game entrance");
            M11_GameView_Shutdown(view);
            free(frame); free(view); continue;
        }
        for (tick = 0; tick < 240u && view->csbState.startup_entrance_active; ++tick)
            (void)M11_GameView_AdvanceIdleTick(view);
        profile = (CSB_V1_BootProfile *)view->csbBootProfile;
        if (view->csbState.startup_entrance_active || !view->csbState.level_loaded ||
            !profile || !profile->runtime.party_state_valid ||
            profile->runtime.party_state.ChampionCount < 1) {
            expect_true(0, "F31 C008 has a native live champion");
            M11_GameView_Shutdown(view);
            free(frame); free(view); continue;
        }
        dead = M11_AssetLoader_Load(&view->assetLoader, 8u);
        if (!dead || !dead->pixels || dead->width != 67u || dead->height != 29u) {
            expect_true(0, "F31 C008 original dead status bitmap is loaded");
            M11_GameView_Shutdown(view);
            free(frame); free(view); continue;
        }
        saved = profile->runtime.party_state.Champions[0];
        saved_count = profile->runtime.party_state.ChampionCount;
        /* Controlled death and short name, not a naturally played state.
         * C008 columns 41 and 42 are C12 in both original F31 editions.
         * The two-character C163 name occupies only x=1..12. */
        memset(profile->runtime.party_state.Champions[0].Name, 0,
               sizeof(profile->runtime.party_state.Champions[0].Name));
        memcpy(profile->runtime.party_state.Champions[0].Name, "JO", 2);
        profile->runtime.party_state.Champions[0].CurrentHealth = 100;
        memset(frame, 0xee, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        for (int y = 0; y < 7; ++y)
            for (int x = 13; x < 43; ++x)
                if ((frame[y * 320 + x] & 15u) != 1u) ok = 0;
        expect_true(ok, "F31 living C159 clears the name area beyond the short name");
        ok = 1;
        profile->runtime.party_state.Champions[0].CurrentHealth = 0;
        memset(frame, 0xee, 320u * 200u);
        M11_GameView_Draw(view, frame, 320, 200);
        for (int y = 0; y < 7; ++y) {
            for (int x = 13; x < 43; ++x)
                if ((frame[y * 320 + x] & 15u) !=
                    (dead->pixels[y * 67 + x] & 15u)) ok = 0;
            for (int x = 41; x <= 42; ++x)
                if ((dead->pixels[y * 67 + x] & 15u) != 12u) ok = 0;
        }
        expect_true(ok, japanese
            ? "F31J dead C008 preserves the pixels beyond the short C163 name"
            : "F31E dead C008 preserves the pixels beyond the short C163 name");
        profile->runtime.party_state.Champions[0] = saved;
        profile->runtime.party_state.ChampionCount = saved_count;
        M11_GameView_Shutdown(view);
        free(frame); free(view);
    }
}

/* COMMAND.C G0447/G0448/G0449: F31 and Amiga have no movement-page
 * C083. The right button belongs to the status boxes or the open inventory.
 * Check the inclusive edges and two-pixel seams through public M11 input. */
static void test_csb_native_status_right_pointer_without_media(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA
    };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "allocate native status pointer fixture");
        free(view); free(profile); return;
    }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 2;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[1].CurrentHealth = 100;
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        expect_true(M11_GameView_HandlePointerButton(view, 67, 12,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) == M11_GAME_INPUT_IGNORED &&
                    !view->inventoryPanelActive, "native status seam is inert");
        expect_true(M11_GameView_HandlePointerButton(view, 310, 12,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) == M11_GAME_INPUT_IGNORED &&
                    !view->inventoryPanelActive, "native icon grid has no right command");
        expect_true(M11_GameView_HandlePointerButton(view, 66, 12,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) == M11_GAME_INPUT_REDRAW &&
                    view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 1,
                    "native first status right edge opens champion zero");
        expect_true(M11_GameView_HandlePointerButton(view, 69, 12,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) == M11_GAME_INPUT_REDRAW &&
                    view->inventoryPanelActive && view->dm1InventoryChampionOrdinal == 2,
                    "native second status left edge switches inventory owner");
        expect_true(M11_GameView_HandlePointerButton(view, 68, 12,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) == M11_GAME_INPUT_REDRAW &&
                    !view->inventoryPanelActive, "native open inventory closes on the seam");
    }
    free(profile); free(view);
}

/* Exercise the public M11 F0389 selection and G0713 readback without media.
 * F0383 always admits the first action, then filters the optional rows. */
static void test_fmtowns_action_snapshot_without_media(void) {
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char actions[3] = {0};
    if (!view || !profile) {
        expect_true(0, "F31 synthetic action fixture allocated");
        free(view); free(profile); return;
    }
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    profile->runtime.action_set_table_valid = 1;
    /* Bare hand selects G0489 set 2. Reject the middle row by its
     * impossible skill threshold, retaining and compacting the last. */
    profile->runtime.action_sets[2][0] = 6;
    profile->runtime.action_sets[2][1] = 7;
    profile->runtime.action_sets[2][2] = 8;
    profile->runtime.action_sets[2][3] = 127;
    profile->runtime.action_sets[2][4] = 0;
    for (int language = 0; language < 2; ++language) {
        profile->variant_id = language ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        profile->runtime.action_area = CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
        expect_true(M11_GameView_SetActingChampion(view, 0) &&
                    view->dm1ActingActionCount == 2 &&
                    M11_GameView_GetActingActionIndices(view, actions) &&
                    actions[0] == 6 && actions[1] == 8 && actions[2] == 255,
                    "F31 F0383 filters and compacts action rows");
        profile->runtime.action_sets[2][1] = 9;
        expect_true(M11_GameView_GetActingActionIndices(view, actions) &&
                    actions[0] == 6 && actions[1] == 8 && actions[2] == 255,
                    "F31 action readback uses the selected snapshot");
        M11_GameView_ClearActingChampion(view);
        expect_true(!M11_GameView_GetActingActionIndices(view, actions),
                    "F31 cleared action snapshot is unavailable");
        profile->runtime.action_sets[2][1] = 7;
    }
    free(profile); free(view);
}


/* MENU.C F0389/F0388 publish G0506 and mark ACTION_HAND in
 * CHARDESC. Exercise both F31 languages without requiring game data. */
static void test_fmtowns_native_acting_owner_without_media(void) {
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) {
        expect_true(0, "F31 acting owner fixture allocated");
        free(view); free(profile); return;
    }
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    profile->runtime.action_set_table_valid = 1;
    profile->runtime.action_sets[2][0] = 6;
    profile->runtime.action_sets[2][1] = 255;
    profile->runtime.action_sets[2][2] = 255;
    for (int language = 0; language < 2; ++language) {
        profile->variant_id = language ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        profile->runtime.action_area = CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
        profile->runtime.party_state.Champions[0].Attributes = 0;
        expect_true(M11_GameView_SetActingChampion(view, 0) &&
                    profile->runtime.acting_champion_ordinal == 1 &&
                    (profile->runtime.party_state.Champions[0].Attributes & 0x8000u),
                    "F31 F0389 publishes native acting owner and action hand");
        profile->runtime.party_state.Champions[0].Attributes = 0;
        M11_GameView_ClearActingChampion(view);
        expect_true(profile->runtime.acting_champion_ordinal == 0 &&
                    (profile->runtime.party_state.Champions[0].Attributes & 0x8000u),
                    "F31 F0388 marks the hand and clears native G0506");
        profile->runtime.action_area = CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
        if (M11_GameView_SetActingChampion(view, 0)) {
            profile->runtime.acting_champion_ordinal = 0; /* F0390 tick */
            profile->runtime.party_state.Champions[0].Attributes = 0;
            M11_GameView_ClearActingChampion(view);
            expect_true((profile->runtime.party_state.Champions[0].Attributes & 0x8000u) != 0,
                        "F31 deferred F0388 retains the previous action hand owner");
        } else expect_true(0, "F31 second selection succeeds");
    }
    free(profile); free(view);
}



/* F0002 keeps the completed Atari page during its input wait even
 * after a movement changes the party pose. No original data is needed. */
static void check_atari_presented_page_during_input_wait(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char *pixels = calloc(320u * 200u, 1);
    expect_true(view && profile && pixels, "Atari page fixture allocation");
    if (!view || !profile || !pixels) goto done;
    view->csbBootProfile = profile;
    view->csbAtariStSourceViewportValid = 1;
    view->csbAtariStSourceViewportTime = 100;
    view->csbAtariStSourceViewportLevel = 1;
    view->csbAtariStSourceViewportX = 4;
    view->csbAtariStSourceViewportY = 5;
    view->csbAtariStSourceViewportDirection = 0;
    memset(view->csbAtariStSourceViewport, 7,
           sizeof(view->csbAtariStSourceViewport));
    for (int i = 0; i < 2; ++i) {
        profile->variant_id = i ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        profile->runtime.game_time = 101;
        profile->runtime.current_level = 1;
        profile->runtime.party_x = 5;
        profile->runtime.party_y = 5;
        profile->runtime.party_dir = 1;
        memset(pixels, 0, 320u * 200u);
        expect_true(M11_GameView_TestPresentCsbAtariCachedViewport(view, pixels) &&
                  pixels[33 * 320 + 48] == 7 &&
                  pixels[(33 + 135) * 320 + 48 + 223] == 7,
              "Atari presents the completed page during input wait");
    }
    /* A new source frame replaces the page; the next paint sees it. */
    memset(view->csbAtariStSourceViewport, 9,
           sizeof(view->csbAtariStSourceViewport));
    view->csbAtariStSourceViewportTime = 101;
    view->csbAtariStSourceViewportX = 5;
    view->csbAtariStSourceViewportDirection = 1;
    expect_true(M11_GameView_TestPresentCsbAtariCachedViewport(view, pixels) &&
              pixels[33 * 320 + 48] == 9,
          "Atari presents the replacement source page");
done:
    free(pixels);
    free(profile);
    free(view);
}

/* A minimal native floor drop exercises the public pointer ingress and
 * verifies that only an accepted transfer resumes the CSB source clock. */
static void check_csb_atari_drop_source_tick(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    unsigned char raw[160] = {0};
    unsigned int source_tick, world_tick;
    int result;

    expect_true(view && profile && dungeon, "CSB drop clock fixture allocation");
    if (!view || !profile || !dungeon) goto done;
    csb_v1_runtime_init(&profile->runtime, NULL);
    profile->variant_id = CSB_V1_VARIANT_ST21_EN;
    profile->runtime.variant_id = profile->variant_id;
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.champion_count = 1;
    profile->runtime.leader_index = 0;
    profile->runtime.party_x = 0;
    profile->runtime.party_y = 1;
    profile->runtime.party_dir = 0;
    profile->runtime.party_state.LeaderHandThing = (unsigned short)(10u << 10);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 1;
    dungeon->level_heights[0] = 2;
    dungeon->level_offsets[0] = 80;
    dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 62;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[10] = 70;
    dungeon->thing_type_counts[10] = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    raw[80] = 0x20;
    raw[81] = 0x30;
    raw[62] = raw[70] = 0xfe;
    raw[63] = raw[71] = 0xff;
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
    source_tick = profile->runtime.game_time;
    world_tick = view->world.gameTick;
    result = M11_GameView_HandlePointerButton(view, 220, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
    expect_true(result != M11_GAME_INPUT_REDRAW &&
                    profile->runtime.game_time == source_tick &&
                    view->world.gameTick == world_tick &&
                    profile->runtime.party_state.LeaderHandThing == (10u << 10),
                "CSB rejected drop keeps the source clock and hand");
    result = M11_GameView_HandlePointerButton(view, 50, 155, DM1_V1_MOUSE_MASK_LEFT_PC34);
    expect_true(result == M11_GAME_INPUT_REDRAW &&
                    profile->runtime.game_time == source_tick + 1u &&
                    view->world.gameTick == world_tick + 1u &&
                    profile->runtime.party_state.LeaderHandThing == THING_NONE,
                "CSB accepted drop resumes exactly one source tick");
    /* The fixture owns its stack-backed bytes. */
    dungeon->raw_data = NULL;
    csb_v1_dungeon_set_current(NULL);
done:
    free(dungeon);
    free(profile);
    free(view);
}

/* ENTRANCE.C F0438 ends at C432's last composite. Its F0710 call
 * is guarded by MEDIA493, which excludes Amiga. Keep the final sound
 * playing while ownership passes to the dungeon, including on A35. */
static void test_csb_amiga_entrance_handoff_without_sound_wait(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
    };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_StartupRuntimeAssetSession_PC34 *session = calloc(1, sizeof(*session));
    /* Synthetic GRAPHICS.DAT table: C673 has a 2-byte header and
     * 2269 PCM bytes. This makes the former A35 wait reachable. */
    const size_t graphics_size = 300000u;
    uint8_t *graphics = calloc(graphics_size, 1u);
    if (!view || !profile || !session || !graphics) {
        expect_true(0, "allocate synthetic Amiga entrance handoff");
        free(graphics);
        free(session);
        free(profile);
        free(view);
        return;
    }
    graphics[0] = 0x80u;
    graphics[1] = 0x01u;
    graphics[2] = 700u >> 8;
    graphics[3] = 700u & 255u;
    graphics[4u + 2u * 673u] = 2271u >> 8;
    graphics[5u + 2u * 673u] = 2271u & 255u;
    graphics[4u + 2u * 700u + 2u * 673u] = 2271u >> 8;
    graphics[5u + 2u * 700u + 2u * 673u] = 2271u & 255u;
    profile->media_graphics_bytes = graphics;
    profile->media_graphics_size = graphics_size;
    strcpy(profile->graphics_path, "synthetic");
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->csbStartupRuntimeAssetSession = session;
    view->csbStartupExpectedPackageIdentity = 1u;
    session->csbStartupPackageIdentity = 1u;
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        profile->variant_id = variants[i];
        view->csbState.startup_entrance_active = 1;
        view->csbState.startup_entrance_opening_active = 1;
        view->csbState.startup_entrance_dismissed = 0;
        view->csbState.startup_entrance_opening_step = 63;
        view->csbState.startup_entrance_opening_delay_ticks = 20;
        expect_true(M11_GameView_AdvanceIdleTick(view) == M11_GAME_INPUT_REDRAW &&
                    view->csbState.startup_entrance_opening_step == 64 &&
                    !view->csbState.startup_entrance_opening_active &&
                    !view->csbState.startup_entrance_active &&
                    view->csbState.startup_entrance_dismissed,
                    "Amiga F0438 hands off immediately after its final composite");
    }
    free(graphics);
    free(session);
    free(profile);
    free(view);
}

/* OBJECT.C F0034:255-259 selects ESC + champion name for F31J
 * champion bones. Exercise the live M11 accessor without original media. */
static void test_csb_f31j_held_bones_name_without_media(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    uint8_t record[4] = {0, 0, 5, 0x40};
    char name[32] = {0};
    expect_true(view && profile && dungeon, "CSB F31J held-bones fixture allocation");
    if (!view || !profile || !dungeon) goto done;
    dungeon->raw_data = record;
    dungeon->raw_size = sizeof(record);
    dungeon->thing_type_counts[THING_TYPE_JUNK] = 1;
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.party_state_valid = 1;
    strcpy(profile->runtime.party_state.Champions[1].Name, "ALPHA");
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->leaderHandObjectPresent = 1;
    view->leaderHandThing = (uint16_t)(THING_TYPE_JUNK << 10);
    strcpy(view->leaderHandObjectName, "BONES");
    expect_true(csb_v1_runtime_object_icon_index(&profile->runtime,
                    view->leaderHandThing) == 147 &&
                DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(
                    view, name, sizeof(name)) &&
                (unsigned char)name[0] == 0x1b && strcmp(name + 1, "ALPHA") == 0,
                "CSB F31J F0034 selects ESC and the bones' champion name");
    expect_true(!DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(
                    view, name, 2), "CSB F31J held name rejects a truncated glyph sequence");
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    expect_true(DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(
                    view, name, sizeof(name)) && strcmp(name, "ALPHABONES") == 0,
                "CSB F31E F0034 puts the champion's name before the bones, no space (BUG7_00)");
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
    record[2] = 0; /* Compass rather than bones. */
    strcpy(view->leaderHandObjectName, "COMPASS");
    expect_true(DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(
                    view, name, sizeof(name)) && strcmp(name, "COMPASS") == 0,
                "CSB F31J ordinary held names retain their catalog route");
done:
    free(dungeon);
    free(profile);
    free(view);
}

int main(void) {
    test_csb_f31j_held_bones_name_without_media();
    test_csb_amiga_entrance_handoff_without_sound_wait();
    check_csb_atari_drop_source_tick();
    check_atari_presented_page_during_input_wait();
    test_csb_amiga_title_keyboard_without_media();
    test_csb_inventory_source_guards_without_media();
    test_csb_atari_rest_closes_inventory_without_media();
    test_csb_atari_freeze_chest_without_media();
    test_csb_native_spell_area_with_inventory_without_media();
    test_csb_atari_right_inventory_without_media();
    test_csb_atari_ctrl_s_without_media();
    expect_csb_dead_caster_clears_symbols();
    test_fmtowns_native_acting_owner_without_media();
    run_real_fmtowns_dead_status_if_available();
    const char *atari_only = getenv("FIRESTAFF_CSB_ATARI_ST_ONLY");
    const char *amiga31_only = getenv("FIRESTAFF_CSB_AMIGA31_ONLY");
    const char *amiga_only = getenv("FIRESTAFF_CSB_AMIGA_ONLY");
    const char *amiga35_only = getenv("FIRESTAFF_CSB_AMIGA35_ONLY");
    const char *amiga35_english_only =
        getenv("FIRESTAFF_CSB_AMIGA35_EN_ONLY");
    const char *amiga31_english_only =
        getenv("FIRESTAFF_CSB_AMIGA31_EN_ONLY");
    test_csb_native_status_right_pointer_without_media();
    test_fmtowns_action_snapshot_without_media();
    printf("=== CSB V1 M12/M11 launcher handoff boundary ===\n");
    expect_true(csb_v1_startup_sequence_source_order_valid_pc34(),
                "CSB launcher startup sequence contract is source-ordered");
    {
        static const uint8_t palette_d3[16] = {
            0, 0, 12, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 1, 0, 2
        };
        static const uint8_t palette_d2[16] = {
            0, 12, 1, 3, 4, 3, 6, 7, 5, 9, 10, 11, 0, 2, 14, 13
        };
        static const uint8_t palette_native[16] = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
        };
        uint8_t actual[16];
        expect_true(csb_v1_viewport_amiga_wall_ornament_palette_map_pc34(
                        6, actual) && memcmp(actual, palette_d3, 16u) == 0 &&
                    csb_v1_viewport_amiga_wall_ornament_palette_map_pc34(
                        7, actual) && memcmp(actual, palette_d2, 16u) == 0 &&
                    csb_v1_viewport_amiga_wall_ornament_palette_map_pc34(
                        12, actual) && memcmp(actual, palette_native, 16u) == 0 &&
                    csb_v1_viewport_amiga_wall_ornament_palette_map_pc34(
                        14, actual) && memcmp(actual, palette_native, 16u) == 0 &&
                    !csb_v1_viewport_amiga_wall_ornament_palette_map_pc34(
                        15, actual),
                    "Amiga F0107 uses D3/D2 palettes and the native D1 palette");
    }
    expect_true(csb_v1_startup_title_stage_for_frame_pc34(0) ==
                    CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34 &&
                    csb_v1_startup_title_stage_for_frame_pc34(
                        csb_v1_startup_title_presents_ticks_pc34()) ==
                        CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34,
                "CSB launcher title helper matches M11 handoff stages");

    /* A supplied Atari-only corpus deliberately has no PC34 package.  Keep
     * the source-specific ANIMATE.SCR regression lane independently runnable
     * instead of making the PC34 assertions dereference a failed launch. */
    if (amiga31_english_only && amiga31_english_only[0]) {
        run_real_amiga31_english_direct_handoff_if_available();
    } else if (amiga35_english_only && amiga35_english_only[0]) {
        run_real_amiga35_english_direct_handoff_if_available();
    } else if (amiga35_only && amiga35_only[0]) {
        run_real_amiga35_selected_package_handoff_if_available();
    } else if ((amiga_only && amiga_only[0]) ||
               (amiga31_only && amiga31_only[0])) {
        run_real_amiga31_selected_package_handoff_if_available();
    } else if (!atari_only || !atari_only[0]) {
        run_empty_launcher_boundary();
        run_real_launcher_handoff_if_available();
        run_real_v2_launcher_handoffs_if_available();
        run_real_atari_st_launcher_handoffs_if_available();
        run_real_amiga31_selected_package_handoff_if_available();
        run_real_amiga35_selected_package_handoff_if_available();
        run_real_amiga31_english_direct_handoff_if_available();
        run_real_amiga35_english_direct_handoff_if_available();
    } else {
        run_real_atari_st_launcher_handoffs_if_available();
    }

    printf("\nCSB V1 M12/M11 launcher handoff boundary: %d passed, %d failed, %d skipped\n",
           g_passed, g_failures, g_skipped);
    if (g_failures) {
        fprintf(stderr,
                "CSB V1 M12/M11 launcher handoff boundary FAILED (%d failures)\n",
                g_failures);
        return 1;
    }
    puts("ok: CSB V1 M12/M11 launcher handoff boundary is wired");
    return 0;
}
