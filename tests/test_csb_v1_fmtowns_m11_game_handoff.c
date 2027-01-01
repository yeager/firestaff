#include "fmtowns_tbios_shim.h"
/* Real FM Towns CSB Game-program handoff.
 *
 * This opt-in test uses a materialized original F31E/F31J media root. It
 * proves that the presentation path reaches SWITCHTW, consumes its Game
 * rectangle, and opens the language-owned C004 entrance session. No generated
 * title, switch, entrance or HUD pixels are accepted.
 */
#include "m11_game_view.h"
#include "m11_csb_magic_map_presentation.h"
#include "asset_status_m12.h"
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_dungeon_world_pc34_compat.h"
#include "csb_v1_f0385_action_damage.h"
#include "csb_v1_f0070_champion_formation_pc34_compat.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "csb_v1_f0093_replacement_palette_pc34_compat.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_fmtowns_cursor.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_champion_panel_hud_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_fmtowns_stairs.h"
#include "csb_v1_fmtowns_portrait.h"
#include "csb_v1_fmtowns_switch.h"
#include "csb_v1_fmtowns_utility_render.h"
#include "csb_v1_f0247_launcher_rng_pc34_compat.h"
#include "csb_v1_viewport_f0110_door_button_pc34_compat.h"
#include "csb_v1_viewport_d3l2_d3r2_f0111_door_pc34_compat.h"
#include "dm1_v1_graphic_ids_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "dm1_v1_center_door_render_pc34_compat.h"
#include "dm1_v1_side_door_render_pc34_compat.h"
#include "dm1_v1_champion_status_layout_pc34_compat.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_fmtowns_dynamenu.h"
#include "dm1_v1_input_command_queue_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_inventory_consumables_pc34_compat.h"
#include "fs_portable_compat.h"
#include "firestaff_po_loader.h"
#include "fmtowns_bios_host.h"
#include "redmcsb_f7062_save_header_pc34_compat.h"
#include "redmcsb_f0952_japanese_print_pc34_compat.h"
#include "render_sdl_m11.h"
#include "vga_palette_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* F0352 samples current LEFT, then waits eight video VBlanks. Tests of
 * the resulting panel must cross that boundary with a held button. */
static int f31_test_current_mouse(void *user, struct M11_Dm1CurrentMouseState *out)
{
    out->buttons = *(const int *)user;
    return 1;
}

static M11_GameInputResult f31_test_press_eye(M11_GameViewState *view,
                                               int x, int y, int buttons)
{
    const struct M11_Dm1CurrentMouseProvider saved = view->dm1CurrentMouse;
    int left = 2;
    const struct M11_Dm1CurrentMouseProvider mouse = {f31_test_current_mouse, &left};
    M11_GameView_BindDm1CurrentMouse(view, &mouse);
    M11_GameInputResult result = M11_GameView_HandlePointerButton(view, x, y, buttons);
    if (view->dm1EyeDelayPending)
        (void)M11_GameView_TickSessionTimerMs(view, 134);
    M11_GameView_BindDm1CurrentMouse(view, &saved);
    return result;
}

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "memory_dungeon_dat_pc34_compat.h"

/* Find a real linked sensor for a deliberately stale candidate receipt.
 * Retail CSB has no C127 mirrors, so this fixture only tests dispatch and
 * rejection, using the original C040 graphics and native sensor chain. */
static int f31_find_sensor_pose(M11_GameViewState *view)
{
    if (!view || !view->world.dungeon || !view->world.things) return 0;
    for (int m = 0; m < view->world.dungeon->header.mapCount; ++m) {
        const struct DungeonMapDesc_Compat *map = &view->world.dungeon->maps[m];
        for (int x = 0; x < (int)map->width; ++x)
            for (int y = 0; y < (int)map->height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    view->world.dungeon, view->world.things, m, x, y);
                for (int guard = 0; guard < 64 && thing != THING_NONE &&
                     thing != THING_ENDOFLIST; ++guard) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                        static const int dx[4] = {0, 1, 0, -1};
                        static const int dy[4] = {-1, 0, 1, 0};
                        int dir = (THING_GET_CELL(thing) + 2) & 3;
                        int px = x - dx[dir], py = y - dy[dir];
                        if (px >= 0 && py >= 0 && px < (int)map->width &&
                            py < (int)map->height) {
                            view->world.party.mapIndex = m;
                            view->world.party.mapX = px;
                            view->world.party.mapY = py;
                            view->world.party.direction = dir;
                            return 1;
                        }
                    }
                    int type = THING_GET_TYPE(thing), index = THING_GET_INDEX(thing);
                    if (type >= DUNGEON_THING_TYPE_COUNT || index < 0 ||
                        index >= view->world.things->thingCounts[type] ||
                        !view->world.things->rawThingData[type] ||
                        s_thingDataByteCount[type] < 2) break;
                    const unsigned char *raw = view->world.things->rawThingData[type] +
                        index * s_thingDataByteCount[type];
                    thing = (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
                }
            }
    }
    return 0;
}

/* Source-pixel tests compare four-bit art indices. The production F31
 * presenter may add the host UI palette bank in bit 4; the dark-palette
 * regression below separately checks that bank and its RGB values. */
static void f31_draw_source_frame(M11_GameViewState *view,
                                  unsigned char *pixels, int width, int height)
{
    M11_GameView_Draw(view, pixels, width, height);
    if (view && pixels && view->csbState.runtime_viewport_source_session_ready &&
        width >= 320 && height >= 200) {
        int vx, vy;
        csb_v1_boot_viewport_origin_pc34(
            (const CSB_V1_BootProfile *)view->csbBootProfile, &vx, &vy);
        for (int y = 0; y < 200; ++y)
            for (int x = 0; x < 320; ++x)
                if (x < vx || x >= vx + 224 || y < vy || y >= vy + 136)
                    pixels[y * width + x] &= 15u;
    }
}

extern void M11_GameView_TestPrepareCsbAtariSourceFrame(M11_GameViewState *);

/* A source frame is produced in F0002, while presentation may run any
 * number of times. Tests that directly alter source state explicitly advance
 * this boundary before checking the next frame. Rest and inventory retain
 * the previous F0128 page, as in the source hook. */
static void f31_draw_next_source_frame(M11_GameViewState *view,
                                      unsigned char *pixels, int width, int height)
{
    CSB_V1_BootProfile *boot = view ? view->csbBootProfile : NULL;
    if (boot && !view->resting && !view->world.partyIsResting &&
        !boot->runtime.csbwin_party_sleeping && !view->inventoryPanelActive) {
        ++boot->runtime.game_time;
        ++boot->runtime.tick_count;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    }
    f31_draw_source_frame(view, pixels, width, height);
}

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", (message)); \
        ++failures; \
    } \
} while (0)

extern int M11_GameView_TestPresentCsbSourceViewport(
    M11_GameViewState *, unsigned char *);
extern int M11_GameView_TestCsbFmtownsFloorTargetAt(int, int);

/* Exercise the shared F0002 source-frame hook independently of host paints. */
static void check_f31_source_frame_rng(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? view->csbBootProfile : NULL;
    M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
    CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
    unsigned char *reference = malloc(320u * 200u);
    unsigned char frame[320 * 200];
    uint32_t first, live;
    CSB_V1_DungeonData *dungeon = profile ? profile->runtime.dungeon_handle : NULL;
    size_t square = 0;
    uint8_t original = 0;
    int level = -1, map_x = 0, map_y = 0;
    CHECK(profile && saved_view && saved_runtime && reference, "F31 source-frame snapshot");
    if (!profile || !saved_view || !saved_runtime || !reference) goto done;
    *saved_view = *view;
    *saved_runtime = profile->runtime;
    /* Select an original corridor and place one visible F0113 field three
     * squares ahead. Its F0128 pass consumes two source random words. */
    if (dungeon && dungeon->square_bytes == 1) {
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
    }
    CHECK(level >= 0, "F31 source-frame fixture has an original corridor");
    if (level < 0) goto done;
    square = (size_t)dungeon->level_offsets[level] +
             (size_t)map_x * dungeon->level_heights[level] + (size_t)map_y;
    original = dungeon->raw_data[square];
    dungeon->raw_data[square] = 0xacu;
    profile->runtime.current_level = level;
    profile->runtime.party_x = map_x;
    profile->runtime.party_y = map_y + 3;
    profile->runtime.party_dir = 0;
    view->csbAtariStSourceViewportValid = 0;
    profile->runtime.csbwin_random_seed = 31459u;
    /* Entrance/load may present before the first F0002. Its preview must
     * preserve the full boot state and must not substitute for that tick. */
    {
        CSB_V1_BootProfile *before = malloc(sizeof(*before));
        unsigned char *raw_before = dungeon && dungeon->raw_size > 0
            ? malloc((size_t)dungeon->raw_size) : NULL;
        if (raw_before) memcpy(raw_before, dungeon->raw_data, (size_t)dungeon->raw_size);
        CHECK(before != NULL && raw_before != NULL, "F31 initial handoff snapshot allocation");
        if (before) {
            memcpy(before, profile, sizeof(*before));
            memset(frame, 0, sizeof(frame));
            CHECK(M11_GameView_TestPresentCsbSourceViewport(view, frame) &&
                      view->csbAtariStSourceViewportValid == 2 &&
                      memcmp(before, profile, sizeof(*before)) == 0 &&
                      raw_before && memcmp(raw_before, dungeon->raw_data,
                                           (size_t)dungeon->raw_size) == 0,
                  "F31 initial handoff previews without consuming source state");
            free(before);
        }
        free(raw_before);
    }
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    first = profile->runtime.csbwin_random_seed;
    CHECK(view->csbAtariStSourceViewportValid && first != 31459u,
          "F31 F0128 source frame commits its visible field RNG");
    /* A cached frame carries its matching source-local input boxes.
     * Install a synthetic receipt to test presentation independently of
     * the original corridor's particular floor contents. */
    {
        M11_CSBRenderedFloorTarget saved = view->csbFmtownsSourceFloorTargets[0];
        int count = view->csbFmtownsSourceFloorTargetCount;
        view->csbFmtownsSourceFloorTargetCount = 1;
        view->csbFmtownsSourceFloorTargets[0] =
            (M11_CSBRenderedFloorTarget){1, 0, 40, 40, 20, 20};
        memset(frame, 0, sizeof(frame));
        CHECK(M11_GameView_TestPresentCsbSourceViewport(view, frame) &&
                  M11_GameView_TestCsbFmtownsFloorTargetAt(45, 45) == 0 &&
                  M11_GameView_TestCsbFmtownsFloorTargetAt(100, 100) == -1,
              "F31 cached presentation restores matching floor input boxes");
        view->csbFmtownsSourceFloorTargets[0] = saved;
        view->csbFmtownsSourceFloorTargetCount = count;
    }
    /* A staged source handoff arriving after F0128 belongs to the next
     * source frame. Presentation must leave the entire boot state alone. */
    {
        CSB_V1_BootProfile *before = malloc(sizeof(*before));
        size_t pending = profile->runtime.post_teleport_projectile_count;
        CHECK(before != NULL, "F31 transient snapshot allocation");
        if (before) {
            profile->runtime.post_teleport_projectile_count = 1;
            memcpy(before, profile, sizeof(*before));
            memset(frame, 0, sizeof(frame));
            CHECK(M11_GameView_TestPresentCsbSourceViewport(view, frame) &&
                      memcmp(before, profile, sizeof(*before)) == 0,
                  "F31 host presentation preserves staged source handoff");
            profile->runtime.post_teleport_projectile_count = pending;
            free(before);
        }
    }
    live = first + 123u; /* An intervening source event owns this value. */
    profile->runtime.csbwin_random_seed = live;
    for (int i = 0; i < 2; ++i) {
        int vx, vy;
        /* Change the source square after the first presentation. Until
         * F0002 advances, host paints must retain the admitted source page
         * rather than re-reading mutable dungeon state. */
        if (i) dungeon->raw_data[square] = original;
        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(view, frame, 320, 200);
        if (i) dungeon->raw_data[square] = 0xacu;
        CHECK(profile->runtime.csbwin_random_seed == live,
              "F31 host repaint preserves intervening source RNG");
        if (!i) {
            memcpy(reference, frame, sizeof(frame));
            live += 456u;
            profile->runtime.csbwin_random_seed = live;
        } else {
            int same = 1;
            csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
            for (int y = 0; y < 136; ++y)
                if (memcmp(reference + (vy + y) * 320 + vx,
                           frame + (vy + y) * 320 + vx, 224)) same = 0;
            CHECK(same, "F31 host repaint reproduces the source-frame viewport");
        }
    }
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    CHECK(profile->runtime.csbwin_random_seed == live,
          "F31 duplicate source-frame preparation does not consume RNG");
    ++profile->runtime.game_time;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    CHECK(view->csbAtariStSourceViewportValid &&
              view->csbAtariStSourceViewportTime == profile->runtime.game_time &&
              profile->runtime.csbwin_random_seed != live,
          "F31 next source tick commits a fresh F0128 frame");
    live = profile->runtime.csbwin_random_seed;
    view->resting = 1;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    CHECK(profile->runtime.csbwin_random_seed == live,
          "F31 resting skips the F0128 source frame");
    view->resting = 0;
    profile->runtime.party_dir = (profile->runtime.party_dir + 1) & 3;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    CHECK(view->csbAtariStSourceViewportValid &&
              view->csbAtariStSourceViewportDirection == profile->runtime.party_dir,
          "F31 changed facing invalidates the source-frame cache");
    live = profile->runtime.csbwin_random_seed;
    view->inventoryPanelActive = 1;
    ++profile->runtime.game_time;
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    CHECK(profile->runtime.csbwin_random_seed == live,
          "F31 inventory skips the F0128 source frame");
    view->inventoryPanelActive = 0;
    if (profile->runtime.dungeon_handle &&
        profile->runtime.dungeon_handle->level_count > 1) {
        int level = (profile->runtime.current_level + 1) %
                    profile->runtime.dungeon_handle->level_count;
        profile->runtime.current_level = level;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        CHECK(!view->csbAtariStSourceViewportValid ||
                  view->csbAtariStSourceViewportLevel == level,
              "F31 changed level cannot reuse an old source frame");
    }
    dungeon->raw_data[square] = original;
    profile->runtime = *saved_runtime;
    *view = *saved_view;
done:
    free(reference);
    free(saved_runtime);
    free(saved_view);
}

/* F0386 hatches the action icon until F0253 clears MASK0x0008.
 * Real actions and Pass may schedule C11 in each presentation mode. */
static void f31_wait_native_c11(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    int pending = 0;
    for (int tick = 0; profile && tick < 256; ++tick) {
        pending = 0;
        for (int slot = 0; slot < profile->runtime.party_state.ChampionCount &&
             slot < CSB_V1_MAX_CHAMPIONS; ++slot)
            pending |= (profile->runtime.party_state.Champions[slot].Attributes &
                        0x0008u) != 0u;
        if (!pending) break;
        (void)M11_GameView_AdvanceIdleTick(view);
    }
    pending = 0;
    for (int slot = 0; profile &&
         slot < profile->runtime.party_state.ChampionCount &&
         slot < CSB_V1_MAX_CHAMPIONS; ++slot)
        pending |= (profile->runtime.party_state.Champions[slot].Attributes &
                    0x0008u) != 0u;
    CHECK(profile && !pending, "F31 native C11 expires before the idle-pixel oracle");
}

/* F31J C015 is 224x33 at (0,167), with two 17-pixel rows.
 * The neighbouring movement controls must survive the final message pass.
 * Test the native ANK subset separately from unavailable JIS ROM glyphs. */
static void check_f31j_message_geometry(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view
        ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_F31JMessageArea *saved;
    unsigned char empty[320 * 200], rendered[320 * 200];
    int changed = 0, right_changed = 0, old_debug;
    if (!profile || profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) return;
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31J C015 fixture allocates native raster snapshot");
    if (!saved) return;
    *saved = profile->runtime.csb_f31j_message_area;
    old_debug = view->showDebugHUD;
    view->showDebugHUD = 0;
    csb_f31j_message_init(&profile->runtime.csb_f31j_message_area);
    M11_GameView_Draw(view, empty, 320, 200);
    CHECK(csb_f31j_message_print(&profile->runtime.csb_f31j_message_area,
        (const uint8_t *)"TEST MESSAGE", sizeof("TEST MESSAGE"), 15,
        profile->runtime.game_time), "F31J C015 stages source F0047 text");
    M11_GameView_Draw(view, rendered, 320, 200);
    for (int y = 167; y < 200; ++y)
        for (int x = 0; x < 320; ++x) {
            if (empty[y * 320 + x] == rendered[y * 320 + x]) continue;
            if (x >= 224) ++right_changed;
            else if (y >= 194 && x < 72) ++changed;
        }
    CHECK(view->originalFontAvailable && changed > 0,
          "F31J C015 draws source ANK on the bottom 6-pixel glyph row");
    CHECK(right_changed == 0,
          "F31J C015 leaves the adjacent movement controls untouched");
    /* F0046/F0644: the last row's baseline is 199 and its M653
     * cell starts at 195. The screen clips the sixth row. */
    {
        const char *label = "TEST MESSAGE";
        int mismatches = 0, above_changed = 0;
        for (int col = 0; label[col]; ++col) {
            for (int dy = 0; dy < 5; ++dy) {
                for (int dx = 0; dx < 6; ++dx) {
                    int bit = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)label[col] * 8 + 3 + dx, dy);
                    if ((rendered[(195 + dy) * 320 + col * 6 + dx] & 15u) !=
                        (bit ? 15u : 0u)) ++mismatches;
                }
            }
        }
        for (int x = 0; x < 72; ++x)
            if (empty[194 * 320 + x] != rendered[194 * 320 + x]) ++above_changed;
        CHECK(mismatches == 0 && above_changed == 0,
              "F31J C015 uses opaque M653 cells at the F0644 baseline");
    }

    if (!getenv("FIRESTAFF_FMTOWNS_FONT_ROM")) {
        csb_f31j_message_init(&profile->runtime.csb_f31j_message_area);
        CHECK(csb_f31j_message_print(&profile->runtime.csb_f31j_message_area,
            (const uint8_t *)"\x82\xa0", 3u, 15, profile->runtime.game_time),
            "F31J C015 stages source JIS text");
        M11_GameView_Draw(view, rendered, 320, 200);
        CHECK(memcmp(empty, rendered, sizeof(empty)) == 0,
              "F31J C015 does not substitute host glyphs for unavailable JIS");
    }
    profile->runtime.csb_f31j_message_area = *saved;
    free(saved);
    view->showDebugHUD = old_debug;
}

static void check_f31_inventory_values(M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile =
        (const CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_RuntimeM11MirrorReceipt_PC34 mirror;
    CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
    unsigned char font[M11_FONT_BITMAP_BYTES], pixels[320 * 200];
    int owner = view->dm1InventoryChampionOrdinal - 1;
    int vx = 0, vy = 0, matches = 0, foreground = 0;
    CHECK(profile && owner >= 0 &&
          csb_v1_boot_runtime_m11_mirror_receipt_pc34(profile, &mirror) &&
          mirror.party.valid && owner < mirror.party.party.championCount,
          "F31 inventory values use current CSB party");
    if (!profile || owner < 0 ||
        !csb_v1_boot_runtime_m11_mirror_receipt_pc34(profile, &mirror) ||
        !mirror.party.valid || owner >= mirror.party.party.championCount) return;
    {
    int copied = csb_v1_fmtowns_graphics_copy_raw_item(
        profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
        695u, font, sizeof(font), &receipt);
    if (!copied || !receipt.valid || !view->originalFontAvailable ||
        view->originalFont.graphicIndex != 695 ||
        (copied && memcmp(font, view->originalFont.bitmap, sizeof(font)) != 0))
        fprintf(stderr, "F31 C695 copied=%d valid=%d fontAvailable=%d index=%d bytes=%zu\n",
                copied, receipt.valid, view->originalFontAvailable,
                view->originalFont.graphicIndex, receipt.stream_byte_count);
    CHECK(copied && receipt.valid &&
          view->originalFontAvailable &&
          view->originalFont.graphicIndex == 695 &&
          memcmp(font, view->originalFont.bitmap, sizeof(font)) == 0,
          "F31 inventory font equals original CSB C695");
    }
    if (!receipt.valid || !view->originalFontAvailable) return;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    memset(pixels, 0x5a, sizeof(pixels));
    f31_draw_source_frame(view, pixels, 320, 200);
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN) {
        static const char *const labels[] = { "HEALTH", "STAMINA", "MANA" };
        int label_matches = 0, label_pixels = 0;
        for (int i = 0; i < 3; ++i) {
            int x, y;
            if (!csb_v1_media720_f0355_label_origin(
                    profile->fmtowns_layout696_bytes,
                    profile->fmtowns_layout696_size, 0, i, &x, &y)) continue;
            for (int c = 0; labels[i][c]; ++c)
                for (int row = 0; row < 6; ++row)
                    for (int col = 0; col < 6; ++col) {
                        int bit = (unsigned char)labels[i][c] * 8 + 3 + col;
                        int on = (font[row * 128 + bit / 8] >> (7 - bit % 8)) & 1;
                        int px = vx + x + c * 6 + col, py = vy + y + row;
                        if (px < 0 || px >= 320 || py < 0 || py >= 200) continue;
                        ++label_pixels;
                        if (pixels[py * 320 + px] == (on ? 13 : 12))
                            ++label_matches;
                    }
        }
        CHECK(label_pixels == 17 * 6 * 6 && label_matches == label_pixels,
              "F31E F0355 labels match every original C695 glyph pixel");
    }
    for (int i = 0; i < 3; ++i) {
        const struct ChampionState_Compat *champ =
            &mirror.party.party.champions[owner];
        char value[16];
        int x, y;
        if (!csb_v1_media720_f0290_value_origin(
                profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                0, i, &x, &y) ||
            !CSB_ChampionPanel_FormatStatusValue(
                i, champ->hp.current, champ->hp.maximum,
                champ->stamina.current, champ->stamina.maximum,
                champ->mana.current, champ->mana.maximum,
                value, sizeof(value))) continue;
        for (int c = 0; value[c]; ++c) {
            for (int row = 0; row < 6; ++row) {
                for (int col = 0; col < 6; ++col) {
                    int bit = (unsigned char)value[c] * 8 + 3 + col;
                    int on = (font[row * 128 + bit / 8] >> (7 - bit % 8)) & 1;
                    int px = vx + x + c * 6 + col, py = vy + y + row;
                    if (px < 0 || px >= 320 || py < 0 || py >= 200) continue;
                    if (pixels[py * 320 + px] == (on ? 13 : 12)) {
                        ++matches;
                        if (on) ++foreground;
                    }
                }
            }
        }
    }
    if (matches != 3 * 7 * 6 * 6 || foreground == 0)
        fprintf(stderr, "F31 F0290 matched=%d foreground=%d owner=%d\n",
                matches, foreground, owner);
    CHECK(matches == 3 * 7 * 6 * 6 && foreground > 0,
          "F31 F0290 framebuffer matches every original C695 glyph pixel");
}

static uint16_t f31_find_original_food_thing(
    const CSB_V1_RuntimeProfile *runtime, int *out_icon)
{
    const CSB_V1_DungeonData *dungeon = runtime ? runtime->dungeon_handle : NULL;
    int index;

    if (out_icon) *out_icon = -1;
    if (!runtime || !dungeon || dungeon->thing_type_counts[THING_TYPE_JUNK] <= 0)
        return THING_NONE;
    for (index = 0; index < dungeon->thing_type_counts[THING_TYPE_JUNK]; ++index) {
        const uint16_t thing = (uint16_t)((THING_TYPE_JUNK << 10) | index);
        const uint8_t *record;
        int type = -1;
        int record_size = 0;
        const int icon = csb_v1_runtime_object_icon_index(runtime, thing);

        if (icon < 168 || icon > 175 ||
            (csb_v1_runtime_object_allowed_slots(runtime, thing) & 1u) == 0u ||
            csb_v1_runtime_get_object_weight_pc34_compat(runtime, thing) <= 0) {
            continue;
        }
        record = csb_v1_dungeon_get_thing_record(
            dungeon, thing, &type, NULL, &record_size);
        if (!record || type != THING_TYPE_JUNK || record_size < 4) continue;
        if (out_icon) *out_icon = icon;
        return thing;
    }
    return THING_NONE;
}

static uint8_t *load_profile_graphics(const CSB_V1_BootProfile *profile,
                                      size_t *out_size);

static void check_f31_inventory_slots(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_RuntimeProfile *runtime = profile ? &profile->runtime : NULL;
    CSB_V1_Champion *champ;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t framebuffer[320 * 200], decoded[320 * 200];
    uint8_t *graphics;
    size_t graphics_size = 0;
    uint16_t saved_slots[3], thing;
    unsigned int saved_wounds;
    int saved_acting, owner, icon, vx, vy;
    int matched = 0, expected = 0, frames = 0, objects = 0;
    if (!runtime || !runtime->party_state_valid) {
        CHECK(0, "F31 inventory slot test requires native party");
        return;
    }
    owner = view->dm1InventoryChampionOrdinal - 1;
    if (owner < 0 || owner >= runtime->party_state.ChampionCount ||
        owner >= CHAMPION_MAX_PARTY) {
        CHECK(0, "F31 inventory slot test requires selected champion");
        return;
    }
    champ = &runtime->party_state.Champions[owner];
    thing = f31_find_original_food_thing(runtime, &icon);
    graphics = load_profile_graphics(profile, &graphics_size);
    CHECK(thing != THING_NONE && icon >= 168 && icon <= 175 && graphics,
          "F31 inventory slot test has an original object and GRAPHICS.DAT");
    if (thing == THING_NONE || icon < 0 || !graphics) {
        free(graphics);
        return;
    }
    {
        int vx, vy;
        csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
        for (int slot = 0; slot < 38; ++slot) {
            int left = vx + profile->fmtowns_inventory_rectangle_x[slot];
            int top = vy + profile->fmtowns_inventory_rectangle_y[slot];
            int width = profile->fmtowns_inventory_rectangle_width[slot];
            int height = profile->fmtowns_inventory_rectangle_height[slot];
            int found = -1;
            CHECK(csb_v1_boot_fmtowns_inventory_slot_at_screen_point_pc34(
                      profile, slot >= 30, left, top, &found) && found == slot,
                  "F31 inventory top-left uses the displayed viewport origin");
            found = -1;
            CHECK(csb_v1_boot_fmtowns_inventory_slot_at_screen_point_pc34(
                      profile, slot >= 30, left + width - 1, top + height - 1,
                      &found) && found == slot,
                  "F31 inventory bottom-right matches the displayed slot");
        }
    }
    /* F31 G0449/C696 owns both halves of a drag. In F31J the native
     * backpack slot 22 overlaps PC3.4's unrelated slot 14 at (83,64).
     * A release there must exchange with 22 even when the press came from 14.
     * F0302 commits each click independently against the leader hand. */
    {
        const int from = 14, to = 22;
        const CSB_V1_Champion saved_champ = *champ;
        const uint16_t saved_hand = runtime->party_state.LeaderHandThing;
        const int saved_drag = view->v1InventoryDragActive;
        const int saved_drag_slot = view->v1InventoryDragSourceSlotBox;
        int sx, sy, tx, ty;
        csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
        sx = vx + profile->fmtowns_inventory_rectangle_x[from] + 8;
        sy = vy + profile->fmtowns_inventory_rectangle_y[from] + 8;
        tx = vx + profile->fmtowns_inventory_rectangle_x[to] + 8;
        ty = vy + profile->fmtowns_inventory_rectangle_y[to] + 8;
        if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
            tx = 83;
            ty = 64;
        }
        champ->Slots[from] = thing;
        champ->Slots[to] = THING_NONE;
        runtime->party_state.LeaderHandThing = THING_NONE;
        CHECK(M11_GameView_HandlePointerButton(view, sx, sy,
                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                  champ->Slots[from] == THING_NONE &&
                  runtime->party_state.LeaderHandThing == thing &&
                  view->v1InventoryDragActive,
              "F31 C696 native backpack press picks up the original object");
        CHECK(M11_GameView_HandlePointerButtonRelease(view, tx, ty,
                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                  champ->Slots[to] == thing &&
                  runtime->party_state.LeaderHandThing == THING_NONE &&
                  !view->v1InventoryDragActive,
              "F31 C696 native backpack release places the object in the displayed destination");
        *champ = saved_champ;
        runtime->party_state.LeaderHandThing = saved_hand;
        view->v1InventoryDragActive = saved_drag;
        view->v1InventoryDragSourceSlotBox = saved_drag_slot;
    }
    for (int i = 0; i < 3; ++i) saved_slots[i] = champ->Slots[i];
    saved_wounds = champ->Wounds;
    saved_acting = runtime->acting_champion_ordinal;
    champ->Slots[0] = thing;
    champ->Slots[1] = champ->Slots[2] = THING_NONE;
    champ->Wounds = (uint16_t)((champ->Wounds & ~7u) | 1u);
    runtime->acting_champion_ordinal = owner + 1;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    memset(framebuffer, 0x5a, sizeof(framebuffer));
    f31_draw_source_frame(view, framebuffer, 320, 200);
    for (int slot = 0; slot < 3; ++slot) {
        int x = vx + profile->fmtowns_inventory_rectangle_x[slot];
        int y = vy + profile->fmtowns_inventory_rectangle_y[slot];
        /* F0291 draws the wounded border around the occupied ready
         * hand, the acting border around the action hand, and a normal
         * border around the empty head slot. */
        int frame = slot == 0 ? 34 : slot == 1 ? 35 : 33;
        int icon_index = slot == 0 ? icon : 212 + slot * 2;
        memset(&receipt, 0, sizeof(receipt));
        if (csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                (uint16_t)frame, decoded, sizeof(decoded), &receipt) &&
            receipt.valid &&
            receipt.width == 18 && receipt.height == 18) {
            for (int row = 0; row < 18; ++row) {
                for (int col = 0; col < 18; ++col) {
                    uint8_t pixel = decoded[row * 18 + col];
                    int px = x - 1 + col, py = y - 1 + row;
                    if ((row > 0 && row < 17 && col > 0 && col < 17) ||
                        pixel == 12 || px < 0 || px >= 320 ||
                        py < 0 || py >= 200) continue;
                    ++expected;
                    ++frames;
                    if (framebuffer[py * 320 + px] == pixel) ++matched;
                }
            }
        }
        memset(&receipt, 0, sizeof(receipt));
        if (csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                (uint16_t)(42 + icon_index / 32), decoded, sizeof(decoded),
                &receipt) && receipt.valid &&
            receipt.width >= 256 && receipt.height >= 32) {
            for (int row = 0; row < 16; ++row) {
                for (int col = 0; col < 16; ++col) {
                    int sx = (icon_index & 15) * 16 + col;
                    int sy = ((icon_index & 31) >> 4) * 16 + row;
                    uint8_t pixel = decoded[sy * receipt.width + sx];
                    int px = x + col, py = y + row;
                    if (px < 0 || px >= 320 || py < 0 || py >= 200) continue;
                    ++expected;
                    ++objects;
                    if (framebuffer[py * 320 + px] == pixel) ++matched;
                }
            }
        }
    }
    /* F0291 F31 keeps an open scroll at C030 in the action hand.
     * MEDIA225's increment to C031 is absent for F31. Exercise both
     * source states against the original atlas, then restore the record. */
    {
        CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
        int n, type = -1, size = 0;
        uint8_t *record = NULL;
        for (n = 0; dungeon && n < dungeon->thing_type_counts[THING_TYPE_SCROLL]; ++n) {
            uint16_t scroll = (uint16_t)((THING_TYPE_SCROLL << 10) | n);
            record = (uint8_t *)csb_v1_dungeon_get_thing_record(
                dungeon, scroll, &type, NULL, &size);
            if (record && type == THING_TYPE_SCROLL && size >= 4) break;
            record = NULL;
        }
        CHECK(record != NULL, "F31 F0291 has an original scroll record");
        if (record) {
            uint8_t saved_byte = record[3];
            champ->Slots[1] = (uint16_t)((THING_TYPE_SCROLL << 10) | n);
            for (int closed = 0; closed <= 1; ++closed) {
                int icon_index = 30 + closed, same = 0;
                int x = vx + profile->fmtowns_inventory_rectangle_x[1];
                int y = vy + profile->fmtowns_inventory_rectangle_y[1];
                record[3] = (uint8_t)((saved_byte & 3u) | (closed ? 4u : 0u));
                CHECK(csb_v1_runtime_object_icon_index(runtime, champ->Slots[1]) == icon_index,
                      "F31 F0033 resolves the native scroll state");
                memset(&receipt, 0, sizeof(receipt));
                if (csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                        42u, decoded, sizeof(decoded), &receipt) &&
                    receipt.valid && receipt.width >= 256 && receipt.height >= 32) {
                    memset(framebuffer, 0x5a, sizeof(framebuffer));
                    f31_draw_source_frame(view, framebuffer, 320, 200);
                    for (int row = 0; row < 16; ++row)
                        for (int col = 0; col < 16; ++col) {
                            int px = x + col, py = y + row;
                            int sx = (icon_index & 15) * 16 + col;
                            int sy = ((icon_index & 31) >> 4) * 16 + row;
                            if (px >= 0 && px < 320 && py >= 0 && py < 200 &&
                                framebuffer[py * 320 + px] == decoded[sy * receipt.width + sx])
                                ++same;
                        }
                }
                CHECK(same == 256, "F31 F0291 draws the native action-hand scroll state");
            }
            record[3] = saved_byte;
        }
    }
    for (int i = 0; i < 3; ++i) champ->Slots[i] = saved_slots[i];
    champ->Wounds = (uint16_t)saved_wounds;
    runtime->acting_champion_ordinal = saved_acting;
    free(graphics);
    if (matched != expected || objects != 768 || frames == 0)
        fprintf(stderr, "F31 F0291 slots matched=%d expected=%d frames=%d icons=%d\n",
                matched, expected, frames, objects);
    CHECK(matched == expected && objects == 768 && frames > 0,
          "F31 F0291 draws native wounded, acting and normal frames and opaque object/empty icons");
}

static uint16_t f31_find_original_water_potion(
    const CSB_V1_RuntimeProfile *runtime)
{
    const CSB_V1_DungeonData *dungeon = runtime ? runtime->dungeon_handle : NULL;
    int index;

    if (!runtime || !dungeon ||
        dungeon->thing_type_counts[THING_TYPE_POTION] <= 0) return THING_NONE;
    for (index = 0; index < dungeon->thing_type_counts[THING_TYPE_POTION]; ++index) {
        const uint16_t thing = (uint16_t)((THING_TYPE_POTION << 10) | index);
        const uint8_t *record;
        int type = -1;
        int record_size = 0;
        uint16_t word;

        record = csb_v1_dungeon_get_thing_record(
            dungeon, thing, &type, NULL, &record_size);
        if (!record || type != THING_TYPE_POTION || record_size < 4 ||
            (record[0] == 0xffu && record[1] == 0xffu) ||
            (csb_v1_runtime_object_allowed_slots(runtime, thing) & 1u) == 0u ||
            csb_v1_runtime_get_object_weight_pc34_compat(runtime, thing) <= 0) {
            continue;
        }
        word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
        if (((word >> 8) & 0x7fu) == 15u) return thing;
    }
    return THING_NONE;
}

static uint16_t f31_find_original_mana_potion(
    const CSB_V1_RuntimeProfile *runtime, int *out_power)
{
    const CSB_V1_DungeonData *dungeon = runtime ? runtime->dungeon_handle : NULL;
    int index;

    if (out_power) *out_power = -1;
    if (!runtime || !dungeon ||
        dungeon->thing_type_counts[THING_TYPE_POTION] <= 0) return THING_NONE;
    for (index = 0; index < dungeon->thing_type_counts[THING_TYPE_POTION]; ++index) {
        const uint16_t thing = (uint16_t)((THING_TYPE_POTION << 10) | index);
        const uint8_t *record;
        int type = -1;
        int record_size = 0;

        record = csb_v1_dungeon_get_thing_record(
            dungeon, thing, &type, NULL, &record_size);
        if (!record || type != THING_TYPE_POTION || record_size < 4 ||
            (record[0] == 0xffu && record[1] == 0xffu) ||
            (record[3] & 0x7fu) != 13u ||
            (csb_v1_runtime_object_allowed_slots(runtime, thing) & 1u) == 0u ||
            csb_v1_runtime_get_object_weight_pc34_compat(runtime, thing) <= 0) {
            continue;
        }
        if (out_power) *out_power = record[2];
        return thing;
    }
    return THING_NONE;
}

/* ReDMCSB PANEL.C F0349:1832-1844 adds 1600 water for C15, caps at 2048,
 * retains the same Thing as C20 and requests C08 at :1944. The F31J retail
 * MINI.DAT contains the authentic C15 record; only assigning it to the
 * controlled leader hand is synthetic. */
static int check_f31_original_c15_water(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view
        ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_RuntimeProfile *runtime = profile ? &profile->runtime : NULL;
    const int leader_index = runtime ? runtime->leader_index : -1;
    CSB_V1_Champion *leader = runtime && leader_index >= 0 &&
        leader_index < runtime->party_state.ChampionCount
            ? &runtime->party_state.Champions[leader_index] : NULL;
    const uint16_t old_hand = runtime
        ? runtime->party_state.LeaderHandThing : THING_NONE;
    const uint16_t potion = f31_find_original_water_potion(runtime);
    const uint8_t *record = runtime && potion != THING_NONE
        ? csb_v1_dungeon_get_thing_record(
              runtime->dungeon_handle, potion, NULL, NULL, NULL) : NULL;
    const int old_weight = runtime && potion != THING_NONE
        ? csb_v1_runtime_get_object_weight_pc34_compat(runtime, potion) : 0;
    const int water_before = leader ? leader->Water : 0;
    const uint16_t load_before = leader ? leader->Load : 0u;
    const uint32_t audio_before = runtime
        ? runtime->audio_runtime.totalRequests : 0u;
    uint16_t original_word;
    uint16_t expected_word;
    int expected_water = water_before + 1600;
    int new_weight;

    CHECK(runtime && runtime->dungeon_handle && leader && old_hand == THING_NONE &&
              potion != THING_NONE && record && old_weight > 0 &&
              load_before <= UINT16_MAX - (unsigned int)old_weight,
          "F31 retail MINI.DAT supplies an original mouth-allowed C15 potion");
    if (!runtime || !leader || old_hand != THING_NONE || potion == THING_NONE ||
        !record || old_weight <= 0 ||
        load_before > UINT16_MAX - (unsigned int)old_weight) return 0;

    original_word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
    expected_word = (uint16_t)((original_word & 0x80ffu) | (20u << 8));
    if (expected_water > 2048) expected_water = 2048;
    if (!view->inventoryPanelActive) {
        CHECK(M11_GameView_HandlePointerButton(
                  view, 50, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && view->inventoryPanelActive,
              "F31 C187 opens inventory before C070 C15 consumption");
    }
    CHECK(M11_GameView_SetActingChampion(view, leader_index),
          "F31 inventory selects the authentic leader for C070");
    /* F0355/F0347 already selects F0345 for an empty action hand.
     * F0349:1792-1795 returns immediately if C565 is already displayed. */
    CHECK(view->v1FoodWaterPanelActive,
          "F31 inventory selects the native food/water panel");
    CHECK(M11_GameView_HandlePointerButton(
              view, 64, 54, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_IGNORED && view->v1FoodWaterPanelActive,
          "F31 C545 leaves the already displayed food/water panel unchanged");
    leader->Load = (uint16_t)(load_before + (unsigned int)old_weight);
    runtime->party_state.LeaderHandThing = potion;
    CHECK(M11_GameView_HandlePointerButton(
              view, 64, 54, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW && !view->v1FoodCommandPending &&
              runtime->party_state.LeaderHandThing == potion,
          "F31 C545 dispatches original C15 through F0349 and retains its Thing");
    new_weight = csb_v1_runtime_get_object_weight_pc34_compat(runtime, potion);
    CHECK(runtime->party_state.Champions[leader_index].Water == expected_water &&
              ((uint16_t)record[2] | ((uint16_t)record[3] << 8)) == expected_word,
          "F31 F0349 caps water and transforms the same C15 record to C20");
    CHECK(runtime->party_state.Champions[leader_index].Load ==
              (uint16_t)(load_before + (unsigned int)new_weight) &&
              new_weight == 1 && runtime->party_state.LeaderHandThing == potion &&
              view->leaderHandObjectPresent && view->leaderHandThing == potion &&
              view->leaderHandIconIndex ==
                  csb_v1_runtime_object_icon_index(runtime, potion),
          "F31 F0296 refreshes the same empty flask, icon and source load");
    CHECK(runtime->audio_runtime.totalRequests == audio_before + 1u &&
              runtime->audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SWALLOW,
          "F31 F0349 requests exactly one C08 swallow after C15");
    CHECK(view->v1FoodWaterPanelActive,
          "F31 F0349 retains the food/water panel after drinking");
    CHECK(!view->v1FoodCommandPending && !view->v1FoodAwaitingPresentation &&
              view->v1MouthAnimationFrameCount == 0,
          "F31 retained C20 flask does not schedule removed-food mouth frames");
    printf("F31 F0349 C15: thing=%04x water=%d->%d load=%u->%u icon=%d C08=%d\n",
           potion, water_before, runtime->party_state.Champions[leader_index].Water,
           (unsigned int)load_before,
           (unsigned int)runtime->party_state.Champions[leader_index].Load,
           view->leaderHandIconIndex,
           runtime->audio_runtime.lastPlayedSoundIndex);
    return 1;
}

/* ReDMCSB PANEL.C F0349:1850-1868 adds the adjusted C13 amount to mana,
 * caps it at 900 and half-adjusts beyond MaximumMana; :1938-1944 retains the
 * empty flask and requests C08. F31J's original campaign table has C13 power 0. */
static int check_f31_original_c13_mana(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = view
        ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_RuntimeProfile *runtime = profile ? &profile->runtime : NULL;
    const int leader_index = runtime ? runtime->leader_index : -1;
    CSB_V1_Champion *leader = runtime && leader_index >= 0 &&
        leader_index < runtime->party_state.ChampionCount
            ? &runtime->party_state.Champions[leader_index] : NULL;
    const uint16_t prior_hand = runtime
        ? runtime->party_state.LeaderHandThing : THING_NONE;
    const int prior_weight = runtime && prior_hand != THING_NONE
        ? csb_v1_runtime_get_object_weight_pc34_compat(runtime, prior_hand) : 0;
    const uint8_t *prior_record = runtime && prior_hand != THING_NONE
        ? csb_v1_dungeon_get_thing_record(
              runtime->dungeon_handle, prior_hand, NULL, NULL, NULL) : NULL;
    const uint16_t potion = f31_find_original_mana_potion(runtime, NULL);
    const uint8_t *record = runtime && potion != THING_NONE
        ? csb_v1_dungeon_get_thing_record(
              runtime->dungeon_handle, potion, NULL, NULL, NULL) : NULL;
    const int old_weight = runtime && potion != THING_NONE
        ? csb_v1_runtime_get_object_weight_pc34_compat(runtime, potion) : 0;
    const uint16_t mana_before = leader ? (uint16_t)leader->CurrentMana : 0u;
    const uint16_t load_before = leader && prior_weight > 0 &&
        leader->Load >= (unsigned int)prior_weight
            ? (uint16_t)(leader->Load - (unsigned int)prior_weight)
            : (leader ? leader->Load : 0u);
    const uint32_t audio_before = runtime
        ? runtime->audio_runtime.totalRequests : 0u;
    const int power = record ? record[2] : 0;
    const uint16_t maximum_mana = leader ? (uint16_t)leader->MaximumMana : 0u;
    uint16_t original_word;
    uint16_t expected_word;
    int adjusted = power / 25 + 8;
    int expected_mana;
    int new_weight;

    CHECK(runtime && runtime->dungeon_handle && leader &&
              (prior_hand == THING_NONE ||
               (prior_weight == 1 && prior_record &&
                (prior_record[3] & 0x7fu) == 20u)) &&
              potion != THING_NONE && record &&
              old_weight > 0 && load_before <= UINT16_MAX - (unsigned int)old_weight,
          "F31 retail world supplies its original C13 and valid leader-hand state");
    if (!runtime || !leader ||
        (prior_hand != THING_NONE &&
         (prior_weight != 1 || !prior_record ||
          (prior_record[3] & 0x7fu) != 20u)) ||
        potion == THING_NONE || !record || old_weight <= 0 ||
        load_before > UINT16_MAX - (unsigned int)old_weight) return 0;

    /* The C15 case above leaves its empty flask in hand. Clear only that
     * controlled test hand and its one-unit carried weight before C13. */
    CHECK(((uint16_t)record[3] & 0x7fu) == 13u,
          "F31 original C13 record retains its source potion type before use");
    if (((uint16_t)record[3] & 0x7fu) != 13u) return 0;
    if (prior_hand != THING_NONE)
        M11_GameView_ClearV1LeaderHandObject(view);
    leader->Load = load_before;
    CHECK(M11_GameView_SetActingChampion(view, leader_index),
          "F31 C13 action selects the same live source champion");
    expected_mana = mana_before + adjusted + (adjusted - 8);
    if (expected_mana > 900) expected_mana = 900;
    if (expected_mana > maximum_mana) {
        int baseline = mana_before > maximum_mana ? mana_before : maximum_mana;
        expected_mana -= (expected_mana - baseline) >> 1;
    }
    original_word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
    expected_word = (uint16_t)((original_word & 0x80ffu) | (20u << 8));
    leader->Load = (uint16_t)(load_before + (unsigned int)old_weight);
    runtime->party_state.LeaderHandThing = potion;
    CHECK(M11_GameView_HandlePointerButton(
              view, 64, 54, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW && !view->v1FoodCommandPending &&
              runtime->party_state.LeaderHandThing == potion,
          "F31 C545 dispatches the original C13 through F0349");
    new_weight = csb_v1_runtime_get_object_weight_pc34_compat(runtime, potion);
    CHECK(runtime->party_state.Champions[leader_index].CurrentMana == expected_mana &&
              ((uint16_t)record[2] | ((uint16_t)record[3] << 8)) == expected_word,
          "F31 F0349 applies C13 mana and transforms the same record to C20");
    CHECK(runtime->party_state.Champions[leader_index].Load ==
              (uint16_t)(load_before + (unsigned int)new_weight) && new_weight == 1 &&
              view->leaderHandObjectPresent && view->leaderHandThing == potion &&
              view->leaderHandIconIndex ==
                  csb_v1_runtime_object_icon_index(runtime, potion),
          "F31 C13 refresh preserves empty-flask identity, icon and source load");
    CHECK(runtime->audio_runtime.totalRequests == audio_before + 1u &&
              runtime->audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SWALLOW,
          "F31 C13 F0349 requests exactly one C08 swallow");
    printf("F31 F0349 C13: thing=%04x power=%d mana=%u->%u load=%u->%u icon=%d C08=%d\n",
           potion, power, (unsigned int)mana_before,
           (unsigned int)runtime->party_state.Champions[leader_index].CurrentMana,
           (unsigned int)load_before,
           (unsigned int)runtime->party_state.Champions[leader_index].Load,
           view->leaderHandIconIndex,
           runtime->audio_runtime.lastPlayedSoundIndex);
    return 1;
}

static int f31_is_melee_contact_action(unsigned char action)
{
    switch (action) {
    case DM1_ACTION_PUNCH:
    case DM1_ACTION_STAB_NINJA:
    case DM1_ACTION_STAB_FIGHTER:
    case DM1_ACTION_THRUST:
    case DM1_ACTION_JAB:
    case DM1_ACTION_PARRY:
    case DM1_ACTION_DISRUPT:
    case DM1_ACTION_MELEE:
    case DM1_ACTION_SLASH:
    case DM1_ACTION_CLEAVE:
    case DM1_ACTION_STUN:
        return 1;
    default:
        return 0;
    }
}

static uint32_t f31_f0027_advance(uint32_t seed, unsigned int draws)
{
    while (draws-- > 0u)
        seed = seed * UINT32_C(0xbb40e62d) + UINT32_C(11);
    return seed;
}

static int f31_f0027_draw_count(uint32_t before, uint32_t after,
                                unsigned int *out_draws)
{
    uint32_t state = before;
    unsigned int draws;

    if (out_draws) *out_draws = 0u;
    for (draws = 1u; draws <= 64u; ++draws) {
        state = f31_f0027_advance(state, 1u);
        if (state == after) {
            if (out_draws) *out_draws = draws;
            return 1;
        }
    }
    return 0;
}

static uint32_t f31_group_total_hp(const uint8_t *record)
{
    const uint16_t flags = (uint16_t)record[14] |
                           ((uint16_t)record[15] << 8);
    unsigned int creature_count = (unsigned int)((flags >> 5) & 3u) + 1u;
    uint32_t total = 0u;
    unsigned int creature;

    if (creature_count > 4u) creature_count = 4u;
    for (creature = 0u; creature < creature_count; ++creature) {
        const unsigned int offset = 6u + creature * 2u;
        total += (uint32_t)record[offset] |
                 ((uint32_t)record[offset + 1u] << 8);
    }
    return total;
}

static int copy_file(const char *source_path, const char *destination_path)
{
    unsigned char buffer[4096];
    FILE *source = fopen(source_path, "rb");
    FILE *destination = NULL;
    size_t count;
    int ok = 0;

    if (!source) return 0;
    destination = fopen(destination_path, "wb");
    if (!destination) {
        fclose(source);
        return 0;
    }
    while ((count = fread(buffer, 1u, sizeof(buffer), source)) != 0u) {
        if (fwrite(buffer, 1u, count, destination) != count) goto done;
    }
    ok = !ferror(source) && fclose(destination) == 0;
    destination = NULL;
done:
    if (destination) fclose(destination);
    fclose(source);
    return ok;
}

static uint8_t *load_file(const char *path, size_t *out_size)
{
    FILE *file;
    long size;
    uint8_t *bytes;

    if (!path || !out_size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0L, SEEK_END) != 0 || (size = ftell(file)) <= 0L ||
        fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    bytes = (uint8_t *)malloc((size_t)size);
    if (!bytes || fread(bytes, 1u, (size_t)size, file) != (size_t)size) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)size;
    return bytes;
}

/* Packed F31 sources retain authenticated CDATA/CJDATA member bytes in the
 * boot profile.  The archive locator is provenance, not a host pathname, so
 * verification must consume that already-admitted view instead of trying to
 * fopen `archive.zip::CDATA/GRAPHICS.DAT`. */
static uint8_t *load_profile_graphics(const CSB_V1_BootProfile *profile,
                                      size_t *out_size)
{
    uint8_t *bytes;

    if (!profile || !out_size) return NULL;
    if (!profile->fmtowns_graphics_bytes ||
        profile->fmtowns_graphics_size == 0u)
        return load_file(profile->graphics_path, out_size);
    bytes = (uint8_t *)malloc(profile->fmtowns_graphics_size);
    if (!bytes) return NULL;
    memcpy(bytes, profile->fmtowns_graphics_bytes,
           profile->fmtowns_graphics_size);
    *out_size = profile->fmtowns_graphics_size;
    return bytes;
}

typedef struct F31DoorRasterProvider {
    const uint8_t *graphics;
    size_t graphics_size;
    uint8_t *scratch;
    int floor_set;
    int wall_set;
    int requests[4]; /* F0110, D3 panel, D2 panel, D1 panel. */
} F31DoorRasterProvider;

static int f31_door_raster_graphic_provider(
    void *user_data, int graphic_index, const uint8_t **out_pixels,
    int *out_width, int *out_height)
{
    F31DoorRasterProvider *provider = (F31DoorRasterProvider *)user_data;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    unsigned int source_index = (unsigned int)graphic_index;
    int slot = -1;

    if (!provider || !provider->graphics || !provider->scratch ||
        !out_pixels || !out_width || !out_height || graphic_index < 0)
        return 0;
    if (graphic_index == 453) {
        slot = 0;
    } else if (graphic_index >= 246 && graphic_index <= 257) {
        int depth = (graphic_index - 246) % 3;
        slot = depth == 0 ? 1 : (depth == 1 ? 2 : 3);
    }
    if (graphic_index >= 86 && graphic_index <= 92) {
        source_index = 86 + provider->wall_set * 40 + graphic_index - 86;
    } else if (graphic_index >= 93 && graphic_index <= 107) {
        source_index = 86 + provider->wall_set * 40 + 7 + graphic_index - 93;
    } else if (graphic_index >= 108 && graphic_index < 126) {
        if (!csb_v1_fmtowns_stairs_graphic_index(
                provider->wall_set, graphic_index, &source_index)) return 0;
    } else if (graphic_index >= 78 && graphic_index <= 85) {
        source_index = 78 + provider->floor_set * 2 + graphic_index - 78;
    }
    memset(&receipt, 0, sizeof(receipt));
    if (!csb_v1_fmtowns_graphics_decode_item(
            provider->graphics, provider->graphics_size,
            (uint16_t)source_index, provider->scratch,
            640u * 400u, &receipt) || !receipt.valid ||
        !receipt.is_image || receipt.pixel_count > 640u * 400u) return 0;
    if (slot >= 0) ++provider->requests[slot];
    *out_pixels = provider->scratch;
    *out_width = receipt.width;
    *out_height = receipt.height;
    return 1;
}

static int f31_find_animated_door(const CSB_V1_DungeonData *dungeon,
                                 F31DoorRasterProvider *provider,
                                 int *out_graphic, int *out_state,
                                 uint16_t *out_door_word)
{
    int level;
    if (!dungeon || !provider || !out_graphic || !out_state || !out_door_word)
        return 0;
    for (level = 0; level < dungeon->level_count; ++level) {
        int y;
        for (y = 0; y < dungeon->level_heights[level]; ++y) {
            int x;
            for (x = 0; x < dungeon->level_widths[level]; ++x) {
                int raw = csb_v1_dungeon_get_raw_square(dungeon, level, x, y);
                int thing, type, size, door_set, graphic;
                const uint8_t *record;
                const uint8_t *pixels = NULL;
                int width = 0, height = 0;
                uint16_t word;
                if (raw < 0 || ((raw >> 5) & 7) != 4 || (raw & 7) == 0)
                    continue;
                thing = csb_v1_dungeon_get_first_thing(dungeon, level, x, y);
                if (thing < 0 || thing == 0xfffe || thing == 0xffff) continue;
                record = csb_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)thing, &type, NULL, &size);
                if (!record || type != 0 || size < 4) continue;
                word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
                door_set = (word & 1u)
                    ? dungeon->map_door_set1[level]
                    : dungeon->map_door_set0[level];
                if (door_set != 3) continue;
                graphic = csb_v1_viewport_door_graphic_index_from_map_pc34(
                    dungeon->map_door_set0[level],
                    dungeon->map_door_set1[level], word, 0);
                if (!csb_v1_viewport_d3_door_graphic_index_valid_pc34(graphic) ||
                    !f31_door_raster_graphic_provider(
                        provider, graphic, &pixels, &width, &height) ||
                    !pixels || width <= 0 || height <= 0) continue;
                *out_graphic = graphic;
                *out_state = raw & 7;
                *out_door_word = word;
                return 1;
            }
        }
    }
    return 0;
}

static uint32_t fnv1a(const uint8_t *bytes, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;

    if (!bytes) return 0u;
    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

/* Retail C696 C007 owns x0,y33 EN / x0,y31 JP. Keep the live
 * frame assertion scoped to those source-owned pixels: C017 HUD updates
 * elsewhere on the page must neither satisfy nor mask a stale viewport. */
static uint32_t f31_viewport_fnv1a(const uint8_t *framebuffer,
                                  CSB_V1_FmtownsSwitchLanguage language)
{
    uint32_t hash = 2166136261u;
    int x;
    int y;

    if (!framebuffer) return 0u;
    const int top = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 31 : 33;
    for (y = top; y < top + 136; ++y) {
        for (x = 0; x < 224; ++x) {
            hash ^= framebuffer[(size_t)y * 320u + (size_t)x];
            hash *= UINT32_C(16777619);
        }
    }
    return hash;
}

/* F0292/F0650 use C09 for the leader and C13 for other living names.
 * Compare the actual M11 pixels with the source font in the C163 field. */
static int f31_check_champion_name_colors(const M11_GameViewState *view,
                                          const uint8_t *framebuffer)
{
    uint8_t expected[320 * 200];
    int slot, checked = 0;
    if (!view || !framebuffer || !view->originalFontAvailable) return 0;
    for (slot = 0; slot < view->world.party.championCount && slot < 4; ++slot) {
        const struct ChampionState_Compat *champ = &view->world.party.champions[slot];
        int count = 0, x, y, i;
        unsigned char color;
        if (!champ->present || !champ->hp.current) continue;
        while (count < 8 && champ->name[count]) ++count;
        while (count > 0 && champ->name[count - 1] == ' ') --count;
        if (!count) return 0;
        memset(expected, 1, sizeof(expected));
        {
            const CSB_V1_BootProfile *profile =
                (const CSB_V1_BootProfile *)view->csbBootProfile;
            if (!profile) return 0;
            color = slot == profile->runtime.leader_index ? 9u : 13u;
        }
        /* F31 C163 is type 18 in C696, left-aligned in C159. */
        {
            const CSB_V1_BootProfile *profile =
                (const CSB_V1_BootProfile *)view->csbBootProfile;
            int y;
            if (!profile || !csb_v1_media720_f0292_status_name_origin(
                    profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                    0, slot, &x, &y) || x != slot * 69 + 1 || y != 1)
                return 0;
        }
        for (i = 0; i < count; ++i)
            (void)M11_Font_DrawChar(&view->originalFont, expected, 320, 200,
                x + i * 6, 1, champ->name[i], color, 1, 1);
        for (y = 0; y < 7; ++y) {
            if (memcmp(expected + y * 320 + slot * 69,
                       framebuffer + y * 320 + slot * 69, 43u) != 0)
                return 0;
        }
        ++checked;
    }
    return checked > 0;
}

/* F0354 blits the source champion's packed portrait opaquely to C175+n. */
/* F0034/F0768/F0644 use C017 and a six-pixel M653 advance for
 * ASCII on both F31 editions. Exercise the real final HUD draw. */
static int f31_check_leader_hand_name(M11_GameViewState *view)
{
    static const char name[] = "APPLE";
    unsigned char frame[320 * 200];
    CSB_V1_BootProfile *profile;
    CSB_V1_RuntimeProfile *runtime;
    uint16_t thing, old_thing;
    char old_name[CSB_V1_OBJECT_NAME_MAX_CHARS + 1];
    int icon, old_eye, wrong = 0, top, japanese_top = 0;
    if (!view || !view->originalFontAvailable || !view->csbBootProfile) return 0;
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    runtime = &profile->runtime;
    thing = f31_find_original_food_thing(runtime, &icon);
    if (thing == THING_NONE || !runtime->party_state_valid ||
        !runtime->object_name_table_valid || icon < 0 ||
        icon >= CSB_V1_OBJECT_NAME_COUNT) {
        fprintf(stderr, "F31 held-name fixture unavailable: thing=%u party=%d table=%d icon=%d\n",
                (unsigned)thing, runtime->party_state_valid,
                runtime->object_name_table_valid, icon);
        return 0;
    }
    top = 33;
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
        CSB_V1_F31HandNameGeometry geometry;
        if (!csb_v1_media720_f31_hand_name_geometry(
                profile->fmtowns_layout696_bytes,
                profile->fmtowns_layout696_size, 0, &geometry)) return 0;
        top = geometry.clear_y;
        japanese_top = geometry.japanese_y;
    }
    /* The HUD rebuilds its mirror from the CSB runtime receipt. Inject the
     * label into its source table and select a real dungeon Thing, then
     * restore both. This is a synthetic label, not a natural item name. */
    memcpy(old_name, runtime->object_names[icon], sizeof(old_name));
    old_thing = runtime->party_state.LeaderHandThing;
    old_eye = view->v1EyePressActive;
    runtime->party_state.LeaderHandThing = thing;
    view->v1EyePressActive = 0;
    strcpy(runtime->object_names[icon], name);
    memset(frame, 0x5a, sizeof(frame));
    f31_draw_source_frame(view, frame, 320, 200);
    for (int i = 0; i < (int)sizeof(name) - 1; ++i)
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < 6; ++x) {
                int bit = M11_Font_GetPixel(&view->originalFont,
                    (unsigned char)name[i] * 8 + 3 + x, y);
                if (frame[(top + y) * 320 + 233 + 6 * i + x] != (bit ? 4u : 0u)) {
                    if (!wrong) fprintf(stderr, "F31 held-name pixel %d,%d expected=%d actual=%u\n",
                        233 + 6 * i + x, top + y, bit ? 4 : 0,
                        (unsigned)frame[(top + y) * 320 + 233 + 6 * i + x]);
                    ++wrong;
                }
            }
    /* F0035 clears the entire 87x6 C017 on both editions. F31E then
     * pads to 14 cells; F31J leaves the remaining cleared pixels intact. */
    for (int y = top; y < top + 6; ++y)
        for (int x = 233 + ((int)sizeof(name) - 1) * 6; x < 320; ++x)
            if (frame[y * 320 + x] != 0u) ++wrong;
    if (((const CSB_V1_BootProfile *)view->csbBootProfile)->variant_id ==
            CSB_V1_VARIANT_FMTOWNS_JA && getenv("FIRESTAFF_FMTOWNS_FONT_ROM")) {
        uint8_t glyph[32], glyph_width, glyph_height;
        size_t glyph_size;
        /* F0635 clips against C016's 87x16 parent, not the six-pixel
         * Latin cell. F0644 places the 16px glyph at the resolved bottom
         * minus 15. This is a presentation probe. */
        strcpy(runtime->object_names[icon], "\x82\xc7");
        memset(frame, 0x5a, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        if (fmtowns_bios_host_fetch_sjis_glyph_pc34(0x82, 0xc7, glyph,
                sizeof(glyph), &glyph_size, &glyph_width, &glyph_height) !=
                FMTOWNS_BIOS_HOST_OK || glyph_size != 32 ||
            glyph_width != 16 || glyph_height != 16) ++wrong;
        else for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                int ink = glyph[y * 2 + x / 8] & (0x80u >> (x & 7));
                if (frame[(japanese_top + y) * 320 + 233 + x] != (ink ? 4u : 0u))
                    ++wrong;
            }
        /* The Japanese glyph extends above C017, but the rest of the
         * cleared field must remain black. */
        for (int y = top; y < top + 6; ++y)
            for (int x = 249; x < 320; ++x)
                if (frame[y * 320 + x] != 0u) ++wrong;
    }
    memcpy(runtime->object_names[icon], old_name, sizeof(old_name));
    runtime->party_state.LeaderHandThing = old_thing;
    view->v1EyePressActive = old_eye;
    return wrong == 0;
}

/* PANEL.C F0347 expands C017 into C007. F31J's C696 places C007 at
 * (0,31), two rows above F31E. Exercise M11_GameView_Draw after the normal
 * inventory pointer transition, without replacing the live receipt. The
 * upper-right sample excludes C568's music button and dynamic slot/text
 * lanes. Decode C017 independently from the authenticated original bytes. */
static int f31_check_japanese_live_inventory_origin(M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    const CSB_V1_StartupRuntimeAssetSession_PC34 *session;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t panel[224 * 136], frame[320 * 200];
    int shifted_differences = 0;
    if (!view || !(profile = view->csbBootProfile)) return 0;
    if (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) return 1;
    session = (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
        view->csbStartupRuntimeAssetSession;
    if (!view->inventoryPanelActive || view->candidateMirrorPanelActive ||
        !session || session->direct_resume_loaded ||
        !csb_v1_fmtowns_graphics_decode_item(profile->fmtowns_graphics_bytes,
            profile->fmtowns_graphics_size, 17u, panel, sizeof(panel), &receipt) ||
        !receipt.valid || receipt.width != 224 || receipt.height != 136) return 0;
    memset(frame, 0x5a, sizeof(frame));
    M11_GameView_Draw(view, frame, 320, 200);
    for (int y = 2; y < 6; ++y) {
        for (int x = 190; x < 219; ++x) {
            uint8_t expected = panel[y * 224 + x];
            if (frame[(31 + y) * 320 + x] != expected) return 0;
            if (expected != panel[(y - 2) * 224 + x]) ++shifted_differences;
        }
    }
    /* Ensure these authentic pixels distinguish y=31 from y=33. */
    return shifted_differences > 0;
}

/* Saves pack portraits; .CMP records keep bit planes (PORTRAIT.C F7251). */
static int f31_packed_matches_cmp(const uint8_t *packed, const uint8_t *planar)
{
    uint8_t converted[CSB_FMTOWNS_PORTRAIT_DATA_SIZE];
    return csb_v1_fmtowns_portrait_planar_to_packed(planar, converted) &&
        memcmp(converted, packed, sizeof(converted)) == 0;
}

static int f31_check_inventory_status_portrait(M11_GameViewState *view)
{
    CSB_V1_FmtownsStartupPortraitReceipt portraits;
    uint8_t pixels[320 * 200], portrait[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
    int owner, x, y;
    if (!view || !view->inventoryPanelActive ||
        !csb_v1_fmtowns_game_load_startup_portraits(
            &view->csbFmtownsGameHandoffReceipt, &portraits)) return 0;
    owner = view->dm1InventoryChampionOrdinal - 1;
    if (owner < 0 || owner >= view->world.party.championCount || owner >= 4 ||
        !csb_v1_fmtowns_portrait_decode_packed(portraits.source_bytes[owner],
            CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, portrait, sizeof(portrait)))
        return 0;
    memset(pixels, 0, sizeof(pixels));
    f31_draw_source_frame(view, pixels, 320, 200);
    for (y = 0; y < 29; ++y) {
        for (x = 0; x < 32; ++x) {
            uint8_t expected = portrait[y * 32 + x];
            if (pixels[y * 320 + owner * 69 + 7 + x] != expected) return 0;
        }
    }
    return 1;
}

/* F0354 copies the live M516 portrait even when it is entirely black.
 * Keep the compatibility mirror unchanged to detect a stale portrait. */
static int f31_check_native_black_inventory_portrait(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    uint8_t pixels[320 * 200], saved[CSB_V1_PORTRAIT_BYTE_COUNT];
    int owner, left, top, ok = 1;
    if (!view || !view->inventoryPanelActive || !view->csbBootProfile) return 0;
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    owner = view->dm1InventoryChampionOrdinal - 1;
    if (!profile->runtime.party_state_valid || owner < 0 ||
        owner >= profile->runtime.party_state.ChampionCount || owner >= 4 ||
        !csb_v1_media720_f0354_portrait_origin(profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size, 0, owner, &left, &top)) return 0;
    memcpy(saved, profile->runtime.party_state.Champions[owner].Portrait, sizeof(saved));
    memset(profile->runtime.party_state.Champions[owner].Portrait, 0, sizeof(saved));
    memset(pixels, 0xee, sizeof(pixels));
    f31_draw_source_frame(view, pixels, 320, 200);
    for (int y = 0; y < 29; ++y)
        for (int x = 0; x < 32; ++x)
            if (pixels[(top + y) * 320 + left + x] != 0u) ok = 0;
    memcpy(profile->runtime.party_state.Champions[owner].Portrait, saved, sizeof(saved));
    return ok;
}

/* F0354 overlays C175 with C12 hatching when invisibility is active. */
static int f31_check_invisible_inventory_portrait(M11_GameViewState *view)
{
    CSB_V1_FmtownsStartupPortraitReceipt portraits;
    CSB_V1_BootProfile *profile;
    uint8_t pixels[320 * 200], portrait[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
    unsigned int previous;
    int owner, left, top, ok = 1;
    if (!view || (!view->inventoryPanelActive && !view->candidateMirrorPanelActive) ||
        view->candidateMirrorRenameActive || !view->csbBootProfile ||
        !csb_v1_fmtowns_game_load_startup_portraits(
            &view->csbFmtownsGameHandoffReceipt, &portraits)) return 0;
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    owner = view->dm1InventoryChampionOrdinal - 1;
    if (owner < 0 || owner >= view->world.party.championCount || owner >= 4 ||
        !csb_v1_media720_f0354_portrait_origin(profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size, 0, owner, &left, &top) ||
        !csb_v1_fmtowns_portrait_decode_packed(portraits.source_bytes[owner],
            CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, portrait, sizeof(portrait)))
        return 0;
    previous = profile->runtime.csbwin_character_tail_invisible;
    profile->runtime.csbwin_character_tail_invisible = 1u;
    memset(pixels, 0, sizeof(pixels));
    f31_draw_source_frame(view, pixels, 320, 200);
    for (int y = 0; y < 29; ++y)
        for (int x = 0; x < 32; ++x) {
            uint8_t expected = (((left + x) ^ (top + y)) & 1) == 0
                ? 12u : portrait[y * 32 + x];
            if (pixels[(top + y) * 320 + left + x] != expected) ok = 0;
        }
    profile->runtime.csbwin_character_tail_invisible = previous;
    return ok;
}

/* F0288/F0622 use formation cells, not party-list indices, for C113..C116. */
/* CHAMDRAW.C F0622 fills every icon with C01 while the party is
 * invisible, then remaps C028 through DATA.C G2362. The native count must
 * win even when the host's cached magic state has not caught up. */
static int f31_check_native_icon_invisibility(M11_GameViewState *view)
{
    static const uint8_t remap[16] = {0,1,2,0,4,0,6,7,8,9,0,11,12,13,14,15};
    CSB_V1_BootProfile *profile;
    const M11_AssetSlot *strip;
    uint8_t actual[320 * 200], saved_count;
    unsigned int saved_host, saved_mask, saved_held;
    int checked = 0, bad = 0;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->runtime.party_state_valid) return 0;
    strip = M11_AssetLoader_Load(&view->assetLoader, 28u);
    if (!strip || !strip->loaded || !strip->pixels ||
        strip->width != 76u || strip->height != 14u) return 0;
    saved_count = profile->runtime.party_state.Event71CountInvisibility;
    saved_host = view->world.magic.event71CountInvisibility;
    saved_mask = view->dm1C71IconBoundMask;
    saved_held = view->csbFmtownsHeldChampionIconOrdinal;
    view->csbFmtownsHeldChampionIconOrdinal = 0;
    view->world.magic.event71CountInvisibility = 0;
    view->dm1C71IconBoundMask = 0;
    profile->runtime.party_state.Event71CountInvisibility = 1;
    f31_draw_source_frame(view, actual, 320, 200);
    for (int i = 0; i < profile->runtime.party_state.ChampionCount && i < 4; ++i) {
        const CSB_V1_Champion *c = &profile->runtime.party_state.Champions[i];
        int cell, facing, left, top;
        if (!c->CurrentHealth) continue;
        cell = (c->Cell + 4 - profile->runtime.party_dir) & 3;
        facing = (c->Direction + 4 - profile->runtime.party_dir) & 3;
        left = (cell == 1 || cell == 2) ? 301 : 281;
        top = (cell >= 2) ? 15 : 0;
        for (int y = 0; y < 14; ++y) for (int x = 0; x < 19; ++x) {
            uint8_t pixel = strip->pixels[y * 76 + 19 * facing + x];
            uint8_t expected = remap[pixel == 12u ? 1u : pixel];
            ++checked;
            if (actual[(top + y) * 320 + left + x] != expected) ++bad;
        }
    }
    profile->runtime.party_state.Event71CountInvisibility = saved_count;
    view->world.magic.event71CountInvisibility = saved_host;
    view->dm1C71IconBoundMask = saved_mask;
    view->csbFmtownsHeldChampionIconOrdinal = saved_held;
    return checked > 0 && bad == 0;
}

static int f31_check_formation_icon(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    CSB_V1_Champion saved_champion;
    const M11_AssetSlot *strip;
    uint8_t pixels[320 * 200];
    unsigned int held, bound, invisible_mask, invisibility;
    int count, direction, ok = 1, visible = 0;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->runtime.party_state_valid) return 0;
    strip = M11_AssetLoader_Load(&view->assetLoader, 28u);
    if (!strip || !strip->loaded || !strip->pixels ||
        strip->width != 76u || strip->height != 14u) return 0;
    saved_champion = profile->runtime.party_state.Champions[0];
    count = profile->runtime.party_state.ChampionCount;
    direction = profile->runtime.party_dir;
    held = view->csbFmtownsHeldChampionIconOrdinal;
    bound = view->dm1C71IconBoundMask;
    invisible_mask = view->dm1C71IconInvisibleMask;
    invisibility = profile->runtime.party_state.Event71CountInvisibility;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_dir = 0;
    profile->runtime.party_state.Champions[0].CurrentHealth = 1;
    profile->runtime.party_state.Champions[0].Cell = 2;
    profile->runtime.party_state.Champions[0].Direction = 1;
    view->csbFmtownsHeldChampionIconOrdinal = 0;
    view->dm1C71IconBoundMask = 0;
    profile->runtime.party_state.Event71CountInvisibility = 0;
    memset(pixels, 0, sizeof(pixels));
    f31_draw_source_frame(view, pixels, 320, 200);
    /* C115 is the lower-right cell. C028 frame 1 has C12 transparent. */
    for (int y = 0; y < 14; ++y)
        for (int x = 0; x < 19; ++x) {
            uint8_t c = strip->pixels[y * 76 + 19 + x];
            if (c != 12u) {
                ++visible;
                if (pixels[(15 + y) * 320 + 301 + x] != c) ok = 0;
            }
        }
    view->csbFmtownsHeldChampionIconOrdinal = 3u;
    memset(pixels, 0, sizeof(pixels));
    f31_draw_source_frame(view, pixels, 320, 200);
    for (int y = 15; y < 29; ++y)
        for (int x = 301; x < 320; ++x)
            if (pixels[y * 320 + x] != 0u) ok = 0;
    profile->runtime.party_state.Champions[0] = saved_champion;
    profile->runtime.party_state.ChampionCount = count;
    profile->runtime.party_dir = direction;
    view->csbFmtownsHeldChampionIconOrdinal = held;
    view->dm1C71IconBoundMask = bound;
    view->dm1C71IconInvisibleMask = invisible_mask;
    profile->runtime.party_state.Event71CountInvisibility = invisibility;
    return ok && visible > 0;
}

/* F0292/F0648 renders the selected champion's name and title in C553. */
static int f31_check_inventory_identity(M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    const CSB_V1_Champion *champ;
    uint8_t expected[320 * 200], actual[320 * 200];
    char name[9], title[21], identity[30];
    size_t n, t;
    int owner, x, y, vx, vy;
    unsigned char color;

    if (!view || !view->inventoryPanelActive || !view->csbBootProfile ||
        !view->originalFontAvailable) return 0;
    profile = (const CSB_V1_BootProfile *)view->csbBootProfile;
    owner = view->dm1InventoryChampionOrdinal - 1;
    if (owner < 0 || owner >= profile->runtime.party_state.ChampionCount ||
        owner >= CSB_V1_MAX_CHAMPIONS) return 0;
    champ = &profile->runtime.party_state.Champions[owner];
    if (!champ->CurrentHealth) return 0;
    memcpy(name, champ->Name, 8u);
    memcpy(title, champ->Title, 20u);
    name[8] = title[20] = '\0';
    n = strlen(name);
    t = strlen(title);
    while (n && name[n - 1] == ' ') name[--n] = '\0';
    while (t && title[t - 1] == ' ') title[--t] = '\0';
    if (!n) return 0;
    snprintf(identity, sizeof(identity), "%s%s%s", name,
        title[0] != ',' && title[0] != ';' && title[0] != '-' ? " " : "",
        title);
    if (!csb_v1_media720_f0292_identity_origin(profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size, 0, strlen(identity), &x, &y))
        return 0;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    x += vx;
    y += vy;
    if (x < vx || y < vy || x + (int)strlen(identity) * 6 > vx + 224 ||
        y + 6 > vy + 136) return 0;
    color = owner == profile->runtime.party_state.LeaderIndex ? 9u : 13u;
    memset(expected, 12, sizeof(expected));
    memset(actual, 0, sizeof(actual));
    for (size_t i = 0; identity[i]; ++i)
        (void)M11_Font_DrawChar(&view->originalFont, expected, 320, 200,
            x + (int)i * 6, y, (unsigned char)identity[i], color, 12, 1);
    f31_draw_source_frame(view, actual, 320, 200);
    for (int row = y; row < y + 6; ++row)
        if (memcmp(expected + row * 320 + x, actual + row * 320 + x,
                   strlen(identity) * 6u) != 0) return 0;
    return 1;
}

/* Original C696 C554 is type 4 at (104,132), C555 is
 * type 3 at (218,132), in both F31 editions. F0648 uses
 * M653's six-pixel cells and F0644's six rows ending at 132. */
/* CHAMDRAW.C F0292 blits C033/C034 with C12 transparent
 * at the C545/C546 border, one pixel outside the 16x16 controls. */
/* CHAMDRAW.C F0291:652-668 uses C12 transparency for C033/C034.
 * Compare the outer border of a live status hand, outside its object icon. */
/* PANEL.C F0355:2365-2373 hatches C009 on inventory entry.
 * Compare the final raster to the original C013 and F0697 checker. */
static int f31_check_inventory_movement_hatch(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t actual[320 * 200], source[96 * 45];
    uint8_t *graphics;
    size_t size = 0;
    int jp, top, height, stride, offset, bad = 0;
    if (!view || !view->inventoryPanelActive ||
        !(profile = (CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    jp = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
    top = jp ? 159 : 124;
    height = jp ? 41 : 45;
    stride = jp ? 96 : 87;
    offset = jp ? 9 : 0;
    graphics = load_profile_graphics(profile, &size);
    memset(&receipt, 0, sizeof(receipt));
    if (!graphics || !csb_v1_fmtowns_graphics_decode_item(graphics, size, 13,
            source, sizeof(source), &receipt) || !receipt.valid ||
        receipt.width != stride || receipt.height != height) {
        free(graphics);
        return 0;
    }
    f31_draw_source_frame(view, actual, 320, 200);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < 87; ++x) {
            uint8_t expected = (((233 + x) ^ (top + y)) & 1) == 0
                ? 0u : source[y * stride + x + offset];
            if (actual[(top + y) * 320 + 233 + x] != expected) ++bad;
        }
    free(graphics);
    return bad == 0;
}

/* OBJECT.C F0618/F0619: C211/C212 in C696 are type 1 at (4,10) and (24,10)
 * of the status box. The icon goes there, the frame one pixel outside. */
static int f31_status_hand_frame_rect(int champion, int hand,
                                      DM1_V1_ChampionStatusRectPc34 *rect)
{
    rect->x = 69 * champion + (hand ? 24 : 4) - 1;
    rect->y = 10 - 1;
    rect->w = rect->h = 18;
    return champion >= 0 && champion < 4;
}

static int f31_check_status_hand_frame(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    const M11_AssetSlot *frame;
    DM1_V1_ChampionStatusRectPc34 rect;
    uint8_t actual[320 * 200];
    int owner = -1, graphic, checked = 0, saved_inventory;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->runtime.party_state_valid) return 0;
    for (int i = 0; i < profile->runtime.party_state.ChampionCount && i < 4; ++i)
        if (profile->runtime.party_state.Champions[i].CurrentHealth) {
            owner = i;
            break;
        }
    if (owner < 0 ||
        !f31_status_hand_frame_rect(owner, 0, &rect) ||
        rect.x < 0 || rect.y < 0 || rect.x + 18 > 320 || rect.y + 18 > 200)
        return 0;
    graphic = (profile->runtime.party_state.Champions[owner].Wounds & 1u) ? 34 : 33;
    frame = M11_AssetLoader_Load(&view->assetLoader, (unsigned int)graphic);
    if (!frame || !frame->loaded || !frame->pixels ||
        frame->width != 18 || frame->height != 18) return 0;
    saved_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    f31_draw_source_frame(view, actual, 320, 200);
    view->inventoryPanelActive = saved_inventory;
    for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x) {
        uint8_t pixel;
        if (x != 0 && x != 17 && y != 0 && y != 17) continue;
        pixel = frame->pixels[y * 18 + x];
        if (pixel == 12) continue;
        ++checked;
        if (actual[(rect.y + y) * 320 + rect.x + x] != pixel) return 0;
    }
    return checked > 0;
}

/* F0291:540-547 skips the candidate's non-inventory status frames.
 * A zero candidate retains the normal source frame. */
static int f31_check_candidate_status_frame(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    const M11_AssetSlot *frame;
    DM1_V1_ChampionStatusRectPc34 rect;
    uint8_t normal[320 * 200], candidate[320 * 200];
    int owner = -1, saved_candidate, saved_inventory, changed = 0, ok = 1;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->runtime.party_state_valid) return 0;
    for (int i = 0; i < profile->runtime.party_state.ChampionCount && i < 4; ++i)
        if (profile->runtime.party_state.Champions[i].CurrentHealth) {
            owner = i;
            break;
        }
    if (owner < 0 ||
        !f31_status_hand_frame_rect(owner, 0, &rect) ||
        rect.x < 0 || rect.y < 0 || rect.x + 18 > 320 || rect.y + 18 > 200)
        return 0;
    frame = M11_AssetLoader_Load(&view->assetLoader,
        (profile->runtime.party_state.Champions[owner].Wounds & 1u) ? 34u : 33u);
    if (!frame || !frame->loaded || !frame->pixels ||
        frame->width != 18 || frame->height != 18) return 0;
    saved_candidate = profile->runtime.candidate_champion_ordinal;
    saved_inventory = view->inventoryPanelActive;
    view->inventoryPanelActive = 0;
    profile->runtime.candidate_champion_ordinal = 0;
    f31_draw_source_frame(view, normal, 320, 200);
    profile->runtime.candidate_champion_ordinal = owner + 1;
    f31_draw_source_frame(view, candidate, 320, 200);
    profile->runtime.candidate_champion_ordinal = saved_candidate;
    view->inventoryPanelActive = saved_inventory;
    for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x) {
        size_t pos = (size_t)(rect.y + y) * 320u + (size_t)(rect.x + x);
        uint8_t pixel = frame->pixels[y * 18 + x];
        if ((x != 0 && x != 17 && y != 0 && y != 17) || pixel == 12) continue;
        if (normal[pos] != pixel) ok = 0;
        if (normal[pos] != candidate[pos]) ++changed;
    }
    return ok && changed > 0;
}

/* F0291:648-651 selects C035 for the live G0506 action hand,
 * including wounded hands and hands containing an object. The host action
 * ordinal may lag the runtime receipt. Check the source-owned border pixels. */
static int f31_check_acting_status_hand(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    DM1_V1_ChampionStatusRectPc34 rect;
    unsigned char actual[320 * 200];
    unsigned int saved_host;
    int saved_actor, saved_inventory, owner = -1, ok = 1;
    if (!view || !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->runtime.party_state_valid) return 0;
    for (int i = 0; i < profile->runtime.party_state.ChampionCount && i < 4; ++i)
        if (profile->runtime.party_state.Champions[i].CurrentHealth) {
            owner = i;
            break;
        }
    if (owner < 0 ||
        !f31_status_hand_frame_rect(owner, 1, &rect) ||
        rect.x < 0 || rect.y < 0 || rect.x + 18 > 320 || rect.y + 18 > 200)
        return 0;
    saved_host = view->actingChampionOrdinal;
    saved_actor = profile->runtime.acting_champion_ordinal;
    saved_inventory = view->inventoryPanelActive;
    view->actingChampionOrdinal = 0;
    view->inventoryPanelActive = 0;
    for (int acting = 0; acting <= 1 && ok; ++acting) {
        const M11_AssetSlot *frame;
        int checked = 0;
        int graphic = acting ? 35 :
            ((profile->runtime.party_state.Champions[owner].Wounds & 2u) ? 34 : 33);
        profile->runtime.acting_champion_ordinal = acting ? owner + 1 : 0;
        f31_draw_source_frame(view, actual, 320, 200);
        frame = M11_AssetLoader_Load(&view->assetLoader, (unsigned int)graphic);
        if (!frame || !frame->loaded || !frame->pixels ||
            frame->width != 18 || frame->height != 18) { ok = 0; break; }
        for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x) {
            uint8_t pixel;
            if (x != 0 && x != 17 && y != 0 && y != 17) continue;
            pixel = frame->pixels[y * 18 + x];
            if (pixel == 12) continue;
            ++checked;
            if (actual[(rect.y + y) * 320 + rect.x + x] != pixel) ok = 0;
        }
        if (!checked) ok = 0;
    }
    view->actingChampionOrdinal = saved_host;
    view->inventoryPanelActive = saved_inventory;
    profile->runtime.acting_champion_ordinal = saved_actor;
    return ok;
}

static int f31_check_inventory_face_borders(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    CSB_V1_Champion *champ;
    CSB_V1_F31InventorySlotRectangle face[2];
    uint8_t actual[320 * 200];
    uint16_t stats[CSB_V1_STAT_COUNT][3];
    int16_t food, water;
    uint8_t poison;
    int owner, vx, vy, ok = 1;
    if (!view || !view->inventoryPanelActive || !view->csbBootProfile) return 0;
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    owner = view->dm1InventoryChampionOrdinal - 1;
    if (owner < 0 || owner >= profile->runtime.party_state.ChampionCount ||
        owner >= CSB_V1_MAX_CHAMPIONS ||
        !csb_v1_media720_f0635_f31_face_rectangles(profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size, 0, face)) return 0;
    champ = &profile->runtime.party_state.Champions[owner];
    food = champ->Food; water = champ->Water; poison = champ->PoisonEventCount;
    memcpy(stats, champ->Statistics, sizeof(stats));
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    champ->Food = champ->Water = 0; champ->PoisonEventCount = 0;
    for (int i = CSB_V1_STAT_STR; i <= CSB_V1_STAT_ANTIFIRE; ++i)
        champ->Statistics[i][CSB_V1_STAT_CUR] = champ->Statistics[i][CSB_V1_STAT_MAX];
    for (int wounded = 0; wounded < 2 && ok; ++wounded) {
        const M11_AssetSlot *border;
        int visible = 0;
        if (wounded) {
            champ->Food = -1;
            champ->Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_MAX] = 1;
            champ->Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_CUR] = 0;
        }
        f31_draw_source_frame(view, actual, 320, 200);
        border = M11_AssetLoader_Load(&view->assetLoader, wounded ? 34u : 33u);
        if (!border || !border->loaded || !border->pixels ||
            border->width != 18 || border->height != 18) { ok = 0; break; }
        for (int i = 0; i < 2; ++i) {
            int left = vx + face[i].x - 1, top = vy + face[i].y - 1;
            if (left < 0 || top < 0 || left + 18 > 320 || top + 18 > 200) {
                ok = 0; break;
            }
            for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x) {
                uint8_t pixel;
                if (x != 0 && x != 17 && y != 0 && y != 17) continue;
                pixel = border->pixels[y * 18 + x];
                if (pixel == 12) continue;
                ++visible;
                if (actual[(top + y) * 320 + left + x] != pixel) ok = 0;
            }
        }
        if (!visible) ok = 0;
    }
    champ->Food = food; champ->Water = water; champ->PoisonEventCount = poison;
    memcpy(champ->Statistics, stats, sizeof(stats));
    return ok;
}

static int f31_check_inventory_load(M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    const CSB_V1_Champion *champ;
    uint8_t expected[320 * 200], actual[320 * 200];
    char value[40], current[16], maximum_text[16];
    unsigned int maximum;
    int owner, vx, vy, x, y, color, english, label_x = 0, label_y = 0;
    if (!view || !view->inventoryPanelActive || !view->csbBootProfile) return 0;
    profile = (const CSB_V1_BootProfile *)view->csbBootProfile;
    owner = view->dm1InventoryChampionOrdinal - 1;
    if (owner < 0 || owner >= profile->runtime.party_state.ChampionCount ||
        owner >= CSB_V1_MAX_CHAMPIONS) return 0;
    champ = &profile->runtime.party_state.Champions[owner];
    maximum = csb_v1_runtime_champion_maximum_load_pc34_compat(&profile->runtime, owner);
    if (!CSB_ChampionPanel_FormatIntegerF0288(champ->Load / 10, 1, 3,
            current, sizeof(current)) ||
        !CSB_ChampionPanel_FormatIntegerF0288((int)((maximum + 5u) / 10u),
            1, 3, maximum_text, sizeof(maximum_text))) return 0;
    snprintf(value, sizeof(value), "%s.%d/%s KG", current, champ->Load % 10, maximum_text);
    color = (unsigned)champ->Load > maximum ? 8 :
        (unsigned)champ->Load * 8u > maximum * 5u ? 11 : 13;
    english = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    if (!csb_v1_media720_f0648_text_origin(profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size, 0, 555, strlen(value), &x, &y) ||
        (english && !csb_v1_media720_f0648_text_origin(profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size, 0, 554, 5u, &label_x, &label_y))) return 0;
    x += vx; y += vy; label_x += vx; label_y += vy;
    memset(expected, 12, sizeof(expected));
    memset(actual, 0, sizeof(actual));
    for (size_t i = 0; value[i]; ++i)
        (void)M11_Font_DrawChar(&view->originalFont, expected, 320, 200,
            x + (int)i * 6, y, (unsigned char)value[i], color, 12, 1);
    if (english) for (int i = 0; i < 5; ++i)
        (void)M11_Font_DrawChar(&view->originalFont, expected, 320, 200,
            label_x + i * 6, label_y, (unsigned char)"LOAD "[i], color, 12, 1);
    f31_draw_source_frame(view, actual, 320, 200);
    for (int row = y; row < y + 6; ++row) {
        if (memcmp(expected + row * 320 + x, actual + row * 320 + x,
                   strlen(value) * 6u)) return 0;
    }
    if (english) for (int row = label_y; row < label_y + 6; ++row)
        if (memcmp(expected + row * 320 + label_x,
                   actual + row * 320 + label_x, 30u)) return 0;
    return 1;
}

static size_t f31_nonblack_champion_row_pixels(const uint8_t *framebuffer)
{
    static const int status_left[] = {0, 69, 138, 207};
    size_t count = 0u;
    int slot, x, y;

    if (!framebuffer) return 0u;
    for (slot = 0; slot < 4; ++slot) {
        for (y = 0; y < 29; ++y) {
            for (x = status_left[slot]; x < status_left[slot] + 67; ++x) {
                if (framebuffer[(size_t)y * 320u + (size_t)x] != 0u) ++count;
            }
        }
    }
    for (y = 0; y < 29; ++y) {
        for (x = 281; x < 320; ++x) {
            if (framebuffer[(size_t)y * 320u + (size_t)x] != 0u) ++count;
        }
    }
    return count;
}

static int f31_has_native_runtime_group_sprite(const M11_GameViewState *view)
{
    int object_sprite_count;
    int object_icon_count;
    int object_marker_count;
    int group_sprite_count;
    int group_marker_count;
    int projectile_sprite_count;
    int projectile_material_count;
    int projectile_marker_count;
    int explosion_sprite_count;
    int explosion_marker_count;

    return M11_GameView_ProbeCsbRuntimeOverlayDrawStats(
               view,
               &object_sprite_count, &object_icon_count,
               &object_marker_count, &group_sprite_count,
               &group_marker_count, &projectile_sprite_count,
               &projectile_material_count, &projectile_marker_count,
               &explosion_sprite_count, &explosion_marker_count) &&
           group_sprite_count > 0 && group_marker_count == 0 &&
           object_marker_count == 0 && projectile_marker_count == 0 &&
           explosion_marker_count == 0;
}

static int f31_visible_group_sprite_matches_img2(const M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    CSB_V1_ViewportRuntimeThingOverlay overlays[80];
    size_t overlay_count;
    size_t overlay_index;

    if (!view || !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile) ||
        !profile->graphics_path[0]) return 0;
    overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
        &profile->runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
    if (overlay_count > sizeof(overlays) / sizeof(overlays[0])) return 0;
    for (overlay_index = 0u; overlay_index < overlay_count; ++overlay_index) {
        const CSB_V1_ViewportRuntimeThingOverlay *overlay =
            &overlays[overlay_index];
        const CSB_V1_ViewportRuntimeGroupOverlayPlacement *placement;
        const M11_AssetSlot *asset;
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        uint8_t *graphics;
        uint8_t *expected;
        size_t graphics_size = 0u;
        unsigned int graphic;
        int mirrored = 0;
        int matches;

        /* C004's source collision leaves the party at (22,18), then C002
         * faces the west Prison group at (21,18). Do not let a different
         * visible group satisfy this exact retail-state regression. */
        if (overlay->kind != CSB_V1_VIEWPORT_RUNTIME_OVERLAY_GROUP ||
            overlay->map_x != 21 || overlay->map_y != 18) continue;
        placement = &overlay->group_placement;
        graphic = dm1_creature_sprite_for_view(
            placement->sprite_creature_type, placement->depth_index,
            placement->sprite_direction, profile->runtime.party_dir, 0,
            &mirrored);
        if (graphic == 0u) continue;
        asset = M11_AssetLoader_Load((M11_AssetLoader *)&view->assetLoader,
                                     graphic);
        graphics = load_profile_graphics(profile, &graphics_size);
        expected = (uint8_t *)malloc(640u * 400u);
        memset(&receipt, 0, sizeof(receipt));
        matches = asset && asset->loaded && asset->pixels && graphics &&
            expected && csb_v1_fmtowns_graphics_decode_item(
                graphics, graphics_size, graphic, expected, 640u * 400u,
                &receipt) && receipt.valid && receipt.is_image &&
            asset->width == receipt.width && asset->height == receipt.height &&
            memcmp(asset->pixels, expected, receipt.pixel_count) == 0;
        free(expected);
        free(graphics);
        if (matches) return 1;
    }
    return 0;
}

static uint32_t f31_advance_random_words(uint32_t state, unsigned int count)
{
    while (count-- != 0u)
        state = state * UINT32_C(0xbb40e62d) + UINT32_C(11);
    return state;
}

static int write_damaged_file(const char *path)
{
    static const unsigned char damaged[] = { 'b', 'a', 'd' };
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) return 0;
    ok = fwrite(damaged, 1u, sizeof(damaged), file) == sizeof(damaged);
    return fclose(file) == 0 && ok;
}

/* This mutates only a private temporary copy of the supplied original save,
 * after F0435 has admitted it. It proves receipt binding; it is not game
 * data manufactured for the test. */
static int flip_file_byte(const char *path, long offset)
{
    FILE *file;
    int value;

    if (!path || offset < 0) return 0;
    file = fopen(path, "r+b");
    if (!file) return 0;
    if (fseek(file, offset, SEEK_SET) != 0 ||
        (value = fgetc(file)) == EOF || fseek(file, offset, SEEK_SET) != 0 ||
        fputc(value ^ 0x01, file) == EOF) {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

/* The wait box goes away by itself after half a second. */
static int wait_box_passes(M11_GameViewState *view,
                           CSB_V1_FmtownsUtilityMessage message)
{
    int shown = view->csbFmtownsUtilitySaveDialogActive == 11 &&
                view->csbFmtownsUtilityMessage == message;
    (void)M11_GameView_TickSessionTimerMs(view, 450u);
    shown = shown && view->csbFmtownsUtilitySaveDialogActive == 11;
    (void)M11_GameView_TickSessionTimerMs(view, 100u);
    return shown && !view->csbFmtownsUtilitySaveDialogActive;
}

/* LOAD CHAMPIONS, GAME, CHAOS STRIKES BACK in the English editor. */
static M11_GameInputResult load_game_in_editor(M11_GameViewState *view)
{
    M11_GameInputResult result;
    strcpy(view->lastOutcome, "");
    (void)M11_GameView_HandlePointerButton(
        view, 50, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)M11_GameView_HandlePointerButton(
        view, 112, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)M11_GameView_TickSessionTimerMs(view, 84u);
    (void)M11_GameView_AdvanceIdleTick(view);
    result = M11_GameView_HandlePointerButton(
        view, 160, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
    for (int i = 0; i < 200 && (view->csbFmtownsUtilityCsbDialogStage ||
                                view->csbFmtownsUtilityGameSourceDialogActive); ++i) {
        (void)M11_GameView_TickSessionTimerMs(view, 20u);
        (void)M11_GameView_AdvanceIdleTick(view);
    }
    return result;
}

static int messages_bind(const CSB_V1_FmtownsUtilityHandoffReceipt *handoff)
{
    CSB_V1_FmtownsUtilityLoadStatusReceipt status;
    int message;
    for (message = 0; message < CSB_V1_FMTOWNS_UTILITY_MESSAGE_COUNT; ++message)
        if (!csb_v1_fmtowns_utility_message_open(
                handoff, (CSB_V1_FmtownsUtilityMessage)message, &status) ||
            !status.valid || !status.damaged[0]) return 0;
    return !csb_v1_fmtowns_utility_message_open(
        handoff, CSB_V1_FMTOWNS_UTILITY_MESSAGE_COUNT, &status);
}

static int test_set_env(const char *name, const char *value)
{
#ifdef _WIN32
    return _putenv_s(name, value ? value : "") == 0;
#else
    if (value) return setenv(name, value, 1) == 0;
    return unsetenv(name) == 0;
#endif
}

/* F0349 paints the entire C205/C206 icon into the C696 C545 box.
 * Compare the native C048 pixels, including color zero, at the actual
 * language-specific viewport origin rather than assuming PC coordinates. */
static void check_f31_food_mouth_pixels(M11_GameViewState *view,
                                        const unsigned char *frame, int icon)
{
    const CSB_V1_BootProfile *bp = (const CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_F31InventorySlotRectangle face[2] = {{0}};
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    unsigned char atlas[256 * 32];
    int vx, vy, wrong = 0;
    if (!bp || (icon != 205 && icon != 206)) return;
    CHECK(csb_v1_media720_f0635_f31_face_rectangles(
              bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face) &&
              face[0].width == 16 && face[0].height == 16,
          "F31 F0349 C545 original mouth box");
    if (face[0].width != 16 || face[0].height != 16) return;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
              bp->fmtowns_graphics_size, 48u, atlas, sizeof(atlas), &receipt) &&
              receipt.valid && receipt.width == 256 && receipt.height == 32,
          "F31 F0349 C048 original mouth atlas");
    if (!receipt.valid || receipt.width != 256 || receipt.height != 32) return;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    if (vx + face[0].x < 0 || vy + face[0].y < 0 ||
        vx + face[0].x + 16 > 320 || vy + face[0].y + 16 > 200) {
        CHECK(0, "F31 F0349 mouth rectangle lies inside the screen");
        return;
    }
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const int sx = (icon & 15) * 16 + x;
            const int sy = ((icon & 31) >> 4) * 16 + y;
            const int dx = vx + face[0].x + x, dy = vy + face[0].y + y;
            if ((frame[dy * 320 + dx] & 15) != atlas[sy * 256 + sx])
                ++wrong;
        }
    CHECK(wrong == 0, "F31 F0349 presents every original C205/C206 mouth pixel");
}

/* F0386 tests the native action-disable bit when hatching a living
 * champion's C089 cell. A stale host timer must neither hide nor add it. */
static void check_f31_action_hatch_source(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = (CSB_V1_BootProfile *)view->csbBootProfile;
    unsigned char plain[320 * 200], hatched[320 * 200], stale[320 * 200];
    int slot, x0, y0, h, wrong = 0, changed = 0;
    uint16_t attributes;
    unsigned char ticks;
    if (!bp || !bp->runtime.party_state_valid || view->inventoryPanelActive ||
        view->actingChampionOrdinal || view->resting ||
        view->candidateMirrorPanelActive || view->candidateMirrorOrdinal > 0) return;
    for (slot = 0; slot < bp->runtime.party_state.ChampionCount && slot < 4; ++slot) {
        const CSB_V1_Champion *c = &bp->runtime.party_state.Champions[slot];
        if (c->CurrentHealth && !(c->Attributes & 0x0008u)) break;
    }
    CHECK(slot < bp->runtime.party_state.ChampionCount && slot < 4,
          "F31 hatch oracle has a living original champion");
    if (slot >= bp->runtime.party_state.ChampionCount || slot >= 4) return;
    attributes = bp->runtime.party_state.Champions[slot].Attributes;
    ticks = view->actionDisabledTicks[slot];
    view->actionDisabledTicks[slot] = 0;
    f31_draw_source_frame(view, plain, 320, 200);
    bp->runtime.party_state.Champions[slot].Attributes = attributes | 0x0008u;
    f31_draw_source_frame(view, hatched, 320, 200);
    bp->runtime.party_state.Champions[slot].Attributes = attributes;
    view->actionDisabledTicks[slot] = 1;
    f31_draw_source_frame(view, stale, 320, 200);
    view->actionDisabledTicks[slot] = ticks;
    x0 = 233 + slot * 22;
    y0 = bp->variant_id == CSB_V1_VARIANT_FMTOWNS_JA ? 94 : 86;
    h = bp->variant_id == CSB_V1_VARIANT_FMTOWNS_JA ? 62 : 35;
    for (int y = y0; y < y0 + h; ++y)
        for (int x = x0; x < x0 + 20; ++x) {
            const int pos = y * 320 + x;
            const unsigned char expected = ((x ^ y) & 1) ? plain[pos] : 0u;
            if (hatched[pos] != expected || stale[pos] != plain[pos]) ++wrong;
            if (hatched[pos] != plain[pos]) ++changed;
        }
    CHECK(changed > 0 && wrong == 0,
          "F31 F0386 hatch follows native attributes rather than a stale host timer");
}

/* F0342's F0303 priest gate prefixes a native M653 symbol for potions,
 * except C163 water flasks. Check the visible C506 glyphs after F0335's
 * overlapping text, using an original potion record and restoring all edits. */
static void check_f31_english_potion_description(M11_GameViewState *view)
{
    static const int powers[] = {0, 39, 40, 255};
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_RuntimeProfile *runtime = bp ? &bp->runtime : NULL;
    CSB_V1_Champion *champ;
    CSB_V1_Champion saved;
    CSB_V1_F31InventorySlotRectangle face[2];
    uint16_t potion, water;
    uint8_t *record;
    int owner, vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    owner = view->dm1InventoryChampionOrdinal ? view->dm1InventoryChampionOrdinal - 1 :
        view->world.party.activeChampionIndex;
    if (!runtime->party_state_valid || owner < 0 ||
        owner >= runtime->party_state.ChampionCount ||
        !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 potion description resolves native inventory owner");
        return;
    }
    potion = f31_find_original_mana_potion(runtime, NULL);
    water = f31_find_original_water_potion(runtime);
    CHECK(potion != THING_NONE && water != THING_NONE,
          "F31 original dungeon contains mana and water flasks");
    if (potion == THING_NONE || water == THING_NONE) return;
    record = (uint8_t *)csb_v1_dungeon_get_thing_record(
        runtime->dungeon_handle, potion, NULL, NULL, NULL);
    if (!record) return;
    champ = &runtime->party_state.Champions[owner];
    saved = *champ;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    {
        const uint8_t original_power = record[2];
        unsigned char frame[320 * 200];
        for (int test = 0; test < 6; ++test) {
            const int high = test != 0;
            const uint16_t thing = test == 5 ? water : potion;
            const int power = test < 5 ? powers[test ? test - 1 : 0] : 0;
            int icon, skill, wrong = 0, count = 0;
            char expected_name[64];
            champ->SkillExperienceValid = 1;
            champ->SkillExperience[2] = high ? 4000u : 0u;
            champ->SkillTemporaryExperience[2] = 0;
            skill = csb_v1_runtime_get_champion_skill_level(runtime, owner, 2);
            CHECK(high ? skill > 1 : skill <= 1,
                  "F31 potion fixture establishes the native priest threshold");
            record[2] = (uint8_t)power;
            icon = csb_v1_runtime_object_icon_index(runtime, thing);
            if (icon < 0 || icon >= CSB_V1_OBJECT_NAME_COUNT ||
                !runtime->object_name_table_valid) {
                CHECK(0, "F31 potion fixture resolves the native C199 name");
                break;
            }
            if (high && icon != 163)
                snprintf(expected_name, sizeof(expected_name), "%c %s",
                         (char)('_' + power / 40), runtime->object_names[icon]);
            else
                snprintf(expected_name, sizeof(expected_name), "%s", runtime->object_names[icon]);
            CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
                  "F31 potion fixture sets the native leader hand");
            CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                      vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                      view->v1ObjectDescriptionThing == thing,
                  "F31 C071 inspects the actual potion");
            memset(frame, 0, sizeof(frame));
            f31_draw_source_frame(view, frame, 320, 200);
            /* F0648 resolves C506 with height 5, then F0644 starts
             * the six-row raster at its bottom minus 4. F31E C506
             * starts at (134,65) in the native viewport. */
            for (int c = 0; expected_name[c] && c < 18; ++c)
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        int expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)expected_name[c] * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                        ++count;
                        if (frame[(vy + 65 + row) * 320 + vx + 134 + 6*c + col] !=
                            expected) ++wrong;
                    }
            CHECK(count > 0 && wrong == 0,
                  "F31 F0342 renders the native potion power symbol and water exception");
            (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
                vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
            DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
        }
        record[2] = original_power;
    }
    *champ = saved;
}

/* F0342/F0336/F0335: inspect a real weapon with each source flag.
 * The record is restored after each test and no game data is written. */
static void check_f31_english_equipment_description(M11_GameViewState *view, int type)
{
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_DungeonData *d;
    CSB_V1_F31InventorySlotRectangle face[2];
    uint16_t thing = THING_NONE;
    uint8_t *record = NULL;
    int icon = -1, vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    d = bp->runtime.dungeon_handle;
    if (!d || !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 weapon fixture resolves native dungeon and eye");
        return;
    }
    for (int i = 0; i < d->thing_type_counts[type]; ++i) {
        uint16_t candidate = (uint16_t)((type << 10) | i);
        int n = 0, candidate_icon = csb_v1_runtime_object_icon_index(&bp->runtime, candidate);
        const uint8_t *r = csb_v1_dungeon_get_thing_record(d, candidate, NULL, NULL, &n);
        if (!r || n < 4 || candidate_icon < (type == THING_TYPE_WEAPON ? 8 : 0) ||
            candidate_icon >= CSB_V1_OBJECT_NAME_COUNT ||
            !bp->runtime.object_names[candidate_icon][0] ||
            strlen(bp->runtime.object_names[candidate_icon]) > 18u) continue;
        thing = candidate; icon = candidate_icon; record = (uint8_t *)r; break;
    }
    CHECK(thing != THING_NONE && record, "F31 weapon fixture finds a native weapon");
    if (!record) return;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    {
        const uint8_t lo = record[2], hi = record[3];
        const char *name = bp->runtime.object_names[icon];
        static const char *const labels[4] = {
            "", "(POISONED)", "(BROKEN)", "(CURSED)"
        };
        static const unsigned flags[4] = {0, 0x0200, 0x4000, 0x0100};
        unsigned char frame[320 * 200];
        CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
              "F31 weapon fixture sets the native leader hand");
        for (int t = 0; t < 5; ++t) {
            if (type == THING_TYPE_ARMOUR && t == 1) continue;
            unsigned f = ((unsigned)lo | ((unsigned)hi << 8)) &
                ~(type == THING_TYPE_ARMOUR ? 0x2100u : 0x4300u);
            char weight[32];
            int pixels = 0, wrong = 0;
            f |= t == 4 ? (type == THING_TYPE_ARMOUR ? 0x2100u : 0x4300u) :
                (type == THING_TYPE_ARMOUR && t == 2 ? 0x2000u : flags[t]);
            record[2] = (uint8_t)f; record[3] = (uint8_t)(f >> 8);
            CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                      vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                      view->v1ObjectDescriptionThing == thing,
                  "F31 C071 inspects the native weapon");
            memset(frame, 0, sizeof(frame));
            f31_draw_source_frame(view, frame, 320, 200);
            snprintf(weight, sizeof(weight), "WEIGHS %d.%d KG.",
                csb_v1_runtime_get_object_weight_pc34_compat(&bp->runtime, thing) / 10,
                csb_v1_runtime_get_object_weight_pc34_compat(&bp->runtime, thing) % 10);
            for (int line = 0; line < 3; ++line) {
                const char *str = t == 4 ?
                    (line == 0 ? (type == THING_TYPE_ARMOUR ? "(BROKEN AND" : "(POISONED, BROKEN") :
                     line == 1 ? (type == THING_TYPE_ARMOUR ? "CURSED)" : "AND CURSED)") : weight) :
                    (line == 0 ? name : line == 1 ? labels[t] : weight);
                int x = t == 4 || line != 0 ? 108 : 134;
                /* F0342 sets G0422 to viewport baseline 87 before
                 * F0335 prints attributes and weight. F0644 starts four
                 * pixels above that baseline. */
                int y = t == 4 ? 83 + 7 * line :
                    (line == 0 ? 66 : line == 1 ? 83 : 83 + (t ? 7 : 0));
                for (int c = 0; str[c]; ++c)
                    for (int row = 2; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            int expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)str[c] * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                            ++pixels;
                            if (frame[(vy + y + row) * 320 + vx + x + 6*c + col] != expected)
                                ++wrong;
                        }
            }
            CHECK(pixels > 0 && !wrong,
                  "F31 F0342 weapon name, attributes and weight use native pixels");
            (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
                vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        }
        record[2] = lo; record[3] = hi;
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    }
}

/* PANEL.C F0342:1159-1162 prefixes champion bones with the
 * champion selected by JUNK.ChargeCount, not the inventory owner. */
static void check_f31_english_champion_bones(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_F31InventorySlotRectangle face[2];
    CSB_V1_DungeonData *d;
    uint16_t thing = THING_NONE;
    uint8_t *record = NULL;
    int index = -1, vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    d = bp->runtime.dungeon_handle;
    if (!d || !bp->runtime.party_state_valid ||
        !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 bones fixture resolves native party and eye");
        return;
    }
    for (int i = 0; i < bp->runtime.party_state.ChampionCount &&
                    i < CSB_V1_MAX_CHAMPIONS; ++i)
        if (bp->runtime.party_state.Champions[i].Name[0]) index = i;
    for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
        uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
        int size = 0;
        const uint8_t *r = csb_v1_dungeon_get_thing_record(d, candidate, NULL, NULL, &size);
        if (r && size >= 4) {
            thing = candidate; record = (uint8_t *)r; break;
        }
    }
    /* The original startup dungeon contains no champion bones. Use a
     * native junk record as a controlled bones fixture and restore it. */
    CHECK(index >= 0 && record, "F31 dungeon supplies a native junk record");
    if (index < 0 || !record) return;
    {
        unsigned char frame[320 * 200];
        const uint8_t lo = record[2], hi = record[3];
        char name[64];
        int wrong = 0, pixels = 0;
        snprintf(name, sizeof(name), "%.*s %s", CHAMPION_NAME_LENGTH,
                 bp->runtime.party_state.Champions[index].Name,
                 bp->runtime.object_names[147]);
        CHECK(strlen(name) <= 18u, "F31 bones name fits the native C506 zone");
        if (strlen(name) > 18u) return;
        record[2] = (uint8_t)((lo & 0x80u) | 5u);
        record[3] = (uint8_t)((hi & 0x3fu) | ((unsigned)index << 6));
        csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
        CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
              "F31 bones fixture sets native hand");
        CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                  vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                  view->v1ObjectDescriptionThing == thing,
              "F31 C071 inspects controlled champion bones");
        memset(frame, 0, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        for (int c = 0; name[c]; ++c)
            for (int row = 2; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                    int expected = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)name[c] * M11_FONT_CHAR_CELL_WIDTH +
                        M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                    ++pixels;
                    if (frame[(vy + 66 + row) * 320 + vx + 134 + 6*c + col] != expected)
                        ++wrong;
                }
        CHECK(pixels > 0 && !wrong, "F31 F0342 prefixes bones with the source champion name");
        (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
            vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        record[2] = lo;
        record[3] = hi;
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    }
}

/* F0342 ordinary junk uses C506 for the source name and F0335
 * for weight. Compasses, waterskins, bones and food have other lines. */
static void check_f31_english_plain_junk(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_F31InventorySlotRectangle face[2];
    CSB_V1_DungeonData *d;
    uint16_t thing = THING_NONE;
    int icon = -1, vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    d = bp->runtime.dungeon_handle;
    if (!d || !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 plain junk resolves native dungeon and eye");
        return;
    }
    for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
        uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
        int size = 0, k = csb_v1_runtime_object_icon_index(&bp->runtime, candidate);
        const uint8_t *r = csb_v1_dungeon_get_thing_record(d, candidate, NULL, NULL, &size);
        if (!r || size < 4 || k < 4 || (k >= 8 && k <= 9) ||
            k == 147 || k >= CSB_V1_OBJECT_NAME_COUNT ||
            (csb_v1_runtime_object_allowed_slots(&bp->runtime, candidate) & 1u) ||
            !bp->runtime.object_names[k][0] ||
            strlen(bp->runtime.object_names[k]) > 18u) continue;
        thing = candidate; icon = k; break;
    }
    CHECK(thing != THING_NONE, "F31 original dungeon contains ordinary junk");
    if (thing == THING_NONE) return;
    {
        unsigned char frame[320 * 200];
        const char *name = bp->runtime.object_names[icon];
        int weight = csb_v1_runtime_get_object_weight_pc34_compat(&bp->runtime, thing);
        char text[32];
        int wrong = 0, pixels = 0;
        snprintf(text, sizeof(text), "WEIGHS %d.%d KG.", weight / 10, weight % 10);
        csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
        CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
              "F31 plain junk fixture sets native hand");
        CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                  vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                  view->v1ObjectDescriptionThing == thing,
              "F31 C071 inspects native ordinary junk");
        memset(frame, 0, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        for (int line = 0; line < 2; ++line) {
            const char *str = line ? text : name;
            /* F0342 sets the F0335 baseline to 87; F0644 starts at 83. */
            int x = line ? 108 : 134, y = line ? 83 : 66;
            for (int c = 0; str[c]; ++c)
                for (int row = 2; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        int expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)str[c] * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                        ++pixels;
                        if (frame[(vy + y + row) * 320 + vx + x + 6*c + col] != expected)
                            ++wrong;
                    }
        }
        CHECK(pixels > 0 && !wrong, "F31 ordinary junk uses native name and weight");
        (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
            vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    }
}

/* F0342:1302-1320 reports the party direction for a compass,
 * then F0335 appends weight. Exercise all four native icon directions. */
static void check_f31_english_compass(M11_GameViewState *view)
{
    static const char *const directions[4] = {
        "PARTY FACING NORTH", "PARTY FACING EAST",
        "PARTY FACING SOUTH", "PARTY FACING WEST"
    };
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_F31InventorySlotRectangle face[2];
    CSB_V1_DungeonData *d;
    uint16_t thing = THING_NONE;
    uint8_t *record = NULL;
    int vx, vy, saved_dir;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    d = bp->runtime.dungeon_handle;
    if (!d || !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) return;
    for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
        uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
        int size = 0;
        const uint8_t *r = csb_v1_dungeon_get_thing_record(d, candidate, NULL, NULL, &size);
        if (r && size >= 4) { thing = candidate; record = (uint8_t *)r; break; }
    }
    CHECK(record && thing != THING_NONE, "F31 compass fixture has native junk");
    if (!record) return;
    {
        const uint8_t lo = record[2];
        unsigned char frame[320 * 200];
        saved_dir = bp->runtime.party_dir;
        record[2] = (uint8_t)(lo & 0x80u); /* JUNK type 0 is the compass. */
        csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
        CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
              "F31 compass fixture sets native hand");
        for (int dir = 0; dir < 4; ++dir) {
            char weight[32];
            int wrong = 0, pixels = 0;
            bp->runtime.party_dir = dir;
            CHECK(csb_v1_runtime_object_icon_index(&bp->runtime, thing) == dir,
                  "F31 compass follows native party direction");
            CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                      vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                      view->v1ObjectDescriptionThing == thing,
                  "F31 C071 inspects the compass");
            memset(frame, 0, sizeof(frame));
            f31_draw_source_frame(view, frame, 320, 200);
            {
                int w = csb_v1_runtime_get_object_weight_pc34_compat(&bp->runtime, thing);
                snprintf(weight, sizeof(weight), "WEIGHS %d.%d KG.", w / 10, w % 10);
            }
            for (int line = 0; line < 2; ++line) {
                const char *str = line ? weight : directions[dir];
                /* F0335 advances its baseline from 87 to 94. */
                int y = line ? 90 : 83;
                for (int c = 0; str[c]; ++c)
                    for (int row = 2; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            int expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)str[c] * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                            ++pixels;
                            if (frame[(vy + y + row) * 320 + vx + 108 + 6*c + col] != expected)
                                ++wrong;
                        }
            }
            CHECK(pixels > 0 && !wrong, "F31 compass prints facing and weight");
            (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
                vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        }
        bp->runtime.party_dir = saved_dir;
        record[2] = lo;
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    }
}

/* F31J forces F0952 for the champion name; check when the user ROM is available. */
static void check_f31_japanese_champion_bones(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_F31InventorySlotRectangle face[2];
    CSB_V1_DungeonData *d;
    uint16_t thing = THING_NONE;
    uint8_t *record = NULL;
    int index = -1, vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) return;
    d = bp->runtime.dungeon_handle;
    if (!d || !bp->runtime.party_state_valid ||
        !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 bones fixture resolves native party and eye");
        return;
    }
    for (int i = 0; i < bp->runtime.party_state.ChampionCount &&
                    i < CSB_V1_MAX_CHAMPIONS; ++i)
        if (bp->runtime.party_state.Champions[i].Name[0]) index = i;
    for (int i = 0; i < d->thing_type_counts[THING_TYPE_JUNK]; ++i) {
        uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
        int size = 0;
        const uint8_t *r = csb_v1_dungeon_get_thing_record(d, candidate, NULL, NULL, &size);
        if (r && size >= 4) {
            thing = candidate; record = (uint8_t *)r; break;
        }
    }
    CHECK(index >= 0 && record, "F31J dungeon supplies a native junk record");
    if (index < 0 || !record) return;
    {
        unsigned char frame[320 * 200], name[CHAMPION_NAME_LENGTH + 1u];
        const uint8_t lo = record[2], hi = record[3];
        int nx, ny, tw = 0, wrong = 0, pixels = 0;
        memcpy(name, bp->runtime.party_state.Champions[index].Name, CHAMPION_NAME_LENGTH);
        name[CHAMPION_NAME_LENGTH] = 0u;
        for (size_t j = 0; name[j]; ++j) {
            unsigned c = name[j];
            if (c == 0x1bu || c == 0x7cu) continue;
            if ((c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu)) {
                if (!name[j + 1u]) return;
                ++j; tw += 16;
            } else tw += 8;
        }
        CHECK(tw > 0 && csb_v1_media720_f0635_amiga_panel_anchor(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size,
            506, -1, tw, 16, &nx, &ny), "F31J bones resolves C506");
        if (!tw || !csb_v1_media720_f0635_amiga_panel_anchor(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size,
            506, -1, tw, 16, &nx, &ny)) return;
        record[2] = (uint8_t)((lo & 0x80u) | 5u);
        record[3] = (uint8_t)((hi & 0x3fu) | ((unsigned)index << 6));
        csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
        CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
              "F31J bones fixture sets native hand");
        {
            char held_name[32] = {0};
            CHECK(DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(
                      view, held_name, sizeof(held_name)) &&
                  (unsigned char)held_name[0] == 0x1bu &&
                  strcmp(held_name + 1, (const char *)name) == 0,
                  "F31J F0034 names held bones with ESC and the source champion name");
        }
        /* The name receipt is independent of the optional Japanese ROM.
         * Pixel comparison below requires that ROM. */
        if (!getenv("FIRESTAFF_FMTOWNS_FONT_ROM")) {
            DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
            record[2] = lo;
            record[3] = hi;
            return;
        }
        CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                  vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                  view->v1ObjectDescriptionThing == thing,
              "F31J C071 inspects controlled champion bones");
        memset(frame, 0, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        {
            int x = nx;
            for (size_t j = 0; name[j]; ++j) {
                uint8_t glyph[32] = {0}, gw = 8, gh = 16;
                size_t bytes = 0;
                unsigned c = name[j];
                int ok, w = 8;
                if (c == 0x1bu || c == 0x7cu) continue;
                if ((c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu)) {
                    w = 16;
                    ok = fmtowns_bios_host_fetch_sjis_glyph_pc34((uint8_t)c,
                        name[++j], glyph, sizeof(glyph), &bytes, &gw, &gh) == FMTOWNS_BIOS_HOST_OK;
                } else ok = fmtowns_tbios_shim_fetch_ank_glyph_pc34((uint8_t)c, glyph);
                CHECK(ok, "F31J bones source glyph is available");
                if (!ok) continue;
                for (int row = 0; row < 16; ++row)
                    for (int col = 0; col < w; ++col) {
                        int expected = glyph[row * 2 + col / 8] & (0x80u >> (col & 7)) ? 13 : 12;
                        ++pixels;
                        if (frame[(vy + ny + row) * 320 + vx + x + col] != expected) ++wrong;
                    }
                x += w;
            }
        }
        CHECK(pixels > 0 && !wrong, "F31J bones uses native F0952 glyphs without a suffix");
        {
            int tx, ty;
            int weight = csb_v1_runtime_get_object_weight_pc34_compat(&bp->runtime, thing);
            char text[32];
            wrong = 0;
            CHECK(weight >= 0 && csb_v1_media720_f0635_amiga_panel_anchor(
                bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size,
                556, -1, 1, 1, &tx, &ty), "F31J bones resolves weight origin");
            if (weight >= 0 && csb_v1_media720_f0635_amiga_panel_anchor(
                bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size,
                556, -1, 1, 1, &tx, &ty)) {
                (void)snprintf(text, sizeof(text), " %d.%d KG.", weight / 10, weight % 10);
                /* F0335/F0052/F0644: ASCII source Y=98, F31J
                 * G2086_=1 and G2083_=6, six rows begin at Y-4. */
                for (size_t i = 0; text[i]; ++i)
                    for (int row = 0; row < 6; ++row)
                        for (int col = 0; col < 6; ++col) {
                            int expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)text[i] * 8 + M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                            if (frame[(vy + 94 + row) * 320 + vx + tx + (int)i * 6 + col] != expected)
                                ++wrong;
                        }
                CHECK(!wrong, "F31J bones weight uses native M653 baseline");
            }
        }
        (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
            vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        record[2] = lo;
        record[3] = hi;
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    }
}

static int f31_panel_child_zone(const CSB_V1_BootProfile *bp, unsigned zone,
                                int w, int h, int *x, int *y);

/* F0342:1250-1269 prints BURNT OUT before attributes for an
 * exhausted torch. Use a real native record and restore it afterward. */
static void check_f31_english_burnt_torch(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_F31InventorySlotRectangle face[2];
    CSB_V1_DungeonData *d;
    uint16_t thing = THING_NONE;
    uint8_t *record = NULL;
    int vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    d = bp->runtime.dungeon_handle;
    if (!d || !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 torch fixture resolves native dungeon and eye");
        return;
    }
    for (int i = 0; i < d->thing_type_counts[THING_TYPE_WEAPON]; ++i) {
        uint16_t candidate = (uint16_t)((THING_TYPE_WEAPON << 10) | i);
        int size = 0, icon = csb_v1_runtime_object_icon_index(&bp->runtime, candidate);
        const uint8_t *r = csb_v1_dungeon_get_thing_record(d, candidate, NULL, NULL, &size);
        if (r && size >= 4 && icon >= 4 && icon <= 7) {
            thing = candidate; record = (uint8_t *)r; break;
        }
    }
    CHECK(record && thing != THING_NONE, "F31 original dungeon contains a torch");
    if (!record) return;
    {
        uint8_t lo = record[2], hi = record[3];
        unsigned char frame[320 * 200];
        const char *label = "(BURNT OUT)";
        int wrong = 0, pixels = 0, text_x, zone_y;
        if (!f31_panel_child_zone(bp, 556u, 1, 1, &text_x, &zone_y)) {
            CHECK(0, "F31 F0342 resolves the original C556 text origin");
            return;
        }
        record[3] = (uint8_t)(hi & ~0x7fu); /* clear charge and attributes */
        csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
        CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
              "F31 torch fixture sets native hand");
        CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                  vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                  view->v1ObjectDescriptionThing == thing,
              "F31 C071 inspects the native torch");
        memset(frame, 0, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        for (int c = 0; label[c]; ++c)
            for (int row = 2; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                    int expected = M11_Font_GetPixel(&view->originalFont,
                        (unsigned char)label[c] * M11_FONT_CHAR_CELL_WIDTH +
                        M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                    ++pixels;
                    /* F0342 sets the F31E baseline to 87. F0644 writes
                     * the six-row glyph starting four pixels above it. */
                    if (frame[(vy + 87 - 4 + row) * 320 + vx + text_x + 6*c + col] != expected)
                        ++wrong;
                }
        CHECK(pixels > 0 && !wrong, "F31 F0342 prints the native burnt-out torch line");
        (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
            vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        record[2] = lo; record[3] = hi;
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    }
}

/* F0342's waterskin description uses the two-bit native charge count
 * even though F0033 exposes only two icon states. Exercise all four states
 * on a real, allocated JUNK record, restoring the original bytes afterward. */
static void check_f31_english_water_description(M11_GameViewState *view)
{
    static const char *const labels[4] = {
        "(EMPTY)", "(ALMOST EMPTY)", "(ALMOST FULL)", "(FULL)"
    };
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_DungeonData *dungeon;
    CSB_V1_F31InventorySlotRectangle face[2];
    uint16_t thing = THING_NONE;
    uint8_t *record = NULL;
    int vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    dungeon = bp->runtime.dungeon_handle;
    if (!dungeon || !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 waterskin resolves native dungeon and eye");
        return;
    }
    for (int i = 0; i < dungeon->thing_type_counts[THING_TYPE_JUNK]; ++i) {
        uint16_t candidate = (uint16_t)((THING_TYPE_JUNK << 10) | i);
        int size = 0, icon = csb_v1_runtime_object_icon_index(&bp->runtime, candidate);
        const uint8_t *r = csb_v1_dungeon_get_thing_record(
            dungeon, candidate, NULL, NULL, &size);
        if (r && size >= 4 && (r[2] & 0x7fu) == 1u && (icon == 8 || icon == 9)) {
            thing = candidate;
            record = (uint8_t *)r;
            break;
        }
    }
    CHECK(record && thing != THING_NONE, "F31 original dungeon contains a waterskin");
    if (!record || thing == THING_NONE) return;
    {
        const uint8_t original = record[3];
        unsigned char frame[320 * 200];
        csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
        /* F0297 and F0298 account for the source object's weight. Establish
         * the hand while its original charge is intact, and restore that
         * charge before removing it from the hand. */
        CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(view, thing),
              "F31 water fixture sets the native leader hand");
        for (int charge = 0; charge < 4; ++charge) {
            int wrong = 0, count = 0;
            record[3] = (uint8_t)((original & 0x3fu) | (charge << 6));
            CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
                      vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
                      view->v1ObjectDescriptionThing == thing,
                  "F31 C071 inspects the actual waterskin");
            memset(frame, 0, sizeof(frame));
            f31_draw_source_frame(view, frame, 320, 200);
            for (int c = 0; labels[charge][c]; ++c)
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        int expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)labels[charge][c] * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                        ++count;
                        /* PANEL.C F0342 sets the F0335 baseline to 87.
                         * F0644 rasterizes the six-row cell at baseline - 4. */
                        if (frame[(vy + 83 + row) * 320 + vx + 108 + 6*c + col] !=
                            expected) ++wrong;
                    }
            CHECK(count > 0 && wrong == 0,
                  "F31 F0342 renders the native waterskin charge description");
            (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
                vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
        }
        record[3] = original;
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(view);
    }
}

/* F0342/F0335/F0336: verify the source C020/C029 composition and M653
 * text on an actual C071 eye press with a real DUNGEON.DAT food Thing. */
static void check_f31_english_food_description(M11_GameViewState *view,
                                               uint16_t thing, int weight)
{
    CSB_V1_BootProfile *bp = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_F31InventorySlotRectangle face[2];
    const M11_AssetSlot *panel, *circle;
    unsigned char frame[320 * 200];
    char lines[2][32];
    const int icon = bp ? csb_v1_runtime_object_icon_index(&bp->runtime, thing) : -1;
    const char *name = bp && bp->runtime.object_name_table_valid &&
        icon >= 168 && icon <= 175 ? bp->runtime.object_names[icon] : NULL;
    int vx, vy, errors = 0, pixels = 0;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    if (!csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 food description resolves the eye");
        return;
    }
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    CHECK(f31_test_press_eye(view, vx + face[1].x + 1,
              vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW && view->v1EyePressActive &&
              view->v1ObjectDescriptionPanelActive &&
              view->v1ObjectDescriptionThing == thing,
          "F31 C071 inspects the actual food in the leader hand");
    memset(frame, 0, sizeof(frame));
    f31_draw_source_frame(view, frame, 320, 200);
    panel = M11_AssetLoader_Load(&view->assetLoader, 20u);
    circle = M11_AssetLoader_Load(&view->assetLoader, 29u);
    if (!panel || !panel->pixels || panel->width != 144u || panel->height != 73u ||
        !circle || !circle->pixels || circle->width != 26u || circle->height != 26u) {
        CHECK(0, "F31 food description loads native C020/C029");
    } else {
        for (int y = 0; y < 73; ++y) {
            for (int x = 0; x < 144; ++x) {
                int px = x + 80, py = y + 52;
                unsigned char expected = panel->pixels[y * 144 + x];
                if (expected == 8u) continue;
                /* Circle and text are verified independently below. */
                if ((px >= 106 && px < 132 && py >= 54 && py < 80) ||
                    (px >= 83 && px < 99 && py >= 57 && py < 66) ||
                    (px >= 108 && px < 222 && py >= 83 && py <= 95) ||
                    (px >= 134 && py >= 65 && py <= 70)) continue;
                ++pixels;
                if (frame[(vy + py) * 320 + vx + px] != expected) ++errors;
            }
        }
        for (int y = 0; y < 26; ++y)
            for (int x = 0; x < 26; ++x) {
                unsigned char expected = circle->pixels[y * 26 + x];
                int px = x + 106, py = y + 54;
                if (expected == 12u || (px >= 108 && py >= 55 && py <= 67) ||
                    (px >= 111 && px < 127 && py >= 59 && py < 75)) continue;
                ++pixels;
                if (frame[(vy + py) * 320 + vx + px] != expected) ++errors;
            }
        CHECK(pixels > 100 && errors == 0,
              "F31 F0342 composes native C020/C029 for inspected food");
        snprintf(lines[0], sizeof(lines[0]), "(CONSUMABLE)");
        snprintf(lines[1], sizeof(lines[1]), "WEIGHS %d.%d KG.", weight / 10, weight % 10);
        errors = 0;
        pixels = 0;
        for (int line = 0; line < 2; ++line)
            for (int c = 0; lines[line][c]; ++c)
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        int expected = M11_Font_GetPixel(&view->originalFont,
                            (unsigned char)lines[line][c] * M11_FONT_CHAR_CELL_WIDTH +
                            M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                        /* F0342:1208 sets the F0335 baseline to 87. */
                        int pos = (vy + 87 + 7 * line - 4 + row) * 320 +
                                  vx + 108 + 6 * c + col;
                        ++pixels;
                        if (frame[pos] != expected) ++errors;
                    }
        CHECK(pixels > 0 && errors == 0,
              "F31 F0336/F0335 print consumable and weight in native M653 pixels");
        {
            DM1_V1_ObjectIconSourceZonePc34 zone;
            CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
            unsigned char atlas[256 * 32];
            int matches = 0, wrong = 0;
            CHECK(name && name[0] && dm1_v1_object_icon_source_zone_pc34(icon, &zone) &&
                  csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
                      bp->fmtowns_graphics_size, (uint16_t)zone.graphic_index,
                      atlas, sizeof(atlas), &receipt) && receipt.valid &&
                  receipt.width == 256 && receipt.height == 32,
                  "F31 F0332 resolves original food icon and C199 name");
            if (name && receipt.valid && receipt.width == 256 && receipt.height == 32) {
                for (int y = 9; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        ++matches;
                        if (frame[(vy + 59 + y) * 320 + vx + 111 + x] !=
                            atlas[(zone.y + y) * 256 + zone.x + x]) ++wrong;
                    }
                /* F0648's measured C506 height is 5. F0644 draws
                 * its six-row cell at the zone top for this layout. */
                for (int c = 0; name[c] && c < 18; ++c)
                    for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                        for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                            int expected = M11_Font_GetPixel(&view->originalFont,
                                (unsigned char)name[c] * M11_FONT_CHAR_CELL_WIDTH +
                                M11_FONT_X_OFFSET + col, row) ? 13 : 12;
                            ++matches;
                            if (frame[(vy + 65 + row) * 320 + vx + 134 + 6 * c + col] !=
                                expected) ++wrong;
                        }
                CHECK(matches > 100 && wrong == 0,
                      "F31 F0342 draws the native food icon and name before attributes");
            }
        }
    }
    (void)M11_GameView_HandlePointerButtonRelease(view, vx + face[1].x + 1,
        vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(!view->v1EyePressActive && !view->v1ObjectDescriptionPanelActive &&
              !view->dialogOverlayActive && !view->graphicsPopupActive,
          "F31 releases the eye and restores the inventory without a host modal");
}

/* The authenticated later F31 save contains the food-free prison exit plus
 * populated campaign Thing pools. Exercise F0349 against that saved runtime
 * so original-media coverage does not depend on fresh-start inventory. */
static void check_f31_saved_f0349_food(M11_GameViewState *view)
{
    static const int food_amounts[8] = {500, 600, 650, 820, 550, 350, 990, 1400};
    CSB_V1_BootProfile *profile = view
        ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    CSB_V1_RuntimeProfile *runtime = profile ? &profile->runtime : NULL;
    const int leader_index = runtime ? runtime->leader_index : -1;
    CSB_V1_Champion *leader = runtime && leader_index >= 0 &&
        leader_index < runtime->party_state.ChampionCount
            ? &runtime->party_state.Champions[leader_index] : NULL;
    const uint16_t old_hand = runtime
        ? runtime->party_state.LeaderHandThing : THING_NONE;
    int icon = -1;
    const uint16_t food_thing = f31_find_original_food_thing(runtime, &icon);
    const int weight = food_thing != THING_NONE
        ? csb_v1_runtime_get_object_weight_pc34_compat(runtime, food_thing) : 0;
    const int food_before = leader ? leader->Food : 0;
    const uint16_t load_before = leader ? leader->Load : 0u;
    const uint32_t audio_before = runtime
        ? runtime->audio_runtime.totalRequests : 0u;
    const unsigned int completion_before = view
        ? view->v1FoodCompletionCount : 0u;
    unsigned char framebuffer[320 * 200];
    const uint8_t *food_record = runtime && food_thing != THING_NONE
        ? csb_v1_dungeon_get_thing_record(
              runtime->dungeon_handle, food_thing, NULL, NULL, NULL)
        : NULL;
    int expected_food = food_before;

    CHECK(runtime && runtime->dungeon_handle && leader && old_hand == THING_NONE &&
              food_thing != THING_NONE && icon >= 168 && icon <= 175 &&
              food_record && weight > 0 &&
              load_before <= UINT16_MAX - (unsigned int)weight,
          "F31 saved DUNGEON.DAT supplies an edible Thing for F0349");
    if (!runtime || !leader || old_hand != THING_NONE ||
        food_thing == THING_NONE || !food_record || weight <= 0 ||
        icon < 168 || icon > 175 ||
        load_before > UINT16_MAX - (unsigned int)weight) return;

    if (!view->inventoryPanelActive) {
        CHECK(M11_GameView_HandlePointerButton(
                  view, 50, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && view->inventoryPanelActive,
              "F31 saved C187 opens inventory before C070");
    }
    CHECK(M11_GameView_SetActingChampion(view, leader_index),
          "F31 saved inventory selects the actual leader for C070");
    check_f31_inventory_values(view);
    leader->Load = (uint16_t)(load_before + (unsigned int)weight);
    runtime->party_state.LeaderHandThing = food_thing;
    expected_food += food_amounts[icon - 168];
    if (expected_food > 2048) expected_food = 2048;
    CHECK(M11_GameView_HandlePointerButton(
              view, 64, 54, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW && view->v1FoodCommandPending &&
              view->v1FoodCsbSourceMode && view->v1FoodAwaitingPresentation &&
              view->v1MouthAnimationFrameCount == 4 &&
              runtime->party_state.LeaderHandThing == THING_NONE,
          "F31 saved C545 pointer consumes original food through F0349");
    CHECK(runtime->party_state.Champions[leader_index].Food == expected_food &&
              food_record[0] == 0xffu && food_record[1] == 0xffu &&
              runtime->party_state.Champions[leader_index].Load == load_before,
          "F31 saved F0349 applies exact G0242 food, detaches Thing, and removes its load");
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_UP) ==
              M11_GAME_INPUT_IGNORED,
          "F31 saved F0349 blocks movement until its source animation completes");
    for (int frame = 0; frame < 4; ++frame) {
        const int expected_icon = (frame & 1) == 0 ? 206 : 205;
        const uint64_t serial = view->v1FoodPresentationSerial;
        CHECK(view->v1FoodAwaitingPresentation &&
                  view->v1MouthVisualIconIndex == expected_icon,
              "F31 saved F0349 presents alternating original C205/C206 frames");
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(view, framebuffer, 320, 200);
        check_f31_food_mouth_pixels(view, framebuffer, expected_icon);
        CHECK(M11_GameView_AcknowledgeFoodPresentation(view, serial),
              "F31 saved F0349 acknowledges only the presented frame");
        for (int wait = 0; wait < 8; ++wait) {
            const M11_GameInputResult result =
                M11_GameView_AdvanceFoodSourceVblank(view);
            CHECK(result == (wait == 7 ? M11_GAME_INPUT_REDRAW
                                       : M11_GAME_INPUT_IGNORED),
                  "F31 saved F0349 waits exactly eight source VSyncs per frame");
        }
    }
    CHECK(!view->v1FoodCommandPending &&
              view->v1FoodCompletionCount == completion_before + 1u &&
              runtime->audio_runtime.totalRequests == audio_before + 1u &&
              runtime->audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SWALLOW,
          "F31 saved F0349 requests one C08 swallow after the fourth delay");
    /* Reuse the original Thing in a controlled hand fixture. A missing
     * host clock must still complete the source's C08 request once. */
    {
        const uint32_t clock_num = view->v1FoodVblankHzNumerator;
        const uint32_t clock_den = view->v1FoodVblankHzDenominator;
        const uint32_t sounds = runtime->audio_runtime.totalRequests;
        view->v1FoodVblankHzNumerator = 0;
        view->v1FoodVblankHzDenominator = 0;
        leader->Load = (uint16_t)(leader->Load + (unsigned int)weight);
        runtime->party_state.LeaderHandThing = food_thing;
        CHECK(M11_GameView_HandlePointerButton(
                  view, 64, 54, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW &&
                  runtime->party_state.LeaderHandThing == THING_NONE &&
                  !view->v1FoodCommandPending &&
                  runtime->audio_runtime.totalRequests == sounds + 1u &&
                  runtime->audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SWALLOW,
              "F31 F0349 requests one C08 when the mouth clock is unavailable");
        view->v1FoodVblankHzNumerator = clock_num;
        view->v1FoodVblankHzDenominator = clock_den;
    }
}

static void verify_original_equipment_mastery(CSB_V1_RuntimeProfile *runtime)
{
    static const int icons[] = {27, 28, 66, 120, 121, 122, 124};
    static const int skills[] = {3, 3, 13, 13, 15, 14, 3};
    uint16_t found[7];
    CSB_V1_Champion saved;
    CSB_V1_Champion *champion;
    const CSB_V1_DungeonData *dungeon;
    int type, index, row, count = 0;

    /* Actual original object records; only equipment assignment is a RAM
     * fixture, not a natural dungeon route. Never create or alter records.
     * ReDMCSB CHAMPION.C F0303:770-824 supplies the modifier oracle. */
    CHECK(runtime && runtime->party_state_valid &&
          runtime->party_state.ChampionCount > 0 && runtime->dungeon_handle,
          "F31 equipment mastery oracle has a live original party/dungeon");
    if (!runtime || !runtime->party_state_valid ||
        runtime->party_state.ChampionCount <= 0 || !runtime->dungeon_handle)
        return;
    dungeon = runtime->dungeon_handle;
    for (row = 0; row < 7; ++row) found[row] = 0xffffu;
    for (type = 5; type <= 10; type += 5) {
        for (index = 0; index < dungeon->thing_type_counts[type] && index < 1024;
             ++index) {
            uint16_t thing = (uint16_t)((type << 10) | index);
            int size = 0;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                dungeon, thing, NULL, NULL, &size);
            int icon;
            if (!record || size < 4 || (record[0] == 0xff && record[1] == 0xff))
                continue; /* Source unused-record marker, not a live object. */
            icon = csb_v1_runtime_object_icon_index(runtime, thing);
            for (row = 0; row < 7; ++row)
                if (icon == icons[row] && found[row] == 0xffffu) found[row] = thing;
        }
    }
    champion = &runtime->party_state.Champions[0];
    saved = *champion;
    for (row = 0; row < 7; ++row) {
        int base, actual;
        if (found[row] == 0xffffu) continue;
        *champion = saved;
        champion->Slots[CSB_V1_SLOT_ACTION_HAND] = 0xffffu;
        champion->Slots[CSB_V1_SLOT_NECK] = 0xffffu;
        champion->Slots[row < 3 ? CSB_V1_SLOT_ACTION_HAND : CSB_V1_SLOT_NECK] = found[row];
        base = csb_v1_runtime_get_champion_skill_level(runtime, 0, skills[row] | 0x4000);
        actual = csb_v1_runtime_get_champion_skill_level(runtime, 0, skills[row]);
        CHECK(base >= 1 && actual == base + (icons[row] == 28 ? 2 : 1),
              "F31 original equipment applies its F0303 mastery modifier");
        CHECK(csb_v1_runtime_get_champion_skill_level(runtime, 0, 0) ==
              csb_v1_runtime_get_champion_skill_level(runtime, 0, 0x4000) +
                  (row < 2 ? (row == 1 ? 2 : 1) : 0),
              "F31 equipment distinguishes universal Firestaff from skill-specific bonuses");
        printf("F31 original equipment mastery: icon=%d thing=%04x skill=%d base=%d actual=%d\n",
               icons[row], found[row], skills[row], base, actual);
        ++count;
    }
    *champion = saved;
    CHECK(count > 0, "F31 corpus supplies at least one authentic mastery-modifying object");
    CHECK(memcmp(champion, &saved, sizeof(saved)) == 0,
          "F31 equipment oracle restores the complete source champion");
}

/* A corridor square with an undecorated wall ahead, from ordinal `first`. */
static int f31_next_wall_place(CSB_V1_RuntimeProfile *runtime, int first)
{
    const CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
    for (int place = first; place < 32 * 32 * 4; ++place) {
        const int x = place / 4 % 32, y = place / 128, dir = place & 3;
        int here = csb_v1_dungeon_get_raw_square(dungeon, runtime->current_level, x, y);
        int ahead = csb_v1_dungeon_get_raw_square(dungeon, runtime->current_level,
            x + (dir == 1) - (dir == 3), y + (dir == 2) - (dir == 0));
        if (here < 0 || (here >> 5) != 1 || (here & 0x10) || ahead < 0 ||
            (ahead & 0xf0)) continue;
        runtime->party_x = x;
        runtime->party_y = y;
        runtime->party_dir = dir;
        return place;
    }
    return -1;
}

/* A hit wakes the party inside the tick. F0002 then draws the dungeon in
 * the same tick, not the WAKE UP page, and spends its random numbers. */
static void check_f31_hit_wakes_to_dungeon(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
    CSB_V1_RuntimeProfile *runtime = &profile->runtime;
    CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
    static const uint8_t lightning[4] = {0, 2, 2, 4};
    const int caster = view->dm1SpellCasting.magicCasterIndex;
    CSB_V1_Champion *champion = &runtime->party_state.Champions[caster];
    uint8_t seen[256] = {0};
    int colours = 0;
    CHECK(saved_view && saved_runtime, "F31 wake fixture snapshots the game");
    if (!saved_view || !saved_runtime) {
        free(saved_view);
        free(saved_runtime);
        return;
    }
    *saved_view = *view;
    *saved_runtime = *runtime;
    if (view->inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(view);
    CHECK(f31_next_wall_place(runtime, 0) >= 0, "F31 wake fixture faces a wall");
    M11_GameView_TestPrepareCsbAtariSourceFrame(view);
    champion->CurrentMana = 1000;
    champion->SkillExperienceValid = 1;
    for (int i = 0; i < 20; ++i) champion->SkillExperience[i] = 100000;
    view->world.party.champions[caster].mana.current = 1000;
    for (int i = 0; i < runtime->party_state.ChampionCount; ++i)
        runtime->party_state.Champions[i].CurrentHealth =
            runtime->party_state.Champions[i].MaximumHealth = 900;
    if (!view->spellPanelOpen) (void)M11_GameView_OpenSpellPanel(view);
    (void)M11_GameView_ClearSpell(view);
    for (int i = 0; i < 4; ++i) (void)M11_GameView_EnterRune(view, lightning[i]);
    CHECK(M11_GameView_CastSpell(view), "F31 wake fixture casts at the wall");
    (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_REST_TOGGLE);
    CHECK(view->resting, "F31 wake fixture sleeps");
    for (int i = 0; i < 8 && view->resting; ++i)
        (void)M11_GameView_AdvanceIdleTick(view);
    for (size_t i = 0; i < 224u * 136u; ++i)
        if (!seen[view->csbAtariStSourceViewport[i]]) {
            seen[view->csbAtariStSourceViewport[i]] = 1;
            ++colours;
        }
    CHECK(!runtime->csbwin_party_sleeping && !view->resting,
          "F31 a blast wakes the party");
    CHECK(view->csbAtariStSourceViewportValid == 1 &&
              view->csbAtariStSourceViewportTime + 1u == runtime->game_time &&
              colours > 3,
          "F31 the waking tick shows the dungeon, not the WAKE UP page");
    saved_view->audioState = view->audioState; /* its buffers may have moved */
    saved_runtime->audio_runtime = runtime->audio_runtime;
    *runtime = *saved_runtime;
    *view = *saved_view;
    free(saved_runtime);
    free(saved_view);
}

/* F0664 only ends the wait: one CSB tick, and no more than one tick off the
 * delay between two steps. */
static void check_f31_wall_knock_delay(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    CSB_V1_RuntimeProfile *runtime = &profile->runtime;
    M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
    CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
    int vx, vy, kx = -1, ky = -1, knocked = 0;
    CHECK(saved_view && saved_runtime, "F31 knock fixture snapshots the game");
    if (!saved_view || !saved_runtime) {
        free(saved_view);
        free(saved_runtime);
        return;
    }
    *saved_view = *view;
    *saved_runtime = *runtime;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    for (int y = 0; y < 136 && kx < 0; ++y)
        for (int x = 0; x < 224 && kx < 0; ++x)
            if (csb_v1_fmtowns_f0664_wall_knock_kind(
                    profile->fmtowns_layout696_bytes,
                    profile->fmtowns_layout696_size, 0, 0, x, y)) {
                kx = x + 4;
                ky = y + 4;
            }
    CHECK(kx >= 0, "F31 C744 has a knock box");
    for (int place = 0; !knocked; ++place) {
        uint32_t time;
        place = f31_next_wall_place(runtime, place);
        if (place < 0) break;
        M11_GameView_TestPrepareCsbAtariSourceFrame(view);
        view->world.disabledMovementTicks = 5;
        time = runtime->game_time;
        (void)M11_GameView_HandlePointerButton(view, vx + kx, vy + ky,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (runtime->game_time != time) {
            knocked = 1;
            CHECK(runtime->game_time == time + 1u &&
                      view->world.disabledMovementTicks == 4,
                  "F31 a knock runs one tick and takes one tick off the delay");
        } else {
            CHECK(view->world.disabledMovementTicks == 5,
                  "F31 a click without a tick leaves the delay alone");
        }
        saved_view->audioState = view->audioState;
        saved_runtime->audio_runtime = runtime->audio_runtime;
        *runtime = *saved_runtime;
        *view = *saved_view;
    }
    CHECK(knocked, "F31 a plain wall answers a knock");
    free(saved_runtime);
    free(saved_view);
}

/* Exercise F31's original G0487 through the same public rune and cast
 * paths as the UI. No original media is copied into the test. */
static void check_f31_native_spell_casts(M11_GameViewState *view)
{
    static const struct {
        uint32_t id;
        uint8_t runes[4], buttons[4], count;
        uint16_t attributes;
    } spells[] = {
        {0x00697072u, {0x60, 0x69, 0x70, 0x72}, {0, 3, 4, 0}, 4, 0x3c71},
        {0x00666f00u, {0x60, 0x66, 0x6f, 0},    {0, 0, 3, 0}, 3, 0x7843},
        {0x00686e76u, {0x60, 0x68, 0x6e, 0x76}, {0, 2, 2, 4}, 4, 0x7822},
        {0x00667073u, {0x60, 0x66, 0x70, 0x73}, {0, 0, 4, 1}, 4, 0x4863},
        {0x00697075u, {0x60, 0x69, 0x70, 0x75}, {0, 3, 4, 3}, 4, 0x7083},
        {0x00687174u, {0x60, 0x68, 0x71, 0x74}, {0, 2, 5, 2}, 4, 0x3c04}
    };
    CSB_V1_BootProfile *profile = view ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    M11_GameViewState *saved_view;
    CSB_V1_RuntimeProfile *saved_runtime;
    int caster;
    CHECK(profile && profile->runtime.party_state_valid &&
          view->csbFmtownsGameHandoffReceipt.spell_table_verified,
          "F31 spell cast fixture has authenticated game table and native party");
    if (!profile || !profile->runtime.party_state_valid) return;
    caster = view->dm1SpellCasting.magicCasterIndex;
    CHECK(caster >= 0 && caster < profile->runtime.party_state.ChampionCount &&
          caster < view->world.party.championCount,
          "F31 spell cast fixture has an active native caster");
    if (caster < 0 || caster >= profile->runtime.party_state.ChampionCount ||
        caster >= view->world.party.championCount) return;
    saved_view = malloc(sizeof(*saved_view));
    saved_runtime = malloc(sizeof(*saved_runtime));
    CHECK(saved_view && saved_runtime, "F31 spell fixture snapshots host and native state");
    if (!saved_view || !saved_runtime) {
        free(saved_view);
        free(saved_runtime);
        return;
    }
    *saved_view = *view;
    *saved_runtime = profile->runtime;
    /* The first click after a game is loaded opens the spell panel and then
     * belongs to the control under it: C254 here, not the rune row above. */
    {
        const int dy = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA ? 8 : 0;
        CSB_V1_Champion *champion =
            &profile->runtime.party_state.Champions[caster];
        champion->CurrentMana = 1000;
        view->world.party.champions[caster].mana.current = 1000;
        (void)M11_GameView_ClearSpell(view);
        view->spellPanelOpen = 0;
        (void)M11_GameView_HandlePointerButton(view, 311, 68 + dy,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(view->spellPanelOpen && view->spellBuffer.runeCount == 0 &&
                  champion->CurrentMana == 1000,
              "F31 first click on the recant button takes no mana");
        (void)M11_GameView_ClearSpell(view);
        view->spellPanelOpen = 0;
        (void)M11_GameView_HandlePointerButton(view, 239, 58 + dy,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(view->spellBuffer.runeCount == 1 && champion->Incantation[0] == 0x60 &&
                  champion->CurrentMana < 1000,
              "F31 first click on a rune enters that rune");
        profile->runtime = *saved_runtime;
        *view = *saved_view;
    }
    for (unsigned i = 0; i < sizeof(spells) / sizeof(spells[0]); ++i) {
        CSB_V1_Champion *champion;
        uint32_t xp;
        int found = 0, entered = 1, skill = -1, events, projectiles;
        int16_t shield;
        for (unsigned j = 0; j < CSB_V1_FMTOWNS_GAME_SPELL_COUNT; ++j) {
            const CSB_V1_FmtownsGameSpell *s = &view->csbFmtownsGameHandoffReceipt.spells[j];
            if (s->symbols == spells[i].id && s->attributes == spells[i].attributes) {
                found = 1;
                skill = s->skill_index;
            }
        }
        CHECK(found && skill >= 0 && skill < 20, "F31 native spell matches original G0487");
        if (!found || skill < 0 || skill >= 20) continue;
        champion = &profile->runtime.party_state.Champions[caster];
        champion->CurrentMana = 1000;
        champion->SkillExperienceValid = 1;
        champion->SkillExperience[skill] = 100000;
        champion->SkillTemporaryExperience[skill] = 0;
        champion->Slots[CSB_V1_SLOT_READY_HAND] = THING_NONE;
        champion->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
        view->world.party.champions[caster].mana.current = 1000;
        profile->runtime.csbwin_random_seed_valid = 1;
        profile->runtime.csbwin_random_seed = 0;
        profile->runtime.party_state.ShieldDefense = 0;
        xp = champion->SkillExperience[skill];
        events = profile->runtime.timeline_queue.eventCount;
        projectiles = profile->runtime.projectiles.count;
        shield = profile->runtime.party_state.ShieldDefense;
        if (!view->spellPanelOpen) entered = M11_GameView_OpenSpellPanel(view);
        entered = entered && M11_GameView_ClearSpell(view);
        for (unsigned r = 0; entered && r < spells[i].count; ++r)
            entered = M11_GameView_EnterRune(view, spells[i].buttons[r]);
        CHECK(entered && view->spellBuffer.runeCount == spells[i].count &&
              memcmp(champion->Incantation, spells[i].runes, spells[i].count) == 0,
              "F31 public rune input reaches the original native symbols");
        if (entered) {
            int cast = M11_GameView_CastSpell(view);
            CHECK(cast, "F31 native F0412 dispatch accepts the original spell");
            if (i == 0 || spells[i].id == 0x00687174u) {
                CHECK(view->spellPanelOpen && view->spellBuffer.runeCount == 4 &&
                      champion->Incantation[3] == (i == 0 ? 0x72 : 0x74) &&
                      champion->SkillExperience[skill] == xp &&
                      profile->runtime.timeline_queue.eventCount == events,
                      "F31 missing flask or magic map preserves symbols without XP or action");
            } else {
                CHECK(view->spellBuffer.runeCount == 0 && champion->Incantation[0] == 0 &&
                      champion->SkillExperience[skill] > xp &&
                      profile->runtime.timeline_queue.eventCount > events,
                      "F31 successful spell clears symbols and schedules native action");
                if (i == 1)
                    CHECK(profile->runtime.party_state.ShieldDefense > shield,
                          "F31 shield updates native party defense");
                else if (spells[i].id == 0x00697075u)
                    CHECK(profile->runtime.party_state.FireShieldDefense > 0 &&
                          profile->runtime.party_state.ShieldDefense == shield,
                          "F31 fire shield updates only native fire defense");
                else if (i == 3) {
                    CHECK(profile->runtime.csbwin_character_tail_magic_footprints_active >
                              saved_runtime->csbwin_character_tail_magic_footprints_active,
                          "F31 footprints activates native scent tracking");
                    CHECK(profile->runtime.party_state.Event79CountFootprints ==
                              (uint8_t)(saved_runtime->csbwin_character_tail_magic_footprints_active + 1u),
                          "F31 F0412 increments the native party footprints counter immediately");
                }
                else
                    CHECK(profile->runtime.projectiles.count > projectiles,
                          "F31 lightning creates a native projectile");
            }
        }
        profile->runtime = *saved_runtime;
        *view = *saved_view;
    }
    free(saved_runtime);
    free(saved_view);
}

/* F31 F0623/F0650 pixel oracle. C696 C150..182 is independently
 * checked below. C015 clips one source column on each side; C016 fits
 * its portrait zone. TEXT.C F0645 measures 6*n-1 by 6 pixels. */
static int f31_damage_test_record(const CSB_V1_BootProfile *bp, unsigned id,
                                  int type, int parent, int x, int y)
{
    const unsigned char *p = bp->fmtowns_layout696_bytes;
    size_t size = bp->fmtowns_layout696_size, off;
    unsigned ranges, i;
    if (!p || size < 4 || (p[0] | p[1] << 8) != 0xfc0d) return 0;
    ranges = p[2] | p[3] << 8;
    if (ranges > (size - 4) / 4) return 0;
    off = 4 + 4 * (size_t)ranges;
    for (i = 0; i < ranges; ++i) {
        unsigned first = p[4 + 4*i] | p[5 + 4*i] << 8;
        unsigned last = p[6 + 4*i] | p[7 + 4*i] << 8;
        unsigned n;
        if (last < first || (size_t)(last - first + 1) > (size - off) / 8) return 0;
        for (n = first; n <= last; ++n, off += 8) if (n == id) {
            const unsigned char *q = p + off;
            return (q[0] | q[1] << 8) == type &&
                   (q[2] | q[3] << 8) == parent &&
                   (int16_t)(q[4] | q[5] << 8) == x &&
                   (int16_t)(q[6] | q[7] << 8) == y;
        }
    }
    return 0;
}

static void check_f31_damage_pixels(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view->csbBootProfile;
    CSB_V1_PartyState party;
    uint16_t damage[CSB_V1_MAX_CHAMPIONS];
    unsigned char frame[320 * 200];
    const M11_AssetSlot *small, *big;
    int inventory, ordinal, overlay, map, food, eye, i, j;
    static const int amounts[] = {7, 42, 123};
    if (!bp || !bp->runtime.party_state_valid) {
        CHECK(0, "F31 damage fixture has native party");
        return;
    }
    CHECK(f31_damage_test_record(bp, 150, 9, 0, 67, 29),
          "F31 native C150 status root");
    for (i = 0; i < 2; ++i) {
        CHECK(f31_damage_test_record(bp, 151+i, 1, 150, 69*i, 0) &&
              f31_damage_test_record(bp, 155+i, 9, 151+i, 43, 7) &&
              f31_damage_test_record(bp, 159+i, 1, 155+i, 0, 0) &&
              f31_damage_test_record(bp, 167+i, 10, 159+i, 0, 0) &&
              f31_damage_test_record(bp, 171+i, 9, 151+i, 32, 29) &&
              f31_damage_test_record(bp, 175+i, 1, 171+i, 7, 0) &&
              f31_damage_test_record(bp, 179+i, 10, 175+i, 0, 0),
              "F31 native damage zone hierarchy");
    }
    small = M11_AssetLoader_Load(&view->assetLoader, 15);
    big = M11_AssetLoader_Load(&view->assetLoader, 16);
    CHECK(small && small->pixels && small->width == 45 && small->height == 7 &&
          big && big->pixels && big->width == 32 && big->height == 29 &&
          M11_Font_IsLoaded(&view->originalFont), "F31 native damage graphics and font");
    if (!small || !small->pixels || !big || !big->pixels) return;
    party = bp->runtime.party_state;
    memcpy(damage, bp->runtime.champion_display_damage, sizeof(damage));
    inventory = view->inventoryPanelActive; ordinal = view->dm1InventoryChampionOrdinal;
    overlay = view->dialogOverlayActive; map = view->mapOverlayActive;
    food = view->v1FoodWaterPanelActive; eye = view->v1EyePressActive;
    bp->runtime.party_state.ChampionCount = 2;
    bp->runtime.party_state.Champions[1] = bp->runtime.party_state.Champions[0];
    view->inventoryPanelActive = 1; view->dm1InventoryChampionOrdinal = 1;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    view->v1FoodWaterPanelActive = view->v1EyePressActive = 0;
    for (j = 0; j < 3; ++j) {
        char text[8];
        int n, slot, wrong = 0, compared = 0;
        snprintf(text, sizeof(text), "%d", amounts[j]);
        n = (int)strlen(text);
        memset(bp->runtime.champion_display_damage, 0, sizeof(damage));
        bp->runtime.champion_display_damage[0] = amounts[j];
        bp->runtime.champion_display_damage[1] = amounts[j];
        memset(frame, 0x5a, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        for (slot = 0; slot < 2; ++slot) {
            const M11_AssetSlot *art = slot == 0 ? big : small;
            int dest_x = slot * 69 + (slot == 0 ? 7 : 0);
            int src_x = slot == 0 ? 0 : 1;
            int w = slot == 0 ? 32 : 43, h = slot == 0 ? 29 : 7;
            int tx = slot * 69 + (slot == 0 ? 23 : 22) - 3*n;
            int ty = slot == 0 ? 12 : 1;
            int x, y;
            for (y = 0; y < h; ++y) for (x = 0; x < w; ++x) {
                int px = dest_x + x, py = y;
                unsigned char expected = art->pixels[y * art->width + src_x + x];
                int glyph = px - tx;
                if (glyph >= 0 && glyph < n * 6 && py >= ty && py < ty + 6) {
                    int ch = (unsigned char)text[glyph / 6];
                    int bit = M11_Font_GetPixel(&view->originalFont,
                        ch * 8 + 3 + glyph % 6, py - ty);
                    expected = bit ? 15 : 8;
                } else if (expected == 10) continue;
                ++compared;
                if (frame[py * 320 + px] != expected) ++wrong;
            }
        }
        if (wrong) fprintf(stderr, "F31 damage %s pixels wrong=%d compared=%d\n",
                           text, wrong, compared);
        CHECK(compared > 100 && !wrong, "F31 F0623 C015/C016 source pixels and centered digits");
    }
    bp->runtime.party_state = party;
    memcpy(bp->runtime.champion_display_damage, damage, sizeof(damage));
    view->inventoryPanelActive = inventory; view->dm1InventoryChampionOrdinal = ordinal;
    view->dialogOverlayActive = overlay; view->mapOverlayActive = map;
    view->v1FoodWaterPanelActive = food; view->v1EyePressActive = eye;
}


static int f31_eye_zone(const CSB_V1_BootProfile *bp, int w, int h,
                        int *x, int *y);

/* The source C018 is overlaid after C023/C025. Its pixels are checked
 * independently by check_f31_object_panel_indicator. */
static int f31_arrow_area(const CSB_V1_BootProfile *bp, int x, int y)
{
    static const unsigned char *cached;
    static int ax, ay, w, h, valid;
    if (cached != bp->fmtowns_graphics_bytes) {
        CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
        unsigned char art[1024];
        cached = bp->fmtowns_graphics_bytes;
        valid = csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
            bp->fmtowns_graphics_size, 18u, art, sizeof(art), &receipt) &&
            receipt.valid && f31_eye_zone(bp, receipt.width, receipt.height, &ax, &ay);
        w = receipt.width;
        h = receipt.height;
    }
    return valid && x >= ax && x < ax + w && y >= ay && y < ay + h;
}

/* F0805 -> F0175 -> F0161: a square beyond the map has no group.
 * The scroll still opens and substitutes NO CREATURE at the map edge.
 * Only the scroll text is synthetic; C023 and the layout are original. */
static void check_f31j_creature_scroll_edge(M11_GameViewState *view, int saved_session)
{
    CSB_V1_BootProfile *bp = view->csbBootProfile;
    CSB_V1_DungeonData *d;
    CSB_V1_Champion *champ;
    M11_GameViewState *saved;
    CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
    uint8_t panel[144 * 73], frame[320 * 200], old_scroll[2], old_text[2], old_words[12];
    uint8_t *scroll, *text, *words;
    char decoded[DM1_V1_SCROLL_TEXT_MAX_LENGTH];
    uint8_t unpacked[DM1_V1_SCROLL_TEXT_MAX_LENGTH];
    size_t unpacked_size = 0u;
    int ss = 0, ts = 0, vx, vy, wrong = 0, checked = 0;
    int old_x, old_y, old_dir;
    uint16_t old_slot;
    static const char marker[] = "CREANAME";
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) return;
    d = bp->runtime.dungeon_handle;
    /* A saved game may legitimately have no remaining scroll/text records. */
    if (saved_session && d && (d->thing_type_counts[THING_TYPE_SCROLL] <= 0 ||
        d->thing_type_counts[THING_TYPE_TEXTSTRING] <= 0 || d->text_word_count < 6)) return;
    CHECK(d && bp->runtime.party_state_valid &&
          bp->runtime.party_state.ChampionCount > 0 &&
          d->raw_data && d->text_data_base >= 0 &&
          d->raw_size >= 12 && d->text_data_base <= d->raw_size - 12 &&
          d->thing_type_counts[THING_TYPE_SCROLL] > 0 &&
          d->thing_type_counts[THING_TYPE_TEXTSTRING] > 0 &&
          d->text_word_count >= 6, "F31J creature-scroll fixture is available");
    if (!d || !bp->runtime.party_state_valid ||
        bp->runtime.party_state.ChampionCount <= 0 ||
        !d->raw_data || d->text_data_base < 0 || d->raw_size < 12 ||
        d->text_data_base > d->raw_size - 12 ||
        d->thing_type_counts[THING_TYPE_SCROLL] <= 0 ||
        d->thing_type_counts[THING_TYPE_TEXTSTRING] <= 0 ||
        d->text_word_count < 6) return;
    scroll = (uint8_t *)csb_v1_dungeon_get_thing_record(d, 0x1c00u, NULL, NULL, &ss);
    text = (uint8_t *)csb_v1_dungeon_get_thing_record(d, 0x0800u, NULL, NULL, &ts);
    CHECK(scroll && text && ss >= 4 && ts >= 4, "F31J scroll records exist");
    if (!scroll || !text || ss < 4 || ts < 4) return;
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
          bp->fmtowns_graphics_size, 23u, panel, sizeof(panel), &receipt) &&
          receipt.valid && receipt.width == 144 && receipt.height == 73,
          "F31J original C023 scroll panel");
    if (!receipt.valid || receipt.width != 144 || receipt.height != 73) return;
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31J allocate view snapshot");
    if (!saved) return;
    *saved = *view;
    words = d->raw_data + d->text_data_base;
    memcpy(old_scroll, scroll + 2, 2); memcpy(old_text, text + 2, 2);
    memcpy(old_words, words, sizeof(old_words));
    old_x = bp->runtime.party_x; old_y = bp->runtime.party_y; old_dir = bp->runtime.party_dir;
    champ = &bp->runtime.party_state.Champions[0];
    old_slot = champ->Slots[CHAMPION_SLOT_ACTION_HAND];
    memset(scroll + 2, 0, 2); memset(text + 2, 0, 2);
    /* F0168 first pass: A..P nibble pairs, then code 31. */
    {
        unsigned codes[18];
        for (int i = 0; i < 8; ++i) {
            unsigned c = (unsigned char)marker[i];
            codes[2*i] = c >> 4;
            codes[2*i+1] = c & 15u;
        }
        codes[16] = codes[17] = 31u;
        for (int i = 0; i < 6; ++i) {
            unsigned word = (codes[3*i] << 10) | (codes[3*i+1] << 5) | codes[3*i+2];
            words[2*i] = (uint8_t)word; words[2*i+1] = (uint8_t)(word >> 8);
        }
    }
    CHECK(csb_v1_runtime_decode_scroll_text_pc34(&bp->runtime, 0x1c00u,
          decoded, sizeof(decoded)) &&
          csb_v1_f31j_unpack_f0168_text((const uint8_t *)decoded, strlen(decoded) + 1u,
              unpacked, sizeof(unpacked), &unpacked_size) &&
          unpacked_size == sizeof(marker) - 1u && !strcmp((const char *)unpacked, marker),
          "F31J synthetic CREANAME decodes through F0168");
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = 0x1c00u;
    bp->runtime.party_x = bp->runtime.party_y = bp->runtime.party_dir = 0;
    view->inventoryPanelActive = 1; view->dm1InventoryChampionOrdinal = 1;
    if (view->world.party.championCount < 1) view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->v1EyePressActive = view->v1FoodWaterPanelActive = 0;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    memset(frame, 0x5a, sizeof(frame));
    f31_draw_source_frame(view, frame, 320, 200);
    /* The first five panel rows precede the C503 arrow/eye overlay. */
    for (int y = 0; y < 5; ++y) for (int x = 0; x < 144; ++x) {
        uint8_t c = panel[y * 144 + x];
        if (c == 8u) continue;
        ++checked;
        if (frame[(vy + 52 + y) * 320 + vx + 80 + x] != c) ++wrong;
    }
    CHECK(checked > 50 && !wrong, "F31J map-edge CREANAME retains C023");
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = old_slot;
    bp->runtime.party_x = old_x; bp->runtime.party_y = old_y; bp->runtime.party_dir = old_dir;
    memcpy(scroll + 2, old_scroll, 2); memcpy(text + 2, old_text, 2);
    memcpy(words, old_words, sizeof(old_words));
    *view = *saved; free(saved);
}

static void check_f31_english_scroll(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view->csbBootProfile;
    CSB_V1_DungeonData *d;
    CSB_V1_Champion *champ;
    M11_GameViewState *saved;
    unsigned short old;
    unsigned char frame[320 * 200], art[144 * 73];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    char text[DM1_V1_SCROLL_TEXT_MAX_LENGTH];
    int n, count = 0, first_len = 0, first_y, first_x, wrong = 0, tested = 0;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN) return;
    d = bp->runtime.dungeon_handle;
    CHECK(d && bp->runtime.party_state_valid &&
          bp->runtime.party_state.ChampionCount > 0, "F31E scroll has native party");
    if (!d || !bp->runtime.party_state_valid ||
        bp->runtime.party_state.ChampionCount <= 0) return;
    for (n = 0; n < d->thing_type_counts[THING_TYPE_SCROLL]; ++n) {
        if (!csb_v1_runtime_decode_scroll_text_pc34(&bp->runtime,
                (uint16_t)(0x1c00u | n), text, sizeof(text)) ||
            !strcmp(text, "MAGICMAP") || !strncmp(text, "MAGICMAP\n", 9) ||
            strstr(text, "CREANAME")) continue;
        int valid = 1;
        for (char *p = text; *p; ++p)
            if (*p != '\n' && ((unsigned char)*p < 32 || (unsigned char)*p > 126))
                valid = 0;
        if (valid && text[0] >= 'A' && text[0] <= 'Z') break;
    }
    CHECK(n < d->thing_type_counts[THING_TYPE_SCROLL], "F31E original ordinary scroll exists");
    if (n >= d->thing_type_counts[THING_TYPE_SCROLL]) return;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
          bp->fmtowns_graphics_size, 23u, art, sizeof(art), &receipt) &&
          receipt.valid && receipt.width == 144 && receipt.height == 73,
          "F31E original C023 scroll panel");
    if (!receipt.valid || receipt.width != 144 || receipt.height != 73) return;
    /* A full view includes the frozen raster pages. Keep the test snapshot
     * off the stack while the source renderer allocates its own workspace. */
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31 view snapshot allocation");
    if (!saved) return;
    *saved = *view;
    champ = &bp->runtime.party_state.Champions[0];
    old = champ->Slots[CHAMPION_SLOT_ACTION_HAND];
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = (uint16_t)(0x1c00u | n);
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->v1EyePressActive = view->v1FoodWaterPanelActive = 0;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    for (char *p = text; *p; ++p) if (*p == '\n') ++count;
    if (text[strlen(text) - 1] != '\n') ++count;
    while (text[first_len] && text[first_len] != '\n') ++first_len;
    if (strlen(text) >= 2 && text[strlen(text)-1] == '\n' &&
        text[strlen(text)-2] == '\n') --count;
    first_x = 163 - ((6 * first_len - 1) >> 1);
    first_y = 33 + 88 - ((7 * count - 2) >> 1);
    memset(frame, 0x5a, sizeof(frame));
    f31_draw_source_frame(view, frame, 320, 200);
    for (int y = 0; y < 73; ++y) for (int x = 0; x < 144; ++x) {
        int py = 33 + 52 + y, px = 80 + x;
        if (f31_arrow_area(bp, px - 0, py - 33)) continue;
        if (py >= first_y && py < first_y + count * 7) continue;
        if (art[y * 144 + x] == 8) continue;
        ++tested;
        if (frame[py * 320 + px] != art[y * 144 + x]) ++wrong;
    }
    for (int y = 0; y < 6; ++y) for (int x = 0; x < 6; ++x) {
        /* F0340 uses the scroll variant of uppercase letters. */
        unsigned char glyph = (unsigned char)text[0];
        if (glyph >= 'A' && glyph <= 'Z') glyph -= 64u;
        else if (glyph >= 0x7bu) glyph -= 96u;
        int bit = M11_Font_GetPixel(&view->originalFont,
            glyph * 8 + 3 + x, y);
        ++tested;
        if (frame[(first_y + y) * 320 + first_x + x] != (bit ? 0 : 15)) ++wrong;
    }
    if (wrong) fprintf(stderr, "F31E scroll pixels wrong=%d tested=%d text=%s\\n",
                       wrong, tested, text);
    CHECK(tested > 100 && !wrong, "F31E F0341 draws source C023 and centered native scroll text");
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = old;
    *view = *saved;
    free(saved);
}


static void check_f31_chest_pixels(M11_GameViewState *view, int saved_session)
{
    CSB_V1_BootProfile *bp = view->csbBootProfile;
    CSB_V1_DungeonData *d;
    CSB_V1_Champion *champ;
    M11_GameViewState *saved;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    unsigned short slots[8], chest = THING_NONE, old;
    unsigned char frame[320 * 200], panel[144 * 73], atlas[256 * 32];
    int n, count = 0, icon = -1, index = -1, vx, vy;
    int checked = 0, wrong = 0, icon_checked = 0;
    if (!bp || !bp->runtime.party_state_valid ||
        bp->runtime.party_state.ChampionCount < 1 ||
        !(d = bp->runtime.dungeon_handle)) return;
    for (n = 0; n < d->thing_type_counts[THING_TYPE_CONTAINER]; ++n) {
        unsigned short candidate = (unsigned short)((THING_TYPE_CONTAINER << 10) | n);
        count = csb_v1_boot_runtime_read_container_slots_pc34(bp, candidate, slots);
        if (count <= 0) continue;
        for (int i = 0; i < 8; ++i) {
            if (slots[i] == THING_NONE || slots[i] == THING_ENDOFLIST) continue;
            icon = csb_v1_boot_runtime_object_icon_index_pc34(bp, slots[i]);
            if (icon >= 0 && icon < 224) { index = i; break; }
        }
        if (index >= 0) { chest = candidate; break; }
    }
    /* A resumed campaign can legitimately contain no nonempty chest.
     * The new-game route still requires the original chest fixture. */
    if (saved_session && chest == THING_NONE) {
        puts("SKIP: F31 saved dungeon has no nonempty chest");
        return;
    }
    CHECK(chest != THING_NONE && index >= 0, "F31 original nonempty chest");
    if (chest == THING_NONE || index < 0) return;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
        bp->fmtowns_graphics_size, 25u, panel, sizeof(panel), &receipt) &&
        receipt.valid && receipt.width == 144 && receipt.height == 73,
        "F31 C025 original chest panel");
    if (!receipt.valid || receipt.width != 144 || receipt.height != 73) return;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
        bp->fmtowns_graphics_size, (uint16_t)(42 + icon / 32), atlas,
        sizeof(atlas), &receipt) && receipt.valid && receipt.width >= 256 &&
        receipt.height >= 32, "F31 original chest icon atlas");
    if (!receipt.valid || receipt.width < 256 || receipt.height < 32) return;
    /* A full view includes the frozen raster pages. Keep the test snapshot
     * off the stack while the source renderer allocates its own workspace. */
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31 view snapshot allocation");
    if (!saved) return;
    *saved = *view;
    champ = &bp->runtime.party_state.Champions[0];
    old = champ->Slots[CHAMPION_SLOT_ACTION_HAND];
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = chest;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->v1EyePressActive = view->v1FoodWaterPanelActive = 0;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    view->v1OpenChestThing = chest;
    view->v1OpenChestSlotsValid = 0;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    memset(frame, 0x5a, sizeof(frame));
    f31_draw_source_frame(view, frame, 320, 200);
    for (int y = 0; y < 73; ++y) for (int x = 0; x < 144; ++x) {
        int px = vx + 80 + x, py = vy + 52 + y, occupied = 0;
        for (int i = 0; i < 8; ++i) {
            int sx = vx + bp->fmtowns_inventory_rectangle_x[30+i];
            int sy = vy + bp->fmtowns_inventory_rectangle_y[30+i];
            if (slots[i] != THING_NONE && slots[i] != THING_ENDOFLIST &&
                px >= sx && px < sx + 16 && py >= sy && py < sy + 16)
                occupied = 1;
        }
        if (occupied || f31_arrow_area(bp, px - vx, py - vy) ||
            panel[y * 144 + x] == 8) continue;
        ++checked;
        if (frame[py * 320 + px] != panel[y * 144 + x]) ++wrong;
    }
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
        int px = vx + bp->fmtowns_inventory_rectangle_x[30+index] + x;
        int py = vy + bp->fmtowns_inventory_rectangle_y[30+index] + y;
        int sx = (icon & 15) * 16 + x, sy = ((icon & 31) >> 4) * 16 + y;
        ++icon_checked;
        if (frame[py * 320 + px] != atlas[sy * receipt.width + sx]) ++wrong;
    }
    if (wrong) fprintf(stderr, "F31 chest pixels wrong=%d panel=%d icon=%d\n",
                       wrong, checked, icon_checked);
    CHECK(checked > 1000 && icon_checked == 256 && !wrong,
          "F31 F0333 draws original C025 and opaque C537 chest icons");
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = old;
    *view = *saved;
    free(saved);
}
/* Independent C696 C101/C503 record reader for the F0339 oracle. */
static int f31_panel_child_zone(const CSB_V1_BootProfile *bp, unsigned zone,
                                int w, int h, int *x, int *y)
{
    const unsigned char *p = bp->fmtowns_layout696_bytes;
    size_t size = bp->fmtowns_layout696_size, off;
    unsigned ranges;
    int px = -1, py = -1, ax = 0, ay = 0, type = -1, parent = -1;
    if (!p || size < 4 || (p[0] | p[1] << 8) != 0xfc0d) return 0;
    ranges = p[2] | p[3] << 8;
    if (ranges > (size - 4) / 4) return 0;
    off = 4 + 4 * (size_t)ranges;
    for (unsigned r = 0; r < ranges; ++r) {
        unsigned first = p[4+4*r] | p[5+4*r] << 8;
        unsigned last = p[6+4*r] | p[7+4*r] << 8;
        if (last < first || (size_t)(last-first+1) > (size-off)/8) return 0;
        for (unsigned n = first; n <= last; ++n, off += 8) {
            const unsigned char *q = p + off;
            if (n == 101) {
                px = (int16_t)(q[4] | q[5] << 8) - 72;
                py = (int16_t)(q[6] | q[7] << 8) - 37;
            }
            if (n == zone) {
                type = q[0] | q[1] << 8;
                parent = q[2] | q[3] << 8;
                ax = (int16_t)(q[4] | q[5] << 8);
                ay = (int16_t)(q[6] | q[7] << 8);
            }
        }
    }
    if (px < 0 || py < 0 || parent != 101 || type < 0 || type > 8) return 0;
    if (type == 0 || type == 5 || type == 7) ax -= (w+1)/2;
    if (type == 2 || type == 3) ax -= w-1;
    if (type == 0 || type == 6 || type == 8) ay -= (h+1)/2;
    if (type == 3 || type == 4 || type == 7) ay -= h-1;
    if (type == 6) ax -= w-1;
    *x = px+ax; *y = py+ay;
    return *x >= 0 && *y >= 0 && *x+w <= 224 && *y+h <= 136;
}

static int f31_eye_zone(const CSB_V1_BootProfile *bp, int w, int h,
                        int *x, int *y)
{
    return f31_panel_child_zone(bp, 503u, w, h, x, y);
}

/* F0342 draws the same C020/C029/C505 artwork in both F31 editions.
 * Text is deliberately unavailable in this isolated presentation fixture. */
/* F0351 uses native current/max values, not the DM1 party mirror. */
static void check_f31_english_statistics(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view ? view->csbBootProfile : NULL;
    M11_GameViewState *saved;
    CSB_V1_Champion *champ;
    unsigned short old_current, old_maximum;
    unsigned char frame[320 * 200];
    int sx, sy, tx, ty, vx, vy, wrong = 0, tested = 0;
    if (!bp || (bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
                bp->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        !bp->runtime.party_state_valid || !bp->runtime.party_state.ChampionCount)
        return;
    CHECK(f31_panel_child_zone(bp, 557u, 1, 1, &sx, &sy) &&
          f31_panel_child_zone(bp, 559u, 1, 1, &tx, &ty),
          "F31E F0351 resolves C557/C559 from original C696");
    if (!f31_panel_child_zone(bp, 557u, 1, 1, &sx, &sy) ||
        !f31_panel_child_zone(bp, 559u, 1, 1, &tx, &ty)) return;
    /* A full view includes the frozen raster pages. Keep the test snapshot
     * off the stack while the source renderer allocates its own workspace. */
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31 view snapshot allocation");
    if (!saved) return;
    *saved = *view;
    champ = &bp->runtime.party_state.Champions[0];
    old_current = champ->Statistics[0][CSB_V1_STAT_CUR];
    old_maximum = champ->Statistics[0][CSB_V1_STAT_MAX];
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->v1EyePressActive = view->v1ChampionStatsPanelActive = 1;
    view->v1FoodWaterPanelActive = view->v1ObjectDescriptionPanelActive = 0;
    view->leaderHandObjectPresent = 0;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    for (int pass = 0; pass < 3; ++pass) {
        const unsigned char color = pass == 0 ? 8u : pass == 1 ? 7u : 13u;
        champ->Statistics[0][CSB_V1_STAT_CUR] = pass == 0 ? 42 : pass == 1 ? 52 : 50;
        champ->Statistics[0][CSB_V1_STAT_MAX] = 50;
        memset(frame, 0x5a, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        /* F31J's F0818 also routes ASCII STRENGTH to M653. Check the
         * label itself as well as the numeric color, using the media font. */
        for (int y = 0; y < 6; ++y) for (int x = 0; x < 6; ++x) {
            int bit = M11_Font_GetPixel(&view->originalFont, 'S' * 8 + 3 + x, y);
            int px = vx + sx + x, py = vy + ty - 4 + y;
            ++tested;
            if (px < 0 || px >= 320 || py < 0 || py >= 200 ||
                frame[py * 320 + px] != (bit ? 13u : 12u)) ++wrong;
        }
        /* F0644 writes six-pixel cells with baseline y+1, background 12.
         * F0288 pads the value to three characters. */
        for (int y = 0; y < 6; ++y) for (int x = 0; x < 6; ++x) {
            unsigned char ch = pass == 0 ? '4' : pass == 1 ? '5' : '5';
            int bit = M11_Font_GetPixel(&view->originalFont, ch * 8 + 3 + x, y);
            int px = vx + tx + 6 + x, py = vy + ty - 4 + y;
            ++tested;
            if (px < 0 || px >= 320 || py < 0 || py >= 200 ||
                frame[py * 320 + px] != (bit ? color : 12u)) ++wrong;
        }
    }
    CHECK(tested == 216 && !wrong,
          "F31E/J F0351 paints native ASCII labels and colored statistics");
    champ->Statistics[0][CSB_V1_STAT_CUR] = old_current;
    champ->Statistics[0][CSB_V1_STAT_MAX] = old_maximum;
    *view = *saved;
    free(saved);
}

/* F0304/F0351/F0353 share G2016, indexed by champion and base skill. */
static void check_f31_recent_skill_highlight(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view ? view->csbBootProfile : NULL;
    CSB_V1_F31InventorySlotRectangle face[2];
    CSB_V1_Champion champion;
    uint8_t flags[CSB_V1_MAX_CHAMPIONS][4];
    M11_GameViewState *saved;
    unsigned char frame[320 * 200];
    int sx, sy, vx, vy;
    if (!bp || bp->variant_id != CSB_V1_VARIANT_FMTOWNS_EN ||
        !bp->runtime.party_state_valid || !bp->runtime.party_state.ChampionCount ||
        !f31_panel_child_zone(bp, 557u, 1, 1, &sx, &sy) ||
        !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) return;
    /* A full view includes the frozen raster pages. Keep the test snapshot
     * off the stack while the source renderer allocates its own workspace. */
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31 view snapshot allocation");
    if (!saved) return;
    *saved = *view;
    champion = bp->runtime.party_state.Champions[0];
    memcpy(flags, bp->runtime.skill_recently_upgraded, sizeof(flags));
    CSB_V1_Champion *c = &bp->runtime.party_state.Champions[0];
    c->SkillExperienceValid = 1;
    memset(c->SkillExperience, 0, sizeof(c->SkillExperience));
    c->SkillExperience[0] = 500;
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
    c->Slots[CSB_V1_SLOT_NECK] = THING_NONE;
    memset(bp->runtime.skill_recently_upgraded, 0, sizeof(flags));
    bp->runtime.skill_recently_upgraded[0][0] = 1;
    bp->runtime.skill_recently_upgraded[1][2] = 1;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->v1EyePressActive = view->v1ChampionStatsPanelActive = 1;
    view->v1FoodWaterPanelActive = view->v1ObjectDescriptionPanelActive = 0;
    view->leaderHandObjectPresent = 0;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    for (int pass = 0; pass < 2; ++pass) {
        int wrong = 0;
        memset(frame, 0x5a, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        for (int y = 0; y < 6; ++y) for (int x = 0; x < 6; ++x) {
            int bit = M11_Font_GetPixel(&view->originalFont, 'N' * 8 + 3 + x, y);
            int px = vx + sx + x, py = vy + sy - 4 + y;
            if (px < 0 || px >= 320 || py < 0 || py >= 200 ||
                frame[py * 320 + px] != (bit ? (pass ? 13u : 7u) : 12u)) ++wrong;
        }
        /* F0351 concatenates the NUL-terminated G0428 rank, one space,
         * and G0417. NEOPHYTE has eight characters, so F starts at 9. */
        for (int y = 0; y < 6; ++y) for (int x = 0; x < 6; ++x) {
            int bit = M11_Font_GetPixel(&view->originalFont, 'F' * 8 + 3 + x, y);
            int px = vx + sx + 9 * 6 + x, py = vy + sy - 4 + y;
            if (px < 0 || px >= 320 || py < 0 || py >= 200 ||
                frame[py * 320 + px] != (bit ? (pass ? 13u : 7u) : 12u)) ++wrong;
        }
        CHECK(!wrong, "F31E F0351 paints recently upgraded base skills green until eye release");
        if (!pass) {
            (void)M11_GameView_HandlePointerButtonRelease(view,
                vx + face[1].x + 1, vy + face[1].y + 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
            CHECK(view->dm1EyeLookingIcon == 2 && !view->v1EyePressActive,
                  "F31 F0353 retains the released eye until inventory changes");
            CHECK(!bp->runtime.skill_recently_upgraded[0][0] &&
                  bp->runtime.skill_recently_upgraded[1][2],
                  "F0353 clears only the viewed champion's highlights");
            view->v1EyePressActive = view->v1ChampionStatsPanelActive = 1;
        }
    }
    bp->runtime.party_state.Champions[0] = champion;
    memcpy(bp->runtime.skill_recently_upgraded, flags, sizeof(flags));
    *view = *saved;
    free(saved);
}

static void check_f31_object_surfaces(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view ? view->csbBootProfile : NULL;
    M11_GameViewState *saved;
    CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
    DM1_V1_ObjectIconSourceZonePc34 zone;
    unsigned char panel[144*73], circle[26*26], atlas[256*32], frame[320*200];
    uint16_t food;
    int icon = -1, cx, cy, ix, iy, vx, vy, wrong = 0, checked = 0;
    if (!bp || !bp->runtime.party_state_valid) return;
    food = f31_find_original_food_thing(&bp->runtime, &icon);
    CHECK(food != THING_NONE && icon >= 168 && icon <= 175 &&
          dm1_v1_object_icon_source_zone_pc34(icon, &zone) &&
          f31_panel_child_zone(bp, 504u, 26, 26, &cx, &cy) &&
          f31_panel_child_zone(bp, 505u, 16, 16, &ix, &iy),
          "F31 F0342 resolves original object and native C504/C505");
    if (food == THING_NONE || icon < 0 ||
        !dm1_v1_object_icon_source_zone_pc34(icon, &zone) ||
        !f31_panel_child_zone(bp, 504u, 26, 26, &cx, &cy) ||
        !f31_panel_child_zone(bp, 505u, 16, 16, &ix, &iy)) return;
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
              bp->fmtowns_graphics_size, 20u, panel, sizeof(panel), &receipt) &&
              receipt.valid && receipt.width == 144 && receipt.height == 73,
          "F31 F0342 decodes C020");
    if (!receipt.valid || receipt.width != 144 || receipt.height != 73) return;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
              bp->fmtowns_graphics_size, 29u, circle, sizeof(circle), &receipt) &&
              receipt.valid && receipt.width == 26 && receipt.height == 26,
          "F31 F0342 decodes C029");
    if (!receipt.valid || receipt.width != 26 || receipt.height != 26) return;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
              bp->fmtowns_graphics_size, (uint16_t)zone.graphic_index,
              atlas, sizeof(atlas), &receipt) && receipt.valid &&
              receipt.width == 256 && receipt.height == 32,
          "F31 F0332 resolves original object atlas");
    if (!receipt.valid || receipt.width != 256 || receipt.height != 32) return;
    /* A full view includes the frozen raster pages. Keep the test snapshot
     * off the stack while the source renderer allocates its own workspace. */
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31 view snapshot allocation");
    if (!saved) return;
    *saved = *view;
    view->inventoryPanelActive = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->v1FoodWaterPanelActive = view->v1ObjectDescriptionPanelActive = 0;
    view->v1EyePressActive = 1;
    view->leaderHandObjectPresent = 1;
    view->leaderHandThing = food;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    memset(frame, 0x5a, sizeof(frame));
    f31_draw_source_frame(view, frame, 320, 200);
    for (int y = 0; y < 73; ++y) for (int x = 0; x < 144; ++x) {
        int px = x + 80, py = y + 52;
        unsigned char pixel = panel[y*144+x];
        if (pixel == 8 || (px >= cx && px < cx+26 && py >= cy && py < cy+26) ||
            (px >= 80 && px < 103 && py >= 52 && py < 70)) continue;
        ++checked;
        if (frame[(vy+py)*320+vx+px] != pixel) ++wrong;
    }
    for (int y = 0; y < 26; ++y) for (int x = 0; x < 26; ++x) {
        int px = cx+x, py = cy+y;
        unsigned char pixel = circle[y*26+x];
        if (pixel == 12 || (px >= ix && px < ix+16 && py >= iy && py < iy+16))
            continue;
        ++checked;
        if (frame[(vy+py)*320+vx+px] != pixel) ++wrong;
    }
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
        ++checked;
        if (frame[(vy+iy+y)*320+vx+ix+x] !=
            (atlas[(zone.y+y)*256+zone.x+x] & 15u)) ++wrong;
    }
    CHECK(checked > 100 && !wrong,
          "F31 F0342 presents native C020/C029/C505 without a text font");
    *view = *saved;
    free(saved);
}

static void check_f31_object_panel_indicator(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view->csbBootProfile;
    CSB_V1_DungeonData *d;
    CSB_V1_Champion *champ;
    M11_GameViewState *saved;
    uint16_t old, chest;
    unsigned char frame[320*200], art[1024];
    int vx, vy;
    if (!bp || !bp->runtime.party_state_valid ||
        bp->runtime.party_state.ChampionCount < 1 ||
        !(d = bp->runtime.dungeon_handle) ||
        !d->thing_type_counts[THING_TYPE_CONTAINER]) return;
    chest = (uint16_t)(THING_TYPE_CONTAINER << 10);
    champ = &bp->runtime.party_state.Champions[0];
    /* A full view includes the frozen raster pages. Keep the test snapshot
     * off the stack while the source renderer allocates its own workspace. */
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31 view snapshot allocation");
    if (!saved) return;
    *saved = *view;
    old = champ->Slots[CHAMPION_SLOT_ACTION_HAND];
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = chest;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->v1FoodWaterPanelActive = 0;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    view->v1OpenChestThing = chest;
    view->v1OpenChestSlotsValid = 0;
    view->leaderHandObjectPresent = 1;
    view->leaderHandThing = chest;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    for (int eye = 0; eye <= 1; ++eye) {
        CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
        int x, y, checked = 0, wrong = 0;
        view->v1EyePressActive = eye;
        CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
            bp->fmtowns_graphics_size, eye ? 19 : 18, art, sizeof(art), &receipt) &&
            receipt.valid && f31_eye_zone(bp, receipt.width, receipt.height, &x, &y),
            "F31 C503 source indicator geometry");
        if (!receipt.valid || !f31_eye_zone(bp, receipt.width, receipt.height, &x, &y))
            continue;
        memset(frame, 0x5a, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        for (int j = 0; j < receipt.height; ++j) for (int i = 0; i < receipt.width; ++i) {
            unsigned char pixel = art[j*receipt.width+i];
            if (pixel == 8) continue;
            ++checked;
            if (frame[(vy+y+j)*320+vx+x+i] != pixel) ++wrong;
        }
        if (wrong) fprintf(stderr, "F31 C503 eye=%d wrong=%d checked=%d\n", eye, wrong, checked);
        CHECK(checked > 0 && !wrong, "F31 F0339 draws source C018/C019 at C503");
    }
    /* F0352 sends every held Thing to F0342. Even if the native
     * text cannot be rendered, F0339 still draws C019. Use an actual
     * food Thing and isolate the indicator from the description body. */
    {
        int icon = -1;
        uint16_t food = f31_find_original_food_thing(&bp->runtime, &icon);
        CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
        int x, y, checked = 0, wrong = 0;
        CHECK(food != THING_NONE && icon >= 168 && icon <= 175,
              "F31 C019 uses an original ordinary food Thing");
        view->v1EyePressActive = 1;
        view->v1ObjectDescriptionPanelActive = 0;
        view->leaderHandObjectPresent = 1;
        view->leaderHandThing = food;
        CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
            bp->fmtowns_graphics_size, 19, art, sizeof(art), &receipt) &&
            receipt.valid && f31_eye_zone(bp, receipt.width, receipt.height, &x, &y),
            "F31 C019 resolves native source geometry");
        if (food != THING_NONE && receipt.valid &&
            f31_eye_zone(bp, receipt.width, receipt.height, &x, &y)) {
            memset(frame, 0x5a, sizeof(frame));
            f31_draw_source_frame(view, frame, 320, 200);
            for (int j = 0; j < receipt.height; ++j)
                for (int i = 0; i < receipt.width; ++i) {
                    unsigned char pixel = art[j*receipt.width+i];
                    if (pixel == 8) continue;
                    ++checked;
                    if (frame[(vy+y+j)*320+vx+x+i] != pixel) ++wrong;
                }
            CHECK(checked > 0 && wrong == 0,
                  "F31 F0339 draws C019 for ordinary held objects without text");
        }
    }
    champ->Slots[CHAMPION_SLOT_ACTION_HAND] = old;
    *view = *saved;
    free(saved);
}

/* PANEL.C F0352/F0353: C203/C202 are opaque 16x16 icon atlas
 * crops, positioned by C546 in the original C696 layout. */
static void check_f31_eye_button(M11_GameViewState *view)
{
    CSB_V1_BootProfile *bp = view->csbBootProfile;
    CSB_V1_F31InventorySlotRectangle face[2];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    M11_GameViewState *saved;
    unsigned char frame[320*200], atlas[256*32], panel[224*136];
    int vx, vy;
    if (!bp || !csb_v1_media720_f0635_f31_face_rectangles(
            bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size, 0, face)) {
        CHECK(0, "F31 C546 eye zone");
        return;
    }
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
        bp->fmtowns_graphics_size, 48, atlas, sizeof(atlas), &receipt) &&
        receipt.valid && receipt.width == 256 && receipt.height == 32,
        "F31 original C048 icon atlas");
    if (!receipt.valid || receipt.width != 256 || receipt.height != 32) return;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(csb_v1_fmtowns_graphics_decode_item(bp->fmtowns_graphics_bytes,
        bp->fmtowns_graphics_size, 17, panel, sizeof(panel), &receipt) &&
        receipt.valid && receipt.width == 224 && receipt.height == 136,
        "F31 original C017 inventory");
    if (!receipt.valid || receipt.width != 224 || receipt.height != 136) return;
    saved = malloc(sizeof(*saved));
    CHECK(saved != NULL, "F31 view snapshot allocation");
    if (!saved) return;
    *saved = *view;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->candidateMirrorPanelActive = view->dm1PressingMouth = 0;
    view->dialogOverlayActive = view->mapOverlayActive = 0;
    csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
    for (int eye = 0; eye < 3; ++eye) {
        /* F0355 uses C017. F0352/F0353 blit C203/C202 respectively. */
        int icon = eye == 1 ? 203 : 202, wrong = 0;
        view->v1EyePressActive = eye == 1;
        view->dm1EyeLookingIcon = eye == 2 ? 2 : 0;
        memset(frame, 0x5a, sizeof(frame));
        f31_draw_source_frame(view, frame, 320, 200);
        for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
            int sx = (icon & 15)*16 + x, sy = ((icon & 31)>>4)*16 + y;
            unsigned char expected = eye == 0
                ? panel[(face[1].y+y)*224+face[1].x+x] : atlas[sy*256+sx];
            if (frame[(vy+face[1].y+y)*320+vx+face[1].x+x] != expected) ++wrong;
        }
        if (wrong) fprintf(stderr, "F31 C546 eye=%d wrong=%d\n", eye, wrong);
        CHECK(!wrong, "F31 C546 presents opaque C202/C203 source pixels");
    }
    *view = *saved;
    free(saved);
}

/* PANEL.C F0337 scans action before ready, then sorts only four
 * entries. The fifth contribution depends on the original hand order. */
static void check_csb_f0337_hand_order(void)
{
    static const unsigned char charges[8] = {8, 5, 3, 5, 6, 1, 2, 6};
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    M11_GameViewState *view = calloc(1, sizeof(*view));
    uint8_t records[8 * 4] = {0};
    if (!profile || !dungeon || !view) {
        CHECK(0, "F0337 synthetic hand-order fixture allocated");
        free(view); free(dungeon); free(profile);
        return;
    }
    dungeon->raw_data = records;
    dungeon->raw_size = sizeof(records);
    dungeon->level_count = 1;
    dungeon->map_experience_multiplier[0] = 1;
    dungeon->thing_type_counts[THING_TYPE_WEAPON] = 8;
    profile->runtime.dungeon_handle = dungeon;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 4;
    for (int i = 0; i < 8; ++i) {
        unsigned int word = 0x8002u | ((unsigned int)charges[i] << 10);
        records[i * 4 + 2] = (uint8_t)word; /* object subtype 2: torch */
        records[i * 4 + 3] = (uint8_t)(word >> 8);
        profile->runtime.party_state.Champions[i / 2].Slots[1 - (i % 2)] =
            (uint16_t)((THING_TYPE_WEAPON << 10) | i);
    }
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    /* Source total 99 selects C00. Reversing each hand pair gives 98,
     * selecting C01, because the first unsorted remainder changes. */
    CHECK(M11_GameView_GetDungeonPaletteIndex(view) == 0,
          "CSB F0337 uses action-before-ready hand order for light");
    free(view); free(dungeon); free(profile);
}

/* F0355 draws F0291's body slots before C040 covers the right panel.
 * Decode the original frame and icon atlas independently of the compositor. */
static int f31_check_candidate_body_slots(M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    const CSB_V1_Champion *champ;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t actual[320 * 200], decoded[320 * 200];
    int owner, vx, vy, checked = 0;
    if (!view || !view->candidateMirrorPanelActive ||
        !(profile = view->csbBootProfile) ||
        !profile->runtime.party_state_valid ||
        !profile->fmtowns_inventory_rectangles_valid) return 0;
    owner = view->candidateMirrorPartyIndex;
    if (owner < 0 || owner >= profile->runtime.party_state.ChampionCount ||
        owner >= CHAMPION_MAX_PARTY ||
        profile->runtime.candidate_champion_ordinal != owner + 1) return 0;
    champ = &profile->runtime.party_state.Champions[owner];
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    f31_draw_source_frame(view, actual, 320, 200);
    for (int slot = 0; slot < 6; ++slot) {
        int x = vx + profile->fmtowns_inventory_rectangle_x[slot];
        int y = vy + profile->fmtowns_inventory_rectangle_y[slot];
        int frame = slot == 1 && profile->runtime.acting_champion_ordinal == owner + 1
            ? 35 : (champ->Wounds & (1u << slot)) ? 34 : 33;
        uint16_t thing = champ->Slots[slot];
        int icon = thing == THING_NONE || thing == THING_ENDOFLIST
            ? 212 + slot * 2 + ((champ->Wounds >> slot) & 1u)
            : csb_v1_runtime_object_icon_index(&profile->runtime, thing);
        if (slot == 1 && icon == 144) ++icon;
        if (x < 1 || y < 1 || x + 17 >= 320 || y + 17 >= 200 || icon < 0)
            return 0;
        if (!csb_v1_fmtowns_graphics_decode_item(profile->fmtowns_graphics_bytes,
                profile->fmtowns_graphics_size, (uint16_t)frame, decoded,
                sizeof(decoded), &receipt) || !receipt.valid ||
            receipt.width != 18 || receipt.height != 18) return 0;
        for (int row = 0; row < 18; ++row)
            for (int col = 0; col < 18; ++col) {
                uint8_t pixel = decoded[row * 18 + col];
                if ((row && row < 17 && col && col < 17) || pixel == 12) continue;
                if (actual[(y - 1 + row) * 320 + x - 1 + col] != pixel) return 0;
                ++checked;
            }
        if (!csb_v1_fmtowns_graphics_decode_item(profile->fmtowns_graphics_bytes,
                profile->fmtowns_graphics_size, (uint16_t)(42 + icon / 32),
                decoded, sizeof(decoded), &receipt) || !receipt.valid ||
            receipt.width < 256 || receipt.height < 32) return 0;
        for (int row = 0; row < 16; ++row)
            for (int col = 0; col < 16; ++col) {
                int sx = (icon & 15) * 16 + col;
                int sy = ((icon & 31) >> 4) * 16 + row;
                if (actual[(y + row) * 320 + x + col] !=
                    decoded[sy * receipt.width + sx]) return 0;
                ++checked;
            }
    }
    return checked > 6 * 256;
}

/* F0456 hatches the two right-column source zones after F0280.
 * The native EGB checker writes black at screen-anchored even parity. */
static int f31_check_candidate_disabled_controls(M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    uint8_t actual[320 * 200];
    int japanese, tops[2], heights[2], visible[2] = {0, 0};
    if (!view || !view->candidateMirrorPanelActive ||
        !(profile = view->csbBootProfile) ||
        profile->runtime.magic_caster_index != 0 || !view->spellPanelOpen)
        return 0;
    japanese = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
    tops[0] = japanese ? 50 : 42;
    tops[1] = japanese ? 85 : 77;
    heights[0] = 33;
    heights[1] = japanese ? 72 : 45;
    f31_draw_source_frame(view, actual, 320, 200);
    for (int zone = 0; zone < 2; ++zone)
        for (int y = tops[zone]; y < tops[zone] + heights[zone]; ++y)
            for (int x = 233; x < 320; ++x) {
                uint8_t pixel = actual[y * 320 + x];
                if (((x ^ y) & 1) == 0) {
                    if (pixel != 0) return 0;
                } else if (pixel != 0) ++visible[zone];
            }
    return visible[0] > 0 && visible[1] > 0;
}

static void f31_check_candidate_cursor(M11_GameViewState *view)
{
    const char *path = getenv("FIRESTAFF_CSB_FMTOWNS_CURSOR_EXE");
    const CSB_V1_BootProfile *profile = view->csbBootProfile;
    char discovered[512];
    uint8_t arrow[324], hand[324], frame[320 * 200], expected[320 * 200];
    uint8_t *exe;
    FILE *f;
    long length;
    int japanese, old_known, old_x, old_y, old_mode;
    if (!path || !*path) {
        const char *end = strstr(profile->graphics_path, "::");
        size_t n = end ? (size_t)(end - profile->graphics_path) :
                         strlen(profile->graphics_path);
        if (n >= sizeof(discovered)) return;
        memcpy(discovered, profile->graphics_path, n); discovered[n] = 0;
        char *slash = strrchr(discovered, '/');
        if (!slash) return;
        *slash = 0;
        char directory[512];
        snprintf(directory, sizeof(directory), "%s", discovered);
        snprintf(discovered, sizeof(discovered), "%s/fmtowns_iso/%s", directory,
            profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA ? "CHTWJ.EXP" : "CHTWE.EXP");
        f = fopen(discovered, "rb");
        if (!f) return; /* Optional extracted executable. */
        fclose(f);
        path = discovered;
    }
    f = fopen(path, "rb");
    if (!f) { CHECK(0, "F31 cursor executable exists"); return; }
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        fseek(f, 0, SEEK_SET)) { fclose(f); CHECK(0, "F31 cursor executable size"); return; }
    exe = malloc((size_t)length);
    if (!exe) { fclose(f); CHECK(0, "F31 cursor allocation"); return; }
    japanese = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
    int valid = fread(exe, 1, (size_t)length, f) == (size_t)length &&
        csb_v1_fmtowns_cursor_decode(exe, (size_t)length, japanese, arrow, hand);
    fclose(f);
    CHECK(valid, "F31 cursor loads authenticated executable");
    if (!valid) { free(exe); return; }
    exe[0] ^= 1u;
    CHECK(!csb_v1_fmtowns_cursor_decode(exe, (size_t)length, japanese, arrow, hand),
          "F31 cursor rejects modified executable");
    free(exe);
    old_known = view->pointerPositionKnown; old_x = view->pointerX;
    old_y = view->pointerY; old_mode = view->presentationMode;
    view->pointerPositionKnown = 1; view->pointerX = 112; view->pointerY = 80;
    view->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    CHECK(M11_GameView_CsbFmtownsCursorReady(view), "F31 candidate owns source cursor");
    memset(frame, 12, sizeof(frame)); memset(expected, 12, sizeof(expected));
    for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x)
        if (arrow[y * 18 + x] != 1)
            expected[(80 + y) * 320 + 112 + x] = arrow[y * 18 + x];
    M11_GameView_DrawLeaderHandCursor(view, frame, 320, 200);
    CHECK(memcmp(frame, expected, sizeof(frame)) == 0, "F31 source arrow raster");
    {
        int candidate = view->candidateMirrorPanelActive;
        int inventory = view->inventoryPanelActive;
        view->candidateMirrorPanelActive = 0;
        view->inventoryPanelActive = 0;
        view->pointerX = 100; view->pointerY = 100;
        memset(frame, 12, sizeof(frame)); memset(expected, 12, sizeof(expected));
        for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x)
            if (hand[y * 18 + x] != 1)
                expected[(100 + y) * 320 + 100 + x] = hand[y * 18 + x];
        M11_GameView_DrawLeaderHandCursor(view, frame, 320, 200);
        CHECK(memcmp(frame, expected, sizeof(frame)) == 0, "F31 dungeon hand raster");
        {
            CSB_V1_BootProfile *mutable_profile = (CSB_V1_BootProfile *)profile;
            int leader = mutable_profile->runtime.leader_index;
            mutable_profile->runtime.leader_index = -1;
            memset(frame, 12, sizeof(frame)); memset(expected, 12, sizeof(expected));
            for (int y = 0; y < 18; ++y) for (int x = 0; x < 18; ++x)
                if (arrow[y * 18 + x] != 1)
                    expected[(100 + y) * 320 + 100 + x] = arrow[y * 18 + x];
            M11_GameView_DrawLeaderHandCursor(view, frame, 320, 200);
            CHECK(memcmp(frame, expected, sizeof(frame)) == 0,
                  "F0282 without a leader restores the arrow");
            mutable_profile->runtime.leader_index = leader;
        }
        CHECK(!csb_v1_fmtowns_cursor_is_hand(280, 100, 1, 0, 1) &&
              !csb_v1_fmtowns_cursor_is_hand(10, 5, 1, 0, 1) &&
              !csb_v1_fmtowns_cursor_is_hand(10, 15, 1, 1, 1) &&
              csb_v1_fmtowns_cursor_is_hand(10, 15, 1, 0, 1),
              "F0073 selects pointer by source zones");
        view->candidateMirrorPanelActive = candidate;
        view->inventoryPanelActive = inventory;
    }
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    CHECK(!M11_GameView_CsbFmtownsCursorReady(view), "Modern retains host cursor");
    view->presentationMode = old_mode; view->pointerPositionKnown = old_known;
    view->pointerX = old_x; view->pointerY = old_y;
}

/* Use the original F31 mirror sensor and object tables, with a private
 * dungeon copy to exercise equipment absent from the prison's mirror cell. */
static void f31_check_original_equipment_staging(CSB_V1_BootProfile *profile)
{
    CSB_V1_DungeonData dungeon = *profile->runtime.dungeon_handle;
    CSB_V1_RuntimeProfile *copy = malloc(sizeof(*copy));
    uint8_t *raw = malloc((size_t)dungeon.raw_size);
    int x = profile->runtime.party_x, y = profile->runtime.party_y - 1;
    int head, type, size, weapon, armour, cell, expected = -1;
    uint8_t *sensor, *w, *a;
    if (!copy || !raw) { free(copy); free(raw); CHECK(0, "F31 equipment fixture allocation"); return; }
    memcpy(raw, dungeon.raw_data, (size_t)dungeon.raw_size);
    dungeon.raw_data = raw;
    *copy = profile->runtime;
    copy->dungeon_handle = &dungeon;
    head = csb_v1_dungeon_get_first_thing(&dungeon, copy->current_level, x, y);
    sensor = head >= 0 ? (uint8_t *)csb_v1_dungeon_get_thing_record(
        &dungeon, (uint16_t)head, &type, NULL, &size) : NULL;
    if (!sensor || type != THING_TYPE_SENSOR || size < 4 ||
        dungeon.thing_type_counts[THING_TYPE_WEAPON] < 1 ||
        dungeon.thing_type_counts[THING_TYPE_ARMOUR] < 1) {
        CHECK(0, "F31 original mirror and equipment tables available");
        free(copy); free(raw); return;
    }
    cell = (copy->party_dir + 2) & 3;
    weapon = (cell << 14) | (THING_TYPE_WEAPON << 10) |
        (dungeon.thing_type_counts[THING_TYPE_WEAPON] - 1);
    armour = (cell << 14) | (THING_TYPE_ARMOUR << 10) |
        (dungeon.thing_type_counts[THING_TYPE_ARMOUR] - 1);
    w = (uint8_t *)csb_v1_dungeon_get_thing_record(&dungeon, weapon, NULL, NULL, &size);
    a = (uint8_t *)csb_v1_dungeon_get_thing_record(&dungeon, armour, NULL, NULL, &size);
    if (!w || !a || size < 4) {
        CHECK(0, "F31 original equipment record capacity");
        free(copy); free(raw); return;
    }
    sensor[0] = (uint8_t)weapon; sensor[1] = (uint8_t)(weapon >> 8);
    w[0] = (uint8_t)armour; w[1] = (uint8_t)(armour >> 8);
    w[2] = w[3] = 0;
    a[0] = 0xfe; a[1] = 0xff; a[2] = a[3] = 0;
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i)
        copy->party_state.Champions[0].Slots[i] = THING_NONE;
    {
        static const int masks[4] = {2, 8, 16, 32};
        uint16_t allowed = csb_v1_runtime_object_allowed_slots(copy, (uint16_t)armour);
        for (int i = 0; i < 4; ++i) if (allowed & masks[i]) { expected = CSB_V1_SLOT_HEAD + i; break; }
        if (expected < 0) expected = (allowed & 4) ? CSB_V1_SLOT_NECK : 13;
    }
    CHECK(csb_v1_runtime_stage_mirror_nonweapon_objects(copy, 0) &&
          copy->party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] == weapon &&
          copy->party_state.Champions[0].Slots[expected] == armour,
          "F31 F0280 stages weapon and armour in native slots");
    /* Occupied equipment slots follow F0280's neck/backpack fallback.
     * Reserve backpack line 1 as well to check the scan starts after it. */
    {
        uint16_t weapon_allowed = csb_v1_runtime_object_allowed_slots(copy, (uint16_t)weapon);
        uint16_t armour_allowed = csb_v1_runtime_object_allowed_slots(copy, (uint16_t)armour);
        int weapon_fallback = (weapon_allowed & 4) ? CSB_V1_SLOT_NECK : 14;
        int armour_fallback = (armour_allowed & 4) && weapon_fallback != CSB_V1_SLOT_NECK
            ? CSB_V1_SLOT_NECK : (weapon_fallback == 14 ? 15 : 14);
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i)
            copy->party_state.Champions[0].Slots[i] = THING_NONE;
        copy->party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = 123;
        copy->party_state.Champions[0].Slots[expected] = 123;
        copy->party_state.Champions[0].Slots[13] = 123;
        CHECK(csb_v1_runtime_stage_mirror_nonweapon_objects(copy, 0) &&
              copy->party_state.Champions[0].Slots[weapon_fallback] == weapon &&
              copy->party_state.Champions[0].Slots[armour_fallback] == armour,
              "F31 F0280 occupied equipment falls back to neck or backpack");
    }
    /* A broken tail must reject the entire plan before modifying slots. */
    {
        CSB_V1_Champion before;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i)
            copy->party_state.Champions[0].Slots[i] = THING_NONE;
        before = copy->party_state.Champions[0];
        w[0] = 0xff; w[1] = 0x3f;
        CHECK(!csb_v1_runtime_stage_mirror_nonweapon_objects(copy, 0) &&
              memcmp(&before, &copy->party_state.Champions[0], sizeof(before)) == 0,
              "F31 F0280 malformed equipment chain leaves champion unchanged");
        w[0] = (uint8_t)armour; w[1] = (uint8_t)(armour >> 8);
    }
    CHECK(csb_v1_runtime_stage_mirror_nonweapon_objects(copy, 0) &&
          csb_v1_runtime_commit_mirror_nonweapon_objects(copy, 0),
          "F31 F0282 unlinks staged equipment");
    free(copy); free(raw);
}

/* F0280 sets the action-hand redraw bit even without an item. Opening
 * another mirror also calls F0388 for the previously acting champion. */
static void f31_check_candidate_action_hand(M11_GameViewState *view,
                                            CSB_V1_BootProfile *profile)
{
    CSB_V1_RuntimeProfile *copy = malloc(sizeof(*copy));
    struct ChampionState_Compat invalid = {0}, source = view->world.party.champions[0];
    /* The live HUD projection no longer retains the encoded mirror fields.
     * Supply valid synthetic encoded values for the second append only. */
    memset(source.mirrorStatsText, 'B', sizeof(source.mirrorStatsText));
    memset(source.mirrorSkillsText, 'C', sizeof(source.mirrorSkillsText));
    memset(source.mirrorInventoryText, 'A', sizeof(source.mirrorInventoryText));
    CHECK((profile->runtime.party_state.Champions[0].Attributes & 0x8000u) != 0,
          "F31 F0280 marks candidate action hand");
    if (!copy) { CHECK(0, "F31 action-hand fixture allocation"); return; }
    *copy = profile->runtime;
    copy->party_state.Champions[0].Attributes &= (uint16_t)~0x8000u;
    copy->acting_champion_ordinal = 1;
    copy->f0388_clear_acting_pending = 0;
    CHECK(csb_v1_runtime_append_mirror_candidate_source_compat(copy, &invalid) < 0 &&
          copy->acting_champion_ordinal == 1 && !copy->f0388_clear_acting_pending,
          "F31 invalid mirror does not clear acting champion");
    CHECK(csb_v1_runtime_append_mirror_candidate_source_compat(copy, &source) == 0 &&
          copy->party_state.ChampionCount == 2 &&
          (copy->party_state.Champions[0].Attributes & 0x8000u) &&
          (copy->party_state.Champions[1].Attributes & 0x8000u) &&
          copy->acting_champion_ordinal == 0 && copy->f0388_clear_acting_pending,
          "F31 F0280/F0388 redraw both action hands and clear acting owner");
    free(copy);
}

/* F0282 draws source statistics in DEFS.H order, with Luck first.
 * This uses the original F31 candidate as the starting state and a fixed
 * G0349 seed to make the twelve increments independently reproducible. */
static void f31_check_reincarnation_stat_order(CSB_V1_BootProfile *profile)
{
    static const unsigned increments[CSB_V1_STAT_COUNT] = {3, 2, 2, 1, 1, 1, 2};
    CSB_V1_RuntimeProfile *copy = malloc(sizeof(*copy));
    CSB_V1_Champion expected;
    if (!copy) { CHECK(0, "F31 reincarnation fixture allocation"); return; }
    *copy = profile->runtime;
    expected = copy->party_state.Champions[0];
    copy->csbwin_random_seed = UINT32_C(0x12345678);
    copy->csbwin_random_seed_valid = 1;
    for (int i = CSB_V1_STAT_STR; i <= CSB_V1_STAT_ANTIFIRE; ++i) {
        unsigned current = expected.Statistics[i][CSB_V1_STAT_CUR];
        unsigned minimum = expected.Statistics[i][CSB_V1_STAT_MIN];
        current -= current >> 3;
        if (current < minimum) current = minimum;
        expected.Statistics[i][CSB_V1_STAT_CUR] = current;
        expected.Statistics[i][CSB_V1_STAT_MAX] = current;
    }
    for (int i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        expected.Statistics[i][CSB_V1_STAT_CUR] += increments[i];
        expected.Statistics[i][CSB_V1_STAT_MAX] += increments[i];
    }
    CHECK(csb_v1_runtime_reincarnate_pending_mirror_candidate_source_compat(copy, 0) &&
          copy->csbwin_random_seed == UINT32_C(0xe722cb44) &&
          memcmp(expected.Statistics, copy->party_state.Champions[0].Statistics,
                 sizeof(expected.Statistics)) == 0,
          "F31 F0282 distributes random boosts in source statistic order");
    free(copy);
}

/* F0304 caps mana only in the Priest/Wizard branches. An equipped
 * mana modifier can put the source maximum above 900. */
static void f31_check_levelup_mana_cap(CSB_V1_BootProfile *profile)
{
    static const int skills[3] = {4, 8, 16}; /* Swing, Steal, Fire */
    CSB_V1_RuntimeProfile *copy = malloc(sizeof(*copy));
    if (!copy) { CHECK(0, "F31 level-up fixture allocation"); return; }
    for (int i = 0; i < 3; ++i) {
        CSB_V1_Champion *c;
        *copy = profile->runtime;
        copy->game_time = 200;
        copy->csbwin_last_monster_attack_time = 100;
        copy->csbwin_random_seed = UINT32_C(0x12345678);
        copy->csbwin_random_seed_valid = 1;
        copy->csbwin_party_sleeping = 0;
        c = &copy->party_state.Champions[0];
        memset(c->SkillExperience, 0, sizeof(c->SkillExperience));
        memset(c->SkillTemporaryExperience, 0, sizeof(c->SkillTemporaryExperience));
        c->SkillExperienceValid = 1;
        c->MaximumMana = 905;
        CHECK(csb_v1_runtime_add_skill_experience_pc34(copy, 0, skills[i], 500) == 1 &&
              c->MaximumMana == (i == 2 ? 900 : 905),
              "F31 F0304 caps mana only for magical classes");
    }
    free(copy);
}

/* F7001's private MINI runtime must never replace the live F31 dungeon.
 * Loading and releasing this independent candidate exercises both ownership
 * transfers with actual source media. */
static void check_f31_private_startup(M11_GameViewState *view)
{
    CSB_V1_FmtownsStartupState *startup = calloc(1u, sizeof(*startup));
    CSB_V1_RuntimeProfile *runtime = calloc(1u, sizeof(*runtime));
    const CSB_V1_DungeonData *live = csb_v1_dungeon_get_current();
    const uint8_t *raw = live ? live->raw_data : NULL;
    int level = csb_v1_dungeon_get_current_level();
    int loaded = startup && runtime && live && raw &&
        csb_v1_fmtowns_game_load_startup_state(
            &view->csbFmtownsGameHandoffReceipt, startup);
    int applied = loaded &&
        csb_v1_fmtowns_game_apply_startup_state_private(startup, runtime);
    CHECK(applied && runtime->dungeon_handle && runtime->dungeon_handle != live &&
              csb_v1_dungeon_get_current() == live && live->raw_data == raw &&
              csb_v1_dungeon_get_current_level() == level,
          "F31 private startup preserves the live dungeon and level");
    if (runtime && runtime->dungeon_handle) {
        csb_v1_dungeon_free(runtime->dungeon_handle);
        free(runtime->dungeon_handle);
    }
    if (startup) csb_v1_fmtowns_game_startup_state_free(startup);
    CHECK(csb_v1_dungeon_get_current() == live && (!live || live->raw_data == raw),
          "F31 private startup cleanup preserves the live dungeon");
    free(runtime);
    free(startup);
}

/* Focused original-media route. This bypasses unrelated Utility, audio and
 * save-corpus fixtures in the larger handoff test. */
#ifndef _WIN32
/* A party recruited after New Game lives in DUNGEON.DAT, whose size differs
 * from MINI.DAT. LOADSAVE.C F0433 must still save it, and F0435 restore it. */
static void check_f31_new_game_save(M11_GameViewState *view,
                                    CSB_V1_BootProfile *profile)
{
    char dir[] = "csb-new-game-save-XXXXXX", path[256], backup[256];
    CSB_V1_FmtownsUserSaveReceipt receipt;
    CSB_V1_Champion champion = profile->runtime.party_state.Champions[0];
    const int level = profile->runtime.current_level;
    const int x = profile->runtime.party_x, y = profile->runtime.party_y;
    const int raw_size = profile->runtime.dungeon_handle->raw_size;
    int ready;
    if (!mkdtemp(dir)) {
        CHECK(0, "F31 new-game save directory");
        return;
    }
    snprintf(path, sizeof(path), "%s/CSBGAME.DAT", dir);
    snprintf(backup, sizeof(backup), "%s/CSBGAME.BAK", dir);
    CHECK(profile->runtime.timeline_queue.maxEvents ==
              100 + profile->runtime.dungeon_handle->thing_type_counts[4] +
                  profile->runtime.dungeon_handle->thing_type_counts[14] +
                  profile->runtime.dungeon_handle->thing_type_counts[15],
          "F31 F0434 sizes the new-game event pool from the dungeon");
    ready = test_set_env("FIRESTAFF_QUICKSAVE_PATH", path) &&
        M11_GameView_QuickSave(view);
    CHECK(ready, "F31 F0433 saves the party recruited after New Game");
    if (ready) {
        memset(&receipt, 0, sizeof(receipt));
        CHECK(csb_v1_fmtowns_game_user_save_open(profile,
                  &view->csbFmtownsGameHandoffReceipt, path, &receipt) &&
                  receipt.dungeon_id == 12u,
              "F31 new-game save keeps the prison dungeon ID");
        profile->runtime.party_x = 0;
        profile->runtime.party_state.Champions[0].CurrentHealth = 1;
        ready = M11_GameView_QuickLoad(view);
        CHECK(ready && profile->runtime.current_level == level &&
                  profile->runtime.party_x == x &&
                  profile->runtime.party_y == y &&
                  profile->runtime.dungeon_handle->raw_size == raw_size &&
                  profile->runtime.party_state.ChampionCount == 1 &&
                  strcmp(profile->runtime.party_state.Champions[0].Name,
                         champion.Name) == 0 &&
                  profile->runtime.party_state.Champions[0].CurrentHealth ==
                      champion.CurrentHealth,
              "F31 F0435 restores the new-game party, position and dungeon");
        CHECK(M11_GameView_QuickSave(view),
              "F31 restored new-game party saves again");
    }
    (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
    remove(path);
    remove(backup);
    rmdir(dir);
}

/* Use a private copy of an authentic F31 save. The source is intentionally
 * different from MINI.DAT so a template substitution cannot pass. */
static void check_f31_utility_loaded_world(M11_GameViewState *view,
                                           CSB_V1_BootProfile *profile)
{
    const char *input = getenv("FIRESTAFF_CSB_FMTOWNS_USER_SAVE");
    char dir[] = "csb-utility-world-XXXXXX", path[256], backup[256], missing[256];
    CSB_V1_FmtownsUserSaveReceipt receipt;
    CSB_V1_FmtownsStartupState *before = calloc(1u, sizeof(*before));
    CSB_V1_FmtownsStartupState *after = calloc(1u, sizeof(*after));
    CSB_V1_FmtownsStartupPortraitReceipt *portraits = calloc(1u, sizeof(*portraits));
    CSB_V1_PartyState *party = calloc(1u, sizeof(*party));
    int created = 0, loaded = 0;
    if (!before || !after || !portraits || !party || !mkdtemp(dir)) {
        CHECK(0, "F31 utility source fixture allocation");
        goto done;
    }
    created = 1;
    snprintf(path, sizeof(path), "%s/CSBGAME.DAT", dir);
    snprintf(backup, sizeof(backup), "%s/CSBGAME.BAK", dir);
    snprintf(missing, sizeof(missing), "%s/MISSING.DAT", dir);
    memset(&receipt, 0, sizeof(receipt));
    if (input && input[0]) {
        loaded = copy_file(input, path);
    } else {
        /* The original MINI supplies a second, 11-map source world.
         * Bootstrap only a private test slot when no matching save is
         * supplied. The Japanese corpus separately exercises a prison save. */
        CSB_V1_BootProfile *private_profile = calloc(1u, sizeof(*private_profile));
        if (private_profile) {
            *private_profile = *profile;
            memset(&private_profile->runtime, 0, sizeof(private_profile->runtime));
            loaded = csb_v1_fmtowns_game_load_startup_state(
                    &view->csbFmtownsGameHandoffReceipt, before) &&
                csb_v1_fmtowns_game_apply_startup_state_private(
                    before, &private_profile->runtime);
            if (loaded) {
                private_profile->runtime.csbwin_random_seed = profile->runtime.csbwin_random_seed;
                private_profile->runtime.csbwin_random_seed_valid = 1;
                loaded = csb_v1_fmtowns_game_create_user_save_from_startup(
                    private_profile, &view->csbFmtownsGameHandoffReceipt, path);
            }
            if (private_profile->runtime.dungeon_handle) {
                csb_v1_dungeon_free(private_profile->runtime.dungeon_handle);
                free(private_profile->runtime.dungeon_handle);
            }
            free(private_profile);
            csb_v1_fmtowns_game_startup_state_free(before);
        }
    }
    loaded = loaded && csb_v1_fmtowns_game_user_save_open(profile,
            &view->csbFmtownsGameHandoffReceipt, path, &receipt) &&
        csb_v1_fmtowns_game_load_user_save_state(&receipt, before) &&
        csb_v1_fmtowns_game_load_user_save_portraits(&receipt, portraits) &&
        before->party.ChampionCount > 0;
    CHECK(loaded, "F31 utility opens original selected CSBGAME world");
    if (!loaded) goto done;
    *party = before->party;
    snprintf(party->Champions[0].Name, sizeof(party->Champions[0].Name), "%s", "EDITED");
    CSB_V1_DungeonData *live_dungeon = profile->runtime.dungeon_handle;
    int live_map = profile->runtime.current_level;
    int live_x = profile->runtime.party_x, live_y = profile->runtime.party_y;
    CHECK(csb_v1_fmtowns_game_write_loaded_utility_user_save(
              profile, &view->csbFmtownsGameHandoffReceipt, party, portraits, path),
          "F31 F7052 writes the selected source world");
    memset(&receipt, 0, sizeof(receipt));
    loaded = csb_v1_fmtowns_game_user_save_open(profile,
            &view->csbFmtownsGameHandoffReceipt, path, &receipt) &&
        csb_v1_fmtowns_game_load_user_save_state(&receipt, after);
    CHECK(loaded && strcmp(after->party.Champions[0].Name, "EDITED") == 0 &&
          after->party_map_index == before->party_map_index &&
          after->party.PartyMapX == before->party.PartyMapX &&
          after->party.PartyMapY == before->party.PartyMapY &&
          after->party.PartyDirection == before->party.PartyDirection &&
          after->game_time == before->game_time &&
          after->dungeon.level_count == before->dungeon.level_count &&
          after->dungeon.raw_size == before->dungeon.raw_size,
          "F31 F7052 preserves selected map, clock and dungeon with edited party");
    CHECK(profile->runtime.dungeon_handle == live_dungeon &&
          profile->runtime.current_level == live_map &&
          profile->runtime.party_x == live_x && profile->runtime.party_y == live_y,
          "F31 F7052 leaves the live game world owned by the game");
    if (receipt.dungeon_id != 12u) {
        CHECK(!csb_v1_fmtowns_game_make_new_adventure_pc34(profile,
            &view->csbFmtownsGameHandoffReceipt, party, portraits, path),
            "F7086 rejects a full CSB game as a new-adventure source");
    } else {
        /* F7051 loads MINI into the destination; F7090 transfers the
         * selected champions, and F7052 replaces only the selected slot. */
        {
            CSB_V1_FmtownsStartupState *mini = calloc(1u, sizeof(*mini));
            size_t source_size = 0u;
            uint8_t *source_bytes = load_file(path, &source_size);
            uint16_t old_slot = party->Champions[0].Slots[0];
            int ready = mini && source_bytes && csb_v1_fmtowns_game_load_startup_state(
                &view->csbFmtownsGameHandoffReceipt, mini);
            CHECK(ready, "F7090 loads original MINI destination and source slot");
            if (ready) {
                party->Champions[0].Slots[0] = 0x1000u;
                csb_v1_fmtowns_game_startup_state_free(after);
                CHECK(csb_v1_fmtowns_game_make_new_adventure_pc34(profile,
                    &view->csbFmtownsGameHandoffReceipt, party, portraits, path),
                    "F7090 writes new adventure for a party that carries objects");
                party->Champions[0].Slots[0] = old_slot;
                memset(&receipt, 0, sizeof(receipt));
                loaded = csb_v1_fmtowns_game_user_save_open(profile,
                    &view->csbFmtownsGameHandoffReceipt, path, &receipt) &&
                    csb_v1_fmtowns_game_load_user_save_state(&receipt, after);
                CHECK(loaded && strcmp(after->party.Champions[0].Name, "EDITED") == 0 &&
                    after->party.ChampionCount == party->ChampionCount &&
                    after->party_map_index == mini->party_map_index &&
                    after->party.PartyMapX == mini->party.PartyMapX &&
                    after->party.PartyMapY == mini->party.PartyMapY &&
                    after->party.PartyDirection == mini->party.PartyDirection &&
                    after->game_time == mini->game_time &&
                    after->dungeon.level_count == mini->dungeon.level_count,
                    "F7090 transfers champions into original MINI world");
                {
                    size_t backup_size = 0u;
                    uint8_t *backup_bytes = load_file(backup, &backup_size);
                    CHECK(backup_bytes && backup_size == source_size &&
                        memcmp(backup_bytes, source_bytes, source_size) == 0,
                        "F7090 retains the original source as recovery backup");
                    free(backup_bytes);
                }
                if (loaded) {
                    int empty = 1;
                    for (int i = 0; i < after->party.ChampionCount; ++i)
                        for (int j = 0; j < CSB_V1_SLOT_COUNT; ++j)
                            if (after->party.Champions[i].Slots[j] != 0xffffu) empty = 0;
                    CHECK(empty && after->party.Champions[0].CurrentHealth ==
                        after->party.Champions[0].MaximumHealth,
                        "F7090 clears equipment and restores health");
                }
                CHECK(profile->runtime.dungeon_handle == live_dungeon &&
                    profile->runtime.current_level == live_map &&
                    profile->runtime.party_x == live_x && profile->runtime.party_y == live_y,
                    "F7090 leaves the live game world untouched");
            }
            free(source_bytes);
            if (mini) { csb_v1_fmtowns_game_startup_state_free(mini); free(mini); }
        }
        }
    CHECK(!csb_v1_fmtowns_game_write_loaded_utility_user_save(
              profile, &view->csbFmtownsGameHandoffReceipt, party, portraits, missing),
          "F31 utility rejects an absent source slot");
done:
    if (created) {
        remove(path);
        remove(backup);
        rmdir(dir);
    }
    if (before) csb_v1_fmtowns_game_startup_state_free(before);
    if (after) csb_v1_fmtowns_game_startup_state_free(after);
    free(before); free(after); free(portraits); free(party);
}
#endif

static int test_f31_new_game_route(void)
{
    const char *root = getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE_DATA_DIR");
    const char *language = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE");
    static const M12_MenuInput route[] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT
    };
    M11_GameViewState *view;
    M11_GameLaunchSpec spec = {0};
    CSB_V1_BootProfile *profile;
    CSB_V1_F31InventorySlotRectangle boxes[3];
    int japanese = language && strcmp(language, "ja") == 0;
    int vx = 0, vy = 0, tick, ready;

    if (!root || !root[0]) root = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    if (!root || !root[0] || (!FSP_FileExists(root) && !FSP_DirExists(root))) {
        puts("SKIP: F31 original media not configured or unavailable");
        return 77;
    }
    view = calloc(1u, sizeof(*view));
    if (!view) return 1;
    spec.gameId = "csb";
    spec.sourceId = "csb";
    spec.title = "CHAOS STRIKES BACK";
    spec.dataDir = root;
    spec.verifiedAssetMd5 = japanese ? "761d6fc588b31aeaaa9caf3725e111b9"
                                     : "405b757038eea3c263e60f240854d6de";
    spec.csbFmtownsJapanese = japanese;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(view);
    if (!M11_GameView_Start(view, &spec)) {
        CHECK(0, "F31 original media starts");
        goto done;
    }
    M11_GameView_SetBootProbeMode(view, 1);
    for (tick = 0; tick < 12000 &&
         (!view->csbFmtownsSwitchBound || view->csbFmtownsSwitchVblanksRemaining); ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    M11_GameView_SetBootProbeMode(view, 0);
    ready = view->csbFmtownsSwitchBound && !view->csbFmtownsSwitchVblanksRemaining &&
        M11_GameView_HandlePointerButton(view, 52, 110, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
            M11_GAME_INPUT_REDRAW &&
        M11_GameView_HandlePointerButton(view, 250, 50, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
            M11_GAME_INPUT_REDRAW &&
        view->csbState.startup_entrance_opening_active;
    CHECK(ready, "F31 Game and C200 start the native entrance");
    if (!ready) goto done;
    for (tick = 0; tick < 500 && view->csbState.startup_entrance_active; ++tick)
        (void)M11_GameView_AdvanceIdleTick(view);
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    ready = profile && !view->csbState.startup_entrance_active &&
        view->csbState.level_loaded && profile->runtime.current_level == 0 &&
        profile->runtime.party_x == 9 && profile->runtime.party_y == 0 &&
        profile->runtime.party_dir == 2 && profile->runtime.party_state.ChampionCount == 0 &&
        view->world.party.mapIndex == 0 && view->world.party.mapX == 9 &&
        view->world.party.mapY == 0 && view->world.party.championCount == 0;
    CHECK(ready, "F31 C200 starts the original dungeon with an empty party");
    if (ready) check_f31_private_startup(view);
    if (!ready) goto done;

    /* F31J Tsugaru: eight forward, strafe left, turn right twice.
     * Both F31 editions share the dungeon and original mirror record. */
    for (size_t i = 0; i < sizeof(route) / sizeof(route[0]); ++i) {
        for (int wait = 0; view->world.disabledMovementTicks > 0 && wait < 32; ++wait)
            (void)M11_GameView_AdvanceIdleTick(view);
        CHECK(M11_GameView_HandleInput(view, route[i]) == M11_GAME_INPUT_REDRAW,
              "F31 fresh route accepts native movement");
    }
    ready = profile->runtime.party_x == 10 && profile->runtime.party_y == 8 &&
        profile->runtime.party_dir == 0 && M11_GameView_GetFrontMirrorOrdinal(view) == 4;
    CHECK(ready, "F31 fresh route reaches Tsugaru's first mirror pose");
    if (!ready) goto done;
    ready = M11_GameView_HandlePointerButton(view, 112, japanese ? 80 : 82,
                                            DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                M11_GAME_INPUT_REDRAW && view->candidateMirrorPanelActive &&
        profile->runtime.party_state.ChampionCount == 1 &&
        strcmp(profile->runtime.party_state.Champions[0].Name, "DEMA") == 0;
    CHECK(ready, "F31 original DEMA candidate opens");
    if (!ready) goto done;
    f31_check_candidate_action_hand(view, profile);
    f31_check_reincarnation_stat_order(profile);
    f31_check_levelup_mana_cap(profile);
    f31_check_original_equipment_staging(profile);
    CHECK(f31_check_inventory_identity(view),
          "F31 candidate F0292 draws the original C553 identity");
    check_f31_inventory_values(view);
    CHECK(f31_check_candidate_body_slots(view),
          "F31 candidate F0291 draws original body frames and icons");
    CHECK(f31_check_candidate_disabled_controls(view),
          "F31 candidate F0394/F0456 draws and hatches the right controls");
    f31_check_candidate_cursor(view);
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    ready = csb_v1_fmtowns_f0346_candidate_rectangles(
        profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size, boxes);
    CHECK(ready, "F31 candidate controls use original C696 rectangles");
    if (!ready) goto done;
    ready = M11_GameView_HandlePointerButton(view,
        vx + boxes[2].x + boxes[2].width / 2, vy + boxes[2].y + boxes[2].height / 2,
        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
        !view->candidateMirrorPanelActive && !view->spellPanelOpen &&
        profile->runtime.party_state.ChampionCount == 0 &&
        profile->runtime.magic_caster_index == -1;
    if (!ready) fprintf(stderr, "F31 cancel active=%d spell=%d count=%d caster=%d\n",
        view->candidateMirrorPanelActive, view->spellPanelOpen,
        profile->runtime.party_state.ChampionCount, profile->runtime.magic_caster_index);
    CHECK(ready, "F31 F0282 cancellation closes the first caster and removes candidate");
    if (!ready) goto done;
    ready = M11_GameView_HandlePointerButton(view, 112, japanese ? 80 : 82,
        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
        view->candidateMirrorPanelActive && view->spellPanelOpen &&
        profile->runtime.magic_caster_index == 0 &&
        view->dm1SpellCasting.magicCasterIndex == 0;
    CHECK(ready, "F31 F0280 can reopen the same mirror and spell area");
    if (!ready) goto done;
    profile->runtime.csbwin_last_party_move_time = profile->runtime.game_time - 100u;
    ready = M11_GameView_HandlePointerButton(view,
        vx + boxes[0].x + boxes[0].width / 2, vy + boxes[0].y + boxes[0].height / 2,
        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
        !view->candidateMirrorPanelActive && profile->runtime.party_state.ChampionCount == 1 &&
        profile->runtime.leader_index == 0;
    CHECK(ready, "F31 resurrects DEMA as leader");
    if (!ready) goto done;
    CHECK(M11_GameView_GetFrontMirrorOrdinal(view) != 4,
          "F31 F0282 disables the confirmed mirror sensor");
    CHECK(profile->runtime.csbwin_last_party_move_time == profile->runtime.game_time,
          "F31 F0282 resets G0362 when the first champion joins");
    {
        const CSB_V1_RuntimeTextMessageReceipt *message =
            &profile->runtime.csbwin_text_message_receipt;
        const char *suffix = japanese
            ? "\x82\xcd\x90\xb6\x82\xab\x95\xd4\x82\xc1\x82\xbd"
            : " RESURRECTED.";
        CHECK(message->valid && message->source_color == 7 &&
              strncmp(message->text, "DEMA", 4) == 0 &&
              strcmp(message->text + 4, suffix) == 0,
              "F31 F0282 publishes native resurrection message");
    }
    /* F0457 restores movement after C160. Reverse the final turn and
     * strafe from the original approach route without reloading the world. */
    {
        static const M12_MenuInput departure[] = {
            M12_MENU_INPUT_TURN_LEFT, M12_MENU_INPUT_TURN_LEFT,
            M12_MENU_INPUT_STRAFE_RIGHT
        };
        for (size_t i = 0; i < sizeof(departure) / sizeof(departure[0]); ++i) {
            for (int wait = 0; view->world.disabledMovementTicks > 0 && wait < 32; ++wait)
                (void)M11_GameView_AdvanceIdleTick(view);
            CHECK(M11_GameView_HandleInput(view, departure[i]) == M11_GAME_INPUT_REDRAW,
                  "F31 post-recruit movement resumes");
        }
        CHECK(profile->runtime.party_x == 9 && profile->runtime.party_y == 8 &&
              profile->runtime.party_dir == 2 &&
              profile->runtime.party_state.ChampionCount == 1 &&
              profile->runtime.leader_index == 0,
              "F31 F0457 restores movement with the recruited leader");
    }
    /* The natural F31 route to the portcullis is documented in
     * TSUGARU_CAPTURE.md. From the recruited DEMA pose, back up twice
     * to rejoin that route. This exercises the live UI click and map
     * handoff without a camera or party-position override. */
    {
        const char *commands = "BBLFFFRFLFFLFRFFF";
        for (const char *c = commands; *c; ++c) {
            M12_MenuInput input = *c == 'F' ? M12_MENU_INPUT_UP :
                *c == 'B' ? M12_MENU_INPUT_DOWN :
                *c == 'L' ? M12_MENU_INPUT_TURN_LEFT :
                *c == 'R' ? M12_MENU_INPUT_TURN_RIGHT :
                *c == 'l' ? M12_MENU_INPUT_STRAFE_LEFT : M12_MENU_INPUT_STRAFE_RIGHT;
            for (int wait = 0; view->world.disabledMovementTicks > 0 && wait < 32; ++wait)
                (void)M11_GameView_AdvanceIdleTick(view);
            (void)M11_GameView_HandleInput(view, input);
        }
        ready = profile->runtime.current_level == 0 &&
            profile->runtime.party_x == 17 && profile->runtime.party_y == 6 &&
            profile->runtime.party_dir == 1;
        CHECK(ready, "F31 recruited party reaches the original portcullis");
        if (!ready) {
            fprintf(stderr, "F31 door pose=%d,%d,%d,%d\n",
                profile->runtime.current_level, profile->runtime.party_x,
                profile->runtime.party_y, profile->runtime.party_dir);
            goto done;
        }
        int minx = 224, maxx = -1, miny = 136, maxy = -1;
        uint8_t frame[320 * 200];
        /* F0377 uses the last F0128 page. Publish the next source frame
         * after the final movement before clicking its C05 rectangle. */
        (void)M11_GameView_AdvanceIdleTick(view);
        M11_GameView_Draw(view, frame, 320, 200);
        csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
        for (int y = 0; y < 136; ++y) {
            for (int x = 0; x < 224; ++x) {
                if (!csb_v1_fmtowns_f0377_door_button_contains(
                        profile->fmtowns_layout696_bytes,
                        profile->fmtowns_layout696_size, x, y)) continue;
                if (x < minx) minx = x;
                if (x > maxx) maxx = x;
                if (y < miny) miny = y;
                if (y > maxy) maxy = y;
            }
        }
        CHECK(maxx >= minx && maxy >= miny, "F31 original C05 door-button zone exists");
        if (maxx < minx || maxy < miny) goto done;
        CHECK((csb_v1_dungeon_get_raw_square(profile->runtime.dungeon_handle, 0, 18, 6) & 7) == 4,
              "F31 original portcullis starts closed");
        CHECK(M11_GameView_HandlePointerButton(view, vx + (minx + maxx) / 2,
                  vy + (miny + maxy) / 2, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW,
              "F31 recruited leader clicks the original door switch");
        for (int wait = 0; wait < 8; ++wait) (void)M11_GameView_AdvanceIdleTick(view);
        int door = csb_v1_dungeon_get_raw_square(profile->runtime.dungeon_handle, 0, 18, 6);
        CHECK(door >= 0 && (door & 7) == 0, "F31 original portcullis opens");
        for (int step = 0; step < 3; ++step) {
            for (int wait = 0; view->world.disabledMovementTicks > 0 && wait < 32; ++wait)
                (void)M11_GameView_AdvanceIdleTick(view);
            (void)M11_GameView_HandleInput(view, step == 2 ?
                M12_MENU_INPUT_STRAFE_RIGHT : M12_MENU_INPUT_UP);
        }
        CHECK(profile->runtime.current_level == 1 &&
              profile->runtime.party_x == 18 && profile->runtime.party_y == 4 &&
              profile->runtime.party_dir == 2 &&
              profile->runtime.party_state.ChampionCount == 1,
              "F31 recruited party crosses the portcullis and enters the stairs");
    }
#ifndef _WIN32
    check_f31_new_game_save(view, profile);
    check_f31_utility_loaded_world(view, profile);
#endif
    ready = test_set_env("FIRESTAFF_QUICKSAVE_PATH",
                         view->csbFmtownsGameHandoffReceipt.startup_mini_path) &&
        M11_GameView_QuickLoad(view);
    (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
    CHECK(ready && profile->runtime.current_level == 4 &&
              profile->runtime.party_x == 22 && profile->runtime.party_y == 18 &&
              profile->runtime.party_state.ChampionCount == 1 &&
              strcmp(profile->runtime.party_state.Champions[0].Name, "HALK") == 0,
          "F31 explicit MINI load restores HALK and the saved dungeon");
done:
    M11_GameView_Shutdown(view);
    free(view);
    if (!failures) puts("PASS: F31 new game, recruitment, portcullis, stairs and MINI load");
    return failures ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--new-game-only") == 0)
        return test_f31_new_game_route();
    /* F7002 normalizes display fields after admitting the CMP header.
     * Exercise the production loader before the original-media gate. */
    {
        CSB_V1_FmtownsUtilityPortraitCatalog *catalog = calloc(1, sizeof(*catalog));
        CSB_V1_FmtownsStartupPortraitReceipt *portraits = calloc(1, sizeof(*portraits));
        CSB_V1_PartyState *party = calloc(1, sizeof(*party));
        uint8_t raw[CSB_FMTOWNS_PORTRAIT_FILE_SIZE] = {0};
        CHECK(catalog && portraits && party, "F7002 fixture allocation");
        if (catalog && portraits && party) {
            raw[0] = 0x91; raw[1] = 0xa7; raw[7] = 1;
            memset(raw + 16, 'A', 8);
            memset(raw + 24, 'T', 20);
            raw[16] = '7'; raw[24] = 0x82;
            catalog->valid = 1; catalog->entry_count = 1;
            catalog->entries[0].portrait.valid = 1;
            catalog->entries[0].source_bytes = raw;
            catalog->entries[0].source_bytes_size = sizeof(raw);
            portraits->valid = 1; party->ChampionCount = 1;
            catalog->entries[0].source_fnv1a = fnv1a(raw, sizeof(raw));
            CHECK(csb_v1_fmtowns_utility_load_portrait(
                      catalog, 0u, party, 0u, portraits, NULL) &&
                      !party->Champions[0].Name[0] && !party->Champions[0].Title[0],
                  "F7002 clears non-letter initial bytes");
            raw[16] = 'a'; raw[24] = 't';
            catalog->entries[0].source_fnv1a = fnv1a(raw, sizeof(raw));
            CHECK(csb_v1_fmtowns_utility_load_portrait(
                      catalog, 0u, party, 0u, portraits, NULL) &&
                      memcmp(party->Champions[0].Name, "aAAAAAA", 7u) == 0 &&
                      !party->Champions[0].Name[7] &&
                      party->Champions[0].Title[0] == 't' &&
                      party->Champions[0].Title[18] == 'T' &&
                      !party->Champions[0].Title[19],
                  "F7002 preserves case and terminates fixed-width fields");
        }
        free(party); free(portraits); free(catalog);
    }
    /* F7076 compares complete first names as case-sensitive byte strings.
     * This check runs before the original-media gate. */
    {
        CSB_V1_PartyState party = {0};
        party.ChampionCount = 2;
        strcpy(party.Champions[0].Name, "ALEX");
        strcpy(party.Champions[1].Name, "ALEX");
        CHECK(!csb_v1_fmtowns_utility_champion_names_unique(&party),
              "F7076 rejects duplicate first names");
        strcpy(party.Champions[1].Name, "Alex");
        CHECK(csb_v1_fmtowns_utility_champion_names_unique(&party),
              "F7076 compares case-sensitive names");
        party.Champions[1].Name[0] = '\0';
        CHECK(!csb_v1_fmtowns_utility_champion_names_unique(&party),
              "F7076 rejects an empty nonselected name");
        memset(party.Champions[1].Name, 'X', sizeof(party.Champions[1].Name));
        CHECK(!csb_v1_fmtowns_utility_champion_names_unique(&party),
              "F7076 rejects an unterminated host name");
        memset(party.Champions[1].Name, 0, sizeof(party.Champions[1].Name));
        memcpy(party.Champions[0].Name, "\x82\xa0", 3u);
        memcpy(party.Champions[1].Name, "\x82\xa0", 3u);
        CHECK(!csb_v1_fmtowns_utility_champion_names_unique(&party),
              "F7076 compares Japanese source bytes");
        party.ChampionCount = CSB_V1_MAX_CHAMPIONS + 1;
        CHECK(!csb_v1_fmtowns_utility_champion_names_unique(&party),
              "F7076 rejects an out-of-range host party");
    }
    /* F7034 centers in logical coordinates before the 2x presentation.
     * A synthetic ANK device makes the pixel phase test independent of ROMs. */
    {
        CSB_V1_FmtownsUtilityHandoffReceipt handoff = {0};
        CSB_V1_FmtownsUtilityJapaneseFileDialogReceipt dialog = {0};
        uint8_t *rom = calloc(8192u, 32u);
        uint8_t *pixels = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
        const fmtowns_bios_host_t *previous = fmtowns_bios_host_current_pc34();
        CHECK(rom && pixels, "F31J button raster fixture allocation");
        if (rom && pixels) {
            for (int ch = 'A'; ch <= 'C'; ++ch)
                for (int row = 0; row < 16; ++row)
                    rom[0x3d800u + (unsigned)ch * 16u + (unsigned)row] = 0x80;
            CHECK(fmtowns_tbios_shim_load_rom_pc34(rom, 8192u * 32u),
                  "F31J synthetic ANK device");
            fmtowns_bios_host_bind_pc34(fmtowns_tbios_shim_host_pc34());
            handoff.valid = handoff.static_art_verified = 1;
            handoff.language = CSB_FMTOWNS_SWITCH_JAPANESE;
            dialog.valid = 1;
            memcpy(dialog.choices, "A\nB\nC", 6);
            int drawn = csb_v1_fmtowns_utility_render_japanese_file_dialog(
                &handoff, &dialog, 0, pixels,
                CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            CHECK(drawn, "F31J synthetic file dialog renders");
            if (drawn) {
                static const int x[] = {220, 394, 310};
                static const int y[] = {204, 204, 254};
                for (int i = 0; i < 3; ++i)
                    CHECK(pixels[y[i] * 640 + x[i] - 1] == 0 &&
                          pixels[y[i] * 640 + x[i]] == 15 &&
                          pixels[y[i] * 640 + x[i] + 1] == 15 &&
                          pixels[y[i] * 640 + x[i] + 2] == 0,
                          "F31J buttons retain the logical pixel phase");
            }
            fmtowns_bios_host_bind_pc34(previous);
            fmtowns_tbios_shim_load_rom_pc34(NULL, 0);
        }
        free(pixels);
        free(rom);
    }
    /* COMMAND.C:573-576 G2195 maps Return to C200 and Ctrl+Q to
     * C216. F0442 credits samples any key. Exercise M11 dispatch before
     * the media gate so this also runs in data-free CI. */
    {
        M11_GameViewState *v = calloc(1, sizeof(*v));
        CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
        CHECK(v && p, "F31 entrance keyboard fixture allocation");
        if (v && p) {
            v->active = 1;
            v->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
            v->csbBootProfile = p;
            v->directCliLaunch = 1;
            v->csbFmtownsGameHandoffReceipt.valid = 1;
            for (int language = 0; language < 2; ++language) {
                p->variant_id = language ? CSB_V1_VARIANT_FMTOWNS_JA :
                                           CSB_V1_VARIANT_FMTOWNS_EN;
                v->csbState.startup_entrance_active = 1;
                /* Match the live F31 C004 handoff. The generic entrance
                 * dispatcher rejects commands before the wait stage. */
                v->csbState.startup_entrance_source_step =
                    csb_v1_startup_entrance_wait_stage_pc34();
                CHECK(M11_GameView_HandleInput(v, M12_MENU_INPUT_CSB_NATIVE_ENTRANCE_QUIT) ==
                          M11_GAME_INPUT_RETURN_TO_MENU,
                      "F31 Ctrl+Q exits a direct launch");
                v->csbState.startup_entrance_opening_active = 1;
                CHECK(M11_GameView_HandleInput(v, M12_MENU_INPUT_CSB_NATIVE_ENTRANCE_QUIT) ==
                          M11_GAME_INPUT_IGNORED,
                      "F31 opening owns input until the transition completes");
                v->csbState.startup_entrance_opening_active = 0;
                CHECK(M11_GameView_HandleInput(v, M12_MENU_INPUT_ACCEPT) ==
                          M11_GAME_INPUT_REDRAW &&
                          v->csbState.startup_entrance_opening_active,
                      "F31 Return opens the entrance");
                v->csbState.startup_entrance_opening_active = 0;
                v->csbState.startup_entrance_credits_active = 1;
                v->csbFmtownsCreditsInputPending = 0;
                CHECK(M11_GameView_HandleInput(v, M12_MENU_INPUT_ACCEPT) ==
                          M11_GAME_INPUT_REDRAW &&
                          v->csbFmtownsCreditsInputPending == 1,
                      "F31 credits accepts keyboard input");
                v->csbState.startup_entrance_credits_active = 0;
            }
        }
        free(p);
        free(v);
    }
    if (argc > 1 && strcmp(argv[1], "--entrance-keyboard-only") == 0) {
        if (failures) return 1;
        puts("CSB F31 entrance keyboard dispatch passed");
        return 0;
    }
    check_csb_f0337_hand_order();
    const char *data_dir = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    const char *archive_data_dir =
        getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE_DATA_DIR");
    const char *loose_data_dir =
        getenv("FIRESTAFF_CSB_FMTOWNS_LOOSE_DATA_DIR");
    const char *language_name = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE");
    const char *user_save_path = getenv("FIRESTAFF_CSB_FMTOWNS_USER_SAVE");
    const char *version_id;
    const char *expected_program;
    const char *expected_utility_program;
    uint32_t expected_mini_size;
    uint32_t expected_mini_fnv1a;
    uint16_t expected_mini_header_key;
    uint16_t expected_mini_header_platform;
    uint32_t expected_utility_load_size;
    uint32_t expected_utility_initial_eip;
    CSB_V1_FmtownsSwitchLanguage language;
    char materialized_data_dir[M12_ASSET_DATA_DIR_CAPACITY];
    char materialized_mini_path[M12_ASSET_DATA_DIR_CAPACITY];
    char expected_disc_root[M12_ASSET_DATA_DIR_CAPACITY];
    M12_AssetStatus asset_status;
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    M11_BootProbeReceipt boot_probe;
    unsigned char framebuffer[320 * 200];
    uint8_t presented_palette[256][3];
    unsigned int tick;
    int result;
    int door_frame_seen = 0;
    int native_door_offset_seen = 0;
    int final_unobstructed_frame_seen = 0;
    int entrance_micro_viewport_seen = 0;
    int entrance_top;
    int live_frame_nonblack = 0;
    uint32_t live_viewport_hash = 0u;
    int game_music_started = 0;
    uint8_t expected_game_music_track = 0u;
    uint8_t entrance_music_track = 0u;
    CSB_V1_FmtownsSwitchInputReceipt switch_input;
    CSB_V1_StartupRuntimeAssetSession_PC34 direct_session;
    CSB_V1_StartupFullRuntimeReceipt_PC34 direct_runtime;
    CSB_V1_FmtownsGameHandoffReceipt direct_handoff;
    CSB_V1_FmtownsUserSaveReceipt user_save;
#ifndef _WIN32
    CSB_V1_FmtownsUserSaveReceipt stale_user_save;
#endif
    CSB_V1_FmtownsUserSaveReceipt recovered_user_save;
    CSB_V1_FmtownsStartupState user_save_state;
    CSB_V1_FmtownsGameHandoffReceipt external_save_handoff;
    CSB_V1_PartyState mini_party;
    CSB_V1_FmtownsStartupPortraitReceipt mini_portraits;
    CSB_V1_FmtownsStartupState mini_state;
    CSB_V1_FmtownsStartupState external_save_state;
    CSB_V1_DungeonData mini_dungeon;
    CSB_V1_FmtownsUtilityHandoffReceipt utility_handoff;
    CSB_V1_FmtownsUtilitySaveMappingReceipt utility_save_mapping;
    CSB_V1_FmtownsUtilityMenuReceipt utility_menu;
    CSB_V1_FmtownsUtilityGameSourceReceipt utility_game_source;
    CSB_V1_FmtownsUtilityFontReceipt utility_font;
    CSB_V1_FmtownsUtilityPortraitCatalog utility_portrait_catalog;
    CSB_V1_FmtownsUtilityPortraitSelector utility_portrait_selector;
    CSB_V1_FmtownsUtilityFilePicker utility_file_picker;
    CSB_V1_FmtownsUtilityRenderReceipt utility_render;
    CSB_V1_FmtownsUtilityMenuHitBox utility_hit;
    CSB_V1_FmtownsItemDecodeReceipt utility_arrows_decode;
    CSB_V1_StartupSessionTerminalReceipt_PC34 terminal;
    DM1_V1_ChampionStatusRectPc34 champion_name_rect;
    DM1_V1_EntranceMenuRouteReceiptPc34 hoc_menu_route;
    const CSB_V1_FmtownsSwitchButton *story_button;
    uint8_t music_track;
    unsigned int mini_active_index;
    uint8_t utility_palette[CSB_V1_FMTOWNS_UTILITY_ICON_PALETTE_COLOR_COUNT][3];
    uint8_t utility_frame[CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS];
    const uint8_t *japanese_utility_frame = NULL;
    int japanese_utility_width = 0;
    int japanese_utility_height = 0;
    uint8_t utility_arrows[32u * 75u];
    uint8_t portrait_pixels[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
    uint8_t portrait_roundtrip[CSB_FMTOWNS_PORTRAIT_DATA_SIZE];
    unsigned char fmtowns_actions[3];
    uint8_t utility_portrait_before[CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES];
    uint8_t *encoded_dungeon_tail = NULL;
    uint8_t *original_dungeon_tail = NULL;
    uint8_t *materialized_mini = NULL;
    size_t materialized_mini_size = 0u;
    int utility_fill_x = -1;
    int utility_fill_y = -1;

    {
        int selected = -1;
        uint8_t track = 0u;
        CHECK(!csb_v1_fmtowns_game_non_csb_music_track(
                  CSB_FMTOWNS_DUNGEON_ID_GAME, &selected, &track) &&
                  selected == -1 && track == 0u,
              "F0743 C13 leaves the square selector to G4099");
        CHECK(csb_v1_fmtowns_game_non_csb_music_track(
                  CSB_FMTOWNS_DUNGEON_ID_PRISON, &selected, &track) &&
                  selected == 1 && track == 6u,
              "F0743 C12 starts physical track 6 once");
        CHECK(!csb_v1_fmtowns_game_non_csb_music_track(
                  CSB_FMTOWNS_DUNGEON_ID_PRISON, &selected, &track) &&
                  selected == 1 && track == 0u,
              "F0743 does not restart track 6 on subsequent updates");
        CHECK(!csb_v1_fmtowns_game_non_csb_music_track(
                  CSB_FMTOWNS_DUNGEON_ID_GAME, &selected, &track) &&
              !csb_v1_fmtowns_game_non_csb_music_track(
                  CSB_FMTOWNS_DUNGEON_ID_PRISON, &selected, &track) &&
                  selected == 1,
              "F0743 preserves G4098 when re-entering Prison");
    }

    {
        int final_frame = 0;
        uint16_t remaining = 0;
        CHECK(csb_v1_fmtowns_entrance_frame_tick(30, &final_frame, &remaining) == 0 &&
                  csb_v1_fmtowns_entrance_frame_tick(30, &final_frame, &remaining) == 0 &&
                  csb_v1_fmtowns_entrance_frame_tick(30, &final_frame, &remaining) == 1 &&
                  final_frame == 0,
              "F31 last strip waits three source ticks");
        CHECK(csb_v1_fmtowns_entrance_frame_tick(31, &final_frame, &remaining) == 0 &&
                  csb_v1_fmtowns_entrance_frame_tick(31, &final_frame, &remaining) == 0 &&
                  csb_v1_fmtowns_entrance_frame_tick(31, &final_frame, &remaining) == 2 &&
                  final_frame == 1,
              "F31 presents the final page and immediately enters the sound wait");
        CHECK(csb_v1_fmtowns_entrance_frame_tick(31, &final_frame, &remaining) == 2 &&
                  final_frame == 1,
              "F31 retains the final page while sound drains");
    }

    if (language_name && strcmp(language_name, "ja") == 0) {
        language = CSB_FMTOWNS_SWITCH_JAPANESE;
        version_id = "fmtowns-ja";
        expected_program = "CHTWJ.EXP";
        expected_utility_program = "UTILJ.EXP";
        expected_mini_size = 43208u;
        expected_mini_fnv1a = 0x284799d1u;
        expected_mini_header_key = 0xf77du;
        expected_mini_header_platform = 8u;
        expected_utility_load_size = 151987u;
        expected_utility_initial_eip = 65200u;
    } else if (!language_name || language_name[0] == '\0' ||
               strcmp(language_name, "en") == 0) {
        language = CSB_FMTOWNS_SWITCH_ENGLISH;
        version_id = "fmtowns-en";
        expected_program = "CHTWE.EXP";
        expected_utility_program = "UTILE.EXP";
        expected_mini_size = 42776u;
        expected_mini_fnv1a = 0x494999c9u;
        expected_mini_header_key = 0x340fu;
        expected_mini_header_platform = 7u;
        expected_utility_load_size = 151875u;
        expected_utility_initial_eip = 65024u;
    } else {
        fprintf(stderr, "SKIP: unsupported FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE\n");
        return failures ? 1 : 77;
    }
    memset(materialized_data_dir, 0, sizeof(materialized_data_dir));
    memset(&asset_status, 0, sizeof(asset_status));
    if (loose_data_dir && loose_data_dir[0]) {
        const M12_AssetVersionStatus *selected_version;
        const char *selected_parent_leaf;
        M12_AssetStatus_ScanGame(&asset_status, loose_data_dir, "csb");
        if (!M12_AssetStatus_MaterializeCSBRuntimeVersion(
                &asset_status, version_id, materialized_data_dir,
                sizeof(materialized_data_dir))) {
            fprintf(stderr, "SKIP: verified loose FM Towns %s CD root unavailable\n",
                    version_id);
            return failures ? 1 : 77;
        }
        selected_version = M12_AssetStatus_GetVersion(
            &asset_status, "csb",
            (size_t)M12_AssetStatus_FindVersionIndex("csb", version_id));
        if (selected_version && selected_version->matchedPath[0] &&
            FSP_ParentDir(expected_disc_root, sizeof(expected_disc_root),
                          selected_version->matchedPath)) {
            selected_parent_leaf = strrchr(expected_disc_root, '/');
            selected_parent_leaf = selected_parent_leaf
                ? selected_parent_leaf + 1 : expected_disc_root;
            if (strcmp(selected_parent_leaf, "CDATA") == 0 ||
                strcmp(selected_parent_leaf, "CJDATA") == 0) {
                (void)FSP_ParentDir(expected_disc_root,
                                    sizeof(expected_disc_root),
                                    expected_disc_root);
            }
            CHECK(strcmp(materialized_data_dir, expected_disc_root) == 0,
                  "loose F31 launch root is the selected disc root");
        } else {
            CHECK(0, "loose F31 selected source resolves to its disc root");
        }
        CHECK(strstr(materialized_data_dir, "asset-cache") == NULL,
              "F31 retains the selected verified source package");
        if (snprintf(materialized_mini_path, sizeof(materialized_mini_path),
                     "%s/%s/MINI.DAT", materialized_data_dir,
                     language == CSB_FMTOWNS_SWITCH_ENGLISH ? "CDATA" : "CJDATA") < 0 ||
            (materialized_mini = load_file(materialized_mini_path,
                                           &materialized_mini_size)) == NULL) {
            fprintf(stderr, "FAIL: loose F31 root retains selected MINI.DAT path\n");
            ++failures;
        } else {
            CHECK(materialized_mini_size == expected_mini_size &&
                  fnv1a(materialized_mini, materialized_mini_size) ==
                      expected_mini_fnv1a,
                  "loose F31 root retains its selected original MINI.DAT");
            free(materialized_mini);
            materialized_mini = NULL;
        }
        data_dir = materialized_data_dir;
    } else if (archive_data_dir && archive_data_dir[0]) {
        M12_AssetStatus_ScanGame(&asset_status, archive_data_dir, "csb");
        if (!M12_AssetStatus_MaterializeCSBRuntimeVersion(
                &asset_status, version_id, materialized_data_dir,
                sizeof(materialized_data_dir))) {
            fprintf(stderr, "SKIP: verified FM Towns %s archive unavailable\n",
                    version_id);
            return failures ? 1 : 77;
        }
        data_dir = materialized_data_dir;
    }
    if (!data_dir || !data_dir[0]) {
        puts("SKIP: FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR, "
             "FIRESTAFF_CSB_FMTOWNS_LOOSE_DATA_DIR or "
             "FIRESTAFF_CSB_FMTOWNS_ARCHIVE_DATA_DIR not set");
        return failures ? 1 : 77;
    }
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "csb";
    spec.sourceId = "csb";
    spec.title = "CHAOS STRIKES BACK";
    spec.dataDir = data_dir;
    /* Direct test launches bypass M12's menu handoff, which normally
     * publishes the selected F31 graphics identity.  M11 must receive that
     * same real-media identity before it can distinguish the English F31
     * ZIP from a generic archive; Japanese also keeps its explicit switch.
     * These are the hashes authenticated from the selected CD member above,
     * not generated test media. */
    spec.verifiedAssetMd5 = language == CSB_FMTOWNS_SWITCH_JAPANESE
        ? "761d6fc588b31aeaaa9caf3725e111b9"
        : "405b757038eea3c263e60f240854d6de";
    spec.csbFmtownsJapanese =
        language == CSB_FMTOWNS_SWITCH_JAPANESE;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    result = M11_GameView_Start(&view, &spec);
    CHECK(result,
          "verified F31 media opens its real TITLE.ANM owner");
    /* A broad loose F31 directory can contain both CDATA and CJDATA.  The
     * production launcher materializes the selected language into its own
     * cache before reaching M11; this direct-root test must never continue
     * with the sibling program merely because it was found first.  In
     * particular, continuing after a failed title owner used to dereference
     * an unopened handoff later in this test.  ReDMCSB COMPILE.H 199-243
     * keeps the English and Japanese executable/media families separate. */
    if (!result || !view.csbBootProfile ||
        ((const CSB_V1_BootProfile *)view.csbBootProfile)->variant_id !=
            (language == CSB_FMTOWNS_SWITCH_JAPANESE
                 ? CSB_V1_VARIANT_FMTOWNS_JA
                 : CSB_V1_VARIANT_FMTOWNS_EN)) {
        if (result) {
            fprintf(stderr,
                    "FAIL: requested FM Towns %s needs its selected "
                    "version-private runtime package\n",
                    language == CSB_FMTOWNS_SWITCH_JAPANESE ? "Japanese"
                                                              : "English");
            ++failures;
        }
        M11_GameView_Shutdown(&view);
        return 1;
    }
    CHECK(((const CSB_V1_BootProfile *)view.csbBootProfile)->runtime
              .csbwin_random_seed_valid &&
          ((const CSB_V1_BootProfile *)view.csbBootProfile)->runtime
              .csbwin_random_seed == 31459u,
          "F31 fresh title retains original BASE.C initial RNG seed");
    CHECK(view.originalFontAvailable &&
              M11_Font_ResolvedGraphicIndex(&view.originalFont) == 695,
          "verified F31 M653 raw interface font is bound before title playback");
    CHECK(view.v1FoodVblankHzNumerator == 60u &&
              view.v1FoodVblankHzDenominator == 1u,
          "F31 F0349 source waits bind to the Towns VSYNC cadence");
    if (view.csbFmtownsSwooshActive) {
        CHECK(!view.csbFmtownsTitleBound,
              "F31 FTL owns the frame before TITLE.ANM");
        /* This fixture advances source time without waiting on the host
         * audio device. Use the same deterministic clock as CLI probes. */
        M11_GameView_SetBootProbeMode(&view, 1);
        for (tick = 0u; tick < 400u && view.csbFmtownsSwooshActive; ++tick)
            (void)M11_GameView_AdvanceIdleTick(&view);
        M11_GameView_SetBootProbeMode(&view, 0);
    }
    CHECK(view.csbFmtownsTitleBound && !view.csbStartupRuntimeAssetSession,
          "FM Towns title remains separate from the Game entrance session");
    /* F31J C06 renders Shift-JIS through the user-authorised FMT_FNT.ROM.
     * Its absence is not permission to use a host font, so the Japanese
     * utility must remain closed until that real ROM device is supplied.
     * F31E has its own authenticated bitmap/text route and needs no ROM. */
    if (language == CSB_FMTOWNS_SWITCH_JAPANESE &&
        !getenv("FIRESTAFF_FMTOWNS_FONT_ROM")) {
        CHECK(!M11_GameView_EnterCsbFmtownsUtility(&view) &&
                  view.csbFmtownsSwitchBound && !view.csbFmtownsUtilityBound,
              "F31J C06 remains fail-closed without an authorised FMT_FNT.ROM");
    } else {
        CHECK(M11_GameView_EnterCsbFmtownsUtility(&view) &&
                  !view.csbFmtownsSwitchBound && view.csbFmtownsUtilityBound,
              "direct C06 entry reuses verified F31 boot before C06 takes ownership from SWITCHTW");
    }
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    result = M11_GameView_Start(&view, &spec);
    CHECK(result,
          "verified F31 media can restart its real TITLE.ANM owner after direct C06 entry");
    if (!result) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(&boot_probe, 0, sizeof(boot_probe));
    if (view.csbFmtownsSwooshActive) {
        CHECK(M11_GameView_GetBootProbeReceipt(&view, &boot_probe) &&
              strcmp(boot_probe.startupPhase, "csb-fmtowns-swoosh") == 0 &&
              strcmp(boot_probe.startupAnimation, "ftl-swoosh") == 0 &&
              !boot_probe.startupTitleReady && !boot_probe.levelLoaded,
              "F31 boot probe reports the native FTL phase before TITLE");
        /* This fixture advances source time without waiting on the host
         * audio device. Use the same deterministic clock as CLI probes. */
        M11_GameView_SetBootProbeMode(&view, 1);
        for (tick = 0u; tick < 400u && view.csbFmtownsSwooshActive; ++tick)
            (void)M11_GameView_AdvanceIdleTick(&view);
        M11_GameView_SetBootProbeMode(&view, 0);
        memset(&boot_probe, 0, sizeof(boot_probe));
    }
    CHECK(M11_GameView_GetBootProbeReceipt(&view, &boot_probe) &&
              strcmp(boot_probe.startupPhase, "csb-fmtowns-title") == 0 &&
              strcmp(boot_probe.startupAnimation, "title-anm") == 0 &&
              boot_probe.startupActive && boot_probe.startupAnimationActive &&
              boot_probe.startupTitleReady && !boot_probe.levelLoaded &&
              boot_probe.mapIndex == -1 && boot_probe.partyX == -1 &&
              boot_probe.partyY == -1 && boot_probe.partyDir == -1 &&
              boot_probe.championCount == -1 && boot_probe.runtimeTick == 0,
          "boot probe retains the standalone F31 TITLE.ANM phase");

    /* TITLE.ANM has 606 Timer-A ticks. Timer A expires at 18*(1024-100) us,
     * not once per 16 ms M11 wake. At 629 wakes only 605 source ticks have
     * elapsed, so the last native title frame must still be displayed. */
    for (tick = 0u; tick < 629u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    CHECK(view.csbFmtownsTitleBound && !view.csbFmtownsSwitchBound,
          "TITLE.ANM cannot advance at the host 16 ms wake cadence");
    (void)M11_GameView_AdvanceIdleTick(&view);
    CHECK(view.csbFmtownsSwitchBound &&
              view.csbFmtownsSwitchVblanksRemaining == 60u,
          "TITLE.ANM reaches SWITCHTW only after its 606th Timer-A tick");
    /* Sixty 16-ms host wakes have delivered only 57 source VBlanks. */
    for (tick = 0u; tick < 60u; ++tick)
        (void)M11_GameView_AdvanceIdleTick(&view);
    CHECK(view.csbFmtownsSwitchVblanksRemaining == 3u,
          "SWITCHTW counts source VBlanks rather than host wakes");
    for (tick = 0u; tick < 80u &&
                       view.csbFmtownsSwitchVblanksRemaining != 0u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    CHECK(view.csbFmtownsSwitchBound &&
              view.csbFmtownsSwitchVblanksRemaining == 0u,
          "TITLE.ANM returns into the original ready SWITCHTW page");
    {
        uint8_t *previous = malloc(CSB_FMTOWNS_SWITCH_PIXELS);
        uint8_t *expected = malloc(CSB_FMTOWNS_SWITCH_PIXELS);
        CSB_V1_FmtownsSwitchLanguage previous_language = view.csbFmtownsSwitchLanguage;
        CHECK(previous != NULL && expected != NULL, "allocate previous SWITCHTW page");
        if (previous && expected) {
            memcpy(previous, view.csbFmtownsSwitchPixels,
                   CSB_FMTOWNS_SWITCH_PIXELS);
            memcpy(expected, previous, CSB_FMTOWNS_SWITCH_PIXELS);
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 52, 155, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW &&
                      view.csbFmtownsSwitchVblanksRemaining == 60u,
                  "language button starts the source VBlank wait");
            memset(framebuffer, 0, sizeof(framebuffer));
            f31_draw_source_frame(&view, framebuffer, 320, 200);
            /* SWITCH.C F2280 draws the hit language bitmap before the
             * next iteration's sixty VBlanks. The rest of the page stays. */
            {
                const CSB_V1_FmtownsSwitchButton *button =
                    &view.csbFmtownsSwitchReceipt.language_buttons[previous_language];
                size_t pixel;
                int outside_unchanged = 1;
                for (pixel = 0u; pixel < CSB_FMTOWNS_SWITCH_PIXELS; ++pixel) {
                    size_t x = pixel % CSB_FMTOWNS_SWITCH_WIDTH;
                    size_t y = pixel / CSB_FMTOWNS_SWITCH_WIDTH;
                    if ((x < button->x || x >= (size_t)button->x + button->width ||
                         y < button->y || y >= (size_t)button->y + button->height) &&
                        framebuffer[pixel] != previous[pixel]) {
                        outside_unchanged = 0;
                        break;
                    }
                }
                CHECK(outside_unchanged,
                      "SWITCHTW retains the previous page outside the hit button during the wait");
                CHECK(csb_v1_fmtowns_switch_draw_button(
                          view.csbFmtownsSwitchBytes, view.csbFmtownsSwitchByteCount,
                          &view.csbFmtownsSwitchReceipt, previous_language, 3u,
                          expected, CSB_FMTOWNS_SWITCH_PIXELS) &&
                          memcmp(framebuffer, expected, CSB_FMTOWNS_SWITCH_PIXELS) == 0,
                      "SWITCHTW shows the source hit bitmap during the wait");
            }
            for (tick = 0u; tick < 64u &&
                               view.csbFmtownsSwitchVblanksRemaining != 0u;
                 ++tick)
                (void)M11_GameView_AdvanceIdleTick(&view);
            CHECK(view.csbFmtownsSwitchVblanksRemaining == 0u &&
                      memcmp(view.csbFmtownsSwitchPixels, previous,
                             CSB_FMTOWNS_SWITCH_PIXELS) != 0,
                  "SWITCHTW presents the other language after sixty VBlanks");
            (void)M11_GameView_HandlePointerButton(
                &view, 52, 155, DM1_V1_MOUSE_MASK_LEFT_PC34);
            for (tick = 0u; tick < 64u &&
                               view.csbFmtownsSwitchVblanksRemaining != 0u;
                 ++tick)
                (void)M11_GameView_AdvanceIdleTick(&view);
            CHECK(memcmp(view.csbFmtownsSwitchPixels, previous,
                         CSB_FMTOWNS_SWITCH_PIXELS) == 0,
                  "SWITCHTW restores the original language page");
        }
        free(previous);
        free(expected);
    }
    memset(&switch_input, 0, sizeof(switch_input));
    CHECK(csb_v1_fmtowns_switch_route_click(
              &view.csbFmtownsSwitchReceipt, view.csbFmtownsSwitchLanguage,
              52, 110, 1, &switch_input) &&
              switch_input.action == CSB_FMTOWNS_SWITCH_ACTION_GAME,
          "source SWITCHTW decoder classifies the Game rectangle as C03_GAME");
    story_button = &view.csbFmtownsSwitchReceipt.buttons[0];
    memset(&switch_input, 0, sizeof(switch_input));
    CHECK(story_button->width > 0u && story_button->height > 0u &&
              csb_v1_fmtowns_switch_route_click(
                  &view.csbFmtownsSwitchReceipt, view.csbFmtownsSwitchLanguage,
                  (int16_t)(story_button->x + story_button->width / 2u),
                  (int16_t)(story_button->y + story_button->height / 2u),
                  1, &switch_input) &&
              switch_input.action == CSB_FMTOWNS_SWITCH_ACTION_STORY &&
              M11_GameView_HandlePointerButton(
                  &view,
                  (int)(story_button->x + story_button->width / 2u),
                  (int)(story_button->y + story_button->height / 2u),
                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
              view.csbFmtownsTitleBound && !view.csbFmtownsSwitchBound &&
              !view.csbFmtownsEndingActive,
          "source SWITCHTW Story rectangle binds retail STORY.ANM");
    if (!view.csbFmtownsTitleBound || !view.csbFmtownsStoryActive ||
        view.csbFmtownsSwitchBound) {
        /* Do not advance or inspect an animation that failed to bind. */
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    f31_draw_source_frame(&view, framebuffer, 320, 200);
    for (tick = 0u; tick < sizeof(framebuffer); ++tick) {
        if (framebuffer[tick] != 0u) {
            live_frame_nonblack = 1;
            break;
        }
    }
    CHECK(live_frame_nonblack,
          "F31 Story presents a decoded original animation frame");
    for (tick = 0u; tick < 12000u && !view.csbFmtownsSwitchBound; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    CHECK(view.csbFmtownsSwitchBound && !view.csbFmtownsTitleBound &&
              view.csbFmtownsSwitchLanguage == language,
          "F31 Story returns to the same original SWITCHTW language page");
    for (tick = 0u; tick < 80u &&
                       view.csbFmtownsSwitchVblanksRemaining != 0u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    CHECK(view.csbFmtownsSwitchVblanksRemaining == 0u,
          "F31 Story return observes the source SWITCHTW VBlank wait");
    if (!view.csbFmtownsSwitchBound || view.csbFmtownsTitleBound ||
        view.csbFmtownsSwitchVblanksRemaining != 0u) {
        /* Later checks require the returned SWITCHTW owner. */
        M11_GameView_Shutdown(&view);
        return 1;
    }
    {
        /* Synthetic CDDA isolates F0740 from the optional original CUE/BIN.
         * Force the active ANM to EOF after binding it, then use the real
         * idle handoff. Pausing must preserve the stream and source position. */
        static const uint8_t pcm[4096] = {0};
        int music_before = view.dm1MusicOn;
        int bound;
        /* MUSIC.C F0719 does not start CDDA for an ANM TR while the
         * pending music setting is off. STORY contains two such requests. */
        (void)M11_Audio_StopCdda(&view.audioState);
        view.csbFmtownsCddaPlaying = 0;
        view.csbFmtownsCddaPaused = 0;
        view.csbFmtownsCddaSourceMsRemaining = 0u;
        (void)M11_GameView_SetMusicEnabled(&view, 0);
        bound = M11_GameView_HandlePointerButton(
            &view, (int)(story_button->x + story_button->width / 2u),
            (int)(story_button->y + story_button->height / 2u),
            DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
            view.csbFmtownsTitleBound && view.csbFmtownsStoryActive &&
            !view.csbFmtownsSwitchBound;
        int saw_track = 0;
        for (tick = 0u; bound && tick < 12000u && view.csbFmtownsTitleBound;
             ++tick) {
            if (view.csbFmtownsTitleFrameReceipt.cdda_track_requested) {
                saw_track = 1;
                break;
            }
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        CHECK(saw_track && !view.csbFmtownsCddaPlaying &&
                  !view.audioState.cddaPlaying,
              "F31 F0719 does not start a Story CDDA track with music off");
        (void)M11_GameView_SetMusicEnabled(&view, music_before);
        int played = bound && M11_Audio_PlayCdda(&view.audioState, pcm,
                                                 sizeof(pcm), 1);
        CHECK(played, "F31 Story completion opens synthetic CDDA transport");
        if (!played) {
            M11_GameView_Shutdown(&view);
            return 1;
        }
        if (played) {
            view.csbFmtownsCddaPlaying = 1;
            view.csbFmtownsCddaPaused = 0;
            view.csbFmtownsCddaSourceMsRemaining = 123u;
            view.csbFmtownsTitlePlayback.offset = view.csbFmtownsTitlePlayback.size;
            view.csbFmtownsFrameTimerARemaining = 1u;
            for (tick = 0u; tick < 4u && !view.csbFmtownsSwitchBound; ++tick)
                (void)M11_GameView_AdvanceIdleTick(&view);
            CHECK(view.csbFmtownsSwitchBound && view.csbFmtownsCddaPlaying &&
                      view.csbFmtownsCddaPaused && view.audioState.cddaPlaying &&
                      view.audioState.cddaPaused &&
                      view.csbFmtownsCddaSourceMsRemaining == 123u,
                  "F31 F0740 pauses CDDA without discarding its position");
            (void)M11_GameView_TickSessionTimerMs(&view, 1000u);
            CHECK(view.csbFmtownsCddaSourceMsRemaining == 123u,
                  "F31 F0740-paused CDDA retains its position during elapsed time");
            (void)M11_Audio_StopCdda(&view.audioState);
            view.csbFmtownsCddaPlaying = 0;
            view.csbFmtownsCddaPaused = 0;
            view.csbFmtownsCddaSourceMsRemaining = 0u;
        }
    }
    /* The forced second STORY.ANM EOF also binds SWITCHTW before
     * its sixty-VBlank input wait has elapsed. */
    for (tick = 0u; tick < 80u &&
                       view.csbFmtownsSwitchVblanksRemaining != 0u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    CHECK(view.csbFmtownsSwitchBound && !view.csbFmtownsTitleBound &&
              view.csbFmtownsSwitchVblanksRemaining == 0u,
          "F31 forced Story return is ready for source input");
    if (!view.csbFmtownsSwitchBound || view.csbFmtownsTitleBound ||
        view.csbFmtownsSwitchVblanksRemaining != 0u) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(&direct_session, 0, sizeof(direct_session));
    memset(&direct_runtime, 0, sizeof(direct_runtime));
    CHECK(csb_v1_boot_startup_runtime_asset_session_open_pc34(
              (const CSB_V1_BootProfile *)view.csbBootProfile,
              &direct_session),
          "real F31 GRAPHICS.DAT opens its C001--C005/C017/C040 session");
    CHECK(csb_v1_boot_startup_full_runtime_receipt_from_session_pc34(
              &direct_session, &direct_runtime),
          "real F31 session satisfies the authenticated runtime surface set");
    csb_v1_boot_startup_runtime_asset_session_release_pc34(&direct_session);
    memset(&direct_handoff, 0, sizeof(direct_handoff));
    CHECK(csb_v1_fmtowns_game_handoff_open(
              (const CSB_V1_BootProfile *)view.csbBootProfile,
              language, &direct_handoff) &&
              strcmp(direct_handoff.executable_name, expected_program) == 0 &&
              direct_handoff.startup_mini_verified &&
              direct_handoff.startup_mini_size == expected_mini_size &&
              direct_handoff.startup_mini_fnv1a == expected_mini_fnv1a &&
              direct_handoff.startup_mini_header_verified &&
              direct_handoff.startup_mini_header_key == expected_mini_header_key &&
              direct_handoff.startup_mini_header_format_id == 5u &&
              direct_handoff.startup_mini_header_platform ==
                  expected_mini_header_platform &&
              direct_handoff.startup_mini_header_dungeon_id == 13u &&
              direct_handoff.startup_mini_save_parts_verified &&
              direct_handoff.startup_mini_party_champion_count == 1u &&
              direct_handoff.startup_mini_game_time ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 82u : 88u) &&
              direct_handoff.startup_mini_party_map_x == 22 &&
              direct_handoff.startup_mini_party_map_y == 18 &&
              direct_handoff.startup_mini_party_direction == 2 &&
              direct_handoff.startup_mini_party_map_index == 4 &&
              direct_handoff.startup_mini_event_count == 23u &&
              direct_handoff.startup_mini_first_unused_event_index == 23u &&
              direct_handoff.startup_mini_current_active_group_count == 8u &&
              direct_handoff.startup_mini_event_maximum_count == 436u &&
              direct_handoff.startup_mini_active_group_capacity == 60u &&
              direct_handoff.startup_mini_verified_save_body_offset == 8236u &&
              direct_handoff.startup_mini_dungeon_tail_verified &&
              direct_handoff.startup_mini_dungeon_map_count == 11u &&
              direct_handoff.startup_mini_dungeon_column_count == 296u &&
              direct_handoff.startup_mini_first_map_offset_x == 17u &&
              direct_handoff.startup_mini_first_map_offset_y == 14u &&
              direct_handoff.music_table_verified &&
              csb_v1_fmtowns_game_music_track_at(&direct_handoff, 0u, 2u, 0u,
                                                  &music_track),
          "verified F31 profile resolves its language-owned Game program and MINI.DAT");
    {
        uint8_t table[29 * 8];
        const size_t offset = language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0x2a07cu : 0x2a254u;
        int loaded = 0, maps = 0;
        if (direct_handoff.executable_bytes &&
            offset + sizeof(table) <= direct_handoff.executable_bytes_size) {
            memcpy(table, direct_handoff.executable_bytes + offset, sizeof(table));
            loaded = 1;
        } else {
            FILE *file = fopen(direct_handoff.executable_path, "rb");
            if (file) {
                loaded = fseek(file, (long)offset, SEEK_SET) == 0 &&
                    fread(table, 1, sizeof(table), file) == sizeof(table);
                fclose(file);
            }
        }
        CHECK(loaded && direct_handoff.spell_table_verified &&
                  direct_handoff.spell_table_source_offset == offset &&
                  direct_handoff.spell_table_fnv1a == 0x9fd916c2u,
              "F31 handoff binds the original language-specific 29-spell table");
        {
            uint8_t costs[30];
            int cost_loaded = 0;
            if (direct_handoff.executable_bytes && offset >= sizeof(costs)) {
                memcpy(costs, direct_handoff.executable_bytes + offset + sizeof(table), sizeof(costs));
                cost_loaded = 1;
            } else {
                FILE *file = fopen(direct_handoff.executable_path, "rb");
                if (file) {
                    cost_loaded = fseek(file, (long)(offset + sizeof(table)), SEEK_SET) == 0 &&
                        fread(costs, 1, sizeof(costs), file) == sizeof(costs);
                    fclose(file);
                }
            }
            CHECK(cost_loaded && direct_handoff.magic_rune_cost_table.valid &&
                      direct_handoff.magic_rune_cost_source_offset == offset + sizeof(table) &&
                      direct_handoff.magic_rune_cost_table.decoded_payload_fnv1a == 0xac3fc8d9u &&
                      memcmp(direct_handoff.magic_rune_cost_table.base_cost, costs, 24) == 0 &&
                      memcmp(direct_handoff.magic_rune_cost_table.power_multiplier, costs + 24, 6) == 0,
                  "F31 binds original G0485/G0486 costs from the selected executable");
            for (int row = 0; cost_loaded && row < 4; ++row) {
                for (int symbol = 0; symbol < 6; ++symbol) {
                    for (int power = 0; power < 6; ++power) {
                        int actual_cost = -1;
                        int expected_cost = costs[row * 6 + symbol];
                        if (row) expected_cost = (expected_cost * costs[24 + power]) >> 3;
                        CHECK(csb_v1_magic_rune_cost_compute_pc34(
                                  &direct_handoff.magic_rune_cost_table, row, symbol,
                                  row ? 96 + power : -1, &actual_cost) &&
                                  actual_cost == expected_cost,
                              "F31 F0399 cost matches original G0485/G0486");
                    }
                }
            }
        }
        for (int i = 0; loaded && i < 29; ++i) {
            const uint8_t *raw = table + 8 * i;
            const CSB_V1_FmtownsGameSpell *spell = &direct_handoff.spells[i];
            uint32_t symbols = raw[0] | ((uint32_t)raw[1] << 8) |
                ((uint32_t)raw[2] << 16) | ((uint32_t)raw[3] << 24);
            CHECK(spell->symbols == symbols && spell->base_required_skill_level == raw[4] &&
                      spell->skill_index == raw[5] &&
                      spell->attributes == (uint16_t)(raw[6] | ((uint16_t)raw[7] << 8)),
                  "F31 every spell field matches independently read original executable bytes");
            if ((spell->attributes & 15u) == 4u) ++maps;
        }
        CHECK(maps == 4 && direct_handoff.spells[24].symbols == 0x006b6e76u &&
                  direct_handoff.spells[24].attributes == 0x3c73u &&
                  direct_handoff.spells[28].attributes == 0x0434u,
              "F31 retains object-creation Zokathra and all four original magic-map spells");
        if (direct_handoff.executable_bytes && loaded) {
            CSB_V1_BootProfile corrupt = *(const CSB_V1_BootProfile *)view.csbBootProfile;
            CSB_V1_FmtownsGameHandoffReceipt rejected;
            uint8_t *image = malloc(direct_handoff.executable_bytes_size);
            CHECK(image != NULL, "F31 corruption check allocates only a bounded RAM executable copy");
            if (image) {
                memcpy(image, direct_handoff.executable_bytes, direct_handoff.executable_bytes_size);
                image[offset] ^= 1u;
                corrupt.fmtowns_executable_bytes = image;
                CHECK(!csb_v1_fmtowns_game_handoff_open(&corrupt, language, &rejected) &&
                          !rejected.valid && !rejected.spell_table_verified,
                      "F31 rejects a RAM-mutated spell byte before admitting any cast table");
                free(image);
            }
        }
    }
    if (user_save_path && user_save_path[0]) {
        M11_GameLaunchSpec resume_spec;
        M11_GameViewState resumed_view;
        M11_BootProbeReceipt resumed_probe;

        memset(&user_save, 0, sizeof(user_save));
        CHECK(csb_v1_fmtowns_game_user_save_open(
                  (const CSB_V1_BootProfile *)view.csbBootProfile,
                  &direct_handoff, user_save_path, &user_save) &&
                  user_save.valid && user_save.language == language &&
                  user_save.variant_id == direct_handoff.variant_id &&
                  user_save.platform == expected_mini_header_platform &&
                  (user_save.dungeon_id == 12u || user_save.dungeon_id == 13u) &&
                  user_save.source_size > 512u &&
                  user_save.event_maximum_count > 0u &&
                  user_save.active_group_capacity > 0u &&
                  user_save.dungeon_tail_size > 0u &&
                  user_save.dungeon_tail_offset > user_save.portraits_offset &&
                  user_save.dungeon_tail_offset + user_save.dungeon_tail_size + 2u ==
                      user_save.source_size,
              "F31 F0435 admits the authentic user CSBGAME.DAT and its four portraits");
        CHECK(user_save.active_group_capacity <=
                  CSB_V1_FMTOWNS_USER_SAVE_ACTIVE_GROUP_CAPACITY &&
                  sizeof(user_save_state.active_groups) /
                      sizeof(user_save_state.active_groups[0]) ==
                      CSB_V1_FMTOWNS_USER_SAVE_ACTIVE_GROUP_CAPACITY,
              "F31 user resume retains the source F0196 110-entry allocation envelope");
        memset(&user_save_state, 0, sizeof(user_save_state));
        CHECK(csb_v1_fmtowns_game_load_user_save_state(
                  &user_save, &user_save_state) && user_save_state.valid &&
                  user_save_state.game_time == user_save.game_time &&
                  user_save_state.party_map_index == user_save.party_map_index &&
                  user_save_state.dungeon.raw_data != NULL,
              "F31 F0435 transfers the authentic user save and appended dungeon atomically");
        csb_v1_fmtowns_game_startup_state_free(&user_save_state);
#ifndef _WIN32
        {
            char stale_dir[] = "firestaff-f31-stale-XXXXXX";
            char stale_path[512];
            CSB_V1_FmtownsStartupState stale_state;

            memset(&stale_user_save, 0, sizeof(stale_user_save));
            memset(&stale_state, 0, sizeof(stale_state));
            CHECK(mkdtemp(stale_dir) != NULL &&
                      snprintf(stale_path, sizeof(stale_path),
                               "%s/CSBGAME.DAT", stale_dir) > 0 &&
                      copy_file(user_save_path, stale_path) &&
                      csb_v1_fmtowns_game_user_save_open(
                          (const CSB_V1_BootProfile *)view.csbBootProfile,
                          &direct_handoff, stale_path, &stale_user_save) &&
                      write_damaged_file(stale_path) &&
                      !csb_v1_fmtowns_game_load_user_save_state(
                          &stale_user_save, &stale_state),
                  "F31 resume rejects a user slot changed after F0435 admission");
            csb_v1_fmtowns_game_startup_state_free(&stale_state);
            remove(stale_path);
            rmdir(stale_dir);

            {
                CSB_V1_FmtownsGameHandoffReceipt stale_handoff;
                CSB_V1_FmtownsStartupPortraitReceipt stale_portraits;
                CSB_V1_DungeonData stale_dungeon;
                CSB_V1_PartyState stale_party;
                char stale_receipt_dir[] = "firestaff-f31-stale-receipt-XXXXXX";

                memset(&stale_handoff, 0, sizeof(stale_handoff));
                memset(&stale_portraits, 0, sizeof(stale_portraits));
                memset(&stale_dungeon, 0, sizeof(stale_dungeon));
                memset(&stale_party, 0, sizeof(stale_party));
                CHECK(mkdtemp(stale_receipt_dir) != NULL &&
                          snprintf(stale_path, sizeof(stale_path),
                                   "%s/CSBGAME.DAT", stale_receipt_dir) > 0 &&
                          copy_file(user_save_path, stale_path) &&
                          csb_v1_fmtowns_game_user_save_handoff_open(
                              (const CSB_V1_BootProfile *)view.csbBootProfile,
                              language, stale_path, &stale_handoff) &&
                          flip_file_byte(
                              stale_path,
                              (long)stale_handoff.startup_mini_verified_save_body_offset) &&
                          !csb_v1_fmtowns_game_load_startup_party(
                              &stale_handoff, &stale_party) &&
                          !csb_v1_fmtowns_game_load_startup_portraits(
                              &stale_handoff, &stale_portraits) &&
                          !csb_v1_fmtowns_game_load_startup_dungeon(
                              &stale_handoff, &stale_dungeon),
                      "F31 receipt readers reject a real save slot replaced after F0435 admission");
                csb_v1_dungeon_free(&stale_dungeon);
                remove(stale_path);
                rmdir(stale_receipt_dir);
            }
        }
#endif
        /* F0433/F7052 owns the canonical M746 CSBGAME.DAT medium, while the
         * external corpus deliberately gives its Japanese witness a distinct
         * filename.  Stage every writeback proof under the native basename:
         * this keeps the licensed corpus immutable and lets both language
         * bodies exercise the actual .BAK transaction rather than inventing
         * a CSBGAME-JP.BAK convention. */
#ifndef _WIN32
        {
            char writeback_dir[] = "firestaff-f31-writeback-XXXXXX";
            char writeback_path[512];
            int writeback_staged = 0;

            writeback_staged = mkdtemp(writeback_dir) != NULL &&
                snprintf(writeback_path, sizeof(writeback_path),
                         "%s/CSBGAME.DAT", writeback_dir) > 0 &&
                copy_file(user_save_path, writeback_path);
            CHECK(writeback_staged,
                  "F31 writeback stages the real language-owned save under M746's canonical name");
            if (writeback_staged) {
        /* Direct CLI resume takes the same M11 start boundary as this spec:
         * CHTWE/CHTWJ owns F0435, then GAMELOOP owns the saved F31 state.
         * It must not route the Towns bytes through the Atari/CSBWin reader
         * or replay TITLE.ANM before the resumed live dungeon. */
        resume_spec = spec;
        resume_spec.savePath = writeback_path;
        M11_GameView_Init(&resumed_view);
        result = M11_GameView_Start(&resumed_view, &resume_spec);
        memset(&resumed_probe, 0, sizeof(resumed_probe));
        CHECK(result && M11_GameView_GetBootProbeReceipt(&resumed_view,
                                                           &resumed_probe) &&
                  !resumed_probe.startupActive && resumed_probe.levelLoaded &&
                  resumed_probe.mapIndex == user_save.party_map_index &&
                  resumed_probe.partyX == user_save.party_map_x &&
                  resumed_probe.partyY == user_save.party_map_y &&
                  resumed_probe.championCount == user_save.party_champion_count,
              "direct F31 resume enters CHTWE/CHTWJ GAMELOOP without title replay");
        if (result) {
            CSB_V1_BootProfile *resumed_profile =
                (CSB_V1_BootProfile *)resumed_view.csbBootProfile;
            uint32_t random_before = resumed_profile
                ? resumed_profile->runtime.csbwin_random_seed : 0u;

            CHECK(test_set_env("FIRESTAFF_QUICKSAVE_PATH", writeback_path),
                  "F31 resumed session keeps its canonical save slot selected");
            CHECK(resumed_profile && resumed_profile->runtime.party_state_valid &&
                      resumed_profile->runtime.csbwin_random_seed_valid &&
                      resumed_profile->runtime.dungeon_handle &&
                      resumed_profile->runtime.active_group_state_count <=
                          user_save.active_group_capacity &&
                      resumed_profile->runtime.timeline_queue.maxEvents >= 0 &&
                      resumed_profile->runtime.timeline_queue.maxEvents <=
                          user_save.event_maximum_count,
                  "F31 resumed runtime remains within its authenticated F0433 save envelope");
            {
                size_t before_size = 0, after_size = 0;
                uint8_t *before = load_file(writeback_path, &before_size);
                uint8_t *after;
                int candidate_set = resumed_profile &&
                    csb_v1_runtime_set_candidate_champion_ordinal(
                        &resumed_profile->runtime, 1) == 0;
                CHECK(candidate_set && !M11_GameView_QuickSave(&resumed_view),
                      "F31 C140 rejects saving a pending native G0299 candidate");
                if (resumed_profile)
                    (void)csb_v1_runtime_set_candidate_champion_ordinal(
                        &resumed_profile->runtime, 0);
                resumed_view.candidateMirrorPanelActive = 1;
                CHECK(!M11_GameView_QuickSave(&resumed_view),
                      "F31 C140 rejects a candidate panel before native publication");
                resumed_view.candidateMirrorPanelActive = 0;
                after = load_file(writeback_path, &after_size);
                CHECK(before && after && before_size == after_size &&
                          memcmp(before, after, before_size) == 0 &&
                          resumed_profile &&
                          resumed_profile->runtime.csbwin_random_seed == random_before,
                      "F31 rejected C140 preserves the slot and source RNG");
                free(before);
                free(after);
            }
            if (resumed_profile && resumed_profile->runtime.party_state_valid) {
                resumed_profile->runtime.party_state.Champions[0].Portrait[0] = 0xa3u;
                resumed_profile->runtime.party_state.ShieldDefense = 53;
                resumed_profile->runtime.csbwin_character_tail_see_thru_walls = 17u;
                resumed_profile->runtime.csbwin_character_tail_invisible = 29u;
                resumed_profile->runtime.party_state.FireShieldDefense = 41;
                resumed_profile->runtime.party_state.SpellShieldDefense = 37;
                resumed_profile->runtime.party_state.Champions[0].MagicMapWizardSpellCount = 2;
                resumed_profile->runtime.party_state.Champions[0].MagicMapNinjaSpellCount = 3;
                resumed_profile->runtime.party_state.Champions[0].MagicMapFighterSpellCount = 4;
                resumed_profile->runtime.party_state.Champions[0].MagicMapPriestSpellDirectionOrdinal = 2;
                resumed_profile->runtime.party_state.Champions[0].MagicMapPriestLocationWord = 0x1234;
            }
            CHECK(M11_GameView_QuickSave(&resumed_view),
                  "F31 resumed session writes its authenticated native CSBGAME.DAT slot");
            CHECK(resumed_profile && resumed_profile->runtime.csbwin_random_seed_valid &&
                      resumed_profile->runtime.csbwin_random_seed ==
                          f31_advance_random_words(
                              random_before, 16u + REDMCSB_F7062_RANDOM_WORDS),
                  "F31 resumed F7052/F7062 path consumes source RNG words exactly once");
            memset(&user_save, 0, sizeof(user_save));
            CHECK(csb_v1_fmtowns_game_user_save_open(
                      resumed_profile, &resumed_view.csbFmtownsGameHandoffReceipt,
                      writeback_path, &user_save) && user_save.valid &&
                      user_save.dungeon_tail_size > 0u,
                  "F31 resumed writeback remains readable through the native F0435 reader");
            {
                CSB_V1_FmtownsStartupPortraitReceipt saved_portraits;
                CSB_V1_FmtownsStartupState restored;
                uint8_t saved_pixels[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
                memset(&saved_portraits, 0, sizeof(saved_portraits));
                memset(&restored, 0, sizeof(restored));
                CHECK(csb_v1_fmtowns_game_load_user_save_portraits(
                          &user_save, &saved_portraits) &&
                          csb_v1_fmtowns_portrait_decode_packed(
                              saved_portraits.source_bytes[0],
                              CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                              saved_pixels, sizeof(saved_pixels)) &&
                          saved_pixels[0] == 10u && saved_pixels[1] == 3u,
                      "F31 F0433 writes live portrait pixels in the packed save layout");
                CHECK(csb_v1_fmtowns_game_load_user_save_state(&user_save, &restored) &&
                          restored.party.Champions[0].Portrait[0] == 0xa3u,
                      "F31 F0435 restores the live portrait in runtime pixel order");
                CHECK(restored.party.FireShieldDefense == 41 && restored.party.SpellShieldDefense == 37 &&
                          restored.party.Champions[0].MagicMapWizardSpellCount == 2 &&
                          restored.party.Champions[0].MagicMapNinjaSpellCount == 3 &&
                          restored.party.Champions[0].MagicMapFighterSpellCount == 4 &&
                          restored.party.Champions[0].MagicMapPriestSpellDirectionOrdinal == 2 &&
                          restored.party.Champions[0].MagicMapPriestLocationWord == 0x1234,
                      "F31 F0433/F0435 round-trips native magic-map state");
                CHECK(restored.party.ShieldDefense == 53,
                      "F31 F0433/F0435 round-trips the native PARTY_INFO shield word");
                CHECK(restored.party.Event73CountThievesEye == 17u &&
                          restored.party.Event71CountInvisibility == 29u,
                      "F31 F0433/F0435 round-trips native vision counters");
                csb_v1_fmtowns_game_startup_state_free(&restored);
            }
            check_f31_saved_f0349_food(&resumed_view);
            {
                CSB_V1_DungeonData *dungeon = resumed_profile->runtime.dungeon_handle;
                const uint8_t *source_sensor = csb_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)(CSB_THING_TYPE_SENSOR << 10),
                    NULL, NULL, NULL);
                int old_type = source_sensor ? source_sensor[2] & 0x7f : -1;
                int new_type = old_type >= 0 ? old_type ^ 1 : -1;
                int saved = 0, loaded = 0;
                CHECK(source_sensor && resumed_view.world.things &&
                          resumed_view.world.things->sensorCount > 0 &&
                          resumed_view.world.things->sensors[0].sensorType == old_type,
                      "F31 query world initially matches the native sensor");
                if (source_sensor) {
                    size_t offset = (size_t)(source_sensor - dungeon->raw_data);
                    dungeon->raw_data[offset + 2u] =
                        (uint8_t)((source_sensor[2] & 0x80u) | new_type);
                    saved = M11_GameView_QuickSave(&resumed_view);
                    /* Leave the old query snapshot and live body unchanged
                     * until F0435 reads the modified private slot. */
                    dungeon->raw_data[offset + 2u] =
                        (uint8_t)((dungeon->raw_data[offset + 2u] & 0x80u) | old_type);
                    loaded = saved && M11_GameView_QuickLoad(&resumed_view);
                }
                CHECK(saved && loaded && resumed_view.world.things &&
                          resumed_view.world.things->sensorCount > 0 &&
                          resumed_view.world.things->sensors[0].sensorType == new_type,
                      "F31 F0435 rebuilds the query world from the saved sensor");
            }
        }
        M11_GameView_Shutdown(&resumed_view);
            (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
            }
            remove(writeback_path);
            {
                char writeback_backup[512];
                if (snprintf(writeback_backup, sizeof(writeback_backup),
                             "%s/CSBGAME.BAK", writeback_dir) > 0) {
                    remove(writeback_backup);
                }
            }
            rmdir(writeback_dir);
        }
#else
        /* The native backup test below is POSIX-only; keep Windows corpus
         * admission read-only until it has an equivalent private staging
         * primitive. */
        CHECK(1, "F31 Windows corpus writeback remains covered by native writer tests");
#endif
        memset(&external_save_handoff, 0, sizeof(external_save_handoff));
        CHECK(csb_v1_fmtowns_game_user_save_handoff_open(
                  (const CSB_V1_BootProfile *)view.csbBootProfile, language,
                  user_save_path, &external_save_handoff) &&
                  external_save_handoff.startup_mini_header_dungeon_id == 12u &&
                  external_save_handoff.startup_mini_dungeon_tail_verified,
              "legacy F31 handoff also admits the authentic Prison save");
#ifndef _WIN32
        {
            char recovery_dir[] = "firestaff-f31-recovery-XXXXXX";
            char selected_path[512];
            char backup_path[512];
            CHECK(mkdtemp(recovery_dir) != NULL &&
                      snprintf(selected_path, sizeof(selected_path),
                               "%s/CSBGAME.DAT", recovery_dir) > 0 &&
                      snprintf(backup_path, sizeof(backup_path),
                               "%s/CSBGAME.BAK", recovery_dir) > 0 &&
                      copy_file(user_save_path, backup_path) &&
                      write_damaged_file(selected_path),
                  "real F31 save corpus and damaged primary are staged in isolation");
            /* The original disk's older BAK is itself retained as corpus but
             * cannot be promoted unless it validates.  A byte-for-byte copy
             * of the genuine current save models F0433's prior slot rotation
             * without fabricating a save body. */
            memset(&recovered_user_save, 0, sizeof(recovered_user_save));
            CHECK(csb_v1_fmtowns_game_user_save_open_or_restore_backup(
                      (const CSB_V1_BootProfile *)view.csbBootProfile,
                      &direct_handoff, selected_path, &recovered_user_save) &&
                      recovered_user_save.valid &&
                      recovered_user_save.recovered_from_backup &&
                      strcmp(recovered_user_save.source_path, selected_path) == 0,
                  "F31 F0435 restores validated CSBGAME.BAK to its canonical slot");
            memset(&external_save_handoff, 0, sizeof(external_save_handoff));
            CHECK(csb_v1_fmtowns_game_user_save_handoff_open(
                      (const CSB_V1_BootProfile *)view.csbBootProfile, language,
                      selected_path, &external_save_handoff) &&
                      external_save_handoff.valid &&
                      strcmp(external_save_handoff.startup_mini_path,
                             selected_path) == 0,
                  "F31 legacy handoff keeps backup recovery on its canonical slot");
            remove(selected_path);
            CHECK(mkdir(selected_path, 0700) == 0 &&
                      copy_file(user_save_path, backup_path) &&
                      !csb_v1_fmtowns_game_user_save_open_or_restore_backup(
                          (const CSB_V1_BootProfile *)view.csbBootProfile,
                          &direct_handoff, selected_path, &recovered_user_save) &&
                      access(backup_path, F_OK) == 0,
                  "F31 failed canonical replacement retains the validated backup");
            rmdir(selected_path);
            remove(selected_path);
            remove(backup_path);
            rmdir(recovery_dir);
        }
#endif
    }
    memset(&external_save_handoff, 0, sizeof(external_save_handoff));
    memset(&external_save_state, 0, sizeof(external_save_state));
    CHECK(csb_v1_fmtowns_game_user_save_handoff_open(
              (const CSB_V1_BootProfile *)view.csbBootProfile, language,
              direct_handoff.startup_mini_path, &external_save_handoff) &&
              external_save_handoff.valid &&
              external_save_handoff.startup_mini_header_verified &&
              external_save_handoff.startup_mini_save_parts_verified &&
              external_save_handoff.startup_mini_dungeon_tail_verified &&
              csb_v1_fmtowns_game_load_startup_state(
                  &external_save_handoff, &external_save_state) &&
              external_save_state.game_time == direct_handoff.startup_mini_game_time &&
              external_save_state.party.PartyMapX == 22 &&
              external_save_state.party.PartyMapY == 18,
          "F31 F0435 admits an external native save candidate without a retail hash");
    csb_v1_fmtowns_game_startup_state_free(&external_save_state);
    memset(&mini_party, 0, sizeof(mini_party));
    CHECK(csb_v1_fmtowns_game_load_startup_party(&direct_handoff, &mini_party) &&
              mini_party.ChampionCount == 1 &&
              mini_party.LeaderIndex == 0 &&
              mini_party.MagicCasterIndex == 0 &&
              mini_party.PartyDirection == 2 &&
              mini_party.PartyMapX == 22 && mini_party.PartyMapY == 18 &&
              mini_party.MagicalLightAmount == 0 &&
              mini_party.Champions[0].Name[0] != '\0' &&
              mini_party.Champions[0].CurrentHealth > 0,
          "F31 MINI.DAT supplies its checksum-verified selectors, champion and PARTY_INFO");
    memset(&mini_portraits, 0, sizeof(mini_portraits));
    CHECK(csb_v1_fmtowns_game_load_startup_portraits(
              &direct_handoff, &mini_portraits) && mini_portraits.valid &&
              mini_portraits.source_size ==
                  CSB_V1_FMTOWNS_STARTUP_PORTRAIT_COUNT *
                      CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES &&
              mini_portraits.source_file_offset ==
                  direct_handoff.startup_mini_dungeon_tail_offset -
                      mini_portraits.source_size &&
              mini_portraits.source_fnv1a ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0x748ce10fu :
                                                           0x4facab0bu),
          "F31 MINI.DAT preserves the four original C06 portrait payloads");
    CHECK(csb_v1_fmtowns_portrait_decode_packed(
              mini_portraits.source_bytes[0],
              CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, portrait_pixels,
              sizeof(portrait_pixels)) &&
              csb_v1_fmtowns_portrait_encode_packed(
                  portrait_pixels, sizeof(portrait_pixels), portrait_roundtrip,
                  sizeof(portrait_roundtrip)) &&
              memcmp(mini_portraits.source_bytes[0], portrait_roundtrip,
                     sizeof(portrait_roundtrip)) == 0,
          "F31 C06 packed portrait conversion preserves real MINI bytes");
    {
        /* MINI.DAT's HALK is grey, black, red and gold. Reading the packed
         * bytes as bit planes scatters every palette colour over him. */
        size_t wrong = 0u, gold = 0u;
        for (size_t i = 0u; i < sizeof(portrait_pixels); ++i) {
            const uint8_t c = portrait_pixels[i];
            if (c == 4u || c == 6u || c == 7u || c == 11u || c == 14u || c == 15u)
                ++wrong;
            if (c == 9u) ++gold;
        }
        CHECK(wrong == 0u && gold > 20u,
              "F31 MINI.DAT portrait decodes to HALK's own colours");
    }
    memset(&mini_state, 0, sizeof(mini_state));
    CHECK(csb_v1_fmtowns_game_load_startup_state(&direct_handoff, &mini_state) &&
              mini_state.valid && mini_state.game_time ==
                  direct_handoff.startup_mini_game_time &&
              mini_state.party_map_index == 4 &&
              mini_state.party.ChampionCount == 1 &&
              mini_state.timeline_queue.gameTick == mini_state.game_time &&
              mini_state.timeline_queue.eventCount == 23 &&
              mini_state.timeline_queue.firstUnusedIndex == 23 &&
              mini_state.timeline_queue.maxEvents == 436 &&
              mini_state.active_group_capacity == 60u &&
              mini_state.active_group_count == 8u &&
              mini_state.active_group_resolved_count == 8u,
          "F31 MINI.DAT preserves its actual event heap and active-group bytes");
    if (mini_state.valid) {
        int portraits_match = 1;
        for (size_t owner = 0; owner < CSB_V1_FMTOWNS_STARTUP_PORTRAIT_COUNT; ++owner) {
            if (!csb_v1_fmtowns_portrait_decode_packed(
                    mini_portraits.source_bytes[owner],
                    CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                    portrait_pixels, sizeof(portrait_pixels))) {
                portraits_match = 0;
                break;
            }
            for (size_t byte = 0; byte < CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES; ++byte) {
                uint8_t expected = (uint8_t)((portrait_pixels[byte * 2u] << 4) |
                                              portrait_pixels[byte * 2u + 1u]);
                if (mini_state.party.Champions[owner].Portrait[byte] != expected)
                    portraits_match = 0;
            }
        }
        CHECK(portraits_match, "F31 F0435 converts all four native packed portraits");
    }
    if (mini_state.valid && mini_state.dungeon.raw_data &&
        direct_handoff.startup_mini_dungeon_tail_size > 0u) {
        const size_t tail_size = direct_handoff.startup_mini_dungeon_tail_size;
        const size_t serialized_size = tail_size + 2u;
        encoded_dungeon_tail = (uint8_t *)malloc(serialized_size);
        original_dungeon_tail = (uint8_t *)malloc(tail_size);
        CHECK(encoded_dungeon_tail && original_dungeon_tail &&
                  csb_v1_fmtowns_game_encode_dungeon_tail(
                      &mini_state.dungeon, encoded_dungeon_tail,
                      serialized_size) &&
                  csb_v1_fmtowns_game_copy_verified_dungeon_tail(
                      &direct_handoff, original_dungeon_tail, tail_size) &&
                  memcmp(encoded_dungeon_tail, original_dungeon_tail,
                         tail_size) == 0,
              "F31 source dungeon tail serializes byte-identically before mutation");
        free(encoded_dungeon_tail);
        free(original_dungeon_tail);
        encoded_dungeon_tail = NULL;
        original_dungeon_tail = NULL;
    }
    for (mini_active_index = 0u; mini_active_index < 8u;
         ++mini_active_index) {
        CHECK(mini_state.active_group_owners[mini_active_index].valid &&
                  mini_state.active_group_owners[mini_active_index].map_index == 4,
              "F31 ACTIVE_GROUP owner resolves to one C04 on the saved party map");
    }
    csb_v1_fmtowns_game_startup_state_free(&mini_state);
    memset(&mini_dungeon, 0, sizeof(mini_dungeon));
    CHECK(csb_v1_fmtowns_game_load_startup_dungeon(
                  &direct_handoff, &mini_dungeon) &&
              mini_dungeon.level_count == 11 &&
              mini_dungeon.map_offset_x[0] == 17 &&
              mini_dungeon.map_offset_y[0] == 14,
          "F31 MINI.DAT dungeon tail opens through the real CSB dungeon loader");
    csb_v1_dungeon_free(&mini_dungeon);
    memset(&utility_handoff, 0, sizeof(utility_handoff));
    CHECK(csb_v1_fmtowns_utility_handoff_open(
              (const CSB_V1_BootProfile *)view.csbBootProfile,
              language, &utility_handoff) &&
              strcmp(utility_handoff.executable_name,
                     expected_utility_program) == 0 &&
              utility_handoff.p3_header_verified &&
              utility_handoff.p3_header_size == 384u &&
              utility_handoff.p3_load_image_offset == 512u &&
              utility_handoff.p3_load_image_size == expected_utility_load_size &&
              utility_handoff.p3_initial_eip == expected_utility_initial_eip &&
              utility_handoff.static_art_verified &&
              utility_handoff.mirror_bitmap_fnv1a == 0xf8a19ba4u &&
              utility_handoff.file_picker_arrows_fnv1a == 0xe2226054u &&
              utility_handoff.mirror_bitmap_file_offset ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0x14e78u :
                                                           0x14ee0u) &&
              utility_handoff.file_picker_arrows_file_offset ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0x14f70u :
                                                           0x14fd8u),
          "verified F31 profile resolves its language-owned C06 P3 envelope");
    memset(&utility_save_mapping, 0, sizeof(utility_save_mapping));
    CHECK(csb_v1_fmtowns_utility_save_mapping_open(
              (const CSB_V1_BootProfile *)view.csbBootProfile,
              language, &utility_save_mapping) &&
              utility_save_mapping.valid &&
              strcmp(utility_save_mapping.template_bytes,
                     "2:\\#CHAMP_NAME#.CMP") == 0 &&
              utility_save_mapping.source_file_offset ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0x11ffcu :
                                                           0x12064u),
          "F7000 save mapping is bound to the authentic C06 image");
    memset(&utility_menu, 0, sizeof(utility_menu));
    CHECK(csb_v1_fmtowns_utility_menu_open(
              (const CSB_V1_BootProfile *)view.csbBootProfile,
              language, &utility_menu) && utility_menu.valid &&
              utility_menu.source_size ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 76u : 68u) &&
              utility_menu.source_fnv1a ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0xfd9986bfu :
                                                           0xdceefc60u),
          "verified F31 profile resolves its language-owned C06 menu bytes");
    memset(&utility_font, 0, sizeof(utility_font));
    CHECK(csb_v1_fmtowns_utility_font_open(
              (const CSB_V1_BootProfile *)view.csbBootProfile,
              language, &utility_font) && utility_font.valid &&
              utility_font.source_size ==
                  CSB_V1_FMTOWNS_UTILITY_INTERFACE_FONT_BYTES &&
              utility_font.source_fnv1a == 0x8c36f65bu &&
              utility_font.source_file_offset ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0x150d8u :
                                                           0x15140u),
          "C06 interface font is read from the selected retail utility image");
    if (language == CSB_FMTOWNS_SWITCH_JAPANESE) {
        static const uint16_t expected_offsets[6] = {0u, 12u, 28u, 40u, 48u, 56u};
        static const uint8_t revert[] = {0x95, 0x9c, 0x8c, 0xb3, 0};
        static const uint8_t undo[] = {0x8e, 0xe6, 0x8f, 0xc1, 0};
        static const uint8_t quit[] = {0x8f, 0x49, 0x97, 0xb9, 0};
        CSB_V1_FmtownsUtilityMissingCsbReceipt missing;
        if (fmtowns_bios_host_current_pc34()) {
            uint8_t *pixels = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            if (pixels) memset(pixels, 0xaa, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            {
                CSB_V1_PartyState roster_party = mini_party;
                roster_party.ChampionCount = 1;
                memset(roster_party.Champions[0].Name, 0, sizeof(roster_party.Champions[0].Name));
                roster_party.Champions[0].Name[0] = 'A';
                roster_party.Champions[0].SkillExperience[1] = 500u;
                {
                    CSB_V1_FmtownsUtilitySkillLabelsReceipt skills;
                    CHECK(csb_v1_fmtowns_utility_skill_labels_open(&utility_handoff, &skills) &&
                              skills.valid && skills.source_fnv1a == 0x87d833d3u,
                          "F31J F7040 skill labels bind original UTILJ");
                    roster_party.Champions[0].SkillExperienceValid = 1u;
                    roster_party.Champions[0].SkillExperience[0] = 499u;
                    roster_party.Champions[0].SkillExperience[1] = 500u;
                    CHECK(pixels && csb_v1_fmtowns_utility_draw_japanese_editor_skills(
                              &utility_handoff, &utility_font, &skills, &roster_party,
                              0u, pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                              pixels[228u * 640u] == 0u &&
                              pixels[300u * 640u + 10u] == 0u,
                          "F31J F7040 clears statistics and draws admitted skill levels");
                    /* Each renderer has its own destination ownership.
                     * F7040 clears the statistics rectangle, including (10,300). */
                    if (pixels) memset(pixels, 0xaa,
                                       CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
                    CSB_V1_FmtownsUtilityVitalsReceipt labels;
                    CHECK(csb_v1_fmtowns_utility_vitals_open(&utility_handoff, &labels) &&
                              labels.valid && labels.source_fnv1a == 0x6ded403bu,
                          "F31J F7039 labels bind the original UTILJ source");
                    CHECK(pixels && csb_v1_fmtowns_utility_draw_japanese_editor_vitals(
                              &utility_handoff, &utility_font, &labels, &roster_party,
                              0u, pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                              pixels[300u * 640u + 10u] == 0xaau,
                          "F31J F7039 draws native stat labels and values in place");
                }
                CHECK(pixels && csb_v1_fmtowns_utility_draw_japanese_editor_roster(
                          &utility_handoff, &utility_font, &roster_party, &mini_portraits,
                          0u, pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                          csb_v1_fmtowns_portrait_decode_packed(mini_portraits.source_bytes[0],
                              CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, portrait_pixels,
                              sizeof(portrait_pixels)) &&
                          pixels[28u * 640u + 22u] == portrait_pixels[0] &&
                          pixels[300u * 640u + 10u] == 0xaau,
                      "F31J F7032/F7033 draw ASCII name and native top portrait");
                memset(roster_party.Champions[0].Title, 0, sizeof(roster_party.Champions[0].Title));
                roster_party.Champions[0].Title[0] = 'B';
                if (pixels) memset(pixels, 0xaa, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
                CHECK(pixels && csb_v1_fmtowns_utility_draw_japanese_editor_fields(
                          &utility_handoff, &utility_font, &roster_party, 0u, pixels,
                          CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                          pixels[180u * 640u + 30u] == 1u &&
                          pixels[300u * 640u + 10u] == 0xaau,
                      "F31J F7038 draws native name/title fields without changing other areas");
                roster_party.Champions[0].Name[0] = (char)0x82;
                roster_party.Champions[0].Name[1] = (char)0xa0;
                roster_party.Champions[0].Name[2] = 0;
                CHECK(csb_v1_fmtowns_utility_draw_japanese_editor_roster(
                          &utility_handoff, &utility_font, &roster_party, &mini_portraits,
                          0u, pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS),
                      "F31J F0952 roster accepts a complete native Shift-JIS glyph");
                roster_party.Champions[0].Name[1] = 0;
                CHECK(!csb_v1_fmtowns_utility_draw_japanese_editor_roster(
                          &utility_handoff, &utility_font, &roster_party, &mini_portraits,
                          0u, pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS),
                      "F31J roster rejects incomplete multibyte names");
                roster_party.Champions[0].Name[0] = 'A';
                {
                    uint8_t color = 0u;
                    CHECK(pixels && csb_v1_fmtowns_utility_render_japanese_editor(
                              &utility_handoff, &utility_menu, &utility_font,
                              &roster_party, &mini_portraits, 0u, 3u, 0, 1u, 1,
                              pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                              pixels[174u * 640u + 44u] == 15u &&
                              csb_v1_fmtowns_utility_palette_color(3u, &color) &&
                              color == 2u &&
                              !csb_v1_fmtowns_utility_palette_color(16u, &color),
                          "F31J complete editor composes the cursor and source palette");
                    CHECK(!csb_v1_fmtowns_utility_render_japanese_editor(
                              &utility_handoff, &utility_menu, &utility_font,
                              &roster_party, &mini_portraits, 0u, 16u, 0, 1u, 1,
                              pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS),
                          "F31J complete editor rejects an invalid palette selection");
                    memcpy(roster_party.Champions[0].Name, "ABCDEFG", 8u);
                    memcpy(roster_party.Champions[0].Title, "ABCDEFGHIJKLMNOPQRS", 20u);
                    CHECK(csb_v1_fmtowns_utility_draw_japanese_editor_fields(
                              &utility_handoff, &utility_font, &roster_party, 0u,
                              pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS),
                          "F31J F7038 accepts the native seven- and nineteen-byte limits");
                    memset(roster_party.Champions[0].Name, 'A', 8u);
                    CHECK(!csb_v1_fmtowns_utility_draw_japanese_editor_fields(
                              &utility_handoff, &utility_font, &roster_party, 0u,
                              pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS),
                          "F31J F7038 rejects an unterminated eight-byte name");
                }
            }
            if (pixels) memset(pixels, 0xaa, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            CHECK(csb_v1_fmtowns_portrait_decode_packed(mini_portraits.source_bytes[0],
                      CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, portrait_pixels,
                      sizeof(portrait_pixels)) &&
                      pixels && csb_v1_fmtowns_utility_draw_japanese_selected_portrait(
                      &utility_handoff, &mini_portraits, 0u, pixels,
                      CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                      pixels[120u * 640u + 314u] == portrait_pixels[0] &&
                      pixels[120u * 640u + 320u] == portrait_pixels[1] &&
                      pixels[300u * 640u + 10u] == 0xaau &&
                      !csb_v1_fmtowns_utility_draw_japanese_selected_portrait(
                          &utility_handoff, &mini_portraits, 4u, pixels,
                          CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS),
                  "F31J F7040/F7031 draw the selected native portrait and zoom");
            if (pixels) memset(pixels, 0xaa, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            CHECK(pixels && csb_v1_fmtowns_utility_draw_japanese_editor_initial_panels(
                      &utility_handoff, pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                      pixels[84u * 640u + 570u] == 15u &&
                      pixels[88u * 640u + 574u] == 0u &&
                      pixels[102u * 640u + 572u] == 12u &&
                      pixels[130u * 640u + 320u] == 0u &&
                      pixels[120u * 640u + 311u] == 3u &&
                      pixels[200u * 640u + 511u] == 3u &&
                      pixels[295u * 640u + 400u] == 3u &&
                      pixels[300u * 640u + 10u] == 0xaau,
                  "F31J F7042 initial panels use native swatches and preserve other pixels");
            if (pixels) memset(pixels, 0xaa, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            CHECK(pixels && csb_v1_fmtowns_utility_draw_japanese_editor_buttons(
                      &utility_handoff, &utility_menu, pixels,
                      CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) &&
                      pixels[354u * 640u + 0u] == 2u &&
                      pixels[358u * 640u + 4u] == 0u &&
                      pixels[365u * 640u + 10u] == 0u &&
                      pixels[300u * 640u + 10u] == 0xaau,
                  "F31J F7042 buttons use native geometry and preserve other pixels");
            free(pixels);
        }
        CHECK(memcmp(utility_menu.label_offsets, expected_offsets,
                     sizeof(expected_offsets)) == 0 &&
                  memcmp(utility_menu.source_bytes + 40u, revert, sizeof(revert)) == 0 &&
                  memcmp(utility_menu.source_bytes + 48u, undo, sizeof(undo)) == 0 &&
                  memcmp(utility_menu.source_bytes + 56u, quit, sizeof(quit)) == 0,
              "F31J C06 menu offsets point to complete native labels");
        CHECK(csb_v1_fmtowns_utility_missing_csb_open(&utility_handoff, &missing) &&
                  missing.valid && missing.source_fnv1a == (0x44f6fe45u ^ 0xea72c7bdu),
              "F31J C06 missing CSB and retry labels bind verified UTILJ spans");
        if (missing.valid && fmtowns_bios_host_current_pc34()) {
            uint8_t *pixels = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            CSB_V1_FmtownsUtilityRenderReceipt drawn;
            CHECK(pixels && csb_v1_fmtowns_utility_render_japanese_missing_csb(
                      &utility_handoff, &missing, pixels,
                      CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, &drawn) &&
                      drawn.valid && drawn.pixel_fnv1a != 0u && pixels[190u * 640u + 400u] == 12u,
                  "F31J missing CSB retry dialog renders through TBIOS");
            free(pixels);
        }
        {
            CSB_V1_FmtownsUtilityLoadStatusReceipt status;
            CHECK(csb_v1_fmtowns_utility_load_status_open(&utility_handoff, &status) &&
                      status.valid && status.source_fnv1a ==
                          (0xacf284c3u ^ 0xdd681d54u ^ 0x7405f6dbu),
                  "F31J C06 loading and damaged messages bind verified UTILJ spans");
            if (status.valid && fmtowns_bios_host_current_pc34()) {
                uint8_t *pixels = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
                CSB_V1_FmtownsUtilityRenderReceipt drawn;
                uint32_t loading_hash = 0u;
                if (pixels && csb_v1_fmtowns_utility_render_japanese_load_status(
                        &utility_handoff, &status, 0, pixels,
                        CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, &drawn))
                    loading_hash = drawn.pixel_fnv1a;
                CHECK(loading_hash && csb_v1_fmtowns_utility_render_japanese_load_status(
                          &utility_handoff, &status, 1, pixels,
                          CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, &drawn) &&
                          drawn.valid && drawn.pixel_fnv1a != loading_hash &&
                          pixels[190u * 640u + 400u] == 12u &&
                          /* F7030's inner line is black; the light-gray
                           * fill lies outside it at the expanded edges. */
                          pixels[252u * 640u + 160u] == 0u &&
                          pixels[248u * 640u + 156u] == 2u &&
                          pixels[248u * 640u + 479u] == 2u &&
                          pixels[291u * 640u + 156u] == 2u &&
                          pixels[291u * 640u + 479u] == 2u &&
                          pixels[254u * 640u + 162u] == 0u,
                      "F31J loading and damaged dialogs render distinct native C06 surfaces");
                if (pixels) {
                    uint8_t border = pixels[252u * 640u + 160u];
                    uint8_t outside = pixels[250u * 640u + 160u];
                    CHECK(csb_v1_fmtowns_utility_render_japanese_load_status(
                              &utility_handoff, &status, 2, pixels,
                              CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, &drawn) &&
                              pixels[252u * 640u + 160u] == (uint8_t)(border ^ 15u) &&
                              pixels[250u * 640u + 160u] == outside,
                          "F31J F7074 inverts only the selected OK box");
                }
                free(pixels);
            }
            status.valid = 0;
            CHECK(!csb_v1_fmtowns_utility_render_japanese_load_status(
                      &utility_handoff, &status, 1, NULL, 0u, NULL),
                  "F31J load status rejects unbound output");
        }
        missing.valid = 0;
        CHECK(!csb_v1_fmtowns_utility_render_japanese_missing_csb(
                  &utility_handoff, &missing, NULL, 0u, NULL),
              "F31J missing CSB rejects unbound output");
    }
    memset(&utility_game_source, 0, sizeof(utility_game_source));
    if (language == CSB_FMTOWNS_SWITCH_ENGLISH) {
        CHECK(csb_v1_fmtowns_utility_game_source_open(
                  (const CSB_V1_BootProfile *)view.csbBootProfile,
                  language, &utility_game_source) && utility_game_source.valid &&
                  utility_game_source.title_file_offset == 0x11aa0u &&
                  utility_game_source.choices_file_offset == 0x11b4cu &&
                  utility_game_source.save_prompt_file_offset == 0x11db8u &&
                  utility_game_source.ok_file_offset == 0x11afeu &&
                  memcmp(utility_game_source.title, "LOAD WHICH SAVED GAME?", 22u) == 0 &&
                  memcmp(utility_game_source.choices,
                         "DUNGEON MASTER\nCHAOS STRIKES BACK\nCANCEL", 39u) == 0 &&
                  memcmp(utility_game_source.save_prompt,
                         "PLEASE PUT THE GAME SAVE\nDISK IN %DEVICE%", 41u) == 0 &&
                  memcmp(utility_game_source.ok, "OK", 3u) == 0,
              "F31E C06 source chooser and A: prompt retain their exact UTILE P3 bytes");
        {
            static const char *titles[2] = {
                "LOAD WHICH SAVED GAME?", "PLEASE PUT THE GAME SAVE"
            };
            for (int mode = 0; mode < 2; ++mode) {
                int rendered = mode == 0
                    ? csb_v1_fmtowns_utility_render_game_source_dialog(
                        &utility_handoff, &utility_game_source, &utility_font,
                        utility_frame, sizeof(utility_frame), &utility_render)
                    : csb_v1_fmtowns_utility_render_game_save_medium_dialog(
                        &utility_handoff, &utility_game_source, &utility_font,
                        utility_frame, sizeof(utility_frame), &utility_render);
                int matches = rendered && utility_frame[48u * 320u + 62u] == 15u &&
                    utility_frame[80u * 320u + 62u] == 15u &&
                    utility_frame[50u * 320u + 64u] == 12u;
                int x = 159 - (int)(strlen(titles[mode]) * 6u) / 2;
                if (rendered) {
                    unsigned ch = (unsigned char)titles[mode][0];
                    for (int row = 0; row < 6; ++row) {
                        uint8_t bits = utility_font.source_bytes[row * 70u + ch - 32u];
                        for (int col = 0; col < 5; ++col) {
                            uint8_t expected = bits & (0x10u >> col) ? 15u : 12u;
                            if (utility_frame[(65u + row) * 320u + x + col] != expected)
                                matches = 0;
                        }
                    }
                }
                CHECK(matches, "F31E F7072 frame and centered F7070 title");
            }
        }
    } else {
        const int game_source_open = csb_v1_fmtowns_utility_game_source_open(
            (const CSB_V1_BootProfile *)view.csbBootProfile,
            language, &utility_game_source);
        if (!game_source_open ||
            utility_game_source.title_file_offset != 0x11aa0u ||
            utility_game_source.choices_file_offset != 0x11b4cu ||
            utility_game_source.save_prompt_file_offset != 0x11db8u ||
            utility_game_source.ok_file_offset != 0x11afeu ||
            utility_game_source.title[0] != 0x82u ||
            utility_game_source.title[1] != 0xb1u ||
            utility_game_source.choices[0] != 0x8eu ||
            utility_game_source.choices[1] != 0x6eu ||
            utility_game_source.save_prompt[0] != 0xb5u ||
            utility_game_source.save_prompt[1] != 0x82u ||
            utility_game_source.ok[0] != 0x82u ||
            utility_game_source.ok[1] != 0xc5u) {
            printf("F31J C06 source diagnostic: open=%d valid=%d offsets=%08x/%08x/%08x/%08x bytes=%02x%02x/%02x%02x/%02x%02x/%02x%02x\n",
                   game_source_open, utility_game_source.valid,
                   utility_game_source.title_file_offset,
                   utility_game_source.choices_file_offset,
                   utility_game_source.save_prompt_file_offset,
                   utility_game_source.ok_file_offset,
                   utility_game_source.title[0], utility_game_source.title[1],
                   utility_game_source.choices[0], utility_game_source.choices[1],
                   utility_game_source.save_prompt[0], utility_game_source.save_prompt[1],
                   utility_game_source.ok[0], utility_game_source.ok[1]);
        }
        CHECK(game_source_open && utility_game_source.valid &&
                  utility_game_source.title_file_offset == 0x11aa0u &&
                  utility_game_source.choices_file_offset == 0x11b4cu &&
                  utility_game_source.save_prompt_file_offset == 0x11db8u &&
                  utility_game_source.ok_file_offset == 0x11afeu &&
                  utility_game_source.title[0] == 0x82u &&
                  utility_game_source.title[1] == 0xb1u &&
                  utility_game_source.choices[0] == 0x8eu &&
                  utility_game_source.choices[1] == 0x6eu &&
                  utility_game_source.save_prompt[0] == 0xb5u &&
                  utility_game_source.save_prompt[1] == 0x82u &&
                  utility_game_source.ok[0] == 0x82u &&
                  utility_game_source.ok[1] == 0xc5u,
              "F31J C06 binds its own authenticated Shift-JIS source and save-medium strings");
        if (game_source_open && fmtowns_bios_host_current_pc34()) {
            uint8_t *pixels = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
            CHECK(pixels && csb_v1_fmtowns_utility_render_japanese_game_source_dialog(
                      &utility_handoff, pixels,
                      CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, NULL) &&
                      pixels[140u * 640u + 400u] == 12u &&
                      pixels[110u * 640u + 144u] == 12u,
                  "F31J source chooser uses native frame and text background");
            free(pixels);
        }
    }
    memset(&utility_portrait_catalog, 0, sizeof(utility_portrait_catalog));
    CHECK(csb_v1_fmtowns_utility_portrait_catalog_open(
              (const CSB_V1_BootProfile *)view.csbBootProfile, language,
              &utility_portrait_catalog) && utility_portrait_catalog.valid &&
              utility_portrait_catalog.entry_count == 24u &&
              utility_portrait_catalog.rejected_entry_count == 0u &&
              strcmp(utility_portrait_catalog.entries[0].filename, "ALEX.CMP") == 0 &&
              utility_portrait_catalog.entries[0].portrait.valid,
          "F31 C06 FILE_PICKER catalogues only real admitted PORTRAIT CMP files");
    memset(&utility_file_picker, 0, sizeof(utility_file_picker));
    CHECK(csb_v1_fmtowns_utility_file_picker_open(
              &utility_portrait_catalog, 0u, &utility_file_picker) &&
              utility_file_picker.valid && utility_file_picker.first_index == 0u &&
              utility_file_picker.selected_index == 0u,
          "F31 C06 F7083 opens the native file-picker state on the real catalog");
    {
        int picker_command = 0;
        int picker_index = -1;
        CHECK(csb_v1_fmtowns_utility_file_picker_input(
                  &utility_file_picker, 80, 63, &picker_command,
                  &picker_index) &&
                  picker_command == CSB_V1_FMTOWNS_FILE_PICKER_FILE_LIST &&
                  picker_index == 0,
              "F31 C06 F7084 resolves the first authentic file-list row");
        CHECK(csb_v1_fmtowns_utility_file_picker_input(
                  &utility_file_picker, 140, 120, &picker_command,
                  &picker_index) &&
                  picker_command == CSB_V1_FMTOWNS_FILE_PICKER_DOWN &&
                  utility_file_picker.first_index == 1u && picker_index == -1,
              "F31 C06 F7084 applies bounded one-row down scrolling");
        CHECK(csb_v1_fmtowns_utility_file_picker_input(
                  &utility_file_picker, 180, 130, &picker_command,
                  &picker_index) &&
                  picker_command == CSB_V1_FMTOWNS_FILE_PICKER_CANCEL &&
                  picker_index == -1,
              "F31 C06 F7084 preserves the source cancel command");
    }
    {
        /* G2285 has separate F31E and F31J button boxes. Exercise input
         * geometry without modifying the authenticated portrait bytes. */
        CSB_V1_FmtownsSwitchLanguage saved_language = utility_portrait_catalog.language;
        CSB_V1_FmtownsUtilityFilePicker zones;
        static const int boxes[2][2][4] = {
            {{165,237,106,114}, {165,237,126,134}},
            {{157,247,101,118}, {157,247,126,143}}
        };
        int variant, button, corner;
        for (variant = 0; variant < 2; ++variant) {
            utility_portrait_catalog.language = variant
                ? CSB_FMTOWNS_SWITCH_JAPANESE : CSB_FMTOWNS_SWITCH_ENGLISH;
            CHECK(csb_v1_fmtowns_utility_file_picker_open(
                      &utility_portrait_catalog, 0u, &zones),
                  "F31 G2285 opens the picker for each language");
            for (button = 0; button < 2; ++button) {
                const int *box = boxes[variant][button];
                for (corner = 0; corner < 4; ++corner) {
                    int command = 0, index = -1;
                    CHECK(csb_v1_fmtowns_utility_file_picker_input(
                              &zones, corner & 1 ? box[1] : box[0],
                              corner & 2 ? box[3] : box[2], &command, &index) &&
                              command == (button ? CSB_V1_FMTOWNS_FILE_PICKER_CANCEL
                                                 : CSB_V1_FMTOWNS_FILE_PICKER_NEW_DISK) &&
                              index == -1,
                          "F31 G2285 admits all four button corners");
                }
                {
                    int command, index;
                    CHECK(!csb_v1_fmtowns_utility_file_picker_input(
                              &zones, box[0] - 1, box[2], &command, &index) &&
                          !csb_v1_fmtowns_utility_file_picker_input(
                              &zones, box[1] + 1, box[3], &command, &index) &&
                          !csb_v1_fmtowns_utility_file_picker_input(
                              &zones, box[0], box[2] - 1, &command, &index) &&
                          !csb_v1_fmtowns_utility_file_picker_input(
                              &zones, box[1], box[3] + 1, &command, &index),
                          "F31 G2285 rejects points outside each button");
                }
            }
        }
        utility_portrait_catalog.language = saved_language;
    }
    if (language == CSB_FMTOWNS_SWITCH_JAPANESE &&
        fmtowns_bios_host_current_pc34()) {
        CSB_V1_FmtownsUtilityFilePicker picker;
        CSB_V1_FmtownsUtilityRenderReceipt first = {0}, scrolled = {0};
        uint8_t *pixels = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
        int command = 0, index = -1;
        CHECK(pixels && csb_v1_fmtowns_utility_file_picker_open(
                  &utility_portrait_catalog, 0u, &picker) &&
              csb_v1_fmtowns_utility_render_japanese_file_picker(
                  &utility_handoff, &utility_font, &picker, pixels,
                  CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, &first) &&
              first.valid && first.pixel_fnv1a != 0u &&
              pixels[96u * 640u + 124u] == 15u &&
              pixels[299u * 640u + 511u] == 15u &&
              pixels[96u * 640u + 123u] == 0u &&
              pixels[299u * 640u + 512u] == 0u &&
              /* F7030 fills G2256 in line color before painting the
               * exterior strips, including all four corners. */
              pixels[160u * 640u + 127u] == 15u &&
              pixels[160u * 640u + 128u] == 12u &&
              pixels[160u * 640u + 507u] == 12u &&
              pixels[160u * 640u + 508u] == 15u &&
              pixels[99u * 640u + 200u] == 15u &&
              pixels[100u * 640u + 200u] == 12u &&
              pixels[295u * 640u + 200u] == 12u &&
              pixels[296u * 640u + 200u] == 15u &&
              pixels[102u * 640u + 130u] == 12u,
              "F31J original portrait picker renders through the native font host");
        if (pixels && first.valid && fmtowns_tbios_shim_has_rom_pc34()) {
            /* F7034 centers G7066 at logical x=202. F7342 measures
             * three 16px pairs and five 8px ANK characters. */
            static const uint8_t label[] = {
                0x90,0x56,0x82,0xb5,0x82,0xa2,0xc3,0xde,0xa8,0xbd,0xb8
            };
            int x = 316, bad = 0;
            for (size_t at = 0; at < sizeof(label); ) {
                uint8_t glyph[32] = {0}, gw = 0, gh = 0;
                size_t count = 0;
                int lead = label[at++];
                int pair = (lead >= 0x81 && lead <= 0x9f) ||
                           (lead >= 0xe0 && lead <= 0xfc);
                int ok = pair ? fmtowns_bios_host_fetch_sjis_glyph_pc34(
                    (uint8_t)lead, label[at++], glyph, sizeof(glyph),
                    &count, &gw, &gh) == FMTOWNS_BIOS_HOST_OK &&
                    count == 32 && gw == 16 && gh == 16 :
                    fmtowns_tbios_shim_fetch_ank_glyph_pc34((uint8_t)lead, glyph);
                if (!ok) ++bad;
                for (int row = 0; row < 32; ++row)
                    for (int col = 0; col < (pair ? 32 : 16); ++col) {
                        int bit = glyph[(row / 2) * 2 + col / 16] &
                                  (0x80u >> ((col / 2) & 7));
                        if (pixels[(204 + row) * 640 + x + col] != (bit ? 15 : 0))
                            ++bad;
                    }
                x += pair ? 32 : 16;
            }
            CHECK(!bad && x == 492, "F31J NEW DISK uses the source-centered raster");
        }
        CHECK(pixels && first.valid && csb_v1_fmtowns_utility_file_picker_input(
                  &picker, 140, 120, &command, &index) &&
              command == CSB_V1_FMTOWNS_FILE_PICKER_DOWN &&
              csb_v1_fmtowns_utility_render_japanese_file_picker(
                  &utility_handoff, &utility_font, &picker, pixels,
                  CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, &scrolled) &&
              scrolled.file_picker_first_index == 1u &&
              scrolled.pixel_fnv1a != first.pixel_fnv1a,
              "F31J original portrait picker redraws the scrolled list");
        free(pixels);
    }
    {
        CSB_V1_FmtownsUtilityPortraitCatalog *empty = calloc(1u, sizeof(*empty));
        CSB_V1_FmtownsUtilityFilePicker picker;
        int command = 0, index = -1;
        CHECK(empty != NULL, "F31 empty portrait catalog fixture allocated");
        if (empty) {
            empty->valid = 1;
            empty->language = language;
            CHECK(csb_v1_fmtowns_utility_file_picker_open(empty, 0u, &picker) &&
                  !csb_v1_fmtowns_utility_file_picker_input(
                      &picker, 80, 63, &command, &index) &&
                  csb_v1_fmtowns_utility_file_picker_input(
                      &picker, 180, 110, &command, &index) &&
                  command == CSB_V1_FMTOWNS_FILE_PICKER_NEW_DISK &&
                  csb_v1_fmtowns_utility_file_picker_input(
                      &picker, 180, 130, &command, &index) &&
                  command == CSB_V1_FMTOWNS_FILE_PICKER_CANCEL,
                  "F31 empty file list retains New Disk and Cancel");
            free(empty);
        }
    }
    memset(&utility_portrait_selector, 0, sizeof(utility_portrait_selector));
    CHECK(csb_v1_fmtowns_utility_portrait_selector_open(
              &utility_portrait_catalog, 0u, &utility_portrait_selector) &&
              utility_portrait_selector.valid &&
              utility_portrait_selector.selected_index == 0u &&
              utility_portrait_selector.entry_count ==
                  utility_portrait_catalog.entry_count,
          "F31 C06 selector binds its initial row to the authenticated catalog");
    CHECK(csb_v1_fmtowns_utility_portrait_selector_move(
              &utility_portrait_selector, 1) &&
              utility_portrait_selector.selected_index == 1u &&
              csb_v1_fmtowns_utility_portrait_selector_move(
                  &utility_portrait_selector, -1) &&
              utility_portrait_selector.selected_index == 0u &&
              !csb_v1_fmtowns_utility_portrait_selector_move(
                  &utility_portrait_selector, -1),
          "F31 C06 selector follows bounded source arrow movement");
    if (utility_portrait_catalog.entry_count > 0u &&
        mini_party.ChampionCount > 0) {
        CSB_V1_PartyState selector_party = mini_party;
        CSB_V1_FmtownsStartupPortraitReceipt selector_portraits = mini_portraits;
        CHECK(csb_v1_fmtowns_utility_portrait_selector_load(
                  &utility_portrait_selector, &selector_party, 0u,
                  &selector_portraits) &&
                  strcmp(selector_party.Champions[0].Name,
                         utility_portrait_catalog.entries[0].portrait.name) == 0,
              "F31 C06 selector load revalidates the selected authentic CMP");
    }
#ifndef _WIN32
    /* Exercise NEW DISK independently of the physical CMP-copy fixture.
     * Packed F31 media exposes portrait bytes through virtual source paths. */
    if (language == CSB_FMTOWNS_SWITCH_ENGLISH && utility_portrait_catalog.valid &&
        mini_party.ChampionCount > 0) {
        char root[] = "firestaff-csb-picker-XXXXXX";
        char saved_path[FSP_PATH_MAX] = {0}, saved_dir[FSP_PATH_MAX];
        char firestaff_dir[FSP_PATH_MAX], previous_home[FSP_PATH_MAX];
        const char *home = getenv("HOME");
        CSB_V1_FmtownsUtilityPortraitCatalog saved_catalog;
        CSB_V1_FmtownsUtilityCmpHeader cmp_header;
        csb_v1_fmtowns_utility_cmp_header_init(
            direct_handoff.startup_mini_header_platform,
            direct_handoff.startup_mini_header_dungeon_id, &cmp_header);
        snprintf(previous_home, sizeof(previous_home), "%s", home ? home : "");
        if (mkdtemp(root)) {
            FSP_SetEnv("HOME", root, 1);
            memset(&saved_catalog, 0, sizeof(saved_catalog));
            if (csb_v1_fmtowns_utility_save_selected_portrait(
                    &utility_save_mapping, &cmp_header,
                    &mini_party, &mini_portraits, 0u, saved_path, sizeof(saved_path)) &&
                csb_v1_fmtowns_utility_portrait_medium_catalog_open(
                    &utility_save_mapping, language, &saved_catalog) &&
                saved_catalog.entry_count == 1u) {
                /* F7082/F7197 replace the file list when NEW DISK selects
                 * the portrait medium. The picker must retain the view-owned
                 * catalogue after the handler returns. */
                M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
                CHECK(saved_view != NULL, "allocate C06 picker ownership fixture");
                if (saved_view) {
                    M11_GameInputResult disk_result;
                    *saved_view = view;
                    view.active = 1;
                    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
                    view.graphicsPopupActive = 0;
                    view.dialogOverlayActive = 0;
                    view.csbState.startup_title_active = 1;
                    view.csbState.startup_entrance_active = 0;
                    view.csbFmtownsUtilityBound = 1;
                    view.csbFmtownsUtilityJapaneseActive = 0;
                    view.csbFmtownsUtilityCsbDialogStage = 0;
                    view.csbFmtownsUtilityGameSourceDialogActive = 0;
                    view.csbFmtownsUtilityGameSaveMediumDialogActive = 0;
                    view.csbFmtownsUtilitySaveDialogActive = 0;
                    view.csbFmtownsUtilityLoadDialogActive = 0;
                    view.csbFmtownsUtilityFilePickerActive = 1;
                    view.csbFmtownsUtilitySaveMappingReceipt = utility_save_mapping;
                    view.csbFmtownsUtilityHandoffReceipt = utility_handoff;
                    view.csbFmtownsUtilityFontReceipt = utility_font;
                    view.csbFmtownsUtilityMenuReceipt.language = language;
                    view.csbFmtownsUtilityPortraitCatalog = saved_catalog;
                    if (csb_v1_fmtowns_utility_file_picker_open(
                            &view.csbFmtownsUtilityPortraitCatalog, 0u,
                            &view.csbFmtownsUtilityFilePicker)) {
                        /* F31J uses a doubled native C06 surface. The last
                         * physical pixel remains in the source arrow box. */
                        int previous_japanese_editor =
                            view.csbFmtownsUtilityJapaneseEditorActive;
                        view.csbFmtownsUtilityJapaneseEditorActive = 1;
                        view.csbFmtownsUtilityFilePicker.hold_command =
                            CSB_V1_FMTOWNS_FILE_PICKER_UP;
                        (void)M11_GameView_HandlePointerMove(&view, 303, 197);
                        CHECK(view.csbFmtownsUtilityFilePicker.hold_command ==
                                  CSB_V1_FMTOWNS_FILE_PICKER_UP,
                              "F31J held arrow retains its doubled boundary");
                        (void)M11_GameView_HandlePointerMove(&view, 304, 197);
                        CHECK(!view.csbFmtownsUtilityFilePicker.hold_command,
                              "F31J leaving the arrow cancels hold");
                        view.csbFmtownsUtilityJapaneseEditorActive =
                            previous_japanese_editor;
                        view.csbFmtownsUtilityFilePicker.hold_command =
                            CSB_V1_FMTOWNS_FILE_PICKER_DOWN;
                        view.csbFmtownsUtilityFilePicker.hold_vblank_phase = 123u;
                        M11_GameView_SetPauseReason(&view, M11_GAME_PAUSE_REASON_FOCUS, 1);
                        CHECK(!view.csbFmtownsUtilityFilePicker.hold_command &&
                                  !view.csbFmtownsUtilityFilePicker.hold_vblank_phase,
                              "focus pause cancels a held C06 arrow");
                        M11_GameView_SetPauseReason(&view, M11_GAME_PAUSE_REASON_FOCUS, 0);
                        disk_result = M11_GameView_HandlePointerButton(
                            &view, 200, 110, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(disk_result == M11_GAME_INPUT_REDRAW &&
                                  view.csbFmtownsUtilityFilePickerActive &&
                                  view.csbFmtownsUtilityFilePicker.catalog ==
                                      &view.csbFmtownsUtilityPortraitCatalog,
                              "C06 NEW DISK binds the picker to the view-owned catalogue");
                        if (view.csbFmtownsUtilityFilePicker.catalog ==
                            &view.csbFmtownsUtilityPortraitCatalog) {
                            int command = 0, index = -1;
                            /* CEDT008.C F7084 retries clicks below the last
                             * filename. A one-file NEW DISK has eight empty
                             * rows, none of which may select a CMP. */
                            CHECK(!csb_v1_fmtowns_utility_file_picker_input(
                                      &view.csbFmtownsUtilityFilePicker,
                                      80, 71, &command, &index) &&
                                      command == 0 && index == -1 &&
                                      view.csbFmtownsUtilityFilePicker.selected_index == 0u,
                                  "C06 NEW DISK ignores an empty file-list row");
                            CHECK(M11_GameView_HandlePointerButton(
                                      &view, 80, 71, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                                      M11_GAME_INPUT_REDRAW &&
                                      view.csbFmtownsUtilityFilePickerActive,
                                  "C06 empty row keeps the picker open");
                            CHECK(csb_v1_fmtowns_utility_file_picker_input(
                                      &view.csbFmtownsUtilityFilePicker,
                                      200, 130, &command, &index) &&
                                      command == CSB_V1_FMTOWNS_FILE_PICKER_CANCEL,
                                  "C06 NEW DISK catalogue remains usable for CANCEL");
                        }
                    } else CHECK(0, "open C06 picker ownership fixture");
                    view = *saved_view;
                    free(saved_view);
                }
            } else CHECK(0, "prepare authentic C06 portrait medium");
            if (previous_home[0]) FSP_SetEnv("HOME", previous_home, 1);
            else FSP_UnsetEnv("HOME");
            if (FSP_ParentDir(saved_dir, sizeof(saved_dir), saved_path) &&
                FSP_ParentDir(firestaff_dir, sizeof(firestaff_dir), saved_dir)) {
                remove(saved_path);
                rmdir(saved_dir);
                rmdir(firestaff_dir);
            }
            rmdir(root);
        } else CHECK(0, "create private C06 portrait medium");
    }
    if (language == CSB_FMTOWNS_SWITCH_ENGLISH &&
        utility_portrait_catalog.valid && utility_portrait_catalog.entry_count > 0u) {
        char temporary_dir[] = "firestaff-csb-cmp-save-XXXXXX";
        CSB_V1_FmtownsUtilityPortraitCatalog copied_catalog =
            utility_portrait_catalog;
        CSB_V1_PartyState copied_party = mini_party;
        CSB_V1_FmtownsStartupPortraitReceipt copied_portraits = mini_portraits;
        unsigned int entry_index;
        int temporary_ok = mkdtemp(temporary_dir) != NULL;
        if (temporary_ok) {
            for (entry_index = 0u;
                 entry_index < copied_catalog.entry_count; ++entry_index) {
                char destination[sizeof(copied_catalog.entries[entry_index].source_path)];
                int written = snprintf(destination, sizeof(destination), "%s/%s",
                                        temporary_dir,
                                        copied_catalog.entries[entry_index].filename);
                if (written < 0 || (size_t)written >= sizeof(destination) ||
                    !copy_file(copied_catalog.entries[entry_index].source_path,
                               destination)) {
                    temporary_ok = 0;
                    break;
                }
                snprintf(copied_catalog.entries[entry_index].source_path,
                         sizeof(copied_catalog.entries[entry_index].source_path),
                         "%s", destination);
            }
        }
        /* The live MINI.DAT party name is the source key for F7001. If this
         * corpus has a one-champion seed, exercise precisely that admitted
         * name and payload; never create a test-only CMP record. */
        if (temporary_ok && copied_party.ChampionCount > 0) {
            int matched = 0;
            for (entry_index = 0u;
                 entry_index < copied_catalog.entry_count; ++entry_index) {
                if (strncmp(copied_party.Champions[0].Name,
                            copied_catalog.entries[entry_index].portrait.name,
                            CSB_V1_MAX_NAME_LEN) == 0) {
                    matched = 1;
                    break;
                }
            }
            CHECK(matched, "F31 MINI.DAT party name matches an admitted CMP record");
            if (matched) {
                /* F7002_ReadCMP is exercised against a different real
                 * catalogue entry.  This is an in-memory import only: the
                 * source CMP remains untouched and no test portrait is
                 * created. */
                if (copied_catalog.entry_count > 1u) {
                    CSB_V1_PartyState loaded_party = mini_party;
                    CSB_V1_FmtownsStartupPortraitReceipt loaded_portraits =
                        mini_portraits;
                    unsigned int load_index =
                        entry_index == 0u ? 1u : 0u;
                    uint8_t load_file[CSB_FMTOWNS_PORTRAIT_FILE_SIZE];
                    FILE *load_handle = fopen(
                        copied_catalog.entries[load_index].source_path, "rb");
                    int load_read = load_handle &&
                        fread(load_file, 1u, sizeof(load_file), load_handle) ==
                            sizeof(load_file);
                    if (load_handle) fclose(load_handle);
                    CHECK(load_read &&
                              csb_v1_fmtowns_utility_load_portrait(
                                  &copied_catalog, (uint16_t)load_index,
                                  &loaded_party, 0u, &loaded_portraits, NULL) &&
                              strcmp(loaded_party.Champions[0].Name,
                                     copied_catalog.entries[load_index].portrait.name) == 0 &&
                              strcmp(loaded_party.Champions[0].Title,
                                     copied_catalog.entries[load_index].portrait.title) == 0 &&
                              f31_packed_matches_cmp(loaded_portraits.source_bytes[0],
                                     load_file + CSB_FMTOWNS_PORTRAIT_HEADER_SIZE),
                          "F7002 imports only the selected authentic CMP record");
                }
                uint8_t before[CSB_FMTOWNS_PORTRAIT_FILE_SIZE];
                uint8_t after[CSB_FMTOWNS_PORTRAIT_FILE_SIZE];
                unsigned int target = entry_index;
                FILE *file = fopen(copied_catalog.entries[target].source_path, "rb");
                size_t payload_offset = CSB_FMTOWNS_PORTRAIT_HEADER_SIZE;
                int read_ok = file && fread(before, 1u, sizeof(before), file) == sizeof(before);
                if (file) fclose(file);
                if (read_ok) {
                    copied_portraits.source_bytes[0][0] ^= 0x01u;
                    snprintf(copied_party.Champions[0].Title,
                             sizeof(copied_party.Champions[0].Title),
                             "%s", "SOURCE TITLE");
                    CHECK(csb_v1_fmtowns_utility_save_portraits(
                              &copied_catalog, &copied_party, &copied_portraits),
                          "F7001 saves an admitted existing CMP atomically");
                    file = fopen(copied_catalog.entries[target].source_path, "rb");
                    read_ok = file && fread(after, 1u, sizeof(after), file) == sizeof(after);
                    if (file) fclose(file);
                    CHECK(read_ok &&
                              memcmp(before, after, 24u) == 0 &&
                              memcmp(after + 24u,
                                     copied_party.Champions[0].Title,
                                     strlen(copied_party.Champions[0].Title)) == 0 &&
                              after[24u + strlen(copied_party.Champions[0].Title)] == 0 &&
                              f31_packed_matches_cmp(copied_portraits.source_bytes[0],
                                     after + payload_offset),
                          "F7001 preserves CMP identity fields and writes live title plus planar payload");
                }
                /* F7000 writes the selected champion to its dynamic drive
                 * rather than overwriting an admitted CD catalogue entry.
                 * Point HOME at this already-cleaned test root so the real
                 * POSIX mapping is exercised without touching user data. */
                {
                    char saved_path[FSP_PATH_MAX];
                    char saved_dir[FSP_PATH_MAX];
                    char firestaff_dir[FSP_PATH_MAX];
                    char previous_home[FSP_PATH_MAX];
                    const char *home = getenv("HOME");
                    uint8_t saved_record[CSB_FMTOWNS_PORTRAIT_FILE_SIZE];
                    FILE *saved_file;
                    int saved_read;
                    int restore_home;
                    snprintf(previous_home, sizeof(previous_home), "%s",
                             home ? home : "");
                    CSB_V1_FmtownsUtilityCmpHeader cmp_header;
                    CSB_V1_PartyState header_party = copied_party;
                    CSB_V1_FmtownsStartupPortraitReceipt header_portraits = copied_portraits;
                    memset(&cmp_header, 0, sizeof(cmp_header));
                    CHECK(csb_v1_fmtowns_utility_load_portrait(
                              &copied_catalog, (uint16_t)entry_index, &header_party,
                              0u, &header_portraits, &cmp_header) &&
                              cmp_header.valid && memcmp(cmp_header.bytes, before, 16u) == 0,
                          "F7002 retains the loaded CMP header independently of its name");
                    FSP_SetEnv("HOME", temporary_dir, 1);
                    CHECK(csb_v1_fmtowns_utility_save_selected_portrait(
                              &utility_save_mapping,
                              &cmp_header, &copied_party, &copied_portraits,
                              0u, saved_path, sizeof(saved_path)),
                          "F7000 writes the selected CMP to the mapped portrait medium");
                    saved_file = fopen(saved_path, "rb");
                    saved_read = saved_file &&
                        fread(saved_record, 1u, sizeof(saved_record), saved_file) ==
                            sizeof(saved_record);
                    if (saved_file) fclose(saved_file);
                    CHECK(saved_read &&
                              csb_v1_fmtowns_portrait_probe(saved_record,
                                                            sizeof(saved_record)) &&
                              memcmp(saved_record, before, 16u) == 0 &&
                              memcmp(saved_record + 24u,
                                     copied_party.Champions[0].Title,
                                     strlen(copied_party.Champions[0].Title)) == 0 &&
                              f31_packed_matches_cmp(copied_portraits.source_bytes[0],
                                     saved_record + payload_offset),
                          "F7000 preserves source header and writes live selected CMP fields");
                    {
                        char renamed_path[FSP_PATH_MAX] = {0};
                        uint8_t renamed_record[CSB_FMTOWNS_PORTRAIT_FILE_SIZE];
                        FILE *renamed_file;
                        int renamed_read;
                        CSB_V1_PartyState renamed = copied_party;
                        memset(renamed.Champions[0].Name, 0,
                               sizeof(renamed.Champions[0].Name));
                        memcpy(renamed.Champions[0].Name, "NEWNAME", 7u);
                        CHECK(csb_v1_fmtowns_utility_save_selected_portrait(
                                  &utility_save_mapping, &cmp_header, &renamed,
                                  &copied_portraits, 0u, renamed_path, sizeof(renamed_path)),
                              "F7000 saves a renamed champion without a matching catalog entry");
                        renamed_file = fopen(renamed_path, "rb");
                        renamed_read = renamed_file &&
                            fread(renamed_record, 1u, sizeof(renamed_record),
                                  renamed_file) == sizeof(renamed_record);
                        if (renamed_file) fclose(renamed_file);
                        CHECK(renamed_read &&
                                  memcmp(renamed_record, before, 16u) == 0 &&
                                  memcmp(renamed_record + 16u, "NEWNAME", 7u) == 0 &&
                                  strstr(renamed_path, "NEWNAME.CMP") != NULL,
                              "F7000 retains the loaded header and uses the edited name");
                        if (renamed_path[0]) remove(renamed_path);
                    }
                    {
                        CSB_V1_FmtownsUtilityPortraitCatalog saved_catalog;
                        memset(&saved_catalog, 0, sizeof(saved_catalog));
                        CHECK(csb_v1_fmtowns_utility_portrait_medium_catalog_open(
                                  &utility_save_mapping, language, &saved_catalog) &&
                                  saved_catalog.entry_count == 1u &&
                                  strcmp(saved_catalog.entries[0].source_path,
                                         saved_path) == 0,
                              "C06 NEW DISK reopens the mapped portrait medium");

                    }
                    restore_home = previous_home[0] != '\0'
                        ? FSP_SetEnv("HOME", previous_home, 1)
                        : FSP_UnsetEnv("HOME");
                    CHECK(restore_home == 0, "F7000 test restores HOME");
                    if (FSP_ParentDir(saved_dir, sizeof(saved_dir), saved_path) &&
                        FSP_ParentDir(firestaff_dir, sizeof(firestaff_dir), saved_dir)) {
                        remove(saved_path);
                        rmdir(saved_dir);
                        rmdir(firestaff_dir);
                    }
                }
            }
        }
        for (entry_index = 0u;
             entry_index < copied_catalog.entry_count; ++entry_index)
            remove(copied_catalog.entries[entry_index].source_path);
        rmdir(temporary_dir);
    }
#endif
    CHECK(csb_v1_fmtowns_utility_menu_action_at(
              &utility_menu,
              language == CSB_FMTOWNS_SWITCH_ENGLISH ? 102 : 98,
              language == CSB_FMTOWNS_SWITCH_ENGLISH ? 194 : 196,
              &utility_hit) &&
              utility_hit.action ==
                  CSB_V1_FMTOWNS_UTILITY_ACTION_SAVE_CHAMPIONS &&
              csb_v1_fmtowns_utility_menu_action_at(
                  &utility_menu,
                  language == CSB_FMTOWNS_SWITCH_ENGLISH ? 288 : 266,
                  language == CSB_FMTOWNS_SWITCH_ENGLISH ? 5 : 6,
                  &utility_hit) &&
              utility_hit.action == CSB_V1_FMTOWNS_UTILITY_ACTION_QUIT,
          "verified F31 profile retains its language-owned C06 input boxes");
    if (language == CSB_FMTOWNS_SWITCH_ENGLISH) {
        size_t arrow_row;
        size_t non_padding_pixels = 0u;
        int padding_is_zero = 1;
        int utility_arrows_ok;
        memset(&utility_arrows_decode, 0, sizeof(utility_arrows_decode));
        memset(utility_arrows, 0xff, sizeof(utility_arrows));
        utility_arrows_ok = csb_v1_fmtowns_img2_decode_strided(
                  utility_handoff.file_picker_arrows,
                  CSB_V1_FMTOWNS_UTILITY_FILE_PICKER_ARROWS_STREAM_BYTES,
                  31u, 75u,
                  32u, utility_arrows, sizeof(utility_arrows),
                  &utility_arrows_decode);
        CHECK(utility_arrows_ok && utility_arrows_decode.valid &&
              utility_arrows_decode.stream_bytes_consumed ==
                  CSB_V1_FMTOWNS_UTILITY_FILE_PICKER_ARROWS_STREAM_BYTES &&
              utility_arrows_decode.pixel_count == sizeof(utility_arrows),
              "C06 F0689 decodes the verified 31x75 file-picker stream with its 32-pixel stride");
        for (arrow_row = 0u; arrow_row < 75u; ++arrow_row) {
            size_t arrow_column;
            if (utility_arrows[arrow_row * 32u + 31u] != 0u)
                padding_is_zero = 0;
            for (arrow_column = 0u; arrow_column < 31u; ++arrow_column)
                non_padding_pixels += utility_arrows[arrow_row * 32u + arrow_column] != 0u;
        }
        CHECK(padding_is_zero && non_padding_pixels != 0u,
              "C06's odd-width IMG2 row padding remains static-buffer zero, not image data");
    }
    memset(utility_palette, 0, sizeof(utility_palette));
    CHECK(csb_v1_fmtowns_utility_icon_palette_rgb6(&utility_menu,
                                                    utility_palette) &&
              utility_menu.icon_palette_verified &&
              utility_menu.icon_palette_file_offset ==
                  (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 0x17db0u : 0x17e18u) &&
              utility_palette[0][0] == 0x00u &&
              utility_palette[4][0] == 0x00u &&
              utility_palette[4][1] == 0x36u &&
              utility_palette[4][2] == 0x36u &&
              utility_palette[14][0] == 0x00u &&
              utility_palette[14][1] == 0x00u &&
              utility_palette[14][2] == 0x3fu &&
              utility_palette[15][0] == 0x3fu &&
              utility_palette[15][1] == 0x3fu &&
              utility_palette[15][2] == 0x3fu,
          "C06 retains its source-owned C09_ICON six-bit palette");

    if (language == CSB_FMTOWNS_SWITCH_ENGLISH) {
        {
            CSB_V1_FmtownsUtilityFilePicker fresh_picker;
            /* F7083 calls F7080 without a pending F7084 inversion. The
             * list bitmap is cleared to black and blitted without transparency. */
            CHECK(csb_v1_fmtowns_utility_file_picker_open(
                      &utility_portrait_catalog, 0u, &fresh_picker) &&
                      csb_v1_fmtowns_utility_render_file_picker(
                          &utility_handoff, &utility_font, &fresh_picker,
                          utility_frame, sizeof(utility_frame), &utility_render) &&
                      utility_frame[63u * 320u + 77u] == 0u &&
                      utility_frame[64u * 320u + 90u] == 0u &&
                      utility_frame[62u * 320u + 76u] == 2u &&
                      /* F7338's sixth column is background for retail G1103. */
                      utility_frame[108u * 320u + 182u] == 0u,
                  "F31E F7083 draws the initial list without a selected-row inversion");
            {
                /* Exercise F7338's next-byte high bit with a synthetic
                 * font, including a nonzero background in the button. */
                CSB_V1_FmtownsUtilityFontReceipt synthetic_font = utility_font;
                synthetic_font.source_bytes['O' - 0x20u] |= 0x80u;
                CHECK(csb_v1_fmtowns_utility_render_file_picker(
                          &utility_handoff, &synthetic_font, &fresh_picker,
                          utility_frame, sizeof(utility_frame), &utility_render) &&
                      utility_frame[108u * 320u + 182u] == 15u,
                      "F31E F7338 sixth pixel uses the next font byte's high bit");
                CHECK(csb_v1_fmtowns_utility_render_file_picker(
                          &utility_handoff, &utility_font, &fresh_picker,
                          utility_frame, sizeof(utility_frame), &utility_render),
                      "F31E restores the authentic font after the synthetic probe");
            }
            {
                /* F7080: bitmap origin (77,63), G7050=3, G7051=6;
                 * F7338 copies five glyph columns and one spacing column
                 * starting at baseline-4. */
                unsigned char ch = (unsigned char)
                    utility_portrait_catalog.entries[0].filename[0];
                size_t r, c;
                if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 'a' + 'A');
                int matches = ch >= 32u && ch < 102u;
                if (matches) {
                    for (r = 0u; r < 6u; ++r) {
                        uint8_t bits = utility_font.source_bytes[r * 70u + ch - 32u];
                        for (c = 0u; c < 5u; ++c) {
                            uint8_t expected = (bits & (0x10u >> c)) ? 15u : 0u;
                            if (utility_frame[(65u + r) * 320u + 80u + c] != expected)
                                matches = 0;
                        }
                    }
                }
                CHECK(matches, "F31E F7080 first filename uses the native bitmap baseline");
            }
            {
                char saved_name[sizeof(utility_portrait_catalog.entries[0].filename)];
                uint32_t original_pixels = 0u;
                memcpy(saved_name, utility_portrait_catalog.entries[0].filename,
                       sizeof(saved_name));
                strcpy(utility_portrait_catalog.entries[0].filename, "ALEX.CMP");
                CHECK(csb_v1_fmtowns_utility_file_picker_open(
                          &utility_portrait_catalog, 0u, &fresh_picker) &&
                          csb_v1_fmtowns_utility_render_file_picker(
                              &utility_handoff, &utility_font, &fresh_picker,
                              utility_frame, sizeof(utility_frame), &utility_render),
                      "F7193/F7079 uppercase reference renders");
                original_pixels = utility_render.pixel_fnv1a;
                strcpy(utility_portrait_catalog.entries[0].filename, "alex.cmp");
                CHECK(csb_v1_fmtowns_utility_file_picker_open(
                          &utility_portrait_catalog, 0u, &fresh_picker) &&
                          csb_v1_fmtowns_utility_render_file_picker(
                              &utility_handoff, &utility_font, &fresh_picker,
                              utility_frame, sizeof(utility_frame), &utility_render) &&
                          utility_render.pixel_fnv1a == original_pixels,
                      "F7193/F7079 display names omit extensions and use uppercase");
                memcpy(utility_portrait_catalog.entries[0].filename, saved_name,
                       sizeof(saved_name));
            }
        }
        memset(&utility_render, 0, sizeof(utility_render));
        memset(utility_frame, 0, sizeof(utility_frame));
        CHECK(csb_v1_fmtowns_utility_render_file_picker(
                  &utility_handoff, &utility_font, &utility_file_picker,
                  utility_frame, sizeof(utility_frame), &utility_render) &&
                  utility_render.valid && utility_render.file_picker_first_index == 1u &&
                  utility_render.file_picker_selected_index == 0u &&
                  utility_frame[63u * 320u + 77u] == 0u &&
                  utility_frame[106u * 320u + 165u] == 0u,
              "F31E C06 file-picker raster uses the real font, arrows and list geometry");
        /* CEDTDATA G2256 and F7072/F7030 place white outer strips
         * at 48..49 and 148..149, with gray inner lines at 50..147. */
        CHECK(utility_frame[48u * 320u + 62u] == 15u &&
                  utility_frame[48u * 320u + 255u] == 15u &&
                  utility_frame[149u * 320u + 62u] == 15u &&
                  utility_frame[149u * 320u + 255u] == 15u &&
                  utility_frame[48u * 320u + 100u] == 15u &&
                  utility_frame[149u * 320u + 100u] == 15u &&
                  utility_frame[80u * 320u + 62u] == 15u &&
                  utility_frame[80u * 320u + 255u] == 15u &&
                  utility_frame[80u * 320u + 63u] == 15u &&
                  utility_frame[80u * 320u + 64u] == 12u &&
                  utility_frame[80u * 320u + 253u] == 12u &&
                  utility_frame[80u * 320u + 254u] == 15u &&
                  utility_frame[49u * 320u + 100u] == 15u &&
                  utility_frame[50u * 320u + 100u] == 12u &&
                  utility_frame[147u * 320u + 100u] == 12u &&
                  utility_frame[148u * 320u + 100u] == 15u &&
                  utility_frame[50u * 320u + 64u] == 12u &&
                  utility_frame[104u * 320u + 163u] == 2u &&
                  utility_frame[116u * 320u + 239u] == 2u &&
                  utility_frame[107u * 320u + 166u] == 0u,
              "F7072/F7030 draw expanded dialog and button strips");
        {
            /* F7070 centers each G7070 line using six pixels per character.
             * F7338 copies six columns and six rows at baseline - 4.
             * The arrow bitmap is confined to G2284, left of the title. */
            static const char *const lines[] = {"PLEASE SELECT", "A PORTRAIT"};
            static const int left[] = {163, 172};
            static const int top[] = {62, 75};
            size_t line, character, row, column, checked = 0u;
            int matches = 1;
            for (line = 0u; line < 2u; ++line) {
                for (character = 0u; lines[line][character]; ++character) {
                    unsigned int glyph = (unsigned char)lines[line][character] - 0x20u;
                    for (row = 0u; row < 6u; ++row) {
                        uint8_t bits = utility_font.source_bytes[row * 70u + glyph];
                        for (column = 0u; column < 5u; ++column) {
                            size_t x = (size_t)left[line] + character * 6u + column;
                            size_t y = (size_t)top[line] + row;
                            uint8_t expected = (bits & (0x10u >> column)) ? 15u : 12u;
                            if (utility_frame[y * 320u + x] != expected) matches = 0;
                            ++checked;
                        }
                    }
                }
            }
            CHECK(matches && checked > 600u,
                  "F31E file-picker title uses native centered lines and colors");
        }
        memset(&utility_render, 0, sizeof(utility_render));
        memset(utility_frame, 0, sizeof(utility_frame));
        CHECK(csb_v1_fmtowns_utility_render_initial(
                  &utility_handoff, &utility_menu, &utility_font, &mini_party,
                  &mini_portraits, utility_frame, sizeof(utility_frame),
                  &utility_render) && utility_render.valid &&
                  utility_render.rendered_champion_count == 1u &&
                  utility_render.pixel_fnv1a != 0u &&
                  utility_frame[9u * 320u + 6u] == 9u &&
                  utility_frame[184u * 320u + 0u] == 2u &&
                  utility_frame[186u * 320u + 2u] == 0u &&
                  utility_frame[188u * 320u + 4u] == 0u &&
                  utility_frame[42u * 320u + 285u] == 15u &&
                  utility_frame[43u * 320u + 286u] == 0u &&
                  utility_frame[44u * 320u + 287u] == 0u &&
                  utility_frame[51u * 320u + 286u] == 12u,
              "F31E C06 initial editor frame uses only verified source pixels");
        {
            /* F7036 uses the source color inside the white selection rim. */
            static const uint8_t colors[16] = {
                0, 12, 1, 2, 13, 15, 3, 5, 10, 8, 9, 11, 7, 6, 4, 14
            };
            int matches = csb_v1_fmtowns_utility_render_editor(
                &utility_handoff, &utility_menu, &utility_font, &mini_party,
                &mini_portraits, 0u, 3u, -1, 0u, 0, utility_frame,
                sizeof(utility_frame), &utility_render);
            for (unsigned int i = 0; matches && i < 16; ++i)
                if (utility_frame[(44u + i * 8u) * 320u + 287u] != colors[i])
                    matches = 0;
            if (matches && (utility_frame[66u * 320u + 285u] != 15u ||
                            utility_frame[74u * 320u + 304u] != 15u))
                matches = 0;
            CHECK(matches, "F31E C06 swatches use the native G2274 colors");
        }
        {
            CSB_V1_PartyState multi_champion_party = mini_party;
            uint8_t selected_portrait[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
            uint8_t following_portrait[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
            size_t sample;

            /* MINI.DAT carries four original external portrait records even
             * when its startup party has one champion.  Exercise CEDT006
             * F7031 with those real records, not an invented portrait: use a
             * pixel at which the selected and following source portraits
             * differ so the enlarged pane cannot accidentally show the
             * last portrait visited by F7033's top-row loop. */
            multi_champion_party.ChampionCount = 4;
            memset(selected_portrait, 0, sizeof(selected_portrait));
            memset(following_portrait, 0, sizeof(following_portrait));
            CHECK(csb_v1_fmtowns_portrait_decode_packed(
                      mini_portraits.source_bytes[2],
                      CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                      selected_portrait, sizeof(selected_portrait)) &&
                      csb_v1_fmtowns_portrait_decode_packed(
                          mini_portraits.source_bytes[3],
                          CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                          following_portrait, sizeof(following_portrait)),
                  "F31 MINI.DAT supplies the selected and following original portraits");
            for (sample = 0u; sample < sizeof(selected_portrait) &&
                              selected_portrait[sample] == following_portrait[sample];
                 ++sample) {
            }
            memset(&utility_render, 0, sizeof(utility_render));
            memset(utility_frame, 0, sizeof(utility_frame));
            CHECK(sample < sizeof(selected_portrait) &&
                      csb_v1_fmtowns_utility_render_editor(
                          &utility_handoff, &utility_menu, &utility_font,
                          &multi_champion_party, &mini_portraits, 2u, 0u,
                          -1, 0u, 0,
                          utility_frame, sizeof(utility_frame),
                          &utility_render) && utility_render.valid &&
                      utility_frame[(60u + (sample / 32u) * 3u) * 320u +
                                    157u + (sample % 32u) * 3u] ==
                          selected_portrait[sample],
                  "F31E C06 zoom pane retains the selected MINI.DAT portrait after top-row drawing");
        }
    }

    if (language == CSB_FMTOWNS_SWITCH_ENGLISH) {
        /* SWITCH.C button two exits with status five and AUTOEXEC.BAT opens
         * UTILE.EXP. C06 first owns its source-family chooser; it must not
         * present the MINI.DAT editor until an F0435 game-save medium is read. */
        result = M11_GameView_HandlePointerButton(
            &view, 57, 59, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW && view.csbFmtownsUtilityBound &&
                  !view.csbFmtownsSwitchBound && !view.csbState.startup_entrance_active,
              "F31E Utility opens its verified C06 game-source chooser");
        /* Exercise F7044/F7046 over the admitted original MINI portrait.
         * This isolated editor fixture does not create an A: save medium. */
        {
            M11_GameViewState *saved = malloc(sizeof(*saved));
            uint8_t decoded[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
            CHECK(saved != NULL, "allocate F31E source palette input fixture");
            if (saved) {
                size_t sample = 0u;
                *saved = view;
                view.csbFmtownsUtilityGameSourceDialogActive = 0;
                view.csbFmtownsUtilityParty = mini_party;
                view.csbFmtownsUtilityPortraitReceipt = mini_portraits;
                view.csbFmtownsUtilitySelectedChampion = 0u;
                CHECK(csb_v1_fmtowns_portrait_decode_packed(
                          mini_portraits.source_bytes[0],
                          CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                          decoded, sizeof(decoded)), "F31E source palette portrait decodes");
                while (sample < sizeof(decoded) && decoded[sample] == 2u) ++sample;
                if (sample < sizeof(decoded)) {
                    int x = 157 + (int)(sample % 32u) * 3;
                    int y = 60 + (int)(sample / 32u) * 3;
                    result = M11_GameView_HandlePointerButton(
                        &view, 290, 67, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              view.csbFmtownsUtilitySelectedColor == 3u,
                          "F31E source palette selects ordinal three");
                    result = M11_GameView_HandlePointerButton(
                        &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              csb_v1_fmtowns_portrait_decode_packed(
                                  view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                                  CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                                  decoded, sizeof(decoded)) && decoded[sample] == 2u,
                          "F31E F7044 writes G2274 color rather than ordinal");
                    view.csbFmtownsUtilityPortraitReceipt = mini_portraits;
                    result = M11_GameView_HandlePointerButton(
                        &view, x, y, DM1_V1_MOUSE_MASK_RIGHT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              csb_v1_fmtowns_portrait_decode_packed(
                                  view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                                  CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES,
                                  decoded, sizeof(decoded)) && decoded[sample] == 2u,
                          "F31E F7046 fills with G2274 color rather than ordinal");
                } else CHECK(0, "F31E source palette has a different original pixel");
                view = *saved;
                free(saved);
            }
        }

        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        CHECK(memcmp(framebuffer, view.csbFmtownsSwitchPixels,
                     sizeof(framebuffer)) != 0,
              "F31E Utility presents its C06 source chooser, not SWITCHTW");
        {
            M11_GameViewState *saved = malloc(sizeof(*saved));
            CHECK(saved != NULL, "allocate F31 C06 undo fixture");
            if (saved) {
                *saved = view;
                /* The four original MINI portraits are available even if
                 * its initial party contains one champion. Exercise F7040
                 * and C09 with a controlled editor over those source bytes. */
                view.csbFmtownsUtilityGameSourceDialogActive = 0;
                view.csbFmtownsUtilityParty = mini_party;
                view.csbFmtownsUtilityParty.ChampionCount = 4;
                view.csbFmtownsUtilityPortraitReceipt = mini_portraits;
                view.csbFmtownsUtilitySelectedChampion = 0;
                view.csbFmtownsUtilityPortraitModified[0] = 1;
                view.csbFmtownsUtilityPortraitModified[1] = 0;
                memcpy(view.csbFmtownsUtilityUndoPortrait,
                       mini_portraits.source_bytes[0],
                       sizeof(view.csbFmtownsUtilityUndoPortrait));
                view.csbFmtownsUtilityUndoModified = 1;
                view.csbFmtownsUtilityUndoAvailable = 1;
                result = M11_GameView_HandlePointerButton(
                    &view, 80, 20, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                      view.csbFmtownsUtilitySelectedChampion == 1 &&
                      view.csbFmtownsUtilityUndoAvailable &&
                      !view.csbFmtownsUtilityUndoModified &&
                      memcmp(view.csbFmtownsUtilityUndoPortrait,
                             mini_portraits.source_bytes[1],
                             sizeof(view.csbFmtownsUtilityUndoPortrait)) == 0,
                      "F31 C06 selecting a champion snapshots the newly selected portrait");
                result = M11_GameView_HandlePointerButton(
                    &view, 230, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                      memcmp(view.csbFmtownsUtilityPortraitReceipt.source_bytes[1],
                             mini_portraits.source_bytes[1],
                             CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES) == 0 &&
                      view.csbFmtownsUtilityPortraitModified[1] == 0,
                      "F31 C06 undo never copies another champion's portrait");
                view = *saved;
                free(saved);
            }
        }
        {
            /* The user's default CSBGAME.DAT may exist. This case specifically
             * exercises the missing A: medium and must never select it. */
            const char *prior_path = getenv("FIRESTAFF_QUICKSAVE_PATH");
            char *saved_path = NULL;
            char directory[] = "firestaff-csb-missing-XXXXXX";
            char missing_path[sizeof(directory) + sizeof("/CSBGAME.DAT")];
            int directory_created = 0;
            int path_ready = 1;
#ifdef _WIN32
            if (_mktemp_s(directory, sizeof(directory)) == 0 &&
                _mkdir(directory) == 0)
                directory_created = 1;
#else
            directory_created = mkdtemp(directory) != NULL;
#endif
            if (directory_created) {
                int written = snprintf(missing_path, sizeof(missing_path),
                                       "%s/CSBGAME.DAT", directory);
                path_ready = written > 0 && (size_t)written < sizeof(missing_path);
            } else {
                path_ready = 0;
            }
            if (prior_path) {
                saved_path = malloc(strlen(prior_path) + 1u);
                if (saved_path) strcpy(saved_path, prior_path);
                else path_ready = 0;
            }
            path_ready = path_ready && test_set_env(
                "FIRESTAFF_QUICKSAVE_PATH",
                missing_path);
            CHECK(path_ready, "F31E C06 selects an isolated missing game medium");
            if (path_ready) {
                result = M11_GameView_HandlePointerButton(
                    &view, 160, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          view.csbFmtownsUtilityCsbDialogStage == 7,
                      "F31E C06 holds the inverted source choice");
                (void)M11_GameView_TickSessionTimerMs(&view, 83u);
                CHECK(view.csbFmtownsUtilityCsbDialogStage == 7,
                      "F31E source choice waits five VBlanks");
                (void)M11_GameView_TickSessionTimerMs(&view, 1u);
                (void)M11_GameView_AdvanceIdleTick(&view);
                CHECK(view.csbFmtownsUtilityCsbDialogStage == 6,
                      "F31E M742 requests its game-save disk without buttons");
                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                (void)M11_GameView_AdvanceIdleTick(&view);
                CHECK(view.csbFmtownsUtilityCsbDialogStage == 1,
                      "F31E missing M742 opens file-not-found after the disk prompt");
                result = M11_GameView_HandlePointerButton(
                    &view, 112, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          view.csbFmtownsUtilityCsbDialogStage == 9,
                      "F31E retry holds the inverted button");
                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                (void)M11_GameView_AdvanceIdleTick(&view);
                CHECK(view.csbFmtownsUtilityCsbDialogStage == 1,
                      "F31E retry rechecks the missing file");
                result = M11_GameView_HandlePointerButton(
                    &view, 200, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          view.csbFmtownsUtilityCsbDialogStage == 10,
                      "F31E cancel holds the inverted button");
                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                (void)M11_GameView_AdvanceIdleTick(&view);
                CHECK(view.csbFmtownsUtilityGameSourceDialogActive &&
                          view.csbFmtownsUtilityCsbDialogStage == 0,
                      "F31E cancel returns to the source chooser");
                result = M11_GameView_HandlePointerButton(
                    &view, 160, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          view.csbFmtownsUtilityCsbDialogStage == 8,
                      "F31E source cancel holds the inverted choice");
                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                (void)M11_GameView_AdvanceIdleTick(&view);
                CHECK(view.csbFmtownsSwitchBound && !view.csbFmtownsUtilityBound,
                      "F31E source cancel returns through AUTOEXEC to SWITCHTW");
            }
            if (path_ready)
                (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", saved_path);
            free(saved_path);
            if (directory_created) {
#ifdef _WIN32
                CHECK(_rmdir(directory) == 0, "remove private C06 fixture directory");
#else
                CHECK(rmdir(directory) == 0, "remove private C06 fixture directory");
#endif
            }
        }
        for (tick = 0u; tick < 80u && view.csbFmtownsSwitchVblanksRemaining != 0u;
             ++tick) {
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        /* The old direct-editor regression suite needs a separately supplied
         * F0435 save medium.  A retail install with only CD files must stop
         * above; it may not synthesize that missing A: disk. */
        if (user_save_path && user_save_path[0] &&
            test_set_env("FIRESTAFF_QUICKSAVE_PATH", user_save_path)) {
            result = M11_GameView_HandlePointerButton(
                &view, 57, 59, DM1_V1_MOUSE_MASK_LEFT_PC34);
            result = M11_GameView_HandlePointerButton(
                &view, 160, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
            (void)M11_GameView_TickSessionTimerMs(&view, 84u);
            (void)M11_GameView_AdvanceIdleTick(&view);
            (void)M11_GameView_TickSessionTimerMs(&view, 84u);
            (void)M11_GameView_AdvanceIdleTick(&view);
            (void)M11_GameView_AdvanceIdleTick(&view);
            result = M11_GameView_HandlePointerButton(
                &view, 112, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
            CHECK(result == M11_GAME_INPUT_REDRAW &&
                      !view.csbFmtownsUtilityGameSaveMediumDialogActive &&
                      view.csbFmtownsUtilityCsbDialogStage == 0,
                  "F31E C06 opens its editor from the supplied native A: medium");
        /* CEDTDATA.C entries 13/14 and CEDT006.C F7027/F7041: the editor
         * owns native name/title text, including F31's 7/19 byte limits and
         * its upper-case punctuation filter. */
        result = M11_GameView_HandlePointerButton(
            &view, 16, 90, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  M11_GameView_CsbFmtownsUtilityTextInputActive(&view),
              "F31E C06 name field takes the native text cursor");
        result = M11_GameView_HandleCsbFmtownsUtilityTextKey(
            &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_CLEAR);
        result = M11_GameView_ConsumeCsbFmtownsUtilityTextInput(
            &view, "ab-");
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  strcmp(view.csbFmtownsUtilityParty.Champions[0].Name, "AB") == 0,
              "F31E C06 name text uppercases letters and rejects non-source punctuation");
        (void)M11_GameView_HandleCsbFmtownsUtilityTextKey(
            &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_LEFT);
        (void)M11_GameView_ConsumeCsbFmtownsUtilityTextInput(&view, "c");
        (void)M11_GameView_HandleCsbFmtownsUtilityTextKey(
            &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_BACKSPACE);
        CHECK(strcmp(view.csbFmtownsUtilityParty.Champions[0].Name, "AB") == 0,
              "F31E C06 name editing inserts and backspaces at its source cursor");
        for (tick = 0u; tick < 29u; ++tick) {
            CHECK(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_IGNORED,
                  "F31E C06 cursor waits the recovered thirty VBlanks");
        }
        result = M11_GameView_AdvanceIdleTick(&view);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  !view.csbFmtownsUtilityTextCursorVisible &&
                  view.csbFmtownsUtilityTextCursorVblanksRemaining == 30u,
              "F31E C06 cursor toggles after exactly thirty VBlanks");
        result = M11_GameView_HandlePointerButton(
            &view, 16, 104, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_HandleCsbFmtownsUtilityTextKey(
            &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_CLEAR);
        result = M11_GameView_ConsumeCsbFmtownsUtilityTextInput(
            &view, "abcdefghijklmnopqrst");
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  strcmp(view.csbFmtownsUtilityParty.Champions[0].Title,
                         "ABCDEFGHIJKLMNOPQRS") == 0,
              "F31E C06 title retains its recovered nineteen-character limit");
        (void)M11_GameView_HandleCsbFmtownsUtilityTextKey(
            &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_PAGE_UP);
        CHECK(view.csbFmtownsUtilityEditField == 0 &&
                  view.csbFmtownsUtilityEditCharacterIndex == 0u,
              "F31E C06 Page Up switches from title to the start of name");
        (void)M11_GameView_HandleCsbFmtownsUtilityTextKey(
            &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_PAGE_DOWN);
        CHECK(view.csbFmtownsUtilityEditField == 1 &&
                  view.csbFmtownsUtilityEditCharacterIndex == 0u,
              "F31E C06 Page Down switches from name to the start of title");
        /* F7001 presents its own GAME / PORTRAIT / CANCEL dialog.  Its
         * selected-portrait branch resolves the dynamic 2:\\#CHAMP_NAME#
         * medium separately from the scanned read-only CD catalogue. The
         * M747 mapping itself is retained from the authentic F31 image. */
        result = M11_GameView_HandlePointerButton(
            &view, 150, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityBound &&
                  view.csbFmtownsUtilitySaveMappingReceipt.valid &&
                  view.csbFmtownsUtilitySaveDialogActive &&
                  !view.csbFmtownsUtilityFilePickerActive,
              "F31E C06 SAVE CHAMPIONS opens its source GAME/PORTRAIT/CANCEL dialog");
        result = M11_GameView_HandlePointerButton(
            &view, 150, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilitySaveDialogActive == 7 &&
                  view.csbFmtownsUtilityAckVblanksRemaining == 5,
              "F31E F7001 CANCEL retains its inverted choice");
        (void)M11_GameView_TickSessionTimerMs(&view, 83u);
        CHECK(view.csbFmtownsUtilitySaveDialogActive == 7 &&
                  view.csbFmtownsUtilityAckVblanksRemaining == 1,
              "F31E F7001 waits four VBlanks");
        (void)M11_GameView_TickSessionTimerMs(&view, 1u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(!view.csbFmtownsUtilitySaveDialogActive,
              "F31E C06 save-dialog cancel restores the editor");
        {
            CSB_V1_PartyState saved_party = view.csbFmtownsUtilityParty;
            CSB_V1_FmtownsUtilityLoadStatusReceipt error;
            uint16_t selected = view.csbFmtownsUtilitySelectedChampion;
            CHECK(csb_v1_fmtowns_utility_english_empty_name_status_open(
                      &view.csbFmtownsUtilityHandoffReceipt, &error) && error.valid &&
                      memcmp(error.damaged, "\nEACH CHAMPION MUST\nHAVE A UNIQUE FIRST NAME!", 45u) == 0,
                  "F31E G7081 comes from the original utility");
            CHECK(messages_bind(&view.csbFmtownsUtilityHandoffReceipt) &&
                      csb_v1_fmtowns_utility_message_open(
                          &view.csbFmtownsUtilityHandoffReceipt,
                          CSB_V1_FMTOWNS_UTILITY_MESSAGE_WRONG_GAME, &error) &&
                      strcmp((const char *)error.damaged,
                             "\nCAN'T MAKE NEW ADVENTURE\nFROM THIS SAVED GAME.") == 0,
                  "F31E wait and error messages come from the original utility");
            view.csbFmtownsUtilityParty.Champions[selected].Name[0] = '\0';
            (void)M11_GameView_HandlePointerButton(&view, 150, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
            CHECK(view.csbFmtownsUtilitySaveDialogActive == 2,
                  "F31E F7001 rejects an empty selected name");
            result = M11_GameView_HandlePointerButton(&view, 160, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
            CHECK(result == M11_GAME_INPUT_REDRAW && view.csbFmtownsUtilitySaveDialogActive == 4,
                  "F31E F7074 retains inverted OK");
            (void)M11_GameView_TickSessionTimerMs(&view, 83u);
            CHECK(view.csbFmtownsUtilitySaveDialogActive == 4,
                  "F31E F7074 waits five VBlanks");
            (void)M11_GameView_TickSessionTimerMs(&view, 17u);
            CHECK(!view.csbFmtownsUtilitySaveDialogActive,
                  "F31E F7074 restores the editor");
            view.csbFmtownsUtilityParty = saved_party;
        }
#ifndef _WIN32
        /* F7001/F7052 saves the selected source GAME. Copy its original
         * medium into a private directory before editing and reopening it. */
        {
            char utility_dir[] = "firestaff-csb-c06-game-XXXXXX";
            char utility_save_path[1024];
            char utility_backup_path[1024];
            CSB_V1_FmtownsUserSaveReceipt utility_save;
            CSB_V1_FmtownsStartupState utility_state;
            uint8_t *utility_bytes = NULL;
            uint8_t saved_portraits[CSB_V1_FMTOWNS_STARTUP_PORTRAIT_COUNT]
                                   [CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES];
            size_t utility_size = 0u;
            int created = 0;
            if (mkdtemp(utility_dir) != NULL &&
                snprintf(utility_save_path, sizeof(utility_save_path),
                         "%s/CSBGAME.DAT", utility_dir) >= 0 &&
                copy_file(user_save_path, utility_save_path)) {
                CHECK(test_set_env("FIRESTAFF_QUICKSAVE_PATH", utility_save_path),
                      "F31E C06 GAME selects an isolated M746 save medium");
                result = M11_GameView_HandlePointerButton(
                    &view, 150, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
                result = M11_GameView_HandlePointerButton(
                    &view, 112, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                (void)M11_GameView_AdvanceIdleTick(&view);
                created = result == M11_GAME_INPUT_REDRAW &&
                    strcmp(view.lastOutcome, "GAME SAVED") == 0 &&
                    wait_box_passes(&view,
                        CSB_V1_FMTOWNS_UTILITY_MESSAGE_SAVING_GAME);
                CHECK(created,
                      "F31E C06 GAME runs F7052 against the selected source world");
                memset(&utility_save, 0, sizeof(utility_save));
                CHECK(created && csb_v1_fmtowns_game_user_save_open(
                          (const CSB_V1_BootProfile *)view.csbBootProfile,
                          &direct_handoff, utility_save_path, &utility_save) &&
                          utility_save.valid,
                      "F31E C06 GAME output passes the native F0435 reader");
                memset(&utility_state, 0, sizeof(utility_state));
                CHECK(created && csb_v1_fmtowns_game_load_user_save_state(
                          &utility_save, &utility_state) && utility_state.valid &&
                          strcmp(utility_state.party.Champions[0].Name, "AB") == 0 &&
                          strcmp(utility_state.party.Champions[0].Title,
                                 "ABCDEFGHIJKLMNOPQRS") == 0,
                      "F31E C06 GAME preserves editor-owned name and title bytes");
                utility_bytes = load_file(utility_save_path, &utility_size);
                CHECK(created && utility_bytes &&
                          utility_save.portraits_offset <= utility_size &&
                          sizeof(view.csbFmtownsUtilityPortraitReceipt.source_bytes) <=
                              utility_size - utility_save.portraits_offset &&
                          memcmp(utility_bytes + utility_save.portraits_offset,
                                 view.csbFmtownsUtilityPortraitReceipt.source_bytes,
                                 sizeof(view.csbFmtownsUtilityPortraitReceipt.source_bytes)) == 0,
                      "F31E C06 GAME writes the editor's raw F31 portrait receipt");
                free(utility_bytes);
                csb_v1_fmtowns_game_startup_state_free(&utility_state);
                memcpy(saved_portraits,
                       view.csbFmtownsUtilityPortraitReceipt.source_bytes,
                       sizeof(saved_portraits));
                snprintf(view.csbFmtownsUtilityParty.Champions[0].Name,
                         sizeof(view.csbFmtownsUtilityParty.Champions[0].Name),
                         "%s", "SAVED2");
                result = M11_GameView_HandlePointerButton(
                    &view, 150, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
                result = M11_GameView_HandlePointerButton(
                    &view, 112, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                (void)M11_GameView_AdvanceIdleTick(&view);
                CHECK(created && result == M11_GAME_INPUT_REDRAW &&
                          strcmp(view.lastOutcome, "GAME SAVED") == 0 &&
                          wait_box_passes(&view,
                              CSB_V1_FMTOWNS_UTILITY_MESSAGE_SAVING_GAME),
                      "F31E C06 F7052 updates an existing native M746 slot");
                memset(&utility_save, 0, sizeof(utility_save));
                memset(&utility_state, 0, sizeof(utility_state));
                CHECK(created && csb_v1_fmtowns_game_user_save_open(
                          (const CSB_V1_BootProfile *)view.csbBootProfile,
                          &direct_handoff, utility_save_path, &utility_save) &&
                          csb_v1_fmtowns_game_load_user_save_state(
                              &utility_save, &utility_state) &&
                          strcmp(utility_state.party.Champions[0].Name,
                                 "SAVED2") == 0,
                      "F31E C06 existing-slot save remains F0435-readable");
                csb_v1_fmtowns_game_startup_state_free(&utility_state);
                snprintf(view.csbFmtownsUtilityParty.Champions[0].Name,
                         sizeof(view.csbFmtownsUtilityParty.Champions[0].Name),
                         "%s", "CHANGED");
                result = load_game_in_editor(&view);
                CHECK(created && result == M11_GAME_INPUT_REDRAW &&
                          !view.csbFmtownsUtilityCsbDialogStage &&
                          strcmp(view.csbFmtownsUtilityParty.Champions[0].Name,
                                 "SAVED2") == 0,
                      "F31E C06 F7004/F7051 restores the saved party into the editor");
                CHECK(created &&
                          memcmp(view.csbFmtownsUtilityPortraitReceipt.source_bytes,
                                 saved_portraits,
                                 sizeof(view.csbFmtownsUtilityPortraitReceipt.source_bytes)) == 0,
                      "F31E C06 F7051 retains the selected slot's raw portrait receipt");
                CHECK(created && write_damaged_file(utility_save_path),
                      "F31E C06 backup recovery test can damage only its private slot");
                snprintf(view.csbFmtownsUtilityParty.Champions[0].Name,
                         sizeof(view.csbFmtownsUtilityParty.Champions[0].Name),
                         "%s", "DAMAGED");
                result = load_game_in_editor(&view);
                CHECK(created && result == M11_GAME_INPUT_REDRAW &&
                          view.csbFmtownsUtilityCsbDialogStage == 3 &&
                          strcmp(view.csbFmtownsUtilityParty.Champions[0].Name,
                                 "DAMAGED") == 0,
                      "F31E C06 F7051 reports a damaged save and keeps the party");
                /* OK goes back to the choice of game, CANCEL to the editor. */
                for (int i = 0; i < 2; ++i) {
                    (void)M11_GameView_HandlePointerButton(
                        &view, 160, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    for (int j = 0; j < 20; ++j) {
                        (void)M11_GameView_TickSessionTimerMs(&view, 20u);
                        (void)M11_GameView_AdvanceIdleTick(&view);
                    }
                }
                CHECK(!view.csbFmtownsUtilityCsbDialogStage &&
                          !view.csbFmtownsUtilityGameSourceDialogActive,
                      "F31E C06 returns to the editor after a damaged save");
                remove(utility_save_path);
                if (snprintf(utility_backup_path, sizeof(utility_backup_path),
                             "%s/CSBGAME.BAK", utility_dir) >= 0)
                    remove(utility_backup_path);
                rmdir(utility_dir);
            } else {
                CHECK(0, "F31E C06 GAME test can allocate an isolated temporary directory");
            }
            (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
        }
#endif
        result = M11_GameView_HandlePointerButton(
            &view, 50, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityLoadDialogActive &&
                  !view.csbFmtownsUtilityFilePickerActive,
              "F31E C06 LOAD CHAMPIONS opens its source GAME/PORTRAIT/CANCEL dialog");
        result = M11_GameView_HandlePointerButton(
            &view, 112, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityLoadDialogActive == 2 &&
                  !view.csbFmtownsUtilityGameSourceDialogActive &&
                  view.csbFmtownsUtilityAckVblanksRemaining == 5,
              "F31E F7004 GAME retains its inverted choice");
        (void)M11_GameView_TickSessionTimerMs(&view, 83u);
        CHECK(view.csbFmtownsUtilityLoadDialogActive == 2 &&
                  view.csbFmtownsUtilityAckVblanksRemaining == 1,
              "F31E F7004 waits four VBlanks");
        (void)M11_GameView_TickSessionTimerMs(&view, 1u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(view.csbFmtownsUtilityGameSourceDialogActive &&
                  view.csbFmtownsUtilitySourceFromEditor,
              "F31E F7004 GAME asks which saved game to load");
        (void)M11_GameView_HandlePointerButton(
            &view, 160, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_TickSessionTimerMs(&view, 84u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(view.csbFmtownsUtilityBound &&
                  !view.csbFmtownsUtilityGameSourceDialogActive &&
                  !view.csbFmtownsUtilitySourceFromEditor &&
                  !view.csbFmtownsSwitchBound,
              "F31E F7051 cancel returns to the editor after F7004");
        (void)M11_GameView_HandlePointerButton(
            &view, 50, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
        result = M11_GameView_HandlePointerButton(
            &view, 150, 132, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityLoadDialogActive == 4,
              "F31E F7004 CANCEL retains its inverted choice");
        (void)M11_GameView_TickSessionTimerMs(&view, 84u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(!view.csbFmtownsUtilityLoadDialogActive,
              "F31E F7004 CANCEL restores the editor");
        (void)M11_GameView_HandlePointerButton(
            &view, 50, 190, DM1_V1_MOUSE_MASK_LEFT_PC34);
        result = M11_GameView_HandlePointerButton(
            &view, 200, 112, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityLoadDialogActive == 3 &&
                  !view.csbFmtownsUtilityFilePickerActive,
              "F31E F7004 PORTRAIT retains its inverted choice");
        (void)M11_GameView_TickSessionTimerMs(&view, 84u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(!view.csbFmtownsUtilityLoadDialogActive &&
                  view.csbFmtownsUtilityFilePickerActive,
              "F31E C06 F7004 PORTRAIT enters the source-owned file picker");
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        CHECK(framebuffer[62u * 320u + 77u] == 2u &&
                  framebuffer[67u * 320u + 80u] == 15u,
              "F31E C06 file picker presents its real list and arrow raster");
        result = M11_GameView_HandlePointerButton(
            &view, 80, 63, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  !view.csbFmtownsUtilityFilePickerActive &&
                  strcmp(view.csbFmtownsUtilityParty.Champions[0].Name,
                         view.csbFmtownsUtilityPortraitCatalog.entries[0].portrait.name) == 0 &&
                  wait_box_passes(&view,
                      CSB_V1_FMTOWNS_UTILITY_MESSAGE_LOADING_CHAMPION),
              "F31E C06 F7002 imports the selected authenticated CMP into the party");
        result = M11_GameView_HandlePointerButton(
            &view, 290, 67, DM1_V1_MOUSE_MASK_LEFT_PC34);
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilitySelectedColor == 3u &&
                  framebuffer[70u * 320u + 285u] == 15u &&
                  framebuffer[70u * 320u + 288u] == 2u,
              "F31E C06 palette selection redraws the original selected swatch");
        /* CEDT006.C F7046 is the source C06 right-button path. Choose an
         * actual MINI.DAT pixel that is not G2274[3], rather than arranging a
         * fixture pattern, then prove the active native portrait changes. */
        memcpy(utility_portrait_before,
               view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
               sizeof(utility_portrait_before));
        CHECK(csb_v1_fmtowns_portrait_decode_packed(
                  utility_portrait_before, sizeof(utility_portrait_before),
                  portrait_pixels, sizeof(portrait_pixels)),
              "F31E C06 flood-fill source portrait decodes from actual MINI.DAT");
        for (tick = 0u; tick < sizeof(portrait_pixels); ++tick) {
            if (portrait_pixels[tick] != 2u) {
                utility_fill_x = (int)(tick % 32u);
                utility_fill_y = (int)(tick / 32u);
                break;
            }
        }
        result = M11_GameView_HandlePointerButton(
            &view, 157 + utility_fill_x * 3, 60 + utility_fill_y * 3,
            DM1_V1_MOUSE_MASK_RIGHT_PC34);
        CHECK(utility_fill_x >= 0 && utility_fill_y >= 0 &&
                  result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityPortraitModified[0] != 0u &&
                  memcmp(view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                         utility_portrait_before,
                         sizeof(utility_portrait_before)) != 0,
              "F31E C06 right-click flood fill updates a connected real MINI.DAT area");
        /* F7050's Undo invokes F7040 after forcing a reselection.
         * Start in the title field to distinguish its cursor from F7027's
         * end-of-name cursor. */
        (void)M11_GameView_HandlePointerButton(
            &view, 16, 104, DM1_V1_MOUSE_MASK_LEFT_PC34);
        result = M11_GameView_HandlePointerButton(
            &view, 230, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityPortraitModified[0] == 0u &&
                  memcmp(view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                         utility_portrait_before,
                         sizeof(utility_portrait_before)) == 0,
              "F31E C06 Undo restores the source-format flood-fill backup");
        CHECK(view.csbFmtownsUtilityEditField == 0 &&
                  view.csbFmtownsUtilityEditCharacterIndex ==
                      strlen(view.csbFmtownsUtilityParty.Champions[0].Name) &&
                  view.csbFmtownsUtilityTextCursorVisible,
              "F31E C06 Undo reselects the end of the champion name");
        result = M11_GameView_HandlePointerButton(
            &view, 157, 60, DM1_V1_MOUSE_MASK_LEFT_PC34);
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityPortraitModified[0] != 0u &&
                  framebuffer[60u * 320u + 157u] == 2u,
              "F31E C06 draw maps the selected source colour into MINI portrait bytes");
        result = M11_GameView_HandlePointerButton(
            &view, 230, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityPortraitModified[0] == 0u &&
                  memcmp(view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                         view.csbFmtownsUtilityOriginalPortraits[0],
                         CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES) == 0,
              "F31E C06 Undo swaps the original source-format portrait backup");
        result = M11_GameView_HandlePointerButton(
            &view, 230, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityPortraitModified[0] != 0u,
              "F31E C06 Undo keeps its source-style toggle backup");
        (void)M11_GameView_HandlePointerButton(
            &view, 16, 104, DM1_V1_MOUSE_MASK_LEFT_PC34);
        result = M11_GameView_HandlePointerButton(
            &view, 160, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityPortraitModified[0] == 0u &&
                  memcmp(view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                         view.csbFmtownsUtilityOriginalPortraits[0],
                         CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES) == 0,
              "F31E C06 Revert restores the original MINI portrait payload");
        CHECK(view.csbFmtownsUtilityEditField == 0 &&
                  view.csbFmtownsUtilityEditCharacterIndex ==
                      strlen(view.csbFmtownsUtilityParty.Champions[0].Name),
              "F31E C06 modified Revert reselects the end of the champion name");
        /* F7050 snapshots F7037 before F7046, including a same-colour
         * right-click. The second click replaces the earlier undo. */
        result = M11_GameView_HandlePointerButton(
            &view, 157 + utility_fill_x * 3, 60 + utility_fill_y * 3,
            DM1_V1_MOUSE_MASK_RIGHT_PC34);
        if (result == M11_GAME_INPUT_REDRAW) {
            uint8_t filled[CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES];
            memcpy(filled, view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                   sizeof(filled));
            result = M11_GameView_HandlePointerButton(
                &view, 157 + utility_fill_x * 3, 60 + utility_fill_y * 3,
                DM1_V1_MOUSE_MASK_RIGHT_PC34);
            CHECK(result == M11_GAME_INPUT_REDRAW &&
                      view.csbFmtownsUtilityUndoModified &&
                      memcmp(view.csbFmtownsUtilityUndoPortrait, filled,
                             sizeof(filled)) == 0,
                  "F31E C06 same-colour fill replaces the undo snapshot");
            result = M11_GameView_HandlePointerButton(
                &view, 230, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
            CHECK(result == M11_GAME_INPUT_REDRAW &&
                      view.csbFmtownsUtilityPortraitModified[0] &&
                      memcmp(view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                             filled, sizeof(filled)) == 0,
                  "F31E C06 Undo after same-colour fill retains the filled portrait");
            (void)M11_GameView_HandlePointerButton(
                &view, 160, 160, DM1_V1_MOUSE_MASK_LEFT_PC34);
        } else {
            CHECK(0, "F31E C06 prepares a filled portrait for same-colour undo");
        }
        result = M11_GameView_HandlePointerButton(
            &view, 300, 8, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW && view.csbFmtownsSwitchBound &&
                  !view.csbFmtownsUtilityBound,
              "F31E C06 Quit returns through AUTOEXEC to SWITCHTW");
        for (tick = 0u; tick < 80u && view.csbFmtownsSwitchVblanksRemaining != 0u;
             ++tick) {
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        CHECK(view.csbFmtownsSwitchVblanksRemaining == 0u,
              "F31E C06 return observes SWITCHTW's source VBlank wait");
        }
        (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
    } else if (getenv("FIRESTAFF_FMTOWNS_FONT_ROM")) {
        /* The Japanese page has no host text fallback.  It is available only
         * when the caller supplies the real FMT_FNT.ROM glyph device. */
        result = M11_GameView_HandlePointerButton(
            &view, 57, 59, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW && view.csbFmtownsUtilityBound &&
                  view.csbFmtownsUtilityJapaneseActive &&
                  M11_GameView_GetCsbFmtownsUtilityJapaneseFrame(
                      &view, &japanese_utility_frame, &japanese_utility_width,
                      &japanese_utility_height) && japanese_utility_frame &&
                  japanese_utility_width == 640 && japanese_utility_height == 400,
              "F31J Utility opens its ROM-bound native 640x400 C06 chooser");
        {
            /* White ink in the title and labels, measured in the
             * original F31J Tsugaru C06 capture after removing its 40-line
             * letterbox. The cursor is outside both rectangles. */
            static const struct {
                int x, y, width;
                uint32_t hash;
            } labels[] = {
                {142, 110, 352, UINT32_C(0x13c8b271)},
                {220, 158, 192, UINT32_C(0x1b28a321)},
                {244, 206, 144, UINT32_C(0xff40d469)},
                {276, 254,  80, UINT32_C(0x309937ad)}
            };
            for (size_t label = 0u; label < sizeof(labels) / sizeof(labels[0]);
                 ++label) {
                uint32_t hash = UINT32_C(2166136261);
                for (int row = 0; row < 32; ++row)
                    for (int col = 0; col < labels[label].width; ++col) {
                        uint8_t pixel = japanese_utility_frame[
                            (labels[label].y + row) * japanese_utility_width +
                            labels[label].x + col];
                        hash ^= pixel == 15u;
                        hash *= UINT32_C(16777619);
                    }
                CHECK(hash == labels[label].hash,
                      "F31J C06 mixed-width text matches original captured pixels");
            }
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        for (tick = 0u; tick < sizeof(framebuffer); ++tick) {
            const size_t y = tick / 320u;
            const size_t x = tick % 320u;
            if (framebuffer[tick] != japanese_utility_frame[
                    (y * 2u) * (size_t)japanese_utility_width + x * 2u]) {
                fprintf(stderr,
                        "NOTE: F31J C06 presentation does not retain the "
                        "source 640x400 raster\n");
                break;
            }
        }
        CHECK(tick == sizeof(framebuffer),
              "F31J C06 presentation maps the ROM-bound 640x400 chooser to M11");
        {
            M11_GameViewState *saved = malloc(sizeof(*saved));
            CHECK(saved != NULL, "Allocate isolated F31J editor input fixture");
            if (saved) {
                uint8_t decoded[CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT];
                *saved = view;
                /* Exercise the live input handlers on a copy of the admitted
                 * MINI party and portraits. No original save is written. */
                view.csbFmtownsUtilityGameSourceDialogActive = 0;
                view.csbFmtownsUtilityJapaneseEditorActive = 1;
                view.csbFmtownsUtilityParty = mini_party;
                view.csbFmtownsUtilityPortraitReceipt = mini_portraits;
                view.csbFmtownsUtilitySelectedChampion = 0u;
                view.csbFmtownsUtilityEditField = 0;
                view.csbFmtownsUtilityTextCursorVisible = 1;
                memset(view.csbFmtownsUtilityParty.Champions[0].Name, 0,
                       sizeof(view.csbFmtownsUtilityParty.Champions[0].Name));
                memcpy(view.csbFmtownsUtilityParty.Champions[0].Name, "\x82\xa0" "A", 3u);
                {
                    CSB_V1_FmtownsUtilityJapaneseFileDialogReceipt dialog;
                    CHECK(csb_v1_fmtowns_utility_japanese_file_dialog_open(
                              &view.csbFmtownsUtilityHandoffReceipt, &dialog) &&
                          dialog.valid && dialog.choices[4] == '\n' &&
                          dialog.choices[11] == '\n',
                          "F31J C06 file dialogs bind the original G7064 labels");
                    result = M11_GameView_HandlePointerButton(
                        &view, 300, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              view.csbFmtownsUtilitySaveDialogActive &&
                              !M11_GameView_CsbFmtownsUtilityTextInputActive(&view),
                          "F31J F7001 owns the native save dialog");
                    result = M11_GameView_HandlePointerButton(
                        &view, 320, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              view.csbFmtownsUtilitySaveDialogActive == 7 &&
                              view.csbFmtownsUtilityAckVblanksRemaining == 5,
                          "F31J F7001 CANCEL retains its inverted choice");
                    (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                    (void)M11_GameView_AdvanceIdleTick(&view);
                    CHECK(!view.csbFmtownsUtilitySaveDialogActive,
                          "F31J F7001 cancel returns to the editor");
                    {
                        char name[sizeof(view.csbFmtownsUtilityParty.Champions[0].Name)];
                        CSB_V1_FmtownsUtilityLoadStatusReceipt error;
                        memcpy(name, view.csbFmtownsUtilityParty.Champions[0].Name,
                               sizeof(name));
                        view.csbFmtownsUtilityParty.Champions[0].Name[0] = '\0';
                        CHECK(csb_v1_fmtowns_utility_japanese_empty_name_status_open(
                                  &view.csbFmtownsUtilityHandoffReceipt, &error) &&
                                  error.valid,
                              "F31J G7081 and G7060 bind to the original utility");
                        CHECK(messages_bind(&view.csbFmtownsUtilityHandoffReceipt),
                              "F31J wait and error messages come from the original utility");
                        result = M11_GameView_HandlePointerButton(
                            &view, 300, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(result == M11_GAME_INPUT_REDRAW &&
                                  view.csbFmtownsUtilitySaveDialogActive == 2,
                              "F31J F7001 rejects an empty selected name before GAME/PORTRAIT");
                        (void)M11_GameView_HandlePointerButton(
                            &view, 224, 224, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(view.csbFmtownsUtilitySaveDialogActive == 2,
                              "F31J G7081 ignores clicks outside OK");
                        result = M11_GameView_HandlePointerButton(
                            &view, 320, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(result == M11_GAME_INPUT_REDRAW &&
                                  view.csbFmtownsUtilitySaveDialogActive == 4 &&
                                  view.csbFmtownsUtilityAckVblanksRemaining == 5,
                              "F31J G7081 OK is inverted during acknowledgement");
                        (void)M11_GameView_HandlePointerButton(
                            &view, 320, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        (void)M11_GameView_TickSessionTimerMs(&view, 83u);
                        CHECK(view.csbFmtownsUtilitySaveDialogActive == 4 &&
                                  view.csbFmtownsUtilityAckVblanksRemaining == 1,
                              "F31J G7081 retains OK through four VBlanks");
                        (void)M11_GameView_TickSessionTimerMs(&view, 1u);
                        CHECK(!view.csbFmtownsUtilitySaveDialogActive &&
                                  !view.csbFmtownsUtilityAckVblanksRemaining,
                              "F31J G7081 restores the editor after five VBlanks");
                        memcpy(view.csbFmtownsUtilityParty.Champions[0].Name, name,
                               sizeof(name));
                    }
#ifndef _WIN32
                    /* F7001 GAME uses a private M746 destination. Original
                     * MINI.DAT and the editor's admitted media stay read-only. */
                    {
                        char dir[] = "firestaff-csb-f31j-game-XXXXXX";
                        char path[FSP_PATH_MAX], backup[FSP_PATH_MAX];
                        const char *old_path = getenv("FIRESTAFF_QUICKSAVE_PATH");
                        char *saved_path = old_path ? strdup(old_path) : NULL;
                        int ready = (!old_path || saved_path) && mkdtemp(dir) != NULL;
                        CHECK(ready, "F31J GAME allocates a private save medium");
                        if (ready) {
                            CSB_V1_FmtownsGameHandoffReceipt game;
                            CSB_V1_FmtownsUserSaveReceipt save;
                            CSB_V1_FmtownsStartupState loaded;
                            const CSB_V1_BootProfile *bp =
                                (const CSB_V1_BootProfile *)view.csbBootProfile;
                            int n = snprintf(path, sizeof(path), "%s/CSBGAME.DAT", dir);
                            int m = snprintf(backup, sizeof(backup), "%s/CSBGAME.BAK", dir);
                            int selected = n > 0 && (size_t)n < sizeof(path) &&
                                m > 0 && (size_t)m < sizeof(backup) &&
                                test_set_env("FIRESTAFF_QUICKSAVE_PATH", path);
                            CHECK(selected, "F31J GAME binds only the private save slot");
                            memset(&game, 0, sizeof(game));
                            memset(&save, 0, sizeof(save));
                            memset(&loaded, 0, sizeof(loaded));
                            if (selected) {
                                /* F7052 checks the whole party before opening M746.
                                 * This remains independent of F7074's OK timing. */
                                CSB_V1_PartyState saved_party = view.csbFmtownsUtilityParty;
                                view.csbFmtownsUtilityParty.ChampionCount = 2;
                                strcpy(view.csbFmtownsUtilityParty.Champions[0].Name, "DUP");
                                strcpy(view.csbFmtownsUtilityParty.Champions[1].Name, "DUP");
                                (void)M11_GameView_HandlePointerButton(
                                    &view, 300, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                                result = M11_GameView_HandlePointerButton(
                                    &view, 224, 224, DM1_V1_MOUSE_MASK_LEFT_PC34);
                                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                                (void)M11_GameView_AdvanceIdleTick(&view);
                                CHECK(result == M11_GAME_INPUT_REDRAW &&
                                          view.csbFmtownsUtilitySaveDialogActive == 3 &&
                                          !FSP_FileExists(path),
                                      "F31J F7076 rejects duplicate names before opening M746");
                                view.csbFmtownsUtilityParty = saved_party;
                                view.csbFmtownsUtilitySaveDialogActive = 0;
                                result = M11_GameView_HandlePointerButton(
                                    &view, 300, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                                CHECK(result == M11_GAME_INPUT_REDRAW &&
                                          view.csbFmtownsUtilitySaveDialogActive,
                                      "F31J F7001 opens before GAME");
                                {
                                    const CSB_V1_DungeonData *live =
                                        csb_v1_dungeon_get_current();
                                    const uint8_t *raw = live ? live->raw_data : NULL;
                                    int level = csb_v1_dungeon_get_current_level();
                                    result = M11_GameView_HandlePointerButton(
                                        &view, 224, 224, DM1_V1_MOUSE_MASK_LEFT_PC34);
                                    (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                                    (void)M11_GameView_AdvanceIdleTick(&view);
                                    CHECK(csb_v1_dungeon_get_current() == live &&
                                              (!live || live->raw_data == raw) &&
                                              csb_v1_dungeon_get_current_level() == level,
                                          "F31J F7001 GAME preserves the live dungeon owner");
                                }
                                CHECK(result == M11_GAME_INPUT_REDRAW &&
                                          strcmp(view.lastOutcome, "GAME SAVED") == 0 &&
                                          wait_box_passes(&view,
                                              CSB_V1_FMTOWNS_UTILITY_MESSAGE_SAVING_GAME),
                                      "F31J F7001 GAME executes F7052");
                                CHECK(csb_v1_fmtowns_game_handoff_open(
                                          bp, CSB_FMTOWNS_SWITCH_JAPANESE, &game) &&
                                          csb_v1_fmtowns_game_user_save_open(
                                              bp, &game, path, &save) &&
                                          save.valid && save.platform == 8u &&
                                          csb_v1_fmtowns_game_load_user_save_state(
                                              &save, &loaded) && loaded.valid &&
                                          memcmp(loaded.party.Champions[0].Name,
                                              view.csbFmtownsUtilityParty.Champions[0].Name,
                                              sizeof(loaded.party.Champions[0].Name)) == 0,
                                      "F31J GAME is a Japanese F0435-readable save with the edited name");
                                csb_v1_fmtowns_game_startup_state_free(&loaded);
                            }
                            (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", saved_path);
                            if (selected) {
                                remove(path);
                                remove(backup);
                            }
                            rmdir(dir);
                        }
                        free(saved_path);
                    }
                    {
                        char dir[] = "firestaff-csb-f31j-portrait-XXXXXX";
                        char root[FSP_PATH_MAX], path[FSP_PATH_MAX], portraits[FSP_PATH_MAX];
                        char original_name[sizeof(view.csbFmtownsUtilityParty.Champions[0].Name)];
                        const char *old_root = getenv("FIRESTAFF_ORIGINALS_DIR");
                        char *saved_root = old_root ? strdup(old_root) : NULL;
                        int ready = (!old_root || saved_root) && mkdtemp(dir) != NULL;
                        CHECK(ready, "F31J portrait test allocates a private medium");
                        if (ready) {
                            snprintf(root, sizeof(root), "%s/data", dir);
                            snprintf(portraits, sizeof(portraits), "%s/portraits", dir);
                            snprintf(path, sizeof(path), "%s/TESTNAM.CMP", portraits);
                            ready = test_set_env("FIRESTAFF_ORIGINALS_DIR", root);
                            CHECK(ready, "F31J portrait test selects its private medium");
                            if (ready) {
                                memcpy(original_name, view.csbFmtownsUtilityParty.Champions[0].Name,
                                       sizeof(original_name));
                                memset(view.csbFmtownsUtilityParty.Champions[0].Name, 0,
                                       sizeof(original_name));
                                memcpy(view.csbFmtownsUtilityParty.Champions[0].Name, "TESTNAM", 7u);
                                csb_v1_fmtowns_utility_cmp_header_init(
                                    1u, 8u, &view.csbFmtownsUtilityCmpHeader);
                                view.csbFmtownsUtilitySelectedChampion = 0u;
                                result = M11_GameView_HandlePointerButton(
                                    &view, 300, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                                CHECK(result == M11_GAME_INPUT_REDRAW &&
                                          view.csbFmtownsUtilitySaveDialogActive,
                                      "F31J F7001 opens before saving a portrait");
                                result = M11_GameView_HandlePointerButton(
                                    &view, 400, 224, DM1_V1_MOUSE_MASK_LEFT_PC34);
                                (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                                (void)M11_GameView_AdvanceIdleTick(&view);
                                {
                                    FILE *file = fopen(path, "rb");
                                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                                              file && wait_box_passes(&view,
                                                  CSB_V1_FMTOWNS_UTILITY_MESSAGE_SAVING_CHAMPION),
                                          "F31J F7001 PORTRAIT writes the private medium");
                                    if (file) fclose(file);
                                }
                                memcpy(view.csbFmtownsUtilityParty.Champions[0].Name,
                                       original_name, sizeof(original_name));
                                (void)test_set_env("FIRESTAFF_ORIGINALS_DIR", saved_root);
                            }
                            remove(path);
                            rmdir(portraits);
                            rmdir(dir);
                        }
                        free(saved_root);
                    }
#endif
                    result = M11_GameView_HandlePointerButton(
                        &view, 100, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              view.csbFmtownsUtilityLoadDialogActive,
                          "F31J F7004 owns the native load dialog");
                    result = M11_GameView_HandlePointerButton(
                        &view, 224, 224, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              view.csbFmtownsUtilityLoadDialogActive == 2 &&
                              !view.csbFmtownsUtilityGameSourceDialogActive,
                          "F31J F7004 GAME retains its inverted choice");
                    (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                    (void)M11_GameView_AdvanceIdleTick(&view);
                    CHECK(!view.csbFmtownsUtilityLoadDialogActive &&
                              view.csbFmtownsUtilityGameSourceDialogActive &&
                              view.csbFmtownsUtilitySourceFromEditor,
                          "F31J F7004 GAME asks which saved game to load");
                    (void)M11_GameView_HandlePointerButton(
                        &view, 320, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                    (void)M11_GameView_AdvanceIdleTick(&view);
                    CHECK(view.csbFmtownsUtilityJapaneseEditorActive &&
                              !view.csbFmtownsUtilitySourceFromEditor &&
                              !view.csbFmtownsUtilityGameSourceDialogActive,
                          "F31J F7051 cancel returns to the editor");
                    result = M11_GameView_HandlePointerButton(
                        &view, 100, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              view.csbFmtownsUtilityLoadDialogActive,
                          "F31J F7004 resumes after source cancel");
                    result = M11_GameView_HandlePointerButton(
                        &view, 320, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_REDRAW &&
                              view.csbFmtownsUtilityLoadDialogActive == 4 &&
                              view.csbFmtownsUtilityAckVblanksRemaining == 5,
                          "F31J F7004 CANCEL retains its inverted choice");
                    (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                    (void)M11_GameView_AdvanceIdleTick(&view);
                    CHECK(!view.csbFmtownsUtilityLoadDialogActive,
                          "F31J F7004 cancel returns to the editor");
                    if (view.csbFmtownsUtilityPortraitCatalog.valid) {
                        (void)M11_GameView_HandlePointerButton(
                            &view, 100, 380, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        result = M11_GameView_HandlePointerButton(
                            &view, 400, 224, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(result == M11_GAME_INPUT_REDRAW &&
                                  view.csbFmtownsUtilityLoadDialogActive == 3 &&
                                  !view.csbFmtownsUtilityFilePickerActive,
                              "F31J F7004 PORTRAIT retains its inverted choice");
                        (void)M11_GameView_TickSessionTimerMs(&view, 84u);
                        (void)M11_GameView_AdvanceIdleTick(&view);
                        CHECK(!view.csbFmtownsUtilityLoadDialogActive &&
                                  view.csbFmtownsUtilityFilePickerActive,
                              "F31J F7004 PORTRAIT opens the picker after five VBlanks");
                        (void)M11_GameView_HandlePointerButton(
                            &view, 400, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    }
                }
                result = M11_GameView_HandlePointerButton(
                    &view, 580, 134, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          view.csbFmtownsUtilitySelectedColor == 3u,
                      "F31J editor selects the native doubled-coordinate swatch");
                result = M11_GameView_HandlePointerButton(
                    &view, 314, 120, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          csb_v1_fmtowns_portrait_decode_packed(
                              view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                              CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, decoded, sizeof(decoded)) &&
                          decoded[0] == 2u,
                      "F31J portrait input uses the source swatch mapping");
                result = M11_GameView_HandlePointerMove(&view, 320, 120);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          csb_v1_fmtowns_portrait_decode_packed(
                              view.csbFmtownsUtilityPortraitReceipt.source_bytes[0],
                              CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES, decoded, sizeof(decoded)) &&
                          decoded[1] == 2u &&
                          memcmp(view.csbFmtownsUtilityUndoPortrait, mini_portraits.source_bytes[0],
                                 sizeof(view.csbFmtownsUtilityUndoPortrait)) == 0,
                      "F31J F7045 held motion paints without replacing the stroke undo");
                CHECK(M11_GameView_HandlePointerMove(&view, 321, 121) == M11_GAME_INPUT_IGNORED,
                      "F31J F7045 ignores motion within the same source pixel");
                (void)M11_GameView_HandlePointerButtonRelease(
                    &view, 320, 120, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(!view.csbFmtownsUtilityStrokeActive &&
                          M11_GameView_HandlePointerMove(&view, 326, 120) == M11_GAME_INPUT_IGNORED,
                      "F31J F7045 stops painting after release");
                (void)M11_GameView_HandlePointerButton(
                    &view, 314, 120, DM1_V1_MOUSE_MASK_LEFT_PC34);
                (void)M11_GameView_HandlePointerMove(&view, 0, 0);
                CHECK(!view.csbFmtownsUtilityStrokeActive &&
                          M11_GameView_HandlePointerMove(&view, 326, 120) == M11_GAME_INPUT_IGNORED,
                      "F31J F7045 ends the stroke when the pointer leaves the zoom box");
                view.csbFmtownsUtilityEditCharacterIndex = 3u;
                (void)M11_GameView_HandleCsbFmtownsUtilityTextKey(
                    &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_LEFT);
                result = M11_GameView_HandleCsbFmtownsUtilityTextKey(
                    &view, M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_BACKSPACE);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          strcmp(view.csbFmtownsUtilityParty.Champions[0].Name, "A") == 0 &&
                          view.csbFmtownsUtilityEditCharacterIndex == 0u,
                      "F31J text input preserves complete Shift-JIS glyphs");
                memcpy(view.csbFmtownsUtilityParty.Champions[0].Name, "ABCDEFG", 8u);
                view.csbFmtownsUtilityEditCharacterIndex = 2u;
                result = M11_GameView_ConsumeCsbFmtownsUtilityTextInput(&view, "X");
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          strcmp(view.csbFmtownsUtilityParty.Champions[0].Name, "ABXCDEF") == 0 &&
                          view.csbFmtownsUtilityEditCharacterIndex == 3u,
                      "F31J F7041 inserts at the seven-byte limit and discards the tail");
                memcpy(view.csbFmtownsUtilityParty.Champions[0].Title,
                       "ABCDEFGHIJKLMNOPQRS", 20u);
                view.csbFmtownsUtilityEditField = 1;
                view.csbFmtownsUtilityEditCharacterIndex = 18u;
                result = M11_GameView_ConsumeCsbFmtownsUtilityTextInput(&view, "X");
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          strcmp(view.csbFmtownsUtilityParty.Champions[0].Title,
                                 "ABCDEFGHIJKLMNOPQRX") == 0,
                      "F31J F7041 inserts at the nineteen-byte title limit");
                view = *saved;
                free(saved);
            }
        }
        /* This fixture has no CSBGAME slot. Select a path beneath a
         * nonexistent directory without creating or changing any save. */
        CHECK(test_set_env("FIRESTAFF_QUICKSAVE_PATH",
                           "firestaff-no-such-fixture-dir/CSBGAME.DAT"),
              "F31J C06 missing-save fixture selects an isolated absent path");
        result = M11_GameView_HandlePointerButton(
            &view, 320, 204, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  !view.csbFmtownsUtilityGameSourceDialogActive &&
                  view.csbFmtownsUtilityCsbDialogStage == 19,
              "F31J C06 requests the absent CSB save disk");
        result = M11_GameView_HandlePointerButton(
            &view, 220, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityCsbDialogStage == 20,
              "F31J disk OK inverts the selected box");
        (void)M11_GameView_HandlePointerButton(
            &view, 400, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_TickSessionTimerMs(&view, 83u);
        CHECK(view.csbFmtownsUtilityCsbDialogStage == 20,
              "F31J disk OK ignores input during its five VBlanks");
        (void)M11_GameView_TickSessionTimerMs(&view, 1u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(view.csbFmtownsUtilityCsbDialogStage == 1,
              "F31J disk OK opens the missing-file dialog");
        result = M11_GameView_HandlePointerButton(
            &view, 220, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityCsbDialogStage == 24,
              "F31J missing-file retry inverts the selected box");
        (void)M11_GameView_HandlePointerButton(
            &view, 400, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_TickSessionTimerMs(&view, 83u);
        CHECK(view.csbFmtownsUtilityCsbDialogStage == 24,
              "F31J missing-file retry ignores input during acknowledgement");
        (void)M11_GameView_TickSessionTimerMs(&view, 1u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(
                  view.csbFmtownsUtilityCsbDialogStage == 19,
              "F31J retry requests the absent disk again");
        result = M11_GameView_HandlePointerButton(
            &view, 400, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityCsbDialogStage == 21,
              "F31J disk cancel inverts the selected box");
        (void)M11_GameView_TickSessionTimerMs(&view, 84u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(
                  view.csbFmtownsUtilityGameSourceDialogActive &&
                  view.csbFmtownsUtilityCsbDialogStage == 0,
              "F31J disk cancel returns to the source chooser");
        (void)M11_GameView_HandlePointerButton(
            &view, 320, 204, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_HandlePointerButton(
            &view, 220, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_TickSessionTimerMs(&view, 84u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        result = M11_GameView_HandlePointerButton(
            &view, 400, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW &&
                  view.csbFmtownsUtilityCsbDialogStage == 25,
              "F31J missing-file cancel inverts the selected box");
        (void)M11_GameView_HandlePointerButton(
            &view, 220, 270, DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_TickSessionTimerMs(&view, 84u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(
                  view.csbFmtownsUtilityGameSourceDialogActive &&
                  view.csbFmtownsUtilityCsbDialogStage == 0,
              "F31J C06 cancel returns from the retry dialog");
        (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
        result = M11_GameView_HandlePointerButton(
            &view, 320, 252, DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(result == M11_GAME_INPUT_REDRAW && view.csbFmtownsSwitchBound &&
                  !view.csbFmtownsUtilityBound &&
                  view.csbFmtownsSwitchLanguage == CSB_FMTOWNS_SWITCH_JAPANESE,
              "F31J C06 cancel returns through the Japanese AUTOEXEC/SWITCHTW route");
        for (tick = 0u; tick < 80u && view.csbFmtownsSwitchVblanksRemaining != 0u;
             ++tick) {
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        CHECK(view.csbFmtownsSwitchVblanksRemaining == 0u,
              "F31J C06 return observes SWITCHTW's source VBlank wait");
    }

    /* ReDMCSB SWITCH.C F2279 registers G4171 at (47,105), 62x39. */
    result = M11_GameView_HandlePointerButton(&view, 52, 110,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(result == M11_GAME_INPUT_REDRAW,
          "SWITCHTW Game rectangle is handled as a modal source action");
    CHECK(view.csbFmtownsGameHandoffReceipt.valid &&
              view.csbFmtownsGameHandoffReceipt.executable_verified &&
              strcmp(view.csbFmtownsGameHandoffReceipt.executable_name,
                     expected_program) == 0 &&
              view.csbStartupRuntimeAssetSession &&
              view.csbState.startup_entrance_active &&
              !view.csbState.startup_title_active,
          "Game click opens only the verified language-owned entrance owner");
    /* REDRAW can also mean a modal click was handled without binding Game.
     * The remaining probes require the verified entrance and runtime
     * session. Never draw or dereference a failed handoff. */
    if (result != M11_GAME_INPUT_REDRAW || !view.csbBootProfile ||
        !view.csbFmtownsGameHandoffReceipt.valid ||
        !view.csbFmtownsGameHandoffReceipt.executable_verified ||
        !view.csbStartupRuntimeAssetSession ||
        !view.csbState.startup_entrance_active ||
        view.csbState.startup_title_active) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    CHECK(csb_v1_fmtowns_game_entrance_music_track(
              &view.csbFmtownsGameHandoffReceipt, &entrance_music_track) &&
              entrance_music_track ==
                  CSB_V1_FMTOWNS_GAME_ENTRANCE_CDDA_TRACK &&
              entrance_music_track == 2u,
          "F31 Game handoff resolves C0_MUSIC_ENTRANCE to original CD-DA track 02");
    CHECK(M11_Audio_IsAvailable(&view.audioState) &&
              view.audioState.cddaStream &&
              view.csbFmtownsCddaPlaying && view.audioState.cddaPlaying &&
              !view.csbFmtownsCddaPaused && !view.audioState.cddaPaused &&
              view.csbFmtownsCddaSourceMsRemaining > 0u,
          "F31 Game handoff queues selected original CUE/IMG PCM in the live CD-DA stream");
    if (view.csbFmtownsCddaPlaying &&
        view.csbFmtownsCddaSourceMsRemaining > 1000u) {
        uint32_t remaining = view.csbFmtownsCddaSourceMsRemaining;
        (void)M11_GameView_TickSessionTimerMs(&view, 1000u);
        CHECK(view.csbState.startup_entrance_active &&
                  view.csbFmtownsCddaSourceMsRemaining == remaining - 1000u,
              "F31 CDDA advances during the entrance wait");
        M11_GameView_SetPauseReason(&view, M11_GAME_PAUSE_REASON_FOCUS, 1);
        (void)M11_GameView_TickSessionTimerMs(&view, 5000u);
        CHECK(view.csbFmtownsCddaSourceMsRemaining == remaining - 1000u,
              "F31 focus pause preserves the CDDA position");
        M11_GameView_SetPauseReason(&view, M11_GAME_PAUSE_REASON_FOCUS, 0);
    }
    {
        const CSB_V1_BootProfile *text_profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        CHECK(text_profile && text_profile->runtime.object_name_table_valid &&
                  text_profile->runtime.action_name_table_valid &&
                  text_profile->runtime.object_names[0][0] != '\0' &&
                  strcmp(csb_v1_runtime_action_name_c699(
                             &text_profile->runtime, 0u), "N") == 0 &&
                  strcmp(csb_v1_runtime_action_name_c699(
                             &text_profile->runtime, 3u), "X") == 0 &&
                  (language != CSB_FMTOWNS_SWITCH_JAPANESE ||
                   (unsigned char)csb_v1_runtime_action_name_c699(
                       &text_profile->runtime, 1u)[0] >= 0x80u) &&
                  (language == CSB_FMTOWNS_SWITCH_JAPANESE ||
                   strcmp(csb_v1_runtime_action_name_c699(
                              &text_profile->runtime, 1u), "BLOCK") == 0),
              "F31 live runtime owns edition-native M564 and DYNA_BUTTONS text");
    }
    CHECK(view.csbFmtownsGameHandoffReceipt.entrance_palette_verified &&
              view.csbFmtownsGameHandoffReceipt.dungeon_palettes_verified &&
              view.csbFmtownsEntrancePaletteValid &&
              view.csbFmtownsDungeonPalettesValid &&
              view.csbFmtownsEntrancePaletteRgb6[1][0] == 0x1bu &&
              view.csbFmtownsEntrancePaletteRgb6[1][1] == 0x1bu &&
              view.csbFmtownsEntrancePaletteRgb6[1][2] == 0x1bu &&
              view.csbFmtownsEntrancePaletteRgb6[8][2] == 0x13u &&
              view.csbFmtownsEntrancePaletteRgb6[8][2] !=
                  view.csbFmtownsSwitchReceipt.palette[8].blue6,
          "F31 Game replaces SWITCHTW C26 with source C28_ENTRANCE_CSB");
    entrance_top = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 28 : 30;
    live_frame_nonblack = 0;
    memset(framebuffer, 0, sizeof(framebuffer));
    f31_draw_source_frame(&view, framebuffer, 320, 200);
    {
        CSB_V1_StartupRenderState_PC34 closed_state;
        CSB_V1_StartupRenderPlan_PC34 closed_plan;
        CSB_V1_StartupRuntimeHostSurfaceReceipt_PC34 closed_surface;

        memset(&closed_state, 0, sizeof(closed_state));
        memset(&closed_plan, 0, sizeof(closed_plan));
        memset(&closed_surface, 0, sizeof(closed_surface));
        closed_state.entrance_active = 1;
        closed_state.entrance_source_step =
            view.csbState.startup_entrance_source_step;
        CHECK(csb_v1_startup_source_render_plan_from_state_pc34(
                  &closed_state, &closed_plan) &&
                  closed_plan.surface ==
                      CSB_V1_STARTUP_RENDER_ENTRANCE_CLOSED_PC34 &&
                  csb_v1_boot_startup_runtime_host_surface_receipt_from_session_pc34(
                      (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                          view.csbStartupRuntimeAssetSession,
                      &closed_plan, 1u, &closed_surface) &&
                  closed_surface.valid &&
                  closed_surface.host_surface ==
                      CSB_V1_STARTUP_RUNTIME_HOST_SURFACE_ENTRANCE_PC34 &&
                  closed_surface.raster.entrance_composited &&
                  closed_surface.raster.door_composited &&
                  closed_surface.raster.source_surface_count == 3 &&
                  closed_surface.raster.pixels,
              "F31 Game handoff retains authenticated entrance source surfaces");
        if (closed_surface.frame.left_door_surface &&
            closed_surface.frame.right_door_surface) {
            const CSB_V1_StartupRuntimeSurface_PC34 *left =
                closed_surface.frame.left_door_surface;
            const CSB_V1_StartupRuntimeSurface_PC34 *right =
                closed_surface.frame.right_door_surface;
            int matches = left->pixels && right->pixels;
            for (int y = 0; matches && y < 161; ++y)
                for (int x = 0; x < 232; ++x) {
                    unsigned char expected = x < 104
                        ? left->pixels[y * 105 + x]
                        : right->pixels[y * 128 + x - 104];
                    if (framebuffer[(entrance_top + y) * 320 + x] != expected) {
                        matches = 0;
                        break;
                    }
                }
            CHECK(matches, "F31 closed C430/C431 use native C427 origin and right overlap");
        } else CHECK(0, "F31 closed door source surfaces");
        csb_v1_boot_startup_runtime_host_surface_receipt_release_pc34(
            &closed_surface);
    }
    CHECK(M11_GameView_GetPresentationSpecialPalette(&view) == -1,
          "F31 C004 rejects the PC3.4 special palette and retains its native DAC state");
    CHECK(M11_Render_CopyIndexedPaletteRgb6(presented_palette) &&
              memcmp(presented_palette,
                     view.csbFmtownsEntrancePaletteRgb6,
                     sizeof(view.csbFmtownsEntrancePaletteRgb6)) == 0,
          "F31 C004 raster is presented through C28_ENTRANCE_CSB, not SWITCHTW's red C26 palette");
    /* A direct --game session ends at the game boundary. The host consumes
     * RETURN_TO_MENU by exiting instead of opening the launcher. */
    view.directCliLaunch = 1;
    result = M11_GameView_HandlePointerButton(&view, 250, 110,
                                              DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(result == M11_GAME_INPUT_RETURN_TO_MENU &&
              view.csbState.startup_entrance_active && !view.csbFmtownsSwitchBound,
          "F31 C216 ends a direct game without entering SWITCHTW");
    view.directCliLaunch = 0;
    /* COMMAND.C C434/C216 ends CHTWE/CHTWJ. The retail AUTOEXEC.BAT
     * returns an interactive session to the selected SWITCHTW loop. */
    result = M11_GameView_HandlePointerButton(&view, 250, 110,
                                              DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(result == M11_GAME_INPUT_REDRAW && view.csbFmtownsSwitchBound &&
              view.csbFmtownsSwitchVblanksRemaining == 60u &&
              !view.csbState.startup_entrance_active &&
              view.csbState.startup_title_active && !view.csbStartupRuntimeAssetSession,
          "F31 C216 returns to the native SWITCHTW loop");
    for (tick = 0u; tick < 80u && view.csbFmtownsSwitchVblanksRemaining; ++tick)
        (void)M11_GameView_AdvanceIdleTick(&view);
    result = M11_GameView_HandlePointerButton(&view, 52, 110,
                                              DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(result == M11_GAME_INPUT_REDRAW && view.csbState.startup_entrance_active &&
              view.csbStartupRuntimeAssetSession && !view.csbFmtownsSwitchBound,
          "F31 Game can reenter after quitting to SWITCHTW");
    /* CHTWE/CHTWJ reaches the native C004 Entrance page without the PC
     * TITLE.C session.  Its C407 box is nevertheless the original C200
     * primary-mouse command (COMMAND.C:342; layout-696 (244,45) 55x14).
     * Exercise the real F31E/F31J Game handoff through that visible box,
     * rather than using a host-only keyboard shortcut. */
    /* F0441 C436 is selected before F0022(20). C000 skips F0438,
     * so missing or damaged saves reach F0435 with the doors still shut. */
    {
        char directory[] = "firestaff-csb-resume-XXXXXX";
        char path[sizeof(directory) + sizeof("/CSBGAME.DAT")];
        int ready = 0, rx = -1, ry = -1;
        const CSB_V1_BootProfile *profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
#ifdef _WIN32
        if (_mktemp_s(directory, sizeof(directory)) == 0 &&
            _mkdir(directory) == 0) ready = 1;
#else
        if (mkdtemp(directory)) ready = 1;
#endif
        if (ready) {
            int n = snprintf(path, sizeof(path), "%s/CSBGAME.DAT", directory);
            ready = n > 0 && (size_t)n < sizeof(path) &&
                test_set_env("FIRESTAFF_QUICKSAVE_PATH", path);
        }
        if (profile) {
            for (int y = 0; y < 200 && rx < 0; ++y)
                for (int x = 0; x < 320; ++x)
                    if (csb_v1_fmtowns_entrance_primary_command_at_point(
                            profile->fmtowns_layout696_bytes,
                            profile->fmtowns_layout696_size, x, y) == 202) {
                        rx = x; ry = y; break;
                    }
        }
        CHECK(ready && rx >= 0, "F31 resume fixture has an isolated slot and native C409");
        if (ready && rx >= 0) {
            for (int damaged = 0; damaged < 2; ++damaged) {
                int ticks = 0, closed = 1;
                if (damaged) {
                    int written = write_damaged_file(path);
                    CHECK(written, "F31 resume fixture creates a damaged private slot");
                    if (!written) break;
                }
                result = M11_GameView_HandlePointerButton(
                    &view, rx, ry, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(result == M11_GAME_INPUT_REDRAW &&
                          view.csbFmtownsResumePending &&
                          view.csbState.startup_entrance_opening_delay_ticks == 20 &&
                          !view.csbFmtownsResumeDialogActive,
                      "F31 resume selects C436 before the load");
                /* F0441:885-903 selects C436 (the second C011 row).
                 * Compare the actual live page before and midway through
                 * F0022's wait with the source-owned button pixels. */
                {
                    const M11_AssetSlot *buttons =
                        M11_AssetLoader_Load(&view.assetLoader, 11u);
                    uint8_t expected[320 * 200], enter[320 * 200];
                    int valid;
                    memset(expected, 0xff, sizeof(expected));
                    memset(enter, 0xff, sizeof(enter));
                    valid = buttons && buttons->loaded && buttons->pixels &&
                        csb_v1_fmtowns_entrance_button_blit(
                            profile->fmtowns_layout696_bytes,
                            profile->fmtowns_layout696_size, buttons->pixels,
                            buttons->width, buttons->height, 1, expected, sizeof(expected)) &&
                        csb_v1_fmtowns_entrance_button_blit(
                            profile->fmtowns_layout696_bytes,
                            profile->fmtowns_layout696_size, buttons->pixels,
                            buttons->width, buttons->height, 0, enter, sizeof(enter));
                    int distinct = 0;
                    for (size_t i = 0; valid && i < sizeof(expected); ++i)
                        if (expected[i] != 0xff && expected[i] != enter[i]) distinct = 1;
                    CHECK(valid && distinct, "F31 C436 and C435 have distinct native pixels");
                    while (view.csbFmtownsResumePending && ticks < 32) {
                        if (ticks == 0 || ticks == 10) {
                            int matches = valid && distinct;
                            memset(framebuffer, 0, sizeof(framebuffer));
                            f31_draw_source_frame(&view, framebuffer, 320, 200);
                            for (size_t i = 0; matches && i < sizeof(expected); ++i)
                                if (expected[i] != 0xff && framebuffer[i] != expected[i])
                                    matches = 0;
                            CHECK(matches, "F31 live resume retains C436 throughout the delay");
                        }
                        if (view.csbState.startup_entrance_opening_step != 0 ||
                            view.csbFmtownsEntranceFinalFrame) closed = 0;
                        (void)M11_GameView_AdvanceIdleTick(&view);
                        ++ticks;
                        if (view.csbFmtownsResumePending &&
                            view.csbFmtownsResumeDialogActive) closed = 0;
                    }
                }
                CHECK(ticks == 21 && closed && !view.csbFmtownsResumePending &&
                          !view.csbState.startup_entrance_opening_active &&
                          view.csbState.startup_entrance_active &&
                          view.csbFmtownsResumeDialogActive ==
                              (damaged ? 3 : (language == CSB_FMTOWNS_SWITCH_JAPANESE ? 2 : 1)),
                      "F31 resume waits 20 VBlanks without opening doors before F0435 failure");
                if (!damaged && view.csbFmtownsResumeDialogActive) {
                    if (view.csbFmtownsResumeDialogActive == 2)
                        (void)M11_GameView_HandlePointerButton(
                            &view, 100, 145, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    (void)M11_GameView_HandlePointerButton(
                        &view, 100, 145, DM1_V1_MOUSE_MASK_LEFT_PC34);
                }
                /* The damaged-save acknowledgement exits to SWITCHTW. The
                 * fixture only needs to retire this modal before testing C200. */
                if (damaged) view.csbFmtownsResumeDialogActive = 0;
            }
        }
        (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
        if (ready) {
            (void)remove(path);
#ifdef _WIN32
            (void)_rmdir(directory);
#else
            (void)rmdir(directory);
#endif
        }
    }
    /* F0814 arms the fade after the switch sound without resetting the
     * source CDDA volume, even if a previous fade was interrupted. */
    view.csbFmtownsCddaFadeInitialized = 1;
    view.csbFmtownsCddaFade.volume = 73;
    view.csbFmtownsCddaFade.active = 0;
    result = M11_GameView_HandlePointerButton(&view, 250, 50,
                                              DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(result == M11_GAME_INPUT_REDRAW &&
              view.csbState.startup_entrance_opening_active,
          "F31 Game C407 pointer command enters the source-owned Prison transition");
    CHECK(view.csbFmtownsCddaFade.active && view.csbFmtownsCddaFade.volume == 73,
          "F31 Enter arms F0814 without resetting the source CDDA volume");
    {
        const M11_AssetSlot *buttons = M11_AssetLoader_Load(&view.assetLoader, 11u);
        const CSB_V1_BootProfile *profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
        int button_y = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 44 : 46;
        int matches = buttons && buttons->loaded && buttons->pixels &&
            buttons->width == 14 && buttons->height == 39 && profile;
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        for (int y = 0; matches && y < 13; ++y)
            for (int x = 0; x < 14; ++x)
                if (framebuffer[(button_y + y) * 320 + 243 + x] !=
                    buttons->pixels[y * 14 + x]) matches = 0;
        CHECK(matches && view.csbState.startup_entrance_opening_delay_ticks > 0,
              "F31 F0441 draws native C011 selected row during the switch delay");
        if (buttons && buttons->pixels && profile) {
            uint8_t page[320 * 200];
            memset(page, 0xff, sizeof(page));
            CHECK(csb_v1_fmtowns_entrance_button_blit(
                      profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                      buttons->pixels, buttons->width, buttons->height, 1,
                      page, sizeof(page)) &&
                      memcmp(page + (button_y + 32) * 320 + 243,
                             buttons->pixels + 13 * 14, 14) == 0 &&
                      page[(button_y + 31) * 320 + 243] == 0xff,
                  "F31 C436 selects C011's second native row");
        }
    }
    view.csbFmtownsCddaFade.volume = 100;
    uint32_t door_steps_seen = 0u;
    for (tick = 0u; tick < 240u && view.csbState.startup_entrance_active;
         ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        if (view.csbState.startup_entrance_opening_active &&
            view.csbState.startup_entrance_opening_step >= 1 &&
            view.csbState.startup_entrance_opening_step <= 31)
            door_steps_seen |= UINT32_C(1) <<
                (view.csbState.startup_entrance_opening_step - 1);
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        if (view.csbState.startup_entrance_opening_active &&
            view.csbFmtownsEntranceFinalFrame) {
            /* F0797 precedes F0435. At the final opening frame the entire
             * C432 aperture is visible, including the floor and ceiling. */
            if (!final_unobstructed_frame_seen) {
                CSB_V1_BootProfile *profile =
                    (CSB_V1_BootProfile *)view.csbBootProfile;
                CSB_V1_DungeonData *dungeon = profile
                    ? profile->runtime.dungeon_handle : NULL;
                int level = profile ? profile->runtime.current_level : -1;
                unsigned char *reference = malloc(sizeof(framebuffer));
                int matches = 0;
                if (dungeon && level >= 0 && level < dungeon->level_count &&
                    reference) {
                    int saved_set = dungeon->map_floor_set[level];
                    dungeon->map_floor_set[level] = 0;
                    memset(reference, 0, sizeof(framebuffer));
                    f31_draw_source_frame(&view, reference, 320, 200);
                    dungeon->map_floor_set[level] = 1;
                    memset(framebuffer, 0, sizeof(framebuffer));
                    f31_draw_source_frame(&view, framebuffer, 320, 200);
                    matches = memcmp(reference, framebuffer,
                                     sizeof(framebuffer)) == 0;
                    dungeon->map_floor_set[level] = saved_set;
                }
                free(reference);
                CHECK(matches, "F31 F0797 entrance retains startup floor set zero independent of campaign map");
            }
            const CSB_V1_StartupRuntimeAssetSession_PC34 *session =
                (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                    view.csbStartupRuntimeAssetSession;
            if (session) {
                const uint8_t *entrance = session->surfaces.surfaces[
                    CSB_V1_STARTUP_RUNTIME_SURFACE_ENTRANCE_SCREEN_PC34].pixels;
                if (entrance &&
                    memcmp(framebuffer + entrance_top * 320 + 229,
                           entrance + entrance_top * 320 + 229, 3) == 0)
                    final_unobstructed_frame_seen = 1;
            }
        }
        if (view.csbState.startup_entrance_opening_active &&
            view.csbState.startup_entrance_opening_step == 2) {
            const CSB_V1_StartupRuntimeAssetSession_PC34 *session =
                (const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                    view.csbStartupRuntimeAssetSession;
            const CSB_V1_StartupRuntimeSurface_PC34 *left =
                session ? &session->surfaces.surfaces[
                    CSB_V1_STARTUP_RUNTIME_SURFACE_OPENING_LEFT_PC34] : NULL;
            int matches = left && left->pixels && left->width >= 40 && left->height >= 161;
            /* Compare the live F31 strip with C002 at the
             * source offset 2 * M075_BITMAP_BYTE_COUNT(2, 4). */
            for (int y = 0; matches && y < 161; ++y)
                for (int x = 0; x < 32; ++x)
                    if ((framebuffer[(entrance_top + y) * 320 + x] & 15u) !=
                        (left->pixels[y * left->width + x + 8] & 15u)) {
                        matches = 0;
                        break;
                    }
            native_door_offset_seen |= matches;
        }
        if (view.csbState.startup_entrance_opening_active &&
            view.csbState.startup_entrance_opening_step > 0 &&
            memcmp(framebuffer,
                   ((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                    view.csbStartupRuntimeAssetSession)->surfaces.surfaces[
                       CSB_V1_STARTUP_RUNTIME_SURFACE_ENTRANCE_SCREEN_PC34]
                       .pixels,
                   sizeof(framebuffer)) != 0) {
            door_frame_seen = 1;
        }
        /* F0439 renders F0797's C255 5x5 micro-dungeon in C432 before
         * F0438 overlays the moving C002/C003 strips.  A mid-opening central
         * aperture is uncovered by both strips; it must therefore differ
         * from C004's red placeholder rather than merely proving that a
         * door edge was painted. */
        if (view.csbState.startup_entrance_opening_active &&
            view.csbState.startup_entrance_opening_step >= 10 &&
            view.csbState.startup_entrance_opening_step <= 20) {
            const CSB_V1_StartupRuntimeSurface_PC34 *c004 =
                &((const CSB_V1_StartupRuntimeAssetSession_PC34 *)
                    view.csbStartupRuntimeAssetSession)->surfaces.surfaces[
                    CSB_V1_STARTUP_RUNTIME_SURFACE_ENTRANCE_SCREEN_PC34];
            int row;
            int x;
            for (row = 0; c004 && c004->pixels && row < 136; ++row) {
                for (x = 96; x < 128; ++x) {
                    if (framebuffer[(size_t)(entrance_top + 3 + row) * 320u + (size_t)x] !=
                        c004->pixels[(size_t)(entrance_top + 3 + row) * 320u + (size_t)x]) {
                        entrance_micro_viewport_seen = 1;
                        break;
                    }
                }
                if (entrance_micro_viewport_seen) break;
            }
        }
    }
    CHECK(door_steps_seen == UINT32_C(0x7fffffff),
          "F31 live entrance visits every native door strip offset");
    CHECK(door_frame_seen,
          "F31 Prison transition draws a source-owned C002/C003 door frame");
    CHECK(native_door_offset_seen,
          "F31 live entrance draws C002 with the native step-two source offset");
    CHECK(final_unobstructed_frame_seen,
          "F31 presents the unobstructed final entrance page before handoff");
    CHECK(entrance_micro_viewport_seen,
          "F31 opening replaces C004's red placeholder with F0797/F0128 C255 viewport");
    CHECK(!view.csbState.startup_entrance_active && view.csbState.level_loaded,
          "F31 Prison door handoff reaches the live CSB runtime");
    {
        const CSB_V1_RuntimeProfile *runtime =
            &((const CSB_V1_BootProfile *)view.csbBootProfile)->runtime;
        CHECK(runtime->current_level == 0 && runtime->party_x == 9 &&
                  runtime->party_y == 0 && runtime->party_dir == 2 &&
                  runtime->party_state.ChampionCount == 0 &&
                  view.world.party.mapIndex == 0 &&
                  view.world.party.mapX == 9 && view.world.party.mapY == 0 &&
                  view.world.party.championCount == 0,
              "F31 C200 starts the original dungeon with an empty party");
            check_f31_private_startup(&view);

        /* The remaining tests exercise the retail MINI's HALK, active
         * groups and map-4 state. Install it explicitly through F0435's
         * existing MINI load path after checking the actual C200 result.
         * This fixture is a saved game, not a fresh entrance outcome. */
        CHECK(test_set_env("FIRESTAFF_QUICKSAVE_PATH",
                           view.csbFmtownsGameHandoffReceipt.startup_mini_path) &&
                  M11_GameView_QuickLoad(&view),
              "F31 test explicitly loads the original MINI runtime fixture");
        (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
    }
    {
        const CSB_V1_RuntimeProfile *runtime =
            &((const CSB_V1_BootProfile *)view.csbBootProfile)->runtime;
        CHECK(runtime->current_level == 4 && runtime->party_x == 22 &&
                  runtime->party_y == 18 && runtime->party_dir == 2 &&
                  runtime->game_time ==
                      (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 82u : 88u) &&
                  runtime->timeline_queue.eventCount == 23 &&
                  runtime->timeline_queue.firstUnusedIndex == 23 &&
                  runtime->timeline_queue.maxEvents == 436 &&
                  runtime->active_group_state_count == 8u,
              "F31 explicit MINI fixture retains the original runtime graph");
    }
    memset(&terminal, 0, sizeof(terminal));
    CHECK(csb_v1_startup_session_terminal_receipt_pc34(
              (CSB_V1_StartupRuntimeAssetSession_PC34 *)
                  view.csbStartupRuntimeAssetSession, &terminal) &&
              terminal.valid && terminal.c017_ready && terminal.c040_ready,
          "F31 title, Switch and Game handoff reaches the real C017/C040 terminal session");
    check_f31_source_frame_rng(&view);
    memset(framebuffer, 0, sizeof(framebuffer));
    f31_draw_source_frame(&view, framebuffer, 320, 200);
    CHECK(f31_nonblack_champion_row_pixels(framebuffer) > 0u,
          "F31 live C151..C154 status panels and C113..C116 icons render beside the viewport");
    CHECK(f31_check_champion_name_colors(&view, framebuffer),
          "F31 F0292 live names use the source leader and nonleader colors");
    {
        /* CLIKCHAM.C permits toggling the leader to NONE. The input
         * mirror's default champion must not turn gold in F0292. */
        CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
        int leader = profile->runtime.leader_index;
        int saved_party_leader = profile->runtime.party_state.LeaderIndex;
        profile->runtime.leader_index = -1;
        profile->runtime.party_state.LeaderIndex = -1;
        memset(framebuffer, 0xee, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        CHECK(f31_check_champion_name_colors(&view, framebuffer),
              "F31 F0292 uses nonleader colors when G0411 is NONE");
        profile->runtime.leader_index = leader;
        profile->runtime.party_state.LeaderIndex = saved_party_leader;
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
    }
    {
        /* F31 DRAWVIEW.C F0097 selects the LIGHT row for DAC 16..31,
         * while G8149_ICON remains bright at DAC 0..15. Force an unlit
         * dungeon using the live native party record, then restore it. */
        CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
        if (profile && profile->runtime.dungeon_handle &&
            profile->runtime.current_level >= 0 &&
            profile->runtime.current_level <
                profile->runtime.dungeon_handle->level_count) {
            CSB_V1_RuntimeProfile *runtime = &profile->runtime;
            CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
            int map = runtime->current_level;
            int old_difficulty = dungeon->map_experience_multiplier[map];
            int old_light = runtime->party_state.MagicalLightAmount;
            uint16_t hands[CSB_V1_MAX_CHAMPIONS][2];
            int vx, vy;
            for (int c = 0; c < CSB_V1_MAX_CHAMPIONS; ++c)
                for (int h = 0; h < 2; ++h) {
                    hands[c][h] = runtime->party_state.Champions[c].Slots[h];
                    runtime->party_state.Champions[c].Slots[h] = THING_NONE;
                }
            dungeon->map_experience_multiplier[map] = 1;
            runtime->party_state.MagicalLightAmount = 0;
            csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
            memset(framebuffer, 0, sizeof(framebuffer));
            f31_draw_next_source_frame(&view, framebuffer, 320, 200);
            /* The source-pixel helper strips the host UI bank outside C007.
             * Inspect the actual presentation for the DAC-bank assertion. */
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            CHECK(M11_GameView_GetDungeonPaletteIndex(&view) == 5 &&
                      M11_Render_CopyIndexedPaletteRgb6(presented_palette) &&
                      memcmp(presented_palette[1],
                             view.csbFmtownsDungeonPaletteRgb6[5][1], 3u) == 0 &&
                      memcmp(presented_palette[17],
                             view.csbFmtownsDungeonPaletteRgb6[0][1], 3u) == 0 &&
                      (framebuffer[vy * 320 + vx] & 16u) == 0u &&
                      (framebuffer[199 * 320 + 319] & 16u) != 0u,
                  "F31 dark viewport keeps the screen HUD on the bright DAC bank");
            for (int c = 0; c < CSB_V1_MAX_CHAMPIONS; ++c)
                for (int h = 0; h < 2; ++h)
                    runtime->party_state.Champions[c].Slots[h] = hands[c][h];
            dungeon->map_experience_multiplier[map] = old_difficulty;
            runtime->party_state.MagicalLightAmount = old_light;
            memset(framebuffer, 0, sizeof(framebuffer));
            f31_draw_next_source_frame(&view, framebuffer, 320, 200);
        } else {
            CHECK(0, "F31 native dungeon is available for palette testing");
        }
    }
    {
        int level, matched_level = -1, map_valid = 0;
        const CSB_V1_BootProfile *profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
        const CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
        struct DungeonMapDesc_Compat map;
        CSB_V1_F0093Graphics558ReceiptPc34 graphics;
        CSB_V1_F0093ReplacementPaletteReceiptPc34 owners;
        if (dungeon && profile->runtime.current_level >= 0 &&
            profile->runtime.current_level < dungeon->level_count &&
            profile->runtime.current_level < CSB_V1_MAX_MAPS) {
            int m = profile->runtime.current_level;
            int count = dungeon->map_creature_type_count[m];
            size_t offset = (size_t)dungeon->level_offsets[m] +
                (size_t)dungeon->level_widths[m] * (size_t)dungeon->level_heights[m];
            memset(&map, 0, sizeof(map));
            if (dungeon->raw_data && dungeon->level_offsets[m] >= 0 &&
                dungeon->level_widths[m] > 0 && dungeon->level_heights[m] > 0 && count >= 0 &&
                (size_t)count <= sizeof(map.allowedCreatureTypes) &&
                dungeon->raw_size > 0 && offset <= (size_t)dungeon->raw_size &&
                (size_t)count <= (size_t)dungeon->raw_size - offset) {
                map.creatureTypeCount = (unsigned char)count;
                memcpy(map.allowedCreatureTypes, dungeon->raw_data + offset, (size_t)count);
                map_valid = csb_v1_f0093_pc34_graphics558_receipt(&graphics) &&
                    csb_v1_f0093_build_replacement_palette_receipt_pc34(&map, &graphics, &owners);
            }
        }
        CHECK(M11_Render_CopyIndexedPaletteRgb6(presented_palette),
              "F31 live dungeon publishes an indexed source palette");
        for (level = 0; level < 6; ++level) {
            uint8_t expected[256][3] = {{0}};
            int color;
            for (color = 0; color < 16; ++color)
                memcpy(expected[color], view.csbFmtownsDungeonPaletteRgb6[level][color], 3u);
            /* F0694 never writes 0x17 in LIGHT3. Its value belongs to
             * the preceding source palette, not the LIGHT3 entry at slot 7. */
            if (level == 3)
                memcpy(expected[7], view.csbFmtownsDungeonRegistersRgb6[7], 3u);
            /* F0695 changes slots 9 and 10 using the current map's ordered
             * creature owners before F0097 publishes the dungeon row. */
            if (map_valid)
                csb_v1_fmtowns_f0093_viewport_palette(expected, level,
                    owners.palette_9.assigned ? owners.palette_9.replacement_set_index : 8,
                    owners.palette_10.assigned ? owners.palette_10.replacement_set_index : 12);
            for (color = 0; color < 16; ++color) {
                if (memcmp(presented_palette[color], expected[color], 3u) != 0) break;
            }
            if (color == 16) {
                matched_level = level;
                break;
            }
        }
        CHECK(map_valid && matched_level >= 0 &&
                  memcmp(presented_palette, view.csbFmtownsEntrancePaletteRgb6,
                         sizeof(view.csbFmtownsEntrancePaletteRgb6)) != 0,
              "F31 post-Entrance frame selects LIGHT0--LIGHT5, not C28");
    }
    for (tick = 0u; tick < sizeof(framebuffer); ++tick) {
        if (framebuffer[tick] != 0u) {
            live_frame_nonblack = 1;
            break;
        }
    }
    CHECK(live_frame_nonblack,
          "F31 C017 HUD and F0128 viewport draw a real live frame after Prison");
    if (view.csbBootProfile)
        verify_original_equipment_mastery(
            &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime);
    {
        const int top = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 31 : 33;
        int valid_indices = 1;
        for (int y = top; y < top + 136; ++y)
            for (int x = 0; x < 224; ++x)
                if (framebuffer[y * 320 + x] > 15u) valid_indices = 0;
        CHECK(valid_indices, "F31 F0128 viewport contains only native four-bit indices");
    }
    live_viewport_hash = f31_viewport_fnv1a(framebuffer, language);
    CHECK(live_viewport_hash == view.csbState.runtime_viewport_pixel_hash,
          "F31 final source-positioned aperture matches the complete runtime frame receipt");
    CHECK(live_viewport_hash != 0u &&
              view.csbState.runtime_viewport_source_session_ready &&
              view.csbState.runtime_viewport_pixel_hash != 0u,
          "F31 first F0128 aperture is source-receipted before live input");
    {
        const CSB_V1_BootProfile *live_profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        const CSB_V1_DungeonData *dungeon =
            live_profile ? live_profile->runtime.dungeon_handle : NULL;
        const M11_AssetSlot *first_lookup = NULL;
        const M11_AssetSlot *second_lookup = NULL;
        const uint8_t *door_record = NULL;
        uint8_t *graphics = NULL;
        uint8_t *expected = NULL;
        size_t graphics_size = 0u;
        int16_t door_x = -1, door_y = -1;
        int raw = -1, thing = -1, thing_type = -1, thing_size = 0;
        int graphic = -1;
        uint16_t door_word = 0u;
        int door_pixel_count = 0;
        DM1_CenterDoorHostMaterialReceiptPc34 door_material;
        CSB_V1_FmtownsItemDecodeReceipt expected_receipt;

        if (live_profile && dungeon) {
            (void)dm1_viewport_3d_resolve_relative_map_xy(
                live_profile->runtime.party_dir, 1, 0,
                live_profile->runtime.party_x, live_profile->runtime.party_y,
                &door_x, &door_y);
            raw = csb_v1_dungeon_get_raw_square(
                dungeon, live_profile->runtime.current_level, door_x, door_y);
            thing = csb_v1_dungeon_get_first_thing(
                dungeon, live_profile->runtime.current_level, door_x, door_y);
            if (thing >= 0 && thing != 0xfffe && thing != 0xffff)
                door_record = csb_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)thing, &thing_type, NULL, &thing_size);
            if (door_record && thing_type == 0 && thing_size >= 4) {
                door_word = (uint16_t)door_record[2] |
                    ((uint16_t)door_record[3] << 8);
                /* G0693=D3, G0694=D2, G0695=D1 in F0111. */
                graphic = csb_v1_viewport_door_graphic_index_from_map_pc34(
                    dungeon->map_door_set0[live_profile->runtime.current_level],
                    dungeon->map_door_set1[live_profile->runtime.current_level],
                    door_word, 2);
            }
        }
        graphics = live_profile ? load_profile_graphics(live_profile,
                                                          &graphics_size) : NULL;
        expected = (uint8_t *)malloc(640u * 400u);
        if (graphic >= 0) {
            for (int cache_index = 0; cache_index < M11_ASSET_CACHE_SLOTS;
                 ++cache_index) {
                const M11_AssetSlot *candidate =
                    &view.assetLoader.cache[cache_index];
                if (candidate->loaded && candidate->graphicIndex ==
                        (unsigned int)graphic) {
                    first_lookup = candidate;
                    break;
                }
            }
        }
        if (graphics && expected && first_lookup && first_lookup->loaded &&
            first_lookup->pixels) {
            second_lookup = M11_AssetLoader_Load(&view.assetLoader,
                                                  (unsigned int)graphic);
        }
        memset(&expected_receipt, 0, sizeof(expected_receipt));
        CHECK(live_profile && dungeon && raw >= 0 && ((raw >> 5) & 7) == 4 &&
                  thing_type == 0 && graphic == 248 && first_lookup &&
                  first_lookup->loaded && first_lookup->pixels &&
                  second_lookup == first_lookup && graphics && expected &&
                  csb_v1_fmtowns_graphics_decode_item(
                      graphics, graphics_size, (uint16_t)graphic, expected,
                      640u * 400u, &expected_receipt) &&
                  expected_receipt.valid && expected_receipt.is_image &&
                  first_lookup->width == expected_receipt.width &&
                  first_lookup->height == expected_receipt.height &&
                  memcmp(first_lookup->pixels, expected,
                         expected_receipt.pixel_count) == 0,
              "F31 live D1C F0111 loads the MAP.D/DB0-selected IMG2 panel");
        memset(&door_material, 0, sizeof(door_material));
        if (live_profile && first_lookup && expected_receipt.valid &&
            expected_receipt.is_image && graphic >= 0) {
            int panel_blit;
            if (dm1_v1_center_door_host_material_receipt_pc34(
                    0, raw & 7, (door_word & 0x0020u) != 0u,
                    graphic, &door_material) && door_material.valid &&
                door_material.panelVisible) {
                for (panel_blit = door_material.frameCount;
                     panel_blit < door_material.blitCount; ++panel_blit) {
                    const DM1_CenterDoorBlitPc34 *blit =
                        &door_material.blits[panel_blit];
                    int row;
                    if (blit->graphicIndex != graphic) continue;
                    for (row = 0; row < blit->height; ++row) {
                        int column;
                        for (column = 0; column < blit->width; ++column) {
                            int src_x, src_y;
                            uint8_t expected_pixel;
                            if (!dm1_v1_f0111_composed_source_xy_pc34(
                                    (int)expected_receipt.width,
                                    (int)expected_receipt.height,
                                    blit->srcX + column, blit->srcY + row,
                                    door_material.panelFlipMask,
                                    &src_x, &src_y)) continue;
                            expected_pixel = expected[
                                (size_t)src_y * expected_receipt.width +
                                (size_t)src_x];
                            if (expected_pixel == 10u) continue;
                            ++door_pixel_count;
                        }
                    }
                }
            }
        }
        /* ReDMCSB DUNVIEW.C F0128 draws F0125/F0126/F0127 after F0124's
         * F0111 door transaction. Later source layers may therefore change
         * panel pixels in the final framebuffer; verify the authentic
         * panel's opaque pixels through its draw plan, not as an unoccluded
         * final-screen image. */
        CHECK(door_material.valid && door_material.panelVisible &&
                  door_pixel_count > 0,
              "F31 F0111 D1C plan contains opaque MAP.D/DB0 panel pixels");
        free(expected);
        free(graphics);
    }
    {
        const CSB_V1_BootProfile *live_profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        const M11_AssetSlot *floor;
        uint8_t *graphics = NULL;
        uint8_t *expected = NULL;
        size_t graphics_size = 0u;
        CSB_V1_FmtownsItemDecodeReceipt expected_receipt;

        /* F31 has a PC-like 0x8001 header but IMAGE2.C F0689's IMG2 command
         * stream. Prove the live F0128 material uses that actual decoder,
         * rather than accepting a PC IMG3 interpretation of the same table. */
        floor = M11_AssetLoader_Load(&view.assetLoader, 78u);
        CHECK(live_profile && view.assetLoader.csbFmtowns && floor &&
                  floor->loaded && floor->pixels,
              "F31 live viewport binds its native IMG2 graphics owner");
        if (live_profile && floor) {
            graphics = load_profile_graphics(live_profile, &graphics_size);
            expected = (uint8_t *)malloc(640u * 400u);
            memset(&expected_receipt, 0, sizeof(expected_receipt));
            CHECK(graphics && expected &&
                      csb_v1_fmtowns_graphics_decode_item(
                          graphics, graphics_size, 78u, expected,
                          640u * 400u, &expected_receipt) &&
                      expected_receipt.valid && expected_receipt.is_image &&
                      floor->width == expected_receipt.width &&
                      floor->height == expected_receipt.height &&
                      memcmp(floor->pixels, expected,
                             expected_receipt.pixel_count) == 0,
                  "F31 floor material is byte-identical to genuine GRAPHICS.DAT IMG2");
        }
        free(expected);
        free(graphics);
    }
    {
        const CSB_V1_BootProfile *live_profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        uint8_t *graphics = NULL;
        uint8_t *scratch = NULL;
        uint8_t *button_zone = NULL;
        size_t graphics_size = 0u;
        F31DoorRasterProvider provider;
        CSB_V1_ViewportDoorButtonPlanPc34 button_plan;
        const uint8_t *decoded = NULL;
        int decoded_width = 0, decoded_height = 0;
        int panel_source_found = 0, panel_graphic = -1;
        int panel_door_set = -1, panel_door_state = -1, panel_flip_draws = -1;
        int animated_source_found = 0, animated_graphic = -1;
        int animated_door_state = -1, random4 = -1;
        uint16_t animated_door_word = 0;
        const CSB_V1_DungeonData *dungeon = NULL;
        int level;

        memset(&provider, 0, sizeof(provider));
        if (live_profile) {
            graphics = load_profile_graphics(live_profile, &graphics_size);
            scratch = (uint8_t *)malloc(640u * 400u);
            button_zone = (uint8_t *)malloc(224u * 136u);
            dungeon = live_profile->runtime.dungeon_handle;
        }
        provider.graphics = graphics;
        provider.graphics_size = graphics_size;
        provider.scratch = scratch;
        CHECK(graphics && scratch && button_zone && dungeon,
              "F31 door transaction binds original IMG2 media and runtime dungeon");
        csb_v1_viewport_f0110_door_button_plan_pc34(
            1, DM1_VIEW_DOOR_BUTTON_D3R, &button_plan);
        CHECK(button_plan.valid && button_plan.native_bitmap_index == 0 &&
                  button_plan.coord_x1 == 199 && button_plan.coord_x2 == 204 &&
                  button_plan.coord_y1 == 41 && button_plan.coord_y2 == 44,
              "F31 F0110 D3R uses the exact G0208 zone and button ordinal");
        CHECK(f31_door_raster_graphic_provider(
                  &provider, 453, &decoded, &decoded_width, &decoded_height) &&
                  decoded && decoded_width > 0 && decoded_height > 0 &&
                  provider.requests[0] == 1,
              "F31 F0110 requests authentic M634 item 453 through the IMG2 provider");
        if (decoded && button_zone) {
            int x, y, changed_inside = 0, outside_changed = 0;
            memset(button_zone, 0x55, 224u * 136u);
            CHECK(csb_v1_viewport_f0110_door_button_raster_pc34(
                      decoded, decoded_width, decoded_height,
                      DM1_VIEW_DOOR_BUTTON_D3R, button_zone, 224, 224, 136) > 0,
                  "F31 F0110 D3R source pixels rasterize into the G0208 clip");
            for (y = 0; y < 136; ++y) for (x = 0; x < 224; ++x) {
                int in_zone = x >= 199 && x <= 204 && y >= 41 && y <= 44;
                if (button_zone[y * 224 + x] != 0x55) {
                    if (in_zone) changed_inside = 1;
                    else outside_changed = 1;
                }
            }
            CHECK(changed_inside && !outside_changed,
                  "F31 F0110 writes pixels only inside the source-owned D3R zone");
        }

        /* Find a real door-button record in the installed F31 maps and
         * resolve its G0693 item from MAP.D DoorSet0/1 plus DB0 type bit.
         * This checks source provenance without moving the party to a
         * synthetic test pose. */
        if (dungeon && graphics && scratch) {
            for (level = 0; level < dungeon->level_count && !panel_source_found;
                 ++level) {
                int y;
                for (y = 0; y < dungeon->level_heights[level] && !panel_source_found;
                     ++y) {
                    int x;
                    for (x = 0; x < dungeon->level_widths[level] && !panel_source_found;
                         ++x) {
                        int raw = csb_v1_dungeon_get_raw_square(
                            dungeon, level, x, y);
                        int thing, type, size;
                        const uint8_t *record;
                        uint16_t word;
                        if (raw < 0 || ((raw >> 5) & 7) != 4) continue;
                        thing = csb_v1_dungeon_get_first_thing(
                            dungeon, level, x, y);
                        if (thing < 0 || thing == 0xfffe || thing == 0xffff) continue;
                        record = csb_v1_dungeon_get_thing_record(
                            dungeon, (uint16_t)thing, &type, NULL, &size);
                        if (!record || type != 0 || size < 4) continue;
                        word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
                        if (!(word & 0x0040u)) continue;
                        panel_door_set = (word & 1u)
                            ? dungeon->map_door_set1[level]
                            : dungeon->map_door_set0[level];
                        panel_door_state = raw & 7;
                        panel_graphic = csb_v1_viewport_door_graphic_index_from_map_pc34(
                            dungeon->map_door_set0[level],
                            dungeon->map_door_set1[level], word, 0);
                        if (csb_v1_viewport_d3_door_graphic_index_valid_pc34(
                                panel_graphic) &&
                            f31_door_raster_graphic_provider(
                                &provider, panel_graphic, &decoded,
                                &decoded_width, &decoded_height) &&
                            decoded_width > 0 && decoded_height > 0) {
                            (void)dm1_v1_f0111_animated_door_flip_mask_pc34(
                                panel_door_set, panel_door_state, 0,
                                &panel_flip_draws);
                            panel_source_found = 1;
                        }
                    }
                }
            }
        }
        CHECK(panel_source_found && panel_graphic >= 246 && panel_graphic <= 257,
              "F31 button door resolves its F0111 G0693 panel from MAP.D and DB0");
        CHECK(panel_door_set >= 0 && panel_door_set <= 2 &&
                  panel_graphic == 246 + panel_door_set * 3 &&
                  panel_flip_draws == 0,
              "F31 non-animated DoorSet selects D3 G0693 with F0111 flip mask zero");
        animated_source_found = f31_find_animated_door(
            dungeon, &provider, &animated_graphic, &animated_door_state,
            &animated_door_word);
        if (animated_source_found) {
            DM1_SideDoorRenderPlanPc34 side_plan;
            DM1_SideDoorF0111CompositionPc34 animated_composition;
            DM1_SideDoorBlitPc34 animated_blits[2];
            uint32_t random_state = live_profile->runtime.csbwin_random_seed;
            CHECK(animated_graphic == 255 && animated_door_state > 0 &&
                      dm1_v1_side_door_render_plan_for_rel_pc34(
                          3, 1, &side_plan) &&
                      csb_v1_f0247_launcher_next_random_masked_pc34_compat(
                          &random_state, UINT16_C(3), &random4) &&
                      dm1_v1_side_door_f0111_composition_pc34(
                          &side_plan, animated_door_state,
                          (animated_door_word & 0x0020u) != 0u,
                          (animated_door_word >> 1) & 0x0fu,
                          3, random4, &animated_composition,
                          animated_blits) && animated_composition.valid &&
                      animated_composition.random4Consumed &&
                      animated_composition.flipMask == random4 &&
                      animated_composition.panelCount > 0,
                  "F31 animated D3R uses original G0693 DoorSet 3 and F0111 M004_RANDOM(4) flip");
        }
        CHECK(animated_source_found,
              "F31 original maps contain a non-open DoorSet 3 panel for F0111 verification");
        free(button_zone);
        free(scratch);
        free(graphics);
    }
    {
        static const unsigned int f0115_native_families[] = {
            454u, /* M613 first projectile */
            486u, /* M614 first explosion */
            498u, /* M612 first object */
            584u  /* M618 first creature */
        };
        const CSB_V1_BootProfile *live_profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        uint8_t *graphics = NULL;
        uint8_t *expected = NULL;
        size_t graphics_size = 0u;
        size_t family;

        if (live_profile) {
            graphics = load_profile_graphics(live_profile, &graphics_size);
            expected = (uint8_t *)malloc(640u * 400u);
        }
        /* ReDMCSB DEFS.H MEDIA720_F31E_F31J binds these F0115 first-native
         * records; DUNVIEW.C uses their relative aspect offsets for object,
         * group, projectile, and explosion passes.  This proves the F31 IMG2
         * path supplies their genuine pixels before the shared F0115 drawers
         * are admitted. */
        for (family = 0u; graphics && expected &&
             family < sizeof(f0115_native_families) /
                 sizeof(f0115_native_families[0]); ++family) {
            const unsigned int graphic = f0115_native_families[family];
            const M11_AssetSlot *asset =
                M11_AssetLoader_Load(&view.assetLoader, graphic);
            CSB_V1_FmtownsItemDecodeReceipt receipt;

            memset(&receipt, 0, sizeof(receipt));
            CHECK(asset && asset->loaded && asset->pixels &&
                      csb_v1_fmtowns_graphics_decode_item(
                          graphics, graphics_size, graphic, expected,
                          640u * 400u, &receipt) && receipt.valid &&
                      receipt.is_image && asset->width == receipt.width &&
                      asset->height == receipt.height &&
                      memcmp(asset->pixels, expected,
                             receipt.pixel_count) == 0,
                  "F31 F0115 family is byte-identical to genuine GRAPHICS.DAT IMG2");
        }
        CHECK(graphics && expected,
              "F31 real GRAPHICS.DAT opens for F0115-family verification");
        free(expected);
        free(graphics);
    }
    {
        const CSB_V1_BootProfile *live_profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        uint8_t *graphics = NULL;
        uint8_t *expected = NULL;
        size_t graphics_size = 0u;
        unsigned int graphic;

        /* F31E/F31J MEDIA720 M649..M634 is the native F0111/F0110 door
         * family: destroyed/thieves-eye masks, twelve ornaments and the
         * button.  It must remain IMG2-owned rather than falling back to a
         * PC graphic table when a live F0128 frame encounters a door. */
        if (live_profile) {
            graphics = load_profile_graphics(live_profile, &graphics_size);
            expected = (uint8_t *)malloc(640u * 400u);
        }
        for (graphic = 439u; graphics && expected && graphic <= 453u;
             ++graphic) {
            const M11_AssetSlot *asset =
                M11_AssetLoader_Load(&view.assetLoader, graphic);
            CSB_V1_FmtownsItemDecodeReceipt receipt;

            memset(&receipt, 0, sizeof(receipt));
            CHECK(asset && asset->loaded && asset->pixels &&
                      csb_v1_fmtowns_graphics_decode_item(
                          graphics, graphics_size, graphic, expected,
                          640u * 400u, &receipt) && receipt.valid &&
                      receipt.is_image && asset->width == receipt.width &&
                      asset->height == receipt.height &&
                      memcmp(asset->pixels, expected,
                             receipt.pixel_count) == 0,
                  "F31 door material is byte-identical to genuine GRAPHICS.DAT IMG2");
        }
        CHECK(graphics && expected,
              "F31 real GRAPHICS.DAT opens for native door-material verification");
        free(expected);
        free(graphics);
    }
    {
        const CSB_V1_BootProfile *live_profile =
            (const CSB_V1_BootProfile *)view.csbBootProfile;
        int prior_direction = live_profile ? live_profile->runtime.party_dir : -1;
        if (live_profile && live_profile->runtime.dungeon_handle) {
            const CSB_V1_DungeonData *d = live_profile->runtime.dungeon_handle;
            const int level = live_profile->runtime.current_level;
            CSB_V1_ViewportRuntimeDrawCounts floor_counts = {0};
            CHECK(d->map_random_floor_ornament_count[level] > 0 &&
                      d->map_floor_ornament_count[level] > 0,
                  "F31 retail Prison level has original floor-ornament selectors");
            memset(framebuffer, 0, sizeof(framebuffer));
            CHECK(csb_v1_boot_render_viewport_frame_pc34(
                      (void *)live_profile, framebuffer, 320, 200, NULL,
                      &floor_counts) &&
                      floor_counts.floor_ornament_random_count ==
                          d->map_random_floor_ornament_count[level] &&
                      floor_counts.floor_ornament_index_table_count ==
                          d->map_floor_ornament_count[level] &&
                      floor_counts.floor_ornament_index_hash ==
                          fnv1a(d->map_floor_ornament_indices[level],
                                 (size_t)d->map_floor_ornament_count[level]) &&
                      floor_counts.ornament_random_seed ==
                          d->ornament_random_seed,
                  "F31 F0128 binds original MAP.C floor ornaments and seed");
        }

        /* CHTWE/CHTWJ has now returned through STARTUP1.C into the ordinary
         * live command loop.  Require that its real MINI.DAT party drives
         * both the native runtime and the rendered M11 mirror; the F31
         * title/switch programs must not leave an inert PC34-style page
         * behind. ReDMCSB COMMAND.C F0358/F0359 dispatches C002..C006 after
         * the F0435/ENTRANCE.C handoff. Exercise C004 first: a prior turn
         * would otherwise hide a stale C040/C017 first-input gate. */
        CHECK(live_profile &&
                  M11_GameView_HandleInput(&view,
                                           M12_MENU_INPUT_STRAFE_RIGHT) ==
                      M11_GAME_INPUT_REDRAW &&
                  live_profile->runtime.last_input_dispatch.command ==
                      DM1_V1_COMMAND_MOVE_RIGHT,
              "F31 first post-Prison C004 side-step reaches the real MINI.DAT command queue");
        CHECK(live_profile &&
                  M11_GameView_HandleInput(&view,
                                           M12_MENU_INPUT_TURN_RIGHT) ==
                      M11_GAME_INPUT_REDRAW &&
                  live_profile->runtime.party_dir ==
                      ((prior_direction + 1) & 3) &&
                  view.csbState.party_dir == live_profile->runtime.party_dir,
              "F31 live HUD routes C002 into the original runtime party state");
        /* The initial Prison record has active GROUP records on both sides
         * of the party. C004 first attempts the source-owned side step into
         * the west group; C002 then faces that same real group. This proves
         * F0115 emits a native creature blit from the admitted
         * MINI.DAT/GRAPHICS.DAT pair, without adding a test object or
         * manufacturing a viewport state. */
        memset(framebuffer, 0, sizeof(framebuffer));
        /* The two direct input calls update the source state. Capture the
         * following F0002/F0128 frame before inspecting its draw receipts. */
        f31_draw_next_source_frame(&view, framebuffer, 320, 200);
        CHECK(f31_has_native_runtime_group_sprite(&view),
              "F31 F0115 draws the adjacent retail Prison group with a native sprite");
        CHECK(f31_visible_group_sprite_matches_img2(&view),
              "F31 Prison group sprite is byte-identical to its selected IMG2 record");
        /* PANEL.C F0345 owns C032 only inside the food/water panel.
         * A poisoned champion must not paint it below a status box over
         * the live dungeon. Compare the non-viewport HUD strip with a
         * second draw using the actual native party as the source. */
        if (live_profile && live_profile->runtime.party_state.ChampionCount > 0) {
            CSB_V1_Champion *champion =
                &((CSB_V1_BootProfile *)live_profile)->runtime.party_state.Champions[0];
            unsigned int old_dose = champion->PoisonDose;
            unsigned int old_count = champion->PoisonEventCount;
            unsigned char clean_strip[320 * 31];
            f31_draw_source_frame(&view, framebuffer, 320, 200);
            memcpy(clean_strip, framebuffer, sizeof(clean_strip));
            champion->PoisonDose = 1u;
            champion->PoisonEventCount = 1u;
            f31_draw_source_frame(&view, framebuffer, 320, 200);
            CHECK(memcmp(clean_strip, framebuffer, sizeof(clean_strip)) == 0,
                  "F31 poison does not draw the C502 inventory label on the status row");
            champion->PoisonDose = old_dose;
            champion->PoisonEventCount = old_count;
        }
        /* F31's real west Prison square contains an 8-byte type-3 Thing
         * before its 16-byte C04 group. Exercise the retail PUNCH row through
         * C696 and prove the combat chain reaches that group, applies an
         * actual hit, and commits the same persistent F0027/G0349 stream. */
        {
            CSB_V1_BootProfile *mutable_profile =
                (CSB_V1_BootProfile *)view.csbBootProfile;
            CSB_V1_RuntimeProfile *runtime = mutable_profile
                ? &mutable_profile->runtime : NULL;
            CSB_V1_DungeonData *dungeon = runtime ? runtime->dungeon_handle : NULL;
            unsigned char action_rows[3] = {0xffu, 0xffu, 0xffu};
            uint16_t group_thing = 0xffffu;
            const uint8_t *first_record = NULL;
            const uint8_t *group_record = NULL;
            int first_thing = -1, first_type = -1, first_size = 0;
            int action_count = 0, contact_row = -1, group_type = -1;
            int group_size = 0, guard;
            int draw_count_valid = 0;
            unsigned int draws = 0u;
            uint32_t hp_before = 0u, hp_after = 0u;
            uint32_t seed_before = 0u, seed_after = 0u;
            const int japanese =
                language == CSB_FMTOWNS_SWITCH_JAPANESE;

            if (dungeon && runtime) {
                first_thing = csb_v1_dungeon_get_first_thing(
                    dungeon, runtime->current_level, 21, 18);
                if (first_thing >= 0 && first_thing != 0xfffe &&
                    first_thing != 0xffff) {
                    first_record = csb_v1_dungeon_get_thing_record(
                        dungeon, (uint16_t)first_thing, &first_type, NULL,
                        &first_size);
                }
                for (guard = 0; guard < 128 && first_thing >= 0 &&
                     first_thing != 0xfffe && first_thing != 0xffff; ++guard) {
                    int type = -1, size = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        dungeon, (uint16_t)first_thing, &type, NULL, &size);
                    if (!record || size < 2) break;
                    if (type == 4 && size >= 16) {
                        group_thing = (uint16_t)first_thing;
                        group_record = record;
                        group_type = type;
                        group_size = size;
                        break;
                    }
                    first_thing = (int)((uint16_t)record[0] |
                                        ((uint16_t)record[1] << 8));
                }
            }
            CHECK(runtime && runtime->current_level == 4 &&
                      runtime->party_x == 22 && runtime->party_y == 18 &&
                      runtime->party_dir == 3 && first_record &&
                      first_type == 3 && first_size == 8 &&
                      group_thing != 0xfffeu && group_thing != 0xffffu &&
                      ((uint16_t)first_record[0] |
                       ((uint16_t)first_record[1] << 8)) == group_thing &&
                      group_type == 4 &&
                      group_size == 16 && group_record &&
                      f31_group_total_hp(group_record) > 0u,
                  "F31 retail Prison square links a short type-3 Thing to a live group");

            CHECK(M11_GameView_SetActingChampion(&view, 0) &&
                      M11_GameView_GetActingActionIndices(&view, action_rows),
                  "F31 leader opens its original C696 melee actions");
            while (action_count < 3 && action_rows[action_count] != 0xffu) {
                if (contact_row < 0 &&
                    f31_is_melee_contact_action(action_rows[action_count]))
                    contact_row = action_count;
                ++action_count;
            }
            CHECK(action_count > 0 && contact_row >= 0,
                  "F31 leader's authentic actions include melee contact");

            if (runtime && dungeon && group_record && contact_row >= 0) {
                const int menu_y = japanese ? 85 : 77;
                const int row_top = menu_y + 9 + contact_row *
                    (japanese ? 21 : 12);
                const int click_y = row_top + (japanese ? 10 : 5);
                /* F0407 draws the stamina bit before F0231. This inverse
                 * F0027 seed yields 0x7ae3 at the start of the melee roll. */
                runtime->csbwin_random_seed = UINT32_C(0x39544538);
                seed_before = runtime->csbwin_random_seed;
                hp_before = f31_group_total_hp(group_record);
                CHECK(runtime->csbwin_random_seed_valid &&
                          dm1_v1_fmtowns_dynamenu_action_row_at_pc34(
                              240, click_y, action_count, japanese) == contact_row &&
                          M11_GameView_HandlePointerButton(
                              &view, 240, click_y,
                              DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW &&
                          view.actingChampionOrdinal == 0u,
                      "F31 normal C696 pointer input dispatches the selected melee action");
                seed_after = runtime->csbwin_random_seed;
                group_record = csb_v1_dungeon_get_thing_record(
                    dungeon, group_thing, NULL, NULL, NULL);
                if (group_record) hp_after = f31_group_total_hp(group_record);
                draw_count_valid = f31_f0027_draw_count(
                    seed_before, seed_after, &draws);
                CHECK(group_record && hp_after + 4u == hp_before,
                      "F31 PUNCH's authentic F0231 roll applies its four-point hit to the adjacent retail group");
                /* Source sequence for this fixture: F0407 stamina (1),
                 * F0228 direction (1), F0311 dexterity (3), F0231
                 * dexterity/random-4 and F0308 luck (4), F0312 strength
                 * (1), damage bonus/defense/attack (3), weak recovery
                 * (3), damage spread/skill (5), F0325 stamina (1).
                 * No level-up occurs in either F0304 award. */
                CHECK(f31_f0027_advance(seed_before, 1u) == UINT32_C(0x00007ae3) &&
                          draw_count_valid &&
                          draws == 22u &&
                          f31_f0027_advance(seed_before, 21u) ==
                              UINT32_C(0xb60312e7) &&
                          seed_after == UINT32_C(0x3845dca6) &&
                          seed_after == f31_f0027_advance(seed_before, draws),
                      "F31 F0231 commits the source hit, strength and conditional damage draws to BASE.C F0027");
            }
        }
        /* F0380 dispatch does not imply F0366 moved the party. Select an
         * empty corridor from the original map before testing F0128. */
        static const struct {
            int depth, lateral;
            M12_MenuInput input, reverse;
        } steps[] = {
            { 1, 0, M12_MENU_INPUT_UP, M12_MENU_INPUT_DOWN },
            { 0, 1, M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_STRAFE_LEFT },
            { 0, -1, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_RIGHT },
            { -1, 0, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_UP }
        };
        const CSB_V1_DungeonData *dungeon =
            live_profile ? live_profile->runtime.dungeon_handle : NULL;
        int choice = -1;
        int16_t destination_x = -1, destination_y = -1;
        int original_x = live_profile ? live_profile->runtime.party_x : -1;
        int original_y = live_profile ? live_profile->runtime.party_y : -1;
        int level = live_profile ? live_profile->runtime.current_level : -1;
        uint32_t before_hash = 0u;
        if (dungeon && live_profile) {
            for (size_t n = 0; n < sizeof(steps) / sizeof(steps[0]); ++n) {
                int16_t x, y;
                if (dm1_viewport_3d_resolve_relative_map_xy(
                        live_profile->runtime.party_dir, steps[n].depth,
                        steps[n].lateral, original_x, original_y, &x, &y) &&
                    csb_v1_dungeon_get_square_type(dungeon, level, x, y) ==
                        DM1_SQUARE_CORRIDOR &&
                    csb_v1_dungeon_get_first_thing(dungeon, level, x, y) < 0) {
                    choice = (int)n;
                    destination_x = x;
                    destination_y = y;
                    break;
                }
            }
        }
        CHECK(choice >= 0, "F31 original map has an empty adjacent corridor");
        if (choice >= 0) {
            f31_draw_next_source_frame(&view, framebuffer, 320, 200);
            before_hash = f31_viewport_fnv1a(framebuffer, language);
            CHECK(M11_GameView_HandleInput(&view, steps[choice].input) ==
                      M11_GAME_INPUT_REDRAW &&
                      live_profile->runtime.last_input_dispatch.dequeued &&
                      live_profile->runtime.last_input_dispatch.dispatchedMove &&
                      live_profile->runtime.current_level == level &&
                      live_profile->runtime.party_x == destination_x &&
                      live_profile->runtime.party_y == destination_y,
                  "F31 source corridor input moves the party through C003..C006");
            f31_draw_next_source_frame(&view, framebuffer, 320, 200);
            CHECK(before_hash != 0u &&
                      f31_viewport_fnv1a(framebuffer, language) != before_hash &&
                      f31_viewport_fnv1a(framebuffer, language) ==
                          view.csbState.runtime_viewport_pixel_hash &&
                      view.csbState.runtime_viewport_source_session_ready,
                  "F31 F0128 redraws the source aperture after a verified step");
            for (int wait = 0; wait < 32 &&
                 (view.world.disabledMovementTicks ||
                  view.world.projectileDisabledMovementTicks); ++wait)
                (void)M11_GameView_AdvanceIdleTick(&view);
            CHECK(M11_GameView_HandleInput(&view, steps[choice].reverse) ==
                      M11_GAME_INPUT_REDRAW &&
                      live_profile->runtime.current_level == level &&
                      live_profile->runtime.party_x == original_x &&
                      live_profile->runtime.party_y == original_y,
                  "F31 returns through the same corridor before later fixtures");
        }
        f31_wait_native_c11(&view);
        {
            const int jp = language == CSB_FMTOWNS_SWITCH_JAPANESE;
            const int viewport_y = jp ? 31 : 33;
            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_REST_TOGGLE) ==
                      M11_GAME_INPUT_REDRAW && view.resting,
                  "F31 C145 enters resting mode");
            {
                CSB_V1_BootProfile *bp = (CSB_V1_BootProfile *)view.csbBootProfile;
                const uint32_t seed = bp->runtime.csbwin_random_seed;
                int x = 0, y = 0, valid, bad = 0, ink = 0;
                unsigned char *rest = malloc(320u * 200u);
                uint8_t *synthetic_font = NULL;
                valid = jp ? csb_v1_media720_f0379_rest_japanese_origin(
                                 bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size,
                                 0, &x, &y) :
                             csb_v1_media720_f0379_rest_text_origin(
                                 bp->fmtowns_layout696_bytes, bp->fmtowns_layout696_size,
                                 0, 7u, &x, &y);
                if (rest && valid) {
                    unsigned char japanese_pixels[16 * 56] = {0};
                    /* Give a configured ROM the first opportunity to bind. */
                    if (jp && getenv("FIRESTAFF_FMTOWNS_FONT_ROM")) {
                        memset(rest, 0xff, 320u * 200u);
                        M11_GameView_Draw(&view, rest, 320, 200);
                    }
                    if (jp &&
                        !fmtowns_bios_host_current_pc34() &&
                        !fmtowns_tbios_shim_has_rom_pc34()) {
                        /* Deterministic test font, not original ROM data.
                         * Exercise the same ANK/JIS transport and raster. */
                        synthetic_font = malloc(8192u * 32u);
                        if (synthetic_font) {
                            for (size_t i = 0; i < 8192u * 32u; ++i)
                                synthetic_font[i] = (uint8_t)(i * 37u ^ (i >> 7) ^ (i >> 13));
                            CHECK(fmtowns_tbios_shim_load_rom_pc34(synthetic_font, 8192u * 32u),
                                  "F31J F0379 deterministic test font loads");
                        } else ++bad;
                    }
                    memset(rest, 0xff, 320u * 200u);
                    M11_GameView_Draw(&view, rest, 320, 200);
                    if (jp && fmtowns_tbios_shim_has_rom_pc34()) {
                        /* COMMAND.C F0379 uses three JIS glyphs and an
                         * 8px ANK exclamation mark. Read the ROM directly
                         * to check the composed pixels independently. */
                        static const uint8_t bytes[] = {0x8b, 0x4e, 0x82, 0xab,
                                                        0x82, 0xeb, '!'};
                        int gx = 0;
                        for (int at = 0; at < 7; ) {
                            uint8_t glyph[32] = {0}, gw = 0, gh = 0;
                            size_t count = 0;
                            int w = at == 6 ? 8 : 16;
                            int ok = w == 8 ? fmtowns_tbios_shim_fetch_ank_glyph_pc34(
                                                   bytes[at], glyph) :
                                fmtowns_bios_host_fetch_sjis_glyph_pc34(bytes[at],
                                    bytes[at + 1], glyph, sizeof(glyph), &count,
                                    &gw, &gh) == FMTOWNS_BIOS_HOST_OK &&
                                count == 32 && gw == 16 && gh == 16;
                            if (!ok) ++bad;
                            for (int r = 0; r < 16; ++r)
                                for (int c = 0; c < w; ++c)
                                    japanese_pixels[r * 56 + gx + c] =
                                        (glyph[r * 2 + c / 8] & (0x80u >> (c & 7))) ? 4u : 0u;
                            gx += w;
                            at += w == 8 ? 1 : 2;
                        }
                    }
                    for (int row = 0; row < 136; ++row)
                        for (int col = 0; col < 224; ++col) {
                            unsigned char expected = 0;
                            if (!jp && row >= y && row < y + M11_FONT_CHAR_VISIBLE_H &&
                                col >= x && col < x + 42) {
                                const char *label = "WAKE UP";
                                int cell = (col - x) / 6, cx = (col - x) % 6;
                                expected = M11_Font_GetPixel(&view.originalFont,
                                    (unsigned char)label[cell] * M11_FONT_CHAR_CELL_WIDTH +
                                    M11_FONT_X_OFFSET + cx, row - y) ? 4u : 0u;
                            }
                            unsigned char actual = rest[(viewport_y + row) * 320 + col];
                            if (jp && row >= y && row < y + 16 && col >= x && col < x + 56)
                                expected = japanese_pixels[(row - y) * 56 + col - x];
                            if (actual != expected) ++bad;
                            ink += actual == 4u;
                        }
                    /* F0456/F0136 hatches C009, C011 and C013 at
                     * screen-anchored EGB checker positions. */
                    for (int row = jp ? 50 : 42; row < 200; ++row) {
                        int in_box = jp ? ((row >= 50 && row < 83) ||
                                            (row >= 85 && row < 157) || row >= 159) :
                                           ((row >= 42 && row < 75) ||
                                            (row >= 77 && row < 122) ||
                                            (row >= 124 && row < 169));
                        if (!in_box) continue;
                        for (int col = 233; col < 320; ++col)
                            if (((col ^ row) & 1) == 0 && (rest[row * 320 + col] & 15u))
                                ++bad;
                    }
                }
                CHECK(rest && valid && !bad &&
                          (ink > 0 || (jp && !fmtowns_tbios_shim_has_rom_pc34())) &&
                          bp->runtime.csbwin_random_seed == seed,
                      "F31 F0379 clears the native viewport without consuming RNG");
                if (synthetic_font) {
                    if (fmtowns_bios_host_current_pc34() == fmtowns_tbios_shim_host_pc34())
                        fmtowns_bios_host_unbind_pc34();
                    (void)fmtowns_tbios_shim_load_rom_pc34(NULL, 0u);
                    free(synthetic_font);
                }
                free(rest);
            }
            (void)M11_GameView_HandlePointerButton(
                &view, 0, viewport_y + 136, DM1_V1_MOUSE_MASK_LEFT_PC34);
            CHECK(view.resting, "F31 C146 excludes the first row below C007");
            if (!view.resting)
                (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_REST_TOGGLE);
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 0, viewport_y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && !view.resting,
                  "F31 C146 wakes on the first native C007 row");
            if (view.resting)
                (void)M11_GameView_HandlePointerButton(
                    &view, 319, 199, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        }
        {
            CHECK(!view.csbGameFrozen, "F31 starts unfrozen");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 1, 199, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && view.csbGameFrozen,
                  "F31 C147 freezes at the last source pixel");
            {
                const uint32_t frozenTime = live_profile->runtime.game_time;
                CHECK(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_IGNORED &&
                          live_profile->runtime.game_time == frozenTime,
                      "F31 C147 stops the native source clock");
                CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                          M11_GAME_INPUT_IGNORED,
                      "F31 frozen game rejects movement");
            }
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 320, 199, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_IGNORED && view.csbGameFrozen,
                  "F31 C148 excludes pixels outside C002");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 319, 199, DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                      M11_GAME_INPUT_REDRAW && !view.csbGameFrozen,
                  "F31 C148 unfreezes on a right click anywhere in C002");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 0, 198, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && view.csbGameFrozen,
                  "F31 C147 includes the first source pixel");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 112, 80, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && !view.csbGameFrozen,
                  "F31 C148 unfreezes on a left click without dungeon interaction");
        }
        {
            /* Exercise the actual SDL CDDA transport with a short silent
             * Red Book buffer. No original audio is embedded in the test. */
            static const uint8_t pcm[4096] = {0};
            const int music_before = M11_GameView_GetMusicEnabled(&view);
            const int played = M11_Audio_PlayCdda(&view.audioState, pcm,
                                                   sizeof(pcm), 1);
            CHECK(played, "F31 freeze audio test opens the SDL CDDA transport");
            if (played) {
                view.csbFmtownsCddaPlaying = 1;
                view.csbFmtownsCddaPaused = 0;
                (void)M11_GameView_SetMusicEnabled(&view, 1);
                (void)M11_GameView_SetMusicEnabled(&view, 0);
                CHECK(!view.csbFmtownsCddaPaused && !view.audioState.cddaPaused,
                      "F31 C141 leaves CDDA unchanged before F0743");
                (void)M11_GameView_SetMusicEnabled(&view, 1);
                (void)M11_GameView_AdvanceIdleTick(&view);
                CHECK(!view.csbFmtownsCddaPaused && !view.audioState.cddaPaused,
                      "F31 two C141 toggles before F0743 do not pause CDDA");
                (void)M11_GameView_SetMusicEnabled(&view, 0);
                (void)M11_GameView_AdvanceIdleTick(&view);
                (void)M11_GameView_SetMusicEnabled(&view, 1);
                CHECK(view.csbFmtownsCddaPaused && view.audioState.cddaPaused,
                      "F31 F0743 pauses CDDA and C141 enable does not resume");
                (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_FREEZE_TOGGLE);
                CHECK(view.csbGameFrozen && view.csbFmtownsCddaPaused &&
                          view.audioState.cddaPaused,
                      "F31 C147 pauses the active CDDA transport");
                (void)M11_GameView_SetMusicEnabled(&view, 0);
                (void)M11_GameView_SetMusicEnabled(&view, 1);
                CHECK(view.audioState.cddaPaused,
                      "F31 enabling music does not resume a frozen game");
                (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_FREEZE_TOGGLE);
                CHECK(!view.csbGameFrozen && !view.csbFmtownsCddaPaused &&
                          !view.audioState.cddaPaused,
                      "F31 C148 resumes the same CDDA transport");
                (void)M11_Audio_StopCdda(&view.audioState);
                view.csbFmtownsCddaPlaying = 0;
                view.csbFmtownsCddaPaused = 0;
                (void)M11_GameView_SetMusicEnabled(&view, music_before);
            }
        }
        {
            /* F31 C147/F0649 C006: independently compare the complete
             * source viewport to native font cells and replay the frozen
             * raster without another F0128 draw. */
            unsigned char frozen[320 * 200], replay[320 * 200];
            const int jp = language == CSB_FMTOWNS_SWITCH_JAPANESE;
            const int vy = jp ? 31 : 33;
            int errors = 0, ink = 0;
            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_FREEZE_TOGGLE) ==
                      M11_GAME_INPUT_REDRAW && view.csbGameFrozen,
                  "F31 C147 enters frozen presentation");
            memset(frozen, 0x5a, sizeof(frozen));
            M11_GameView_Draw(&view, frozen, 320, 200);
            {
                const int tops[] = {jp ? 50 : 42, jp ? 85 : 77, jp ? 159 : 124};
                const int heights[] = {33, jp ? 72 : 45, jp ? 41 : 45};
                int bad = 0;
                for (int area = 0; area < 3; ++area) {
                    if (area == 2 && view.inventoryPanelActive) continue;
                    for (int y = tops[area]; y < tops[area] + heights[area]; ++y)
                        for (int x = 233; x < 320; ++x)
                            if (((x ^ y) & 1) == 0 &&
                                frozen[y * 320 + x] != 0) ++bad;
                }
                CHECK(bad == 0, "F31 C147 hatches native C009/C013/C011");
            }
            if (!jp) {
                const char *label = "GAME FROZEN";
                for (int y = 0; y < 136; ++y) for (int x = 0; x < 224; ++x) {
                    int expected = 0;
                    /* F0645 measures 65x5; C006 centers at (112,68).
                     * F0649 passes bottom 69 to F0644, which writes six rows from 65. */
                    if (y >= 65 && y < 71 && x >= 79 && x < 145) {
                        int c = (x - 79) / 6, col = (x - 79) % 6;
                        expected = M11_Font_GetPixel(&view.originalFont,
                            (unsigned char)label[c] * 8 + 3 + col, y - 65) ? 4 : 0;
                    }
                    int actual = frozen[(vy + y) * 320 + x];
                    if (actual != expected) ++errors;
                    if (actual == 4) ++ink;
                }
                CHECK(ink > 0 && errors == 0,
                      "F31E frozen C006 matches original C695 font and black viewport");
            } else {
                const uint8_t bytes[] = {0xb9,0xde,0xb0,0xd1,0x92,0x86,0x92,0x66};
                const int offsets[] = {0,1,2,3,4,6};
                int has_rom = fmtowns_tbios_shim_has_rom_pc34();
                int gx = 80;
                for (int g = 0; g < 6; ++g) {
                    uint8_t glyph[32] = {0}, gw = 0, gh = 0;
                    size_t count = 0;
                    int at = offsets[g], gw_pixels = g < 4 ? 8 : 16;
                    if (has_rom) {
                        int ok = g < 4
                            ? fmtowns_tbios_shim_fetch_ank_glyph_pc34(bytes[at], glyph)
                            : fmtowns_bios_host_fetch_sjis_glyph_pc34(bytes[at],
                                  bytes[at + 1], glyph, sizeof(glyph), &count,
                                  &gw, &gh) == FMTOWNS_BIOS_HOST_OK;
                        CHECK(ok, "F31J frozen source glyph is available");
                    }
                    for (int row = 0; row < 16; ++row)
                        for (int col = 0; col < gw_pixels; ++col) {
                            int expected = glyph[row * 2 + col / 8] &
                                           (0x80u >> (col & 7)) ? 4 : 0;
                            int actual = frozen[(vy + 60 + row) * 320 + gx + col];
                            if (actual != expected) ++errors;
                            if (actual == 4) ++ink;
                        }
                    gx += gw_pixels;
                }
                CHECK(errors == 0 && (!has_rom || ink > 0),
                      "F31J frozen C006 uses native ANK/JIS or remains black without ROM");
            }
            memset(replay, 0xa5, sizeof(replay));
            M11_GameView_Draw(&view, replay, 320, 200);
            CHECK(memcmp(frozen, replay, sizeof(frozen)) == 0,
                  "F31 C147 replays the frozen raster");
            (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_FREEZE_TOGGLE);
            CHECK(!view.csbGameFrozen && !view.csbFmtownsFrozenFrameValid,
                  "F31 C148 releases the frozen raster");
        }
        /* F0371 selects G0452 while G0506 is set. Construct a second
         * source-backed champion from the admitted original for this
         * two-player overlap test, then restore both owners. */
        {
            CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
            M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
            CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
            CHECK(saved_view && saved_runtime, "F31 action priority snapshot");
            if (saved_view && saved_runtime) {
                memcpy(saved_view, &view, sizeof(view));
                memcpy(saved_runtime, &profile->runtime, sizeof(*saved_runtime));
                if (profile->runtime.party_state.ChampionCount == 1) {
                    profile->runtime.party_state.Champions[1] =
                        profile->runtime.party_state.Champions[0];
                    profile->runtime.party_state.ChampionCount = 2;
                    view.world.party.champions[1] = view.world.party.champions[0];
                    view.world.party.championCount = 2;
                }
                CHECK(M11_GameView_SetActingChampion(&view, 0) &&
                          M11_GameView_SetActingChampion(&view, 1) &&
                          M11_GameView_SetActingChampion(&view, 0),
                      "F31 overlap fixture admits two source actors");
                (void)M11_GameView_HandlePointerButton(&view, 256,
                    language == CSB_FMTOWNS_SWITCH_JAPANESE ? 99 : 91,
                    DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(view.actingChampionOrdinal == 0,
                      "F31 C113 row wins over underlying other-champion icon");
                memcpy(&profile->runtime, saved_runtime, sizeof(*saved_runtime));
                memcpy(&view, saved_view, sizeof(view));
            }
            free(saved_runtime);
            free(saved_view);
        }
        /* PANEL.C F0355 replaces C003's viewport with C017.
         * C010 retains its pixels, while F0136 hatches C009 on open. */
        {
            CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
            M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
            CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
            CHECK(saved_view && saved_runtime, "F31 right-column snapshot");
            if (saved_view && saved_runtime) {
                unsigned char before[320 * 200], after[320 * 200];
                const int top = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 85 : 77;
                const int movement_top = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 159 : 124;
                memcpy(saved_view, &view, sizeof(view));
                memcpy(saved_runtime, &profile->runtime, sizeof(*saved_runtime));
                if (view.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&view);
                for (int active = 0; active < 2; ++active) {
                    int mismatches = 0, hatched_changes = 0;
                    M11_GameView_ClearActingChampion(&view);
                    if (active) CHECK(M11_GameView_SetActingChampion(&view, 0),
                                      "F31 right-column source actor");
                    memset(before, 0, sizeof(before));
                    f31_draw_next_source_frame(&view, before, 320, 200);
                    (void)M11_GameView_HandlePointerButton(&view, 50, 5,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34);
                    CHECK(view.inventoryPanelActive, "F31 native inventory opens");
                    memset(after, 0, sizeof(after));
                    f31_draw_next_source_frame(&view, after, 320, 200);
                    for (int y = top; y < 200; ++y)
                        for (int x = 233; x < 320; ++x) {
                            int i = y * 320 + x;
                            /* F0355:2372 hatches C009 using F0136. Towns
                             * F0697 writes black on the screen-anchored
                             * checker and leaves all other pixels intact. */
                            unsigned char expected = y >= movement_top &&
                                ((x + y) & 1) == 0 ? 0u : before[i];
                            hatched_changes += expected != before[i];
                            mismatches += expected != after[i];
                        }
                    CHECK(mismatches == 0 && hatched_changes > 0,
                          "F31 inventory preserves C010 and hatches C009");
                    (void)M11_GameView_HandlePointerButton(&view, 50, 5,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34);
                }
                memcpy(&profile->runtime, saved_runtime, sizeof(*saved_runtime));
                memcpy(&view, saved_view, sizeof(view));
            }
            free(saved_runtime);
            free(saved_view);
        }
        /* PANEL.C F0355:2267-2272 rejects a dead champion before
         * changing G0423, including a right-click on the status box. */
        {
            CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
            M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
            CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
            CHECK(saved_view && saved_runtime, "F31 dead inventory snapshot");
            if (saved_view && saved_runtime) {
                memcpy(saved_view, &view, sizeof(view));
                memcpy(saved_runtime, &profile->runtime, sizeof(*saved_runtime));
                if (view.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&view);
                profile->runtime.party_state.Champions[0].CurrentHealth = 0;
                view.world.party.champions[0].hp.current = 0;
                (void)M11_GameView_HandlePointerButton(&view, 50, 5,
                    DM1_V1_MOUSE_MASK_RIGHT_PC34);
                CHECK(!view.inventoryPanelActive && view.dm1InventoryChampionOrdinal == 0,
                      "F31 dead champion cannot open inventory through C007");
                memcpy(&profile->runtime, saved_runtime, sizeof(*saved_runtime));
                memcpy(&view, saved_view, sizeof(view));
            }
            free(saved_runtime);
            free(saved_view);
        }
        /* PANEL.C F0355 and COMMAND.C F0380 reject inventory changes
         * while G0331/G0333 or G2152 owns a held control. */
        {
            CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
            M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
            CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
            CHECK(saved_view && saved_runtime, "F31 held-control snapshot");
            if (saved_view && saved_runtime) {
                memcpy(saved_view, &view, sizeof(view));
                memcpy(saved_runtime, &profile->runtime, sizeof(*saved_runtime));
                if (view.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&view);
                for (int held = 0; held < 3; ++held) {
                    const int ordinal = view.dm1InventoryChampionOrdinal;
                    view.v1EyePressActive = held == 0;
                    view.dm1PressingMouth = held == 1;
                    view.dm1PressingClosedWall = held == 2;
                    (void)M11_GameView_HandlePointerButton(&view, 50, 5,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34);
                    CHECK(!view.inventoryPanelActive &&
                              view.dm1InventoryChampionOrdinal == ordinal,
                          "F31 C007 cannot change inventory while a control is held");
                }
            }
            if (saved_view && saved_runtime) {
                memcpy(&profile->runtime, saved_runtime, sizeof(*saved_runtime));
                memcpy(&view, saved_view, sizeof(view));
            }
            free(saved_runtime);
            free(saved_view);
        }
        /* Retail F31 C696 C082 is x234..318, EN y86..96 / JP y94..113.
         * C098 is a separate Pass zone. The old seven-pixel text-line
         * approximation incorrectly dispatched the name band. This
         * uses the admitted F31 MINI.DAT champion/action list; no action
         * fixture or synthetic menu state is introduced. */
        {
            /* F0383 copies row zero unconditionally, then compacts only
             * qualified optional rows. Exercise the live F31 selector and
             * its public row consumer with a reversible G0489 fixture. */
            CSB_V1_BootProfile *p = (CSB_V1_BootProfile *)view.csbBootProfile;
            uint16_t hand = p->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND];
            int set = hand == THING_NONE ? 2 :
                csb_v1_boot_runtime_object_action_set_index_pc34(p, hand);
            CHECK(set > 0 && set < CSB_V1_ACTION_SET_COUNT,
                  "F31 native action-hand set is available");
            if (set > 0 && set < CSB_V1_ACTION_SET_COUNT) {
                uint8_t saved_set[CSB_V1_ACTION_SET_BYTES], rows[3];
                DM1_V1_ActionListPc34 saved_list = view.dm1ActingActionList;
                unsigned int saved_owner = view.dm1ActingActionListOwnerOrdinal;
                unsigned int saved_actor = view.actingChampionOrdinal;
                int saved_count = view.dm1ActingActionCount;
                memcpy(saved_set, p->runtime.action_sets[set], sizeof(saved_set));
                p->runtime.action_sets[set][0] = 6;
                p->runtime.action_sets[set][1] = 7;
                p->runtime.action_sets[set][2] = 8;
                p->runtime.action_sets[set][3] = 127;
                p->runtime.action_sets[set][4] = 0;
                CHECK(M11_GameView_SetActingChampion(&view, 0) &&
                          M11_GameView_GetActingActionIndices(&view, rows) &&
                          rows[0] == 6 && rows[1] == 8 && rows[2] == 255 &&
                          view.dm1ActingActionCount == 2,
                      "F31 F0383 filters and compacts optional source rows");
                memcpy(p->runtime.action_sets[set], saved_set, sizeof(saved_set));
                view.dm1ActingActionList = saved_list;
                view.dm1ActingActionListOwnerOrdinal = saved_owner;
                view.actingChampionOrdinal = saved_actor;
                view.dm1ActingActionCount = saved_count;
            }
        }
        memset(fmtowns_actions, 0xff, sizeof(fmtowns_actions));
        ((CSB_V1_BootProfile *)view.csbBootProfile)->runtime.action_area =
            CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
        CHECK(M11_GameView_SetActingChampion(&view, 0),
              "F31 actor opens original action menu");
        {
            static const int modes[] = {M12_PRESENTATION_V1_ORIGINAL,
                M12_PRESENTATION_V20_FILTERED, M12_PRESENTATION_V21_UPSCALED};
            const int savedMode = view.presentationMode;
            const int jp = language == CSB_FMTOWNS_SWITCH_JAPANESE;
            const int width = jp ? 96 : 87, height = jp ? 72 : 45;
            const int menuY = jp ? 85 : 77;
            int cropHeight = height;
            size_t graphics_size = 0;
            uint8_t *graphics = load_profile_graphics(live_profile, &graphics_size);
            uint8_t source[96 * 72];
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            memset(&receipt, 0, sizeof(receipt));
            CHECK(M11_GameView_GetActingActionIndices(&view, fmtowns_actions),
                  "F31 original action rows available for source crop oracle");
            if (fmtowns_actions[2] == 0xffu) cropHeight = jp ? 51 : 33;
            if (fmtowns_actions[1] == 0xffu) cropHeight = jp ? 30 : 21;
            CHECK(graphics && csb_v1_fmtowns_graphics_decode_item(
                      graphics, graphics_size, 10, source, sizeof(source), &receipt) &&
                      receipt.valid && receipt.width == width && receipt.height == height,
                  "F31 oracle decodes original language-specific C010");
            if (receipt.valid && receipt.width == width && receipt.height == height) {
                for (int mode = 0; mode < 3; ++mode) {
                    int mismatch = 0;
                    view.presentationMode = modes[mode];
                    f31_draw_next_source_frame(&view, framebuffer, 320, 200);
                    if (jp && mode == 0 && getenv("FIRESTAFF_FMTOWNS_FONT_ROM")) {
                        const CSB_V1_BootProfile *p =
                            (const CSB_V1_BootProfile *)view.csbBootProfile;
                        const char *label = csb_v1_runtime_action_name_c699(
                            &p->runtime, fmtowns_actions[0]);
                        size_t length = strlen(label), glyph_size = 0u;
                        uint8_t glyph[32], gw = 0u, gh = 0u;
                        int mismatch = 0;
                        CHECK(length > 0u && (length % 2u) == 0u &&
                              fmtowns_bios_host_fetch_sjis_glyph_pc34(
                                  (uint8_t)label[0], (uint8_t)label[1],
                                  glyph, sizeof(glyph), &glyph_size, &gw, &gh) ==
                                      FMTOWNS_BIOS_HOST_OK &&
                              glyph_size == sizeof(glyph) && gw == 16u && gh == 16u,
                              "F31J action label binds the source Towns glyph");
                        if (length > 0u && (length % 2u) == 0u &&
                            glyph_size == sizeof(glyph)) {
                            int left = 277 - ((int)(length / 2u) * 16 + 1) / 2;
                            for (int gy = 0; gy < 16; ++gy)
                                for (int gx = 0; gx < 16; ++gx) {
                                    uint8_t expected =
                                        (glyph[gy * 2 + gx / 8] & (0x80u >> (gx & 7)))
                                            ? 4u : 0u;
                                    if (framebuffer[(96 + gy) * 320 + left + gx] != expected)
                                        ++mismatch;
                                }
                            CHECK(mismatch == 0,
                                  "F31J action label uses source glyph pixels at C085");
                        }
                    }
                    CHECK(f31_viewport_fnv1a(framebuffer, language) ==
                              view.csbState.runtime_viewport_pixel_hash,
                          "F31 full viewport remains source-positioned beside the active menu in every mode");
                    /* Border columns exclude name/action glyphs. Include
                     * x233/234, previously overwritten by viewport restore.
                     * Check the final public frame, not an isolated blit. */
                    for (int y = 0; y < height; ++y)
                        for (int x = 0; x < 87; ++x) {
                            if (x >= 2 && x < 81) continue;
                            uint8_t expected = y < cropHeight ?
                                source[y * width + x + (jp ? 9 : 0)] : 0;
                            if (framebuffer[(menuY + y) * 320 + 233 + x] != expected)
                                ++mismatch;
                        }
                    CHECK(mismatch == 0,
                          "F31 final active-menu border matches original C010 in all modes");
                }
            }
#ifndef _WIN32
            if (!jp && fmtowns_actions[0] != 0xffu) {
                /* A loaded UI catalog must not replace the original F0384
                 * G0490 text in the F31E native action panel. */
                char dir[] = "firestaff-csb-action-po-XXXXXX";
                const CSB_V1_BootProfile *p =
                    (const CSB_V1_BootProfile *)view.csbBootProfile;
                const char *label = csb_v1_runtime_action_name_c699(
                    &p->runtime, fmtowns_actions[0]);
                char path[128];
                int mismatch = 0;
                FILE *file = NULL;
                int ready = mkdtemp(dir) != NULL;
                if (ready) {
                    snprintf(path, sizeof(path), "%s/csb.sv.po", dir);
                    file = fopen(path, "wb");
                    if (file) {
                        fprintf(file, "msgid \"%s\"\nmsgstr \"ZZZZZZZZZZZZ\"\n", label);
                        ready = fclose(file) == 0 && fs_po_load(path) > 0;
                    } else ready = 0;
                }
                CHECK(ready && label[0] && strcmp(label, "ZZZZZZZZZZZZ") != 0 &&
                      strcmp(fs_po_gettext_in_domain("csb", label), "ZZZZZZZZZZZZ") == 0,
                      "F31E action test loads a distinct UI translation");
                if (ready) {
                    view.presentationMode = modes[0];
                    f31_draw_next_source_frame(&view, framebuffer, 320, 200);
                    for (int cell = 0, ended = 0; cell < 12; ++cell) {
                        unsigned char ch = ' ';
                        if (!ended && label[cell]) ch = (unsigned char)label[cell];
                        else ended = 1;
                        for (int y = 0; y < 6; ++y)
                            for (int x = 0; x < 6; ++x) {
                                int bit = y * 1024 + ch * 8 + 3 + x;
                                unsigned char expected = view.originalFont.bitmap[bit / 8] &
                                    (0x80u >> (bit % 8)) ? 4u : 0u;
                                if (framebuffer[(89 + y) * 320 + 241 + cell * 6 + x] != expected)
                                    ++mismatch;
                            }
                    }
                    CHECK(mismatch == 0, "F31E action uses native C699 bytes despite UI translation");
                    /* Reset the test process's CSB catalog to pass-through. */
                    file = fopen(path, "wb");
                    if (file) { fclose(file); (void)fs_po_load(path); }
                }
                if (dir[0] && ready) { unlink(path); rmdir(dir); }
            }
#endif
            free(graphics);
            view.presentationMode = savedMode;
        }
        (void)M11_GameView_HandlePointerButton(
            &view, 240, language == CSB_FMTOWNS_SWITCH_JAPANESE ? 87 : 79,
            DM1_V1_MOUSE_MASK_LEFT_PC34);
        CHECK(view.actingChampionOrdinal == 1u,
              "F31 name band does not dispatch an action");
        {
            const int passX = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 295 : 285;
            const int passY = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 85 : 77;
            const int leader = view.world.party.activeChampionIndex;
            const int stamina = view.world.party.champions[0].stamina.current;
            for (int corner = 0; corner < 2; ++corner) {
                ((CSB_V1_BootProfile *)view.csbBootProfile)->runtime.action_area =
                    CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
                CHECK(M11_GameView_SetActingChampion(&view, 0),
                      "F31 original actor reopens menu for Pass");
                (void)M11_GameView_HandlePointerButton(
                    &view, corner ? 319 : passX, passY + (corner ? 6 : 0),
                    DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(view.actingChampionOrdinal == 0u &&
                          view.world.party.activeChampionIndex == leader &&
                          view.world.party.champions[0].stamina.current == stamina,
                      "F31 C098 inclusive Pass corners close without an action");
            }
        }
        ((CSB_V1_BootProfile *)view.csbBootProfile)->runtime.action_area =
            CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
        CHECK(M11_GameView_SetActingChampion(&view, 0) &&
                  M11_GameView_GetActingActionIndices(&view, fmtowns_actions) &&
                  fmtowns_actions[0] != 0xffu &&
                  M11_GameView_HandlePointerButton(
                      &view, 240, language == CSB_FMTOWNS_SWITCH_JAPANESE ? 99 : 91,
                      DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW &&
                  view.actingChampionOrdinal == 0u,
              "F31 CHTW Game action row uses its original C696 geometry");
        {
            static const int modes[] = {M12_PRESENTATION_V1_ORIGINAL,
                M12_PRESENTATION_V20_FILTERED, M12_PRESENTATION_V21_UPSCALED};
            const int savedMode = view.presentationMode;
            const int jp = language == CSB_FMTOWNS_SWITCH_JAPANESE;
            const int width = jp ? 96 : 87, height = jp ? 41 : 45;
            const int panelY = jp ? 159 : 124;
            const int pointerY = jp ? 169 : 135;
            size_t graphics_size = 0;
            uint8_t *graphics = load_profile_graphics(live_profile, &graphics_size);
            uint8_t source[96 * 45];
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            memset(&receipt, 0, sizeof(receipt));
            /* MENUDRAW.C F0395 -> F0660(C013,C009): decode the retail
             * bitmap independently of M11's installed asset cache. F31J's
             * 96-pixel source is right-anchored then clipped by nine pixels.
             * The full final panel, not an isolated blitter, is the oracle. */
            CHECK(graphics && csb_v1_fmtowns_graphics_decode_item(
                      graphics, graphics_size, 13, source, sizeof(source), &receipt) &&
                      receipt.valid && receipt.width == width && receipt.height == height,
                  "F31 oracle decodes original language-specific C013");
            if (receipt.valid && receipt.width == width && receipt.height == height &&
                live_profile) {
                for (int mode = 0; mode < 3; ++mode) {
                    int mismatch = 0;
                    int beforeDirection = live_profile->runtime.party_dir;
                    int beforeX = live_profile->runtime.party_x;
                    int beforeY = live_profile->runtime.party_y;
                    int beforeLevel = live_profile->runtime.current_level;
                    view.presentationMode = modes[mode];
                    f31_draw_next_source_frame(&view, framebuffer, 320, 200);
                    for (int y = 0; y < height; ++y)
                        for (int x = 0; x < 87; ++x)
                            if (framebuffer[(panelY + y) * 320 + 233 + x] !=
                                source[y * width + x + (jp ? 9 : 0)]) ++mismatch;
                    CHECK(mismatch == 0,
                          "F31 final movement panel matches all original C013 pixels in every mode");
                    /* COMMAND.C C068/C069: exercise genuine existing party
                     * rotation through public mouse input, without relocating
                     * the party or inventing a traversable square. */
                    CHECK(M11_GameView_HandlePointerButton(
                              &view, 248, pointerY, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW &&
                              live_profile->runtime.party_dir == ((beforeDirection + 3) & 3),
                          "F31 original left-arrow mouse region rotates the source party");
                    CHECK(live_profile->runtime.party_x == beforeX &&
                              live_profile->runtime.party_y == beforeY &&
                              live_profile->runtime.current_level == beforeLevel,
                          "F31 left-arrow rotation preserves source party position");
                    CHECK(M11_GameView_HandlePointerButton(
                              &view, 305, pointerY, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW &&
                              live_profile->runtime.party_dir == beforeDirection,
                          "F31 original right-arrow mouse region restores source facing");
                    CHECK(live_profile->runtime.party_x == beforeX &&
                              live_profile->runtime.party_y == beforeY &&
                              live_profile->runtime.current_level == beforeLevel,
                          "F31 right-arrow rotation preserves source party position");
                }
            }
            /* PANEL.C:2445 installs G0449 instead of G0448 while the
             * inventory is open. An arrow click must not rotate the party
             * through the obscured movement input list. */
            if (live_profile && !view.inventoryPanelActive) {
                int direction = live_profile->runtime.party_dir;
                M11_GameView_ToggleInventoryPanel(&view);
                CHECK(view.inventoryPanelActive,
                      "F31 inventory owns secondary mouse input");
                if (view.inventoryPanelActive) {
                    M11_GameInputResult result = M11_GameView_HandlePointerButton(
                        &view, 248, pointerY, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(result == M11_GAME_INPUT_IGNORED &&
                              live_profile->runtime.party_dir == direction,
                          "F31 inventory does not dispatch G0448 movement");
                    M11_GameView_ToggleInventoryPanel(&view);
                }
            }
            /* G0447 owns the status boxes. F31 G0448 has no C083;
             * G0449 C011 closes inventory anywhere on screen. */
            if (live_profile && !view.inventoryPanelActive) {
                int leader = live_profile->runtime.leader_index;
                M11_GameInputResult miss = M11_GameView_HandlePointerButton(
                    &view, 310, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34);
                CHECK(miss == M11_GAME_INPUT_IGNORED && !view.inventoryPanelActive,
                      "F31 movement right-click on the icon grid is ignored");
                if (leader >= 0 && leader < 4) {
                    miss = M11_GameView_HandlePointerButton(
                        &view, 69 * leader + 67, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34);
                    CHECK(miss == M11_GAME_INPUT_IGNORED && !view.inventoryPanelActive,
                          "F31 movement right-click in the status seam is ignored");
                }
                M11_GameInputResult opened = M11_GameView_HandlePointerButton(
                    &view, leader >= 0 && leader < 4 ? 69 * leader + 66 : 10,
                    12, DM1_V1_MOUSE_MASK_RIGHT_PC34);
                CHECK(leader >= 0 && opened == M11_GAME_INPUT_REDRAW &&
                          view.inventoryPanelActive &&
                          view.dm1InventoryChampionOrdinal == leader + 1,
                      "F31 right-click on the status box opens its inventory");
                if (view.inventoryPanelActive) {
                    M11_GameInputResult closed = M11_GameView_HandlePointerButton(
                        &view, 310, 12, DM1_V1_MOUSE_MASK_RIGHT_PC34);
                    CHECK(closed == M11_GAME_INPUT_REDRAW &&
                              !view.inventoryPanelActive,
                          "F31 right-click on the icon grid closes inventory");
                }
            }
            free(graphics);
            view.presentationMode = savedMode;
        }
        {
            static const int modes[] = {M12_PRESENTATION_V1_ORIGINAL,
                M12_PRESENTATION_V20_FILTERED, M12_PRESENTATION_V21_UPSCALED};
            const int savedMode = view.presentationMode;
            const int jp = language == CSB_FMTOWNS_SWITCH_JAPANESE;
            const int cellY = jp ? 94 : 86, cellH = jp ? 62 : 35;
            const int iconY = jp ? 117 : 96;
            size_t graphicsSize = 0;
            uint8_t *graphics = load_profile_graphics(live_profile, &graphicsSize);
            CHECK(graphics != NULL, "F31 idle oracle reads original graphics in RAM");
            for (int mode = 0; graphics && mode < 3; ++mode) {
                CSB_V1_RuntimeM11MirrorReceipt_PC34 mirror;
                int checked = 0, clicked = 0;
                f31_wait_native_c11(&view);
                memset(&mirror, 0, sizeof(mirror));
                CHECK(csb_v1_boot_runtime_m11_mirror_receipt_pc34(live_profile, &mirror) &&
                          mirror.valid && mirror.party.valid,
                      "F31 idle oracle uses the current original party receipt");
                view.presentationMode = modes[mode];
                f31_draw_source_frame(&view, framebuffer, 320, 200);
                check_f31_action_hatch_source(&view);
                for (int slot = 0; mirror.valid && mirror.party.valid &&
                     slot < mirror.party.party.championCount && slot < 4; ++slot) {
                    const struct ChampionState_Compat *champ = &mirror.party.party.champions[slot];
                    uint16_t hand = champ->inventory[CHAMPION_SLOT_ACTION_HAND];
                    int icon = -1, mismatch = 0;
                    uint8_t atlas[256 * 32];
                    CSB_V1_FmtownsItemDecodeReceipt decoded;
                    if (!champ->present) continue;
                    /* This original-party oracle covers unhatched cells.
                     * Cooldown/dead fixtures are tested separately; do not
                     * fabricate a retail party state to increase coverage. */
                    if (view.actionDisabledTicks[slot] || view.resting ||
                        view.candidateMirrorOrdinal > 0 || view.candidateMirrorPanelActive) continue;
                    if (champ->hp.current) {
                        if (hand == THING_NONE || hand == THING_ENDOFLIST) icon = 201;
                        else if (csb_v1_runtime_object_action_set_index(&live_profile->runtime, hand) > 0) {
                            icon = csb_v1_runtime_object_icon_index(&live_profile->runtime, hand);
                            CHECK(icon >= 0, "F31 actionable original hand resolves its source icon");
                            if (icon < 0) continue;
                        }
                    }
                    memset(&decoded, 0, sizeof(decoded));
                    if (icon >= 0) {
                        CHECK(csb_v1_fmtowns_graphics_decode_item(graphics, graphicsSize,
                                  42 + icon / 32, atlas, sizeof(atlas), &decoded) &&
                                  decoded.valid && decoded.width == 256 && decoded.height == 32,
                              "F31 idle oracle independently decodes the original icon atlas");
                        if (!decoded.valid || decoded.width != 256 || decoded.height != 32) continue;
                    }
                    /* OBJECT.C F0036:32 icons per atlas,16 per row;
                     * ACTIDRAW.C F0386:264-281 draws a cyan backdrop.
                     * Decoded F31 C201 uses index 12 for that backdrop,
                     * verified against the Tsugaru F31J display. */
                    for (int y = 0; y < cellH; ++y)
                        for (int x = 0; x < 20; ++x) {
                            uint8_t expected = champ->hp.current ? 4 : 0;
                            int iy = cellY + y - iconY;
                            if (icon >= 0 && x >= 2 && x < 18 && iy >= 0 && iy < 16) {
                                int sx = (icon % 16) * 16 + x - 2;
                                int sy = ((icon % 32) / 16) * 16 + iy;
                                expected = atlas[sy * 256 + sx] == 12u ? 4u : 0u;
                            }
                            if (framebuffer[(cellY + y) * 320 + 233 + 22 * slot + x] != expected)
                                ++mismatch;
                        }
                    CHECK(mismatch == 0, "F31 final idle cell matches original icon/cyan source pixels");
                    ++checked;
                    if (champ->hp.current && M11_GameView_SetActingChampion(&view, slot)) {
                        int leader = view.world.party.activeChampionIndex;
                        M11_GameView_ClearActingChampion(&view);
                        ((CSB_V1_BootProfile *)view.csbBootProfile)->runtime.action_area =
                            CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
                        (void)M11_GameView_HandlePointerButton(&view, 234 + 22 * slot,
                            cellY + cellH - 1, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(view.actingChampionOrdinal == (unsigned int)slot + 1 &&
                                  view.world.party.activeChampionIndex == leader,
                              "F31 lower idle-cell edge opens its actor without changing leader");
                        (void)M11_GameView_HandlePointerButton(&view, jp ? 295 : 285,
                            jp ? 85 : 77, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(view.actingChampionOrdinal == 0,
                              "F31 Pass closes the mouse-opened original actor menu");
                        ((CSB_V1_BootProfile *)view.csbBootProfile)->runtime.action_area =
                            CSB_V1_ACTION_AREA_ICONS; /* F0390 tick */
                        ++clicked;
                    }
                }
                CHECK(checked > 0 && clicked > 0,
                      "F31 every mode verifies real idle pixels and an eligible original actor click");
                printf("F31_IDLE_SOURCE_PIXELS language=%s mode=%d cells=%d clicks=%d\n",
                    jp ? "ja" : "en", modes[mode], checked, clicked);
            }
            free(graphics);
            view.presentationMode = savedMode;
        }
        {
            /* F0367 resolves C159 and C211/C212 inside the C151
             * status box. The gap below the name is not a leader command. */
            const int leader = view.world.party.activeChampionIndex;
            CHECK(!view.inventoryPanelActive && leader >= 0,
                  "F31 status test starts without the selected inventory");
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 4, 7, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_IGNORED &&
                      view.world.party.activeChampionIndex == leader,
                  "F31 C151 gap does not select a leader");
            CSB_V1_BootProfile *mutable_profile = (CSB_V1_BootProfile *)view.csbBootProfile;
            if (mutable_profile && mutable_profile->runtime.party_state_valid &&
                leader >= 0 && leader < view.world.party.championCount) {
                CSB_V1_Champion *champ =
                    &mutable_profile->runtime.party_state.Champions[leader];
                const uint16_t hand = mutable_profile->runtime.party_state.LeaderHandThing;
                const uint16_t slot = champ->Slots[CSB_V1_SLOT_READY_HAND];
                const int old_drag = view.v1InventoryDragActive;
                const int old_drag_slot = view.v1InventoryDragSourceSlotBox;
                if (hand == THING_NONE && slot != THING_NONE &&
                    slot != THING_ENDOFLIST) {
                    const int load = champ->Load;
                    CHECK(M11_GameView_HandlePointerButton(
                              &view, 69 * leader + 4, 10,
                              DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                              mutable_profile->runtime.party_state.LeaderHandThing == slot &&
                              champ->Slots[CSB_V1_SLOT_READY_HAND] == THING_NONE &&
                              view.v1InventoryDragActive &&
                              view.v1InventoryDragSourceSlotBox == 2 * leader,
                          "F31 C211 status hand transfers its native object");
                    champ->Slots[CSB_V1_SLOT_READY_HAND] = slot;
                    champ->Load = load;
                    mutable_profile->runtime.party_state.LeaderHandThing = hand;
                    view.v1InventoryDragActive = old_drag;
                    view.v1InventoryDragSourceSlotBox = old_drag_slot;
                }
            }
        }
        {
            static const int modes[] = {M12_PRESENTATION_V1_ORIGINAL,
                M12_PRESENTATION_V20_FILTERED, M12_PRESENTATION_V21_UPSCALED};
            const int savedMode = view.presentationMode;
            const int offsetY = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 8 : 0;
            size_t graphicsSize = 0;
            uint8_t *graphics = load_profile_graphics(live_profile, &graphicsSize);
            uint8_t background[87 * 25];
            CSB_V1_FmtownsItemDecodeReceipt decoded;
            memset(&decoded, 0, sizeof(decoded));
            CHECK(graphics && csb_v1_fmtowns_graphics_decode_item(graphics, graphicsSize,
                      9, background, sizeof(background), &decoded) && decoded.valid &&
                      decoded.width == 87 && decoded.height == 25,
                  "F31 spell oracle independently decodes authentic C009 87x25");
            if (!view.spellPanelOpen)
                (void)M11_GameView_HandlePointerButton(&view, 319, 74 + offsetY,
                    DM1_V1_MOUSE_MASK_LEFT_PC34);
            CHECK(view.spellPanelOpen && view.originalFontAvailable,
                  "F31 source spell-area parent opens its original font-backed panel");
            for (int mode = 0; decoded.valid && view.spellPanelOpen &&
                 view.originalFontAvailable && mode < 3; ++mode) {
                int mismatch = 0;
                int caster = view.dm1SpellCasting.magicCasterIndex;
                CHECK(caster >= 0 && caster < view.world.party.championCount && caster < 4,
                      "F31 spell raster has an admitted living source caster");
                if (caster < 0 || caster >= view.world.party.championCount || caster >= 4) break;
                view.presentationMode = modes[mode];
                {
                    int before = view.spellBuffer.runeCount;
                    (void)M11_GameView_HandlePointerButton(&view, 239, 58 + offsetY,
                        DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(before >= 0 && before < 4 && view.spellBuffer.runeCount == before + 1 &&
                              live_profile->runtime.party_state.Champions[caster].Incantation[before] != 0,
                          "F31 public rune click reaches the original champion incantation");
                }
                /* Deliberately stale host mirror. F0397/F0398 read the
                 * native champion, including after a save restore. */
                DM1_ChampionSpellInput savedInput = view.dm1SpellCasting.input[caster];
                view.dm1SpellCasting.input[caster].symbolStep =
                    (uint8_t)((live_profile->runtime.party_state.Champions[caster].SymbolStep + 1u) % 4u);
                view.dm1SpellCasting.input[caster].symbols[0] = 'Z';
                f31_draw_source_frame(&view, framebuffer, 320, 200);
                /* CASTER.C:90 blits C009 at C013's bottom-right. C696
                 * 220..264 are identical in CDATA/CJDATA; root C013's
                 * bottom is74/82. Border excludes all name/rune text. */
                for (int y = 0; y < 25; ++y)
                    for (int x = 0; x < 87; ++x) {
                        if (x >= 2 && x < 85 && y < 23) continue;
                        if (framebuffer[(50 + offsetY + y) * 320 + 233 + x] !=
                            background[y * 87 + x]) ++mismatch;
                    }
                CHECK(mismatch == 0, "F31 final spell border matches original C009 in every mode");
                {
                    int savedFontAvailable = view.originalFontAvailable;
                    view.originalFontAvailable = 0;
                    f31_draw_source_frame(&view, framebuffer, 320, 200);
                    mismatch = 0;
                    for (int y = 0; y < 25; ++y)
                        for (int x = 0; x < 87; ++x) {
                            if (x >= 2 && x < 85 && y < 23) continue;
                            if (framebuffer[(50 + offsetY + y) * 320 + 233 + x] !=
                                background[y * 87 + x]) ++mismatch;
                        }
                    CHECK(mismatch == 0,
                          "F31 C009 background remains source-rendered when the M653 font receipt is absent");
                    view.originalFontAvailable = savedFontAvailable;
                    f31_draw_source_frame(&view, framebuffer, 320, 200);
                }
                if (mode == 0) {
                    CHECK(f31_damage_test_record(live_profile, 251, 9, 13, 70, 11) &&
                          f31_damage_test_record(live_profile, 252, 1, 251, 1, 21),
                          "F31 F0398 native symbol container and anchor");
                    for (int cell = 0; cell < 4; ++cell)
                        CHECK(f31_damage_test_record(live_profile, 261 + cell,
                                  18, 252, 8 + 9 * cell, 0),
                              "F31 F0398 native centered symbol zone");
                }
                mismatch = 0;
                /* MENUDRAW.C:62-78 and105-119 draw six available/four
                 * selected cells. The original M653 bitmap is the oracle,
                 * not M11's glyph renderer. These low-byte rune strings
                 * do not enter F0818's Japanese system-font path. */
                for (int line = 0; line < 2; ++line) {
                    int cells = line ? 4 : 6;
                    for (int cell = 0; cell < cells; ++cell) {
                        unsigned char ch = line ?
                            (unsigned char)live_profile->runtime.party_state.Champions[caster].Incantation[cell] :
                            (unsigned char)(96 + 6 * live_profile->runtime.party_state.Champions[caster].SymbolStep + cell);
                        /* C261's left anchor is C013's x233 + C252's x1
                         * + C261's x8; it is one pixel right of PC34. */
                        int px = line ? 242 + 9 * cell : 239 + 14 * cell;
                        int py = (line ? 66 : 54) + offsetY;
                        if (line)
                            for (int prior = 0; prior <= cell; ++prior)
                                if (!live_profile->runtime.party_state.Champions[caster].Incantation[prior]) ch = ' ';
                        for (int y = 0; y < 6; ++y)
                            for (int x = 0; x < 6; ++x) {
                                int bit = y * 1024 + ch * 8 + 3 + x;
                                uint8_t expected = view.originalFont.bitmap[bit / 8] &
                                    (0x80u >> (bit % 8)) ? 4 : 0;
                                if (framebuffer[(py + y) * 320 + px + x] != expected) ++mismatch;
                            }
                    }
                }
                CHECK(mismatch == 0, "F31 source available/selected rune glyphs match M653 in every mode");
                view.dm1SpellCasting.input[caster] = savedInput;
                if (!offsetY) {
                    /* SPELDRAW.C F0393 uses C224+5*caster, visiting all
                     * living slots. C696 CDATA gives these tab origins;
                     * F0650 C228+5*caster left-aligns the native name.
                     * Inspect the untouched top row and the first M653
                     * character independently of the M11 glyph painter. */
                    static const int tab_x[4][4] = {
                        {233,280,294,308}, {233,247,294,308},
                        {233,247,261,308}, {233,247,261,275}
                    };
                    const CSB_V1_PartyState *party = &live_profile->runtime.party_state;
                    unsigned char ch = party->Champions[caster].Name[0];
                    int bad_tabs = 0, bad_name = 0;
                    for (int slot = 0; slot < 4; ++slot) {
                        unsigned char expected = slot < party->ChampionCount &&
                            party->Champions[slot].CurrentHealth ? 4u : 0u;
                        if (framebuffer[42 * 320 + tab_x[caster][slot]] != expected)
                            ++bad_tabs;
                    }
                    if (!ch || ch >= 128) ++bad_name;
                    else for (int y = 0; y < 6; ++y)
                        for (int x = 0; x < 6; ++x) {
                            int bit = y * 1024 + ch * 8 + 3 + x;
                            int ink = view.originalFont.bitmap[bit / 8] &
                                (0x80u >> (bit % 8));
                            int expected = ink ? 0 : 4;
                            if (framebuffer[(44 + y) * 320 + 235 + 14 * caster + x] != expected)
                                ++bad_name;
                        }
                    CHECK(bad_tabs == 0, "F31E F0393 inverts every living native caster tab");
                    CHECK(bad_name == 0, "F31E F0393 prints the selected native caster name in M653");
                }

                if (offsetY && !fmtowns_bios_host_current_pc34() &&
                    !fmtowns_tbios_shim_has_rom_pc34()) {
                    /* Synthetic ANK ROM, not original media. F0393 must
                     * classify native CHARDESC.Name before the M11 mirror
                     * replaces high bytes with spaces. */
                    uint8_t *rom = (uint8_t *)calloc(1u, 8192u * 32u);
                    CSB_V1_BootProfile *test_profile = (CSB_V1_BootProfile *)live_profile;
                    CSB_V1_Champion *native = &test_profile->runtime.party_state.Champions[caster];
                    char saved_name[sizeof(native->Name)];
                    CHECK(rom != NULL, "F31J synthetic ANK ROM allocated");
                    if (rom) {
                        memcpy(saved_name, native->Name, sizeof(saved_name));
                        memset(native->Name, 0, sizeof(native->Name));
                        native->Name[0] = (char)0xb9;
                        native->Name[1] = 'A';
                        /* Rows 8 and 9 survive the source's clipped
                         * C222 and C155 measurements respectively. */
                        for (int row = 8; row <= 9; ++row) {
                            rom[0x3d800u + 0xb9u * 16u + row] = 0x80u;
                            rom[0x3d800u + (unsigned)'A' * 16u + row] = 0x40u;
                        }
                        CHECK(fmtowns_tbios_shim_load_rom_pc34(rom, 8192u * 32u),
                              "F31J synthetic ANK ROM binds");
                        f31_draw_source_frame(&view, framebuffer, 320, 200);
                        {
                            int x = 235 + 14 * caster;
                            CHECK(framebuffer[50 * 320 + x] == 0 &&
                                  framebuffer[50 * 320 + x + 1] == 4 &&
                                  framebuffer[50 * 320 + x + 8] == 4 &&
                                  framebuffer[50 * 320 + x + 9] == 0,
                                  "F31J F0393 reads native high-byte and ASCII ANK name");
                            {
                                int sx, sy;
                                int resolved = csb_v1_media720_f0292_status_name_origin(
                                    live_profile->fmtowns_layout696_bytes,
                                    live_profile->fmtowns_layout696_size, 0,
                                    caster, &sx, &sy);
                                CHECK(resolved && sy == 1 &&
                                      framebuffer[(sy - 1) * 320 + sx] != 1 &&
                                      framebuffer[(sy - 1) * 320 + sx + 1] == 1 &&
                                      framebuffer[(sy - 1) * 320 + sx + 8] == 1 &&
                                      framebuffer[(sy - 1) * 320 + sx + 9] != 1,
                                      "F31J F0292 reads native high-byte and ASCII ANK name");
                            }
                        }
                        /* F31J F0952 reads EGB for JIS 7423. The P31J
                         * embedded G2216 pattern must not override this ROM. */
                        memset(rom + 7299u * 32u, 0, 32u);
                        rom[7299u * 32u] = 0x80u;
                        memset(native->Name, 0, sizeof(native->Name));
                        native->Name[0] = (char)0xea;
                        native->Name[1] = (char)0xa1;
                        f31_draw_source_frame(&view, framebuffer, 320, 200);
                        {
                            int bad = 0, x = 235 + 14 * caster;
                            for (int gy = 0; gy < 16; ++gy)
                                for (int gx = 0; gx < 16; ++gx) {
                                    int expected = gy == 0 && gx == 0 ? 0 : 4;
                                    if (framebuffer[(42 + gy) * 320 + x + gx] != expected)
                                        ++bad;
                                }
                            CHECK(bad == 0, "F31J F0393 uses the FM Towns glyph for JIS 7423");
                        }
                        memcpy(native->Name, saved_name, sizeof(saved_name));
                        fmtowns_bios_host_unbind_pc34();
                        (void)fmtowns_tbios_shim_load_rom_pc34(NULL, 0u);
                        free(rom);
                        /* Restore the source frame before the next panel
                         * snapshot. The last draw used the synthetic name. */
                        f31_draw_source_frame(&view, framebuffer, 320, 200);
                    }
                }

                {
                    uint8_t sourcePanel[87 * 33];
                    int savedCaster = view.dm1SpellCasting.magicCasterIndex;
                    for (int y = 0; y < 33; ++y)
                        memcpy(sourcePanel + y * 87,
                            framebuffer + (42 + offsetY + y) * 320 + 233, 87);
                    /* Perturb only the host presentation mirror. The
                     * original party, G0514 and incantation remain intact. */
                    view.dm1SpellCasting.magicCasterIndex = -1;
                    f31_draw_source_frame(&view, framebuffer, 320, 200);
                    mismatch = 0;
                    for (int y = 0; y < 33; ++y)
                        if (memcmp(sourcePanel + y * 87,
                            framebuffer + (42 + offsetY + y) * 320 + 233, 87)) ++mismatch;
                    CHECK(mismatch == 0,
                          "F31 source caster owns the panel even with a stale host caster mirror");
                    view.dm1SpellCasting.magicCasterIndex = savedCaster;
                }
                {
                    CSB_V1_Champion savedChampion;
                    uint32_t savedRandom = live_profile->runtime.csbwin_random_seed;
                    int savedRuneCount = view.spellBuffer.runeCount;
                    memcpy(&savedChampion, &live_profile->runtime.party_state.Champions[caster],
                        sizeof(savedChampion));
                    CHECK(M11_GameView_CloseSpellPanel(&view) && !view.spellPanelOpen &&
                              live_profile->runtime.magic_caster_index == -1 &&
                              live_profile->runtime.party_state.MagicCasterIndex == -1,
                          "F31 close clears both source caster selectors");
                    f31_draw_source_frame(&view, framebuffer, 320, 200);
                    mismatch = 0;
                    /* F0394 clears C013, including the eight rows above
                     * C009. C696 C013 is 87x33, bottom 74/82. */
                    for (int y = 0; y < 33; ++y)
                        for (int x = 0; x < 87; ++x)
                            if (framebuffer[(42 + offsetY + y) * 320 + 233 + x] != 0)
                                ++mismatch;
                    CHECK(mismatch == 0,
                          "F31 closed source spell area clears C013 in every mode");
                    CHECK(memcmp(&savedChampion,
                              &live_profile->runtime.party_state.Champions[caster],
                              sizeof(savedChampion)) == 0 &&
                              live_profile->runtime.csbwin_random_seed == savedRandom,
                          "F31 close and draw preserve the whole paid-rune champion and source RNG");
                    CHECK(M11_GameView_HandlePointerButton(&view, 319, 74 + offsetY,
                              DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_IGNORED &&
                              !view.spellPanelOpen &&
                              live_profile->runtime.magic_caster_index == -1 &&
                              live_profile->runtime.party_state.MagicCasterIndex == -1,
                          "F31 C100 cannot select a caster after F0394 clears G0514");
                    /* Model a separate F0394 selection before the host
                     * presentation is reopened; C100 itself cannot select. */
                    CHECK(csb_v1_runtime_set_magic_caster(&((CSB_V1_BootProfile *)view.csbBootProfile)->runtime, caster) >= 0 &&
                              M11_GameView_OpenSpellPanel(&view),
                          "F31 explicit F0394 selection restores the source caster");
                    CHECK(view.spellPanelOpen &&
                              live_profile->runtime.magic_caster_index == caster &&
                              live_profile->runtime.party_state.MagicCasterIndex == caster &&
                              view.spellBuffer.runeCount == savedRuneCount,
                          "F31 public reopen restores the source caster and paid incantation length");
                    for (int rune = 0; rune < savedRuneCount && rune < 4; ++rune)
                        CHECK(view.spellBuffer.runes[rune] ==
                                  (unsigned char)savedChampion.Incantation[rune],
                              "F31 public reopen restores each original paid rune");
                    CHECK(memcmp(&savedChampion,
                              &live_profile->runtime.party_state.Champions[caster],
                              sizeof(savedChampion)) == 0 &&
                              live_profile->runtime.csbwin_random_seed == savedRandom,
                          "F31 public reopen does not debit mana or mutate source champion/RNG state");
                }
                {
                    int before = view.spellBuffer.runeCount;
                    (void)M11_GameView_HandlePointerButton(&view, 311, 70 + offsetY,
                        DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(before > 0 && before <= 4 && view.spellBuffer.runeCount == before - 1 &&
                              live_profile->runtime.party_state.Champions[caster].Incantation[before - 1] == 0,
                          "F31 public recant removes the source rune without casting");
                }
            }
            free(graphics);
            view.presentationMode = savedMode;

            /* COMMAND.C G0447 keeps C100 on the primary interface while
             * PANEL.C F0355 replaces only G0442 with G0449. Inventory
             * therefore must not hide or disable the independent spell area. */
            {
                M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
                CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
                CSB_V1_RuntimeProfile *saved_runtime =
                    malloc(sizeof(profile->runtime));
                CHECK(saved_view && saved_runtime, "F31 inventory/spell snapshot");
                if (saved_view && saved_runtime) {
                    const int dy = language == CSB_FMTOWNS_SWITCH_JAPANESE ? 8 : 0;
                    memcpy(saved_view, &view, sizeof(view));
                    memcpy(saved_runtime, &profile->runtime, sizeof(profile->runtime));
                    (void)M11_GameView_HandlePointerButton(&view, 50, 5,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34);
                    CHECK(view.inventoryPanelActive && view.spellPanelOpen,
                          "F31 inventory leaves the source spell area visible");
                    if (view.inventoryPanelActive) {
                        int caster = view.dm1SpellCasting.magicCasterIndex;
                        int before = view.spellBuffer.runeCount;
                        (void)M11_GameView_HandlePointerButton(&view, 239, 58 + dy,
                            DM1_V1_MOUSE_MASK_LEFT_PC34);
                        CHECK(caster >= 0 && caster < CHAMPION_MAX_PARTY &&
                              before >= 0 && before < 4 && view.spellBuffer.runeCount == before + 1 &&
                              profile->runtime.party_state.Champions[caster].Incantation[before] != 0 &&
                              view.inventoryPanelActive,
                              "F31 C101 remains usable with inventory open");
                    }
                    memcpy(&profile->runtime, saved_runtime, sizeof(profile->runtime));
                    memcpy(&view, saved_view, sizeof(view));
                }
                free(saved_runtime);
                free(saved_view);
            }

            const int spell_failures_before = failures;
            check_f31_native_spell_casts(&view);
            check_f31_hit_wakes_to_dungeon(&view);
            check_f31_wall_knock_delay(&view);

            /* F0408 clears invalid incantations without consuming RNG;
             * a valid F0412 cast uses the native CSB runtime. */
            {
                int caster = view.dm1SpellCasting.magicCasterIndex;
                CSB_V1_BootProfile *mutable_profile =
                    (CSB_V1_BootProfile *)view.csbBootProfile;
                CSB_V1_Champion *source_champion;
                uint32_t rng_before;
                if (!view.spellPanelOpen)
                    (void)M11_GameView_OpenSpellPanel(&view);
                CHECK(mutable_profile && caster >= 0 &&
                          caster < mutable_profile->runtime.party_state.ChampionCount,
                      "F31 source-invalid cast retains an admitted magic caster");
                if (mutable_profile && caster >= 0 &&
                    caster < mutable_profile->runtime.party_state.ChampionCount &&
                    view.spellPanelOpen) {
                    source_champion =
                        &mutable_profile->runtime.party_state.Champions[caster];
                    memset(view.spellBuffer.runes, 0, sizeof(view.spellBuffer.runes));
                    view.spellBuffer.runes[0] = 0x60u; /* Lo Lo is absent from G0487. */
                    view.spellBuffer.runes[1] = 0x60u;
                    view.spellBuffer.runeCount = 2;
                    view.spellRuneRow = 0;
                    memset(source_champion->Incantation, 0,
                           sizeof(source_champion->Incantation));
                    source_champion->Incantation[0] = 0x60;
                    source_champion->Incantation[1] = 0x60;
                    source_champion->SymbolStep = 0u;
                    CSB_F31JMessageArea expected_failure;
                    int check_japanese_failure =
                        mutable_profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
                    if (check_japanese_failure) {
                        char name[sizeof(source_champion->Name) + 2u];
                        const char suffix[] = "\202\252\217\245\202\246\202\275\216\364\225\266\202\311\202\315\174\214\370\227\315\202\310\202\265";
                        expected_failure = mutable_profile->runtime.csb_f31j_message_area;
                        if (!expected_failure.initialized) csb_f31j_message_init(&expected_failure);
                        name[0] = 0x1b;
                        memcpy(name + 1, source_champion->Name, sizeof(source_champion->Name));
                        name[sizeof(name) - 1u] = 0;
                        CHECK(csb_f31j_message_print(&expected_failure, (const uint8_t *)"\n", 2, 4,
                                  mutable_profile->runtime.game_time) &&
                              csb_f31j_message_print(&expected_failure, (const uint8_t *)name, sizeof(name), 4,
                                  mutable_profile->runtime.game_time) &&
                              csb_f31j_message_print(&expected_failure, (const uint8_t *)suffix, sizeof(suffix), 4,
                                  mutable_profile->runtime.game_time),
                              "F31J F0410 source Japanese fragments are admitted");
                    }
                    rng_before = mutable_profile->runtime.csbwin_random_seed;
                    CHECK(M11_GameView_CastSpell(&view) == 1 &&
                              view.spellPanelOpen && view.spellBuffer.runeCount == 0 &&
                              source_champion->Incantation[0] == 0 &&
                              source_champion->SymbolStep == 0u &&
                              mutable_profile->runtime.csbwin_random_seed == rng_before,
                          "F31 F0409-invalid cast clears only source symbols through authenticated G0487");
                    if (check_japanese_failure)
                        CHECK(memcmp(&expected_failure, &mutable_profile->runtime.csb_f31j_message_area,
                                     sizeof(expected_failure)) == 0,
                              "F31J F0410 prints the original Japanese meaningless-spell fragments");


                    /* F0370 ignores an empty cast click, then passes a
                     * lone power rune to F0408/F0409. Exercise the pointer
                     * route, including the guard before CastSpell. */
                    CHECK(M11_GameView_HandlePointerButton(&view, 250, 68 + offsetY,
                                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_IGNORED &&
                          view.spellBuffer.runeCount == 0 &&
                          source_champion->Incantation[0] == 0,
                          "F31 empty cast pointer is ignored");
                    view.spellBuffer.runes[0] = 0x60u;
                    view.spellBuffer.runeCount = 1;
                    memset(source_champion->Incantation, 0,
                           sizeof(source_champion->Incantation));
                    source_champion->Incantation[0] = 0x60;
                    source_champion->SymbolStep = 1u;
                    rng_before = mutable_profile->runtime.csbwin_random_seed;
                    CHECK(M11_GameView_HandlePointerButton(&view, 250, 68 + offsetY,
                                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                              view.spellPanelOpen && view.spellBuffer.runeCount == 0 &&
                              source_champion->Incantation[0] == 0 &&
                              source_champion->SymbolStep == 0u &&
                              mutable_profile->runtime.csbwin_random_seed == rng_before,
                          "F31 lone power rune follows F0409/F0408 meaningless-spell path");

                    /* Keep the native allocation and timeline local to this
                     * test so the following Torch cast starts unchanged. */
                    CSB_V1_RuntimeProfile *saved_runtime =
                        malloc(sizeof(*saved_runtime));
                    CSB_V1_DungeonData *dungeon =
                        mutable_profile->runtime.dungeon_handle;
                    uint8_t *saved_raw = dungeon && dungeon->raw_data &&
                            dungeon->raw_size > 0
                        ? malloc((size_t)dungeon->raw_size) : NULL;
                    CHECK(saved_runtime && saved_raw,
                          "F31 Zokathra fixture snapshots native state");
                    if (saved_runtime && saved_raw) {
                        *saved_runtime = mutable_profile->runtime;
                        memcpy(saved_raw, dungeon->raw_data, (size_t)dungeon->raw_size);
                        view.spellBuffer.runes[0] = 0x60u;
                        view.spellBuffer.runes[1] = 0x6bu;
                        view.spellBuffer.runes[2] = 0x6eu;
                        view.spellBuffer.runes[3] = 0x76u;
                        view.spellBuffer.runeCount = 4;
                        source_champion->Incantation[0] = 0x60;
                        source_champion->Incantation[1] = 0x6b;
                        source_champion->Incantation[2] = 0x6e;
                        source_champion->Incantation[3] = 0x76;
                        mutable_profile->runtime.csbwin_random_seed = 3;
                        rng_before = mutable_profile->runtime.csbwin_random_seed;
                        CHECK(M11_GameView_CastSpell(&view) == 1 &&
                                  view.spellPanelOpen && view.spellBuffer.runeCount == 0 &&
                                  source_champion->Incantation[0] == 0 &&
                                  source_champion->SymbolStep == 0 &&
                                  mutable_profile->runtime.csbwin_random_seed != rng_before,
                              "F31 F0412 resolves native Zokathra and clears its symbols");
                        memcpy(dungeon->raw_data, saved_raw, (size_t)dungeon->raw_size);
                        mutable_profile->runtime = *saved_runtime;
                    }
                    free(saved_raw);
                    free(saved_runtime);
                }
            }
            if (argc > 1 && strcmp(argv[1], "--flip-rng-only") == 0) {
                CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
                int before = failures;
                if (profile && profile->runtime.party_state_valid &&
                    view.world.party.championCount > 0) {
                    CSB_V1_Champion *c = &profile->runtime.party_state.Champions[0];
                    struct ChampionState_Compat *mirror = &view.world.party.champions[0];
                    uint32_t expected = 3u;
                    expected = expected * UINT32_C(0xbb40e62d) + 11u;
                    expected = expected * UINT32_C(0xbb40e62d) + 11u;
                    view.inventoryPanelActive = view.dialogOverlayActive = view.mapOverlayActive = 0;
                    mirror->stamina.current = c->CurrentStamina = 100;
                    mirror->stamina.maximum = c->MaximumStamina = 100;
                    view.actionDisabledTicks[0] = 0;
                    profile->runtime.csbwin_random_seed_valid = 1;
                    profile->runtime.csbwin_random_seed = 3;
                    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&view, 0, DM1_ACTION_FLIP) &&
                              profile->runtime.csbwin_random_seed == expected,
                          "F31 FLIP advances native G0349 for stamina and the coin");
                } else {
                    CHECK(0, "F31 FLIP requires an original boot champion");
                }
                M11_GameView_Shutdown(&view);
                if (failures != before) return 1;
                puts("PASS: F31 FLIP uses the native random stream");
                return 0;
            }
            if (argc > 1 && strcmp(argv[1], "--spell-failure-only") == 0) {
                int spell_failed = failures != spell_failures_before;
                M11_GameView_Shutdown(&view);
                if (spell_failed) return 1;
                puts("PASS: original F31 spell casts and F0408 failure fragments");
                return 0;
            }
            /* F0409 uses the original F31 executable's G0487 record.
             * Enter the two paid runes through the public F0399 path, then
             * check the native F0412/F0404/F0330 transaction. */
            {
                CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
                int caster = view.dm1SpellCasting.magicCasterIndex;
                int found = 0;
                for (unsigned i = 0; i < CSB_V1_FMTOWNS_GAME_SPELL_COUNT; ++i) {
                    const CSB_V1_FmtownsGameSpell *spell =
                        &view.csbFmtownsGameHandoffReceipt.spells[i];
                    if (spell->symbols == 0x00690000u &&
                        spell->base_required_skill_level == 1 &&
                        spell->skill_index == 16 && spell->attributes == 0x3c53u) found = 1;
                }
                CHECK(found && view.csbFmtownsGameHandoffReceipt.spell_table_verified,
                      "F31 original G0487 authenticates the Torch record");
                CHECK(profile && caster >= 0 &&
                          caster < profile->runtime.party_state.ChampionCount &&
                          M11_GameView_ClearSpell(&view) &&
                          M11_GameView_EnterRune(&view, 0) &&
                          M11_GameView_EnterRune(&view, 3),
                      "F31 F0399 pays and enters the original Torch symbols");
                if (found && profile && caster >= 0 &&
                    caster < profile->runtime.party_state.ChampionCount &&
                    view.spellBuffer.runeCount == 2) {
                    CSB_V1_RuntimeProfile *runtime = &profile->runtime;
                    CSB_V1_Champion *champion = &runtime->party_state.Champions[caster];
                    int mana = champion->CurrentMana;
                    int light = runtime->party_state.MagicalLightAmount;
                    uint32_t xp = champion->SkillExperience[16];
                    uint32_t now = runtime->game_time;
                    int event_index;
                    /* The next F0027 practice roll is 15, which succeeds at
                     * any valid Wisdom. This seeds the native RNG only. */
                    runtime->csbwin_random_seed = 3;
                    CHECK(M11_GameView_CastSpell(&view) == 1 &&
                              view.spellBuffer.runeCount == 0 && view.spellPanelOpen &&
                              champion->Incantation[0] == 0 && champion->SymbolStep == 0 &&
                              champion->CurrentMana == mana &&
                              champion->SkillExperience[16] > xp &&
                              runtime->party_state.MagicalLightAmount > light,
                          "F31 F0412 Torch applies native light and XP without a second mana debit");
                    event_index = champion->EnableActionEventIndex;
                    CHECK(event_index >= 0 &&
                              runtime->timeline_queue.events[event_index].type ==
                                  DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                              DM1_MAP_TIME_TIME(runtime->timeline_queue.events[event_index].map_time) == now + 15u,
                          "F31 F0412 Torch schedules native C11");
                    for (int tick = 0; tick < 16; ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
                    CHECK(champion->EnableActionEventIndex == -1 &&
                              !(champion->Attributes & 8u),
                          "F31 F0253 releases the Torch action gate");
                }
            }
        }
        /* F31 G0447 keeps C012 (status selection) separate from C007
         * (inventory): a named status rectangle must never inherit the
         * convenient host inventory behavior.  C187's adjacent source bar
         * is the actual C007 left-click target. */
        memset(&champion_name_rect, 0, sizeof(champion_name_rect));
        CHECK(dm1_v1_champion_status_name_rect_pc34(0,
                                                     &champion_name_rect) &&
                  champion_name_rect.w > 0 && champion_name_rect.h > 0 &&
                  ((void)M11_GameView_HandlePointerButton(
                       &view,
                       champion_name_rect.x + champion_name_rect.w / 2,
                       champion_name_rect.y + champion_name_rect.h / 2,
                       DM1_V1_MOUSE_MASK_LEFT_PC34), 1) &&
                  !view.inventoryPanelActive && view.pointerPositionKnown &&
                  view.pointerX == champion_name_rect.x +
                                       champion_name_rect.w / 2 &&
                  view.pointerY == champion_name_rect.y +
                                       champion_name_rect.h / 2,
              "F31 C012 status rectangle remains a selection-only source route");
        CHECK(M11_GameView_HandlePointerButton(
                  &view, 50, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && view.inventoryPanelActive,
              "F31 C187 opens inventory for native identity rendering");
        {
            CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
            int owner = view.dm1InventoryChampionOrdinal - 1;
            int matched = 0, visible = 0;
            CHECK(view.v1FoodWaterPanelActive,
                  "F31 F0347 selects the food/water panel for an ordinary action hand");
            if (profile && owner >= 0 &&
                owner < profile->runtime.party_state.ChampionCount) {
                CSB_V1_Champion *champion = &profile->runtime.party_state.Champions[owner];
                unsigned int old_count = champion->PoisonEventCount;
                const M11_AssetSlot *poison;
                int vx, vy;
                {
                    unsigned char panel_pixels[144 * 73];
                    uint64_t bound = view.csbRuntimeSourceGraphicsBound[0];
                    uint64_t rejected = view.csbRuntimeSourceGraphicsRejected[0];
                    champion->PoisonEventCount = 0u;
                    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
                    f31_draw_source_frame(&view, framebuffer, 320, 200);
                    for (int row = 0; row < 73; ++row)
                        memcpy(panel_pixels + row * 144,
                               framebuffer + (vy + 52 + row) * 320 + vx + 80, 144);
                    view.csbRuntimeSourceGraphicsBound[0] &= ~(UINT64_C(1) << 32);
                    view.csbRuntimeSourceGraphicsRejected[0] |= UINT64_C(1) << 32;
                    f31_draw_source_frame(&view, framebuffer, 320, 200);
                    matched = 0;
                    for (int row = 0; row < 73; ++row)
                        matched += memcmp(panel_pixels + row * 144,
                            framebuffer + (vy + 52 + row) * 320 + vx + 80, 144) == 0;
                    CHECK(matched == 73,
                          "F31 unpoisoned food panel does not require C032");
                    view.csbRuntimeSourceGraphicsBound[0] = bound;
                    view.csbRuntimeSourceGraphicsRejected[0] = rejected;
                    matched = 0;
                }
                champion->PoisonEventCount = 1u;
                f31_draw_source_frame(&view, framebuffer, 320, 200);
                poison = M11_AssetLoader_Load(&view.assetLoader, 32u);
                csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
                if (poison && poison->pixels) {
                    int japanese = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
                    /* Native C696 C502 differs between F31E and F31J. */
                    int left = vx + (japanese ? 132 : 112);
                    int top = vy + 52 + (japanese ? 63 : 58) -
                              (((int)poison->height + 1) >> 1);
                    for (int y = 0; y < (int)poison->height; ++y)
                        for (int x = 0; x < (int)poison->width; ++x) {
                            unsigned char pixel = poison->pixels[y * poison->width + x];
                            if (pixel == 12u) continue;
                            ++visible;
                            if (framebuffer[(top + y) * 320 + left + x] == pixel)
                                ++matched;
                        }
                }
                CHECK(visible > 20 && matched == visible,
                      "F31 F0345 draws the native C032 at C502 for a poisoned champion");
                champion->PoisonEventCount = (unsigned char)old_count;
            }
        }
        CHECK(f31_check_leader_hand_name(&view),
              "F31 F0034 draws the held object name in C017 with native M653 cells");
        check_f31_inventory_slots(&view);
        CHECK(f31_check_native_icon_invisibility(&view),
              "F31 F0622 uses the native party invisibility count");
        CHECK(f31_check_formation_icon(&view),
              "F31 F0288/F0622 place and hide native C028 in formation cells");
        CHECK(f31_check_japanese_live_inventory_origin(&view),
              "F31J normal live C017 uses the C696 viewport origin");
        CHECK(f31_check_inventory_status_portrait(&view),
              "F31 F0354 presents the selected original C175 portrait");
        CHECK(f31_check_native_black_inventory_portrait(&view),
              "F31 F0354 copies the live native portrait even when black");
        CHECK(f31_check_invisible_inventory_portrait(&view),
              "F31 F0354 hatches the selected C175 portrait while invisible");
        CHECK(f31_check_inventory_identity(&view),
              "F31 F0292 C553 presents the selected name and title in source colors");
        CHECK(f31_check_inventory_movement_hatch(&view),
              "F31 F0355 hatches the native C009 movement panel");
        CHECK(f31_check_inventory_load(&view),
              "F31 F0292 C554/C555 present native load and maximum in source colors");
        CHECK(f31_check_status_hand_frame(&view),
              "F31 F0291 presents native status-hand frame pixels with C12 transparency");
        CHECK(f31_check_candidate_status_frame(&view),
              "F31 F0291 suppresses only the matching candidate status frame");
        CHECK(f31_check_acting_status_hand(&view),
              "F31 F0291 uses the live runtime acting ordinal for C035");
        CHECK(f31_check_inventory_face_borders(&view),
              "F31 F0292 C545/C546 present native normal and wounded borders");
        {
            CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
            int owner = view.dm1InventoryChampionOrdinal - 1;
            if (profile && owner >= 0 &&
                owner < profile->runtime.party_state.ChampionCount) {
                unsigned char saved = profile->runtime.party_state.Champions[owner].Title[0];
                profile->runtime.party_state.Champions[owner].Title[0] = 0;
                CHECK(f31_check_inventory_identity(&view),
                      "F31 F0292 appends the source space even when the title is empty");
                profile->runtime.party_state.Champions[owner].Title[0] = saved;
            }
        }
        CHECK(M11_GameView_HandlePointerButton(
                      &view, 50, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                  M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
              "F31 C187 bar opens and closes inventory through C007");
        memset(framebuffer, 0, sizeof(framebuffer));
        f31_draw_source_frame(&view, framebuffer, 320, 200);
        CHECK(f31_check_champion_name_colors(&view, framebuffer),
              "F31 closing inventory restores compact champion names");
        {
            /* G0447 binds the F31 C113..C116 cells to C125..C128, and
             * F0380 routes those commands directly to IO.C F0070.  Select
             * the occupied source cell from the real MINI.DAT party rather
             * than manufacturing a formation fixture, then move it to an
             * actually empty native icon cell.  F31's 32x32 IODRV cursor
             * is intentionally not asserted here: only F0070's durable
             * GAMEBLOCK Cell/Direction/0x0400 transaction is portable to
             * the M11 source runtime. */
            CSB_V1_BootProfile *formation_profile =
                (CSB_V1_BootProfile *)view.csbBootProfile;
            int source_icon = -1;
            int target_icon = -1;
            int candidate;
            const int icon_x[4] = { 290, 310, 310, 290 };
            const int icon_y[4] = { 7, 7, 21, 21 };

            if (formation_profile &&
                formation_profile->runtime.party_state_valid &&
                formation_profile->runtime.party_state.ChampionCount > 0) {
                source_icon =
                    ((int)formation_profile->runtime.party_state.Champions[0].Cell -
                     formation_profile->runtime.party_state.PartyDirection) & 3;
                for (candidate = 0; candidate < 4; ++candidate) {
                    int champion;
                    int occupied = 0;
                    const int cell = (candidate +
                                      formation_profile->runtime.party_state.PartyDirection) & 3;
                    for (champion = 0;
                         champion < formation_profile->runtime.party_state.ChampionCount;
                         ++champion) {
                        if (formation_profile->runtime.party_state.Champions[champion].Cell ==
                            (uint8_t)cell) {
                            occupied = 1;
                            break;
                        }
                    }
                    if (!occupied) {
                        target_icon = candidate;
                        break;
                    }
                }
            }
            CHECK(source_icon >= 0 && target_icon >= 0 &&
                      M11_GameView_HandlePointerButton(
                          &view, icon_x[source_icon], icon_y[source_icon],
                          DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                      view.csbFmtownsHeldChampionIconOrdinal ==
                          (unsigned int)source_icon + 1u,
                  "F31 C125-C128 picks up the real MINI.DAT formation icon through F0070");
            CHECK(source_icon >= 0 && target_icon >= 0 &&
                      M11_GameView_HandlePointerButton(
                          &view, icon_x[target_icon], icon_y[target_icon],
                          DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                      view.csbFmtownsHeldChampionIconOrdinal == 0u &&
                      formation_profile->runtime.party_state.Champions[0].Cell ==
                          (uint8_t)((target_icon +
                                     formation_profile->runtime.party_state.PartyDirection) & 3) &&
                      (formation_profile->runtime.party_state.Champions[0].Attributes &
                       CSB_V1_F0070_ATTRIBUTE_ICON_DIRTY_PC34) != 0u,
                  "F31 F0070 releases the real champion into its selected source icon cell");
        }
        /* CEDTINC8.C F7052 creates M746's first CSBGAME.DAT from the selected
         * verified MINI.DAT.  Exercise that transaction with real source
         * bytes: the temporary directory is removed before this test exits. */
#ifndef _WIN32
        if (!user_save_path || !user_save_path[0]) {
            char bootstrap_dir[] = "firestaff-csb-bootstrap-XXXXXX";
            char bootstrap_save_path[1024];
            char bootstrap_stage_path[1024];
            CSB_V1_BootProfile *bootstrap_profile =
                (CSB_V1_BootProfile *)view.csbBootProfile;
            CSB_V1_FmtownsUserSaveReceipt bootstrap_save;
            CSB_V1_FmtownsStartupState bootstrap_state;
            uint32_t random_before = bootstrap_profile
                ? bootstrap_profile->runtime.csbwin_random_seed : 0u;
            int created = 0;
            if (mkdtemp(bootstrap_dir) != NULL &&
                snprintf(bootstrap_save_path, sizeof(bootstrap_save_path),
                         "%s/CSBGAME.DAT", bootstrap_dir) >= 0 &&
                snprintf(bootstrap_stage_path, sizeof(bootstrap_stage_path),
                         "%s.firestaff-bootstrap", bootstrap_save_path) >= 0) {
                if (bootstrap_profile) {
                    snprintf(bootstrap_profile->runtime.party_state.Champions[0].Name,
                             sizeof(bootstrap_profile->runtime.party_state.Champions[0].Name),
                             "%s", "F31NAME");
                    snprintf(bootstrap_profile->runtime.party_state.Champions[0].Title,
                             sizeof(bootstrap_profile->runtime.party_state.Champions[0].Title),
                             "%s", "F31 NINETEEN CHARS!");
                    bootstrap_profile->runtime.party_state.Champions[0].Direction = 2u;
                    bootstrap_profile->runtime.party_state.Champions[0].Cell = 1u;
                    memset(&bootstrap_profile->runtime.pc34_party_scents, 0,
                           sizeof(bootstrap_profile->runtime.pc34_party_scents));
                    bootstrap_profile->runtime.pc34_party_scents.count = 2u;
                    bootstrap_profile->runtime.pc34_party_scents.firstScentIndex = 0u;
                    bootstrap_profile->runtime.pc34_party_scents.lastScentIndex = 2u;
                    bootstrap_profile->runtime.pc34_party_scents.entries[0] =
                        (DM1_V1_NeedsScentPc34Compat){ .mapX = 17u, .mapY = 9u, .mapIndex = 4u, .strength = 24u };
                    bootstrap_profile->runtime.pc34_party_scents.entries[1] =
                        (DM1_V1_NeedsScentPc34Compat){ .mapX = 3u, .mapY = 21u, .mapIndex = 12u, .strength = 71u };
                    bootstrap_profile->runtime.csbwin_character_tail_magic_footprints_active = 3u;
                }
                CHECK(test_set_env("FIRESTAFF_QUICKSAVE_PATH", bootstrap_save_path),
                      "F31 C140 binds the selected native save-disk slot");
                created = M11_GameView_QuickSave(&view);
                CHECK(created,
                      "F31 C140/F7052 creates a new canonical CSBGAME.DAT from verified MINI.DAT");
                memset(&bootstrap_save, 0, sizeof(bootstrap_save));
                CHECK(created && csb_v1_fmtowns_game_user_save_open(
                          bootstrap_profile, &direct_handoff, bootstrap_save_path,
                          &bootstrap_save) && bootstrap_save.valid,
                      "F31 C140/F7052-created CSBGAME.DAT passes the native F0435 reader");
                memset(&bootstrap_state, 0, sizeof(bootstrap_state));
                CHECK(created && csb_v1_fmtowns_game_load_user_save_state(
                          &bootstrap_save, &bootstrap_state) && bootstrap_state.valid &&
                          strcmp(bootstrap_state.party.Champions[0].Name,
                                 "F31NAME") == 0 &&
                          strcmp(bootstrap_state.party.Champions[0].Title,
                                 "F31 NINETEEN CHARS!") == 0 &&
                          bootstrap_state.party.Champions[0].Direction == 2u &&
                          bootstrap_state.party.Champions[0].Cell == 1u,
                      "F31 F0433/F0435 preserves 8/20 name-title bytes and direction/cell order");
                CHECK(created && bootstrap_state.party.ScentStateValid &&
                          bootstrap_state.party.ScentCount == 2u &&
                          bootstrap_state.party.FirstScentIndex == 0u &&
                          bootstrap_state.party.LastScentIndex == 2u &&
                          bootstrap_state.party.ScentWords[0] == (17u | (9u << 5) | (4u << 10)) &&
                          bootstrap_state.party.ScentWords[1] == (3u | (21u << 5) | (12u << 10)) &&
                          bootstrap_state.party.ScentStrengths[0] == 24u &&
                          bootstrap_state.party.ScentStrengths[1] == 71u &&
                          bootstrap_state.party.Event79CountFootprints == 3u,
                      "F31 F0433/F0435 preserves native scent words, strengths and footprints");
                csb_v1_fmtowns_game_startup_state_free(&bootstrap_state);
                CHECK(created && bootstrap_profile->runtime.csbwin_random_seed ==
                          f31_advance_random_words(
                              random_before, 16u + REDMCSB_F7062_RANDOM_WORDS),
                      "F31 first-save path consumes F7052 and F7062 RNG words exactly once");
                {
                    FILE *stage = fopen(bootstrap_stage_path, "rb");
                    CHECK(stage == NULL,
                          "F31 first-save bootstrap staging file is never retained");
                    if (stage) fclose(stage);
                }
                remove(bootstrap_save_path);
                rmdir(bootstrap_dir);
            } else {
                CHECK(0, "F31 first-save test can allocate an isolated temporary directory");
            }
        }
#endif
        /* F0433 writes only an already-admitted native F31 slot.  It must
         * still reject MINI.DAT and every non-canonical target, while a real
         * CSBGAME.DAT must survive a native write followed by F0435 readback.
         * Both branches use source bytes; no private envelope is accepted. */
        CHECK(test_set_env("FIRESTAFF_QUICKSAVE_PATH",
                           user_save_path && user_save_path[0]
                               ? user_save_path : direct_handoff.startup_mini_path),
              "F31 resume test selects the authentic native save candidate");
        if (user_save_path && user_save_path[0]) {
            int save_result = M11_GameView_QuickSave(&view);
            CHECK(!save_result &&
                      strcmp(view.lastAction, "SAVE") == 0 &&
                      strcmp(view.lastOutcome,
                             language == CSB_FMTOWNS_SWITCH_JAPANESE
                                 ? "FM TOWNS NATIVE WRITEBACK REQUIRED"
                                 : "FM TOWNS NATIVE SAVE FAILED") == 0,
                  "F31 MINI.DAT session cannot overwrite a distinct resumed slot");
        } else {
            int save_result = M11_GameView_QuickSave(&view);
            CHECK(!save_result &&
                      strcmp(view.lastAction, "SAVE") == 0 &&
                      strcmp(view.lastOutcome,
                             "FM TOWNS NATIVE WRITEBACK REQUIRED") == 0,
                  "F31 live session rejects MINI.DAT as a user save target");
        }
        memset(&external_save_handoff, 0, sizeof(external_save_handoff));
        CHECK(csb_v1_fmtowns_game_user_save_handoff_open(
                  (const CSB_V1_BootProfile *)view.csbBootProfile, language,
                  direct_handoff.startup_mini_path, &external_save_handoff),
              "F31 live profile continues to admit the selected native save");
        memset(&external_save_state, 0, sizeof(external_save_state));
        CHECK(csb_v1_fmtowns_game_load_startup_state(
                  &external_save_handoff, &external_save_state),
              "F31 live profile decodes the selected native save state");
        csb_v1_fmtowns_game_startup_state_free(&external_save_state);
        memset(&hoc_menu_route, 0, sizeof(hoc_menu_route));
        CHECK(!M11_GameView_GetDm1HocMenuRouteReceipt(&view, &hoc_menu_route) ||
                  (!hoc_menu_route.showChampionPanel &&
                   !hoc_menu_route.showResurrectReincarnateChoices),
              "F31 native resume is not hidden behind an active mirror panel");
        result = M11_GameView_QuickLoad(&view);
        CHECK(result,
              "F31 live session restores a native F0435 candidate");
        CHECK(live_profile && live_profile->runtime.game_time ==
                  (user_save_path && user_save_path[0]
                       ? user_save.game_time : direct_handoff.startup_mini_game_time) &&
                  live_profile->runtime.party_x ==
                      (user_save_path && user_save_path[0]
                           ? user_save.party_map_x : 22) &&
                  live_profile->runtime.party_y ==
                      (user_save_path && user_save_path[0]
                           ? user_save.party_map_y : 18),
              "F31 native resume restores the saved source-owned party state");
#ifndef _WIN32
        if (user_save_path && user_save_path[0]) {
            char recovery_dir[] = "firestaff-f31-m11-recovery-XXXXXX";
            char selected_path[512];
            char backup_path[512];

            CHECK(mkdtemp(recovery_dir) != NULL &&
                      snprintf(selected_path, sizeof(selected_path),
                               "%s/CSBGAME.DAT", recovery_dir) > 0 &&
                      snprintf(backup_path, sizeof(backup_path),
                               "%s/CSBGAME.BAK", recovery_dir) > 0 &&
                      copy_file(user_save_path, backup_path) &&
                      write_damaged_file(selected_path) &&
                      test_set_env("FIRESTAFF_QUICKSAVE_PATH", selected_path),
                  "F31 M11 backup-recovery slot is staged from real save bytes");
            result = M11_GameView_QuickLoad(&view);
            CHECK(result && live_profile &&
                      live_profile->runtime.game_time == user_save.game_time &&
                      strcmp(view.lastOutcome, "CSB QUICKSAVE RESTORED") == 0 &&
                      access(selected_path, F_OK) == 0 &&
                      access(backup_path, F_OK) != 0,
                  "F31 M11 F9 restores the canonical slot before binding live runtime");
            remove(selected_path);
            remove(backup_path);
            rmdir(recovery_dir);
        }
#endif
        (void)test_set_env("FIRESTAFF_QUICKSAVE_PATH", NULL);
    }
    /* ReDMCSB MUSIC.C F0743 reads G4099[map][y][x] after each game update.
     * The atomic F31 resume owns map 4 and its saved pose, so query the
     * matching retail selector instead of retaining the old map-0 fixture
     * expectation. */
    if (!user_save_path || !user_save_path[0]) CHECK(csb_v1_fmtowns_game_music_track_at(
              &direct_handoff,
              (uint32_t)((const CSB_V1_BootProfile *)view.csbBootProfile)
                  ->runtime.current_level,
              (uint32_t)((const CSB_V1_BootProfile *)view.csbBootProfile)
                  ->runtime.party_x,
              (uint32_t)((const CSB_V1_BootProfile *)view.csbBootProfile)
                  ->runtime.party_y,
              &expected_game_music_track) && expected_game_music_track != 0u,
          "F31 resumed party pose selects a nonzero retail F0743 music byte");
    for (tick = 0u; (!user_save_path || !user_save_path[0]) && tick < 101u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    game_music_started = view.csbFmtownsGameMusicPlayingTrack ==
                             expected_game_music_track &&
                         !view.csbFmtownsGameMusicPending;
    if (!user_save_path || !user_save_path[0]) CHECK(game_music_started,
          "F31 live map music waits 100 F0743 updates then selects its retail CUE track");

    /* F0743 checks F2257 before consuming the countdown or requesting a
     * replacement track. A pending selection must wait for the physical CD
     * to finish, even after its source countdown has expired. */
    if (!user_save_path || !user_save_path[0]) {
        const uint8_t previous_track = expected_game_music_track == 2u ? 3u : 2u;
        view.csbFmtownsGameMusicSelectedTrack = expected_game_music_track;
        view.csbFmtownsGameMusicPlayingTrack = previous_track;
        view.csbFmtownsGameMusicPending = 1;
        view.csbFmtownsGameMusicCountdown = 0;
        view.csbFmtownsCddaPlaying = 1;
        view.csbFmtownsCddaPaused = 0;
        view.csbFmtownsCddaSourceMsRemaining = 2u;
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(view.csbFmtownsGameMusicPending &&
                  view.csbFmtownsGameMusicCountdown == 0 &&
                  view.csbFmtownsGameMusicPlayingTrack == previous_track &&
                  view.csbFmtownsCddaSourceMsRemaining == 2u,
              "F31 F0743 waits for F2257 without advancing the CD clock");
        (void)M11_GameView_TickSessionTimerMs(&view, 1u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(view.csbFmtownsGameMusicPending &&
                  view.csbFmtownsCddaSourceMsRemaining == 1u,
              "F31 CD clock advances once per elapsed millisecond");
        (void)M11_GameView_TickSessionTimerMs(&view, 1u);
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(!view.csbFmtownsGameMusicPending &&
                  view.csbFmtownsGameMusicPlayingTrack ==
                      expected_game_music_track,
              "F31 F0743 requests the selected track after CD completion");
    }

    /* C145/C146 must reach the native G0300 owner across idle ticks. */
    if (!user_save_path || !user_save_path[0]) {
        CSB_V1_RuntimeProfile *runtime =
            &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime;
        const CSB_V1_BootProfile *boot = view.csbBootProfile;
        int vx = 0, vy = 0;
        csb_v1_boot_viewport_origin_pc34(boot, &vx, &vy);
        if (view.inventoryPanelActive) (void)M11_GameView_ToggleInventoryPanel(&view);
        CHECK(M11_GameView_HandlePointerButton(&view, 50, 10,
                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                  view.inventoryPanelActive && view.dm1InventoryChampionOrdinal == 1,
              "F31 C187 opens the first champion inventory for C145");
        /* C696 C564 is (190,2), 11x11 in C003. F0380 C145 closes
         * inventory through F0355(C04) before entering the rest list. */
        CHECK(M11_GameView_HandlePointerButton(&view, vx + 190, vy + 2,
                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                  view.resting && !view.inventoryPanelActive &&
                  view.dm1InventoryChampionOrdinal == 0 && !view.v1FoodWaterPanelActive,
              "F31 C145 closes the native inventory owner before resting");
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(runtime->csbwin_party_sleeping && view.resting,
              "F31 resting reaches the native tick");
        CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
                  M11_GAME_INPUT_REDRAW && !view.resting,
              "F31 C146 wakes the party");
        (void)M11_GameView_AdvanceIdleTick(&view);
        CHECK(!runtime->csbwin_party_sleeping,
              "F31 wake reaches the native tick");
    }

    /* The F31 C20 event carries sound priority in A.Priority and the PCM
     * selector in C.SoundIndex. Exercise the due-tick decoder against the
     * authenticated post-Entrance runtime instead of a generated dungeon. */
    if (!user_save_path || !user_save_path[0]) {
        CSB_V1_RuntimeProfile *runtime =
            &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime;
        struct DM1_Event_V1 sound_event = {0};
        CSB_V1_F0261_ProcessTickReceipt tick_receipt;
        const CsbV1Pc34SoundSpec *sound_spec =
            csb_v1_audio_runtime_pc34_sound_spec(17);
        uint32_t plays_before = runtime->audio_runtime.totalCompletedPlays;
        int16_t heard_index = -1;
        uint32_t completed_sequence;
        int heard_expected_pcm = 0;
        sound_event.map_time = DM1_MAP_TIME_MAKE(
            (uint32_t)runtime->current_level, runtime->game_time + 1u);
        sound_event.type = DM1_EVENT_PLAY_SOUND;
        sound_event.priority = sound_spec ? sound_spec->priority : 0u;
        sound_event.b_mapX = (uint8_t)runtime->party_x;
        sound_event.b_mapY = (uint8_t)runtime->party_y;
        sound_event.c_cell = 17u;
        CHECK(sound_spec && sound_event.priority != sound_event.c_cell &&
                  csb_v1_runtime_add_timeline_event(runtime, &sound_event) >= 0,
              "F31 real runtime queues source C20 with distinct priority and PCM index");
        memset(&tick_receipt, 0, sizeof(tick_receipt));
        CHECK(csb_v1_runtime_f0261_process_tick(runtime, &tick_receipt) &&
                  runtime->audio_runtime.fmtownsPendingVolume[17] == 0,
              "F31 C20 waits for its due tick before selecting PCM");
        memset(&tick_receipt, 0, sizeof(tick_receipt));
        CHECK(csb_v1_runtime_f0261_process_tick(runtime, &tick_receipt) &&
                  runtime->audio_runtime.totalCompletedPlays > plays_before &&
                  runtime->audio_runtime.fmtownsPendingVolume[17] == 0,
              "F31 C20 selects C.SoundIndex at its due tick, not A.Priority");
        memset(&tick_receipt, 0, sizeof(tick_receipt));
        CHECK(csb_v1_runtime_f0261_process_tick(runtime, &tick_receipt) &&
                  runtime->audio_runtime.totalCompletedPlays > plays_before,
              "F31 C20 flushes pending PCM after dispatch");
        for (completed_sequence = plays_before + 1u;
             completed_sequence <= runtime->audio_runtime.totalCompletedPlays;
             ++completed_sequence) {
            if (csb_v1_audio_runtime_completed_play_at(
                    &runtime->audio_runtime, completed_sequence,
                    &heard_index) && heard_index == 17) {
                heard_expected_pcm = 1;
                break;
            }
        }
        CHECK(heard_expected_pcm,
              "F31 C20 completes its authenticated C.SoundIndex PCM despite concurrent game sounds");
    }

    /* ReDMCSB COMMAND.C:426 maps C070 to viewport-relative C545 and
     * COMMAND.C:2314-2315 dispatches F0349. PANEL.C:1743-1949 consumes the
     * held source Thing and keeps the command synchronous through four
     * presented C205/C206 frames, each followed by eight F0022 waits. Use an
     * actual edible Thing from the authenticated F31 DUNGEON.DAT table, then
     * exercise the ordinary F31 C187/C545 pointer route rather than calling
     * the CSB consumer directly. This controlled hand assignment isolates
     * the source interaction; it is not a natural pickup-path claim. */
    if (!user_save_path || !user_save_path[0]) {
        static const int food_amounts[8] = {500, 600, 650, 820, 550, 350, 990, 1400};
        CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
        CSB_V1_RuntimeProfile *runtime = profile ? &profile->runtime : NULL;
        CSB_V1_Champion *leader = runtime && runtime->leader_index >= 0 &&
            runtime->leader_index < runtime->party_state.ChampionCount
                ? &runtime->party_state.Champions[runtime->leader_index] : NULL;
        const uint16_t old_hand = runtime ? runtime->party_state.LeaderHandThing
                                          : THING_NONE;
        int icon = -1;
        uint16_t food_thing = f31_find_original_food_thing(runtime, &icon);
        int object_weight = food_thing != THING_NONE
            ? csb_v1_runtime_get_object_weight_pc34_compat(runtime, food_thing) : 0;
        int food_before = leader ? leader->Food : 0;
        uint16_t load_before = leader ? leader->Load : 0u;
        int food_after = 0;
        int expected_food = food_before;
        uint32_t requests_before = runtime ? runtime->audio_runtime.totalRequests : 0u;
        uint32_t completions_before = view.v1FoodCompletionCount;
        const uint8_t *food_record = runtime && food_thing != THING_NONE
            ? csb_v1_dungeon_get_thing_record(runtime->dungeon_handle,
                                               food_thing, NULL, NULL, NULL)
            : NULL;

        CHECK(runtime && leader && old_hand == THING_NONE &&
                  food_thing != THING_NONE && icon >= 168 && icon <= 175 &&
                  food_record && object_weight > 0 &&
                  leader->Load <= UINT16_MAX - (unsigned int)object_weight,
              "F31 original DUNGEON.DAT supplies an edible, hand-allowed Thing");
        if (runtime && leader && old_hand == THING_NONE &&
            food_thing != THING_NONE && food_record && object_weight > 0 &&
            icon >= 168 && icon <= 175 &&
            leader->Load <= UINT16_MAX - (unsigned int)object_weight) {
            if (!view.inventoryPanelActive) {
                CHECK(M11_GameView_HandlePointerButton(
                          &view, 50, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_REDRAW && view.inventoryPanelActive,
                      "F31 C187 opens inventory before C070 mouth command");
            }
            {
                const int japanese = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
                const int music_before = M11_GameView_GetMusicEnabled(&view);
                const int music_y = (japanese ? 31 : 33) + 3;
                if (japanese) {
                    (void)M11_GameView_HandlePointerButton(
                        &view, 168, 43, DM1_V1_MOUSE_MASK_LEFT_PC34);
                    CHECK(M11_GameView_GetMusicEnabled(&view) == music_before,
                          "F31J C568 excludes the first pixel below the native button");
                    (void)M11_GameView_SetMusicEnabled(&view, music_before);
                }
                CHECK(M11_GameView_HandlePointerButton(
                          &view, 168, music_y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_REDRAW &&
                          M11_GameView_GetMusicEnabled(&view) != music_before,
                      "F31 C568 native music top-left toggles music");
                (void)M11_GameView_SetMusicEnabled(&view, music_before);
            }
            CHECK(M11_GameView_SetActingChampion(&view, runtime->leader_index),
                  "F31 inventory selects the real source leader for C070");
            check_f31_inventory_values(&view);
            check_f31j_message_geometry(&view);
            {
                const int eye_y = (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33) + 13;
                /* F0706 checks the physical button at consumption. F0022
                 * then waits eight VSYNCs even when LEFT is released early. */
                const struct M11_Dm1CurrentMouseProvider saved_mouse = view.dm1CurrentMouse;
                const uint32_t saved_phase = view.csbFmtownsCreditsVblankPhase;
                int left = 0;
                const struct M11_Dm1CurrentMouseProvider mouse = {f31_test_current_mouse, &left};
                M11_GameView_BindDm1CurrentMouse(&view, &mouse);
                CHECK(M11_GameView_HandlePointerButton(
                          &view, 12, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_IGNORED && !view.dm1EyeDelayPending &&
                          !view.v1EyePressActive && !view.dm1SourcePointerHidden,
                      "F31 C071 rejects a button released before F0706");
                left = 2;
                view.csbFmtownsCreditsVblankPhase = 0;
                CHECK(M11_GameView_HandlePointerButton(
                          &view, 12, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_REDRAW && view.dm1EyeDelayPending &&
                          view.dm1EyeDelayRemaining == 8 && !view.v1EyePressActive &&
                          view.dm1SourcePointerHidden,
                      "F31 C071 hides the pointer before the eight-VBlank wait");
                (void)M11_GameView_TickSessionTimerMs(&view, 116);
                CHECK(view.dm1EyeDelayPending && view.dm1EyeDelayRemaining == 2 &&
                          !view.v1EyePressActive,
                      "F31 C071 waits through six video VBlanks");
                (void)M11_GameView_TickSessionTimerMs(&view, 16);
                CHECK(view.dm1EyeDelayPending && view.dm1EyeDelayRemaining == 1 &&
                          !view.v1EyePressActive,
                      "F31 C071 does not draw at the seventh VBlank");
                (void)M11_GameView_TickSessionTimerMs(&view, 2);
                CHECK(!view.dm1EyeDelayPending && view.v1EyePressActive &&
                          view.v1ChampionStatsPanelActive,
                      "F31 C071 draws at the eighth video VBlank");
                (void)M11_GameView_HandlePointerButtonRelease(
                    &view, 12, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(!view.v1EyePressActive && !view.dm1SourcePointerHidden,
                      "F31 C071 releases the panel and pointer");
                view.csbFmtownsCreditsVblankPhase = 0;
                (void)M11_GameView_HandlePointerButton(
                    &view, 12, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
                left = 0;
                (void)M11_GameView_HandlePointerButtonRelease(
                    &view, 12, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(view.dm1EyeDelayPending && !view.v1EyePressActive,
                      "F31 C071 queues a release during the VBlank wait");
                (void)M11_GameView_TickSessionTimerMs(&view, 134);
                CHECK(!view.dm1EyeDelayPending && !view.v1EyePressActive &&
                          !view.dm1SourcePointerHidden && view.inventoryPanelActive,
                      "F31 C071 completes then restores after an early release");
                M11_GameView_BindDm1CurrentMouse(&view, &saved_mouse);
                view.csbFmtownsCreditsVblankPhase = saved_phase;
                CHECK(f31_test_press_eye(
                          &view, 12, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                          M11_GAME_INPUT_REDRAW && view.v1EyePressActive &&
                          view.v1ChampionStatsPanelActive,
                      "F31 C546 native top-left opens champion statistics");
                (void)M11_GameView_HandlePointerButtonRelease(
                    &view, 12, eye_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
                CHECK(!view.v1EyePressActive && view.inventoryPanelActive,
                      "F31 C546 release restores the inventory");
            }
            check_f31_english_water_description(&view);
            check_f31_english_potion_description(&view);
            check_f31_english_equipment_description(&view, THING_TYPE_WEAPON);
            check_f31_english_equipment_description(&view, THING_TYPE_ARMOUR);
            check_f31_english_burnt_torch(&view);
            check_f31_english_champion_bones(&view);
            check_f31_english_plain_junk(&view);
            check_f31_english_compass(&view);
            check_f31_japanese_champion_bones(&view);
            /* Inventory/eye presentation can refresh the native load. Measure
             * it at the pickup boundary, after those source operations. */
            load_before = leader->Load;
            CHECK(load_before <= UINT16_MAX - (unsigned int)object_weight,
                  "F31 food fixture has room for the held object");
            /* The native bridge adds the held object's weight in F0297. */
            /* The live leader hand has both a native G4055 owner and an
             * M11 cursor mirror. A direct native assignment leaves C071/C070
             * reading stale host state. Use the same bridge as a real pickup. */
            CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&view, food_thing) &&
                      runtime->party_state.LeaderHandThing == food_thing &&
                      DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) == food_thing,
                  "F31 food fixture establishes both leader-hand owners");
            CHECK(leader->Load == (uint16_t)(load_before + object_weight),
                  "F31 F0297 adds the held food weight once");
            check_f31_english_food_description(&view, food_thing, object_weight);
            CHECK(runtime->party_state.LeaderHandThing == food_thing &&
                      DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) == food_thing,
                  "F31 C071 release preserves the food in both leader-hand owners");
            expected_food += food_amounts[icon - 168];
            if (expected_food > 2048) expected_food = 2048;
            CHECK(M11_GameView_HandlePointerButton(
                      &view, 56, (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33) + 13, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                      M11_GAME_INPUT_REDRAW && view.v1FoodCommandPending &&
                      view.v1FoodCsbSourceMode &&
                      view.v1FoodAwaitingPresentation &&
                      view.v1MouthAnimationFrameCount == 4 &&
                      runtime->party_state.LeaderHandThing == THING_NONE,
                  "F31 C545 pointer dispatch consumes original food through F0349");
            food_after = runtime->party_state.Champions[runtime->leader_index].Food;
            if (food_after != expected_food || food_record[0] != 0xffu ||
                food_record[1] != 0xffu ||
                runtime->party_state.Champions[runtime->leader_index].Load != load_before) {
                fprintf(stderr, "F31 food icon=%d before=%d expected=%d actual=%d next=%02x%02x load=%u->%u weight=%d\n",
                        icon, food_before, expected_food, food_after, food_record[0], food_record[1],
                        (unsigned int)load_before,
                        (unsigned int)runtime->party_state.Champions[runtime->leader_index].Load,
                        object_weight);
            }
            CHECK(food_after == expected_food &&
                      food_record[0] == 0xffu && food_record[1] == 0xffu &&
                      runtime->party_state.Champions[runtime->leader_index].Load == load_before,
                  "F31 F0349 applies exact G0242 food, detaches Thing, and removes its load");
            CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                      M11_GAME_INPUT_IGNORED,
                  "F31 blocks dungeon input while the synchronous mouth command runs");
            for (int frame = 0; frame < 4; ++frame) {
                const int expected_icon = (frame & 1) == 0 ? 206 : 205;
                const uint64_t serial = view.v1FoodPresentationSerial;
                CHECK(view.v1FoodAwaitingPresentation &&
                          view.v1MouthVisualIconIndex == expected_icon,
                      "F31 F0349 presents the original alternating C205/C206 frame");
                f31_draw_source_frame(&view, framebuffer, 320, 200);
                CHECK(M11_GameView_AcknowledgeFoodPresentation(&view, serial),
                      "F31 F0349 acknowledges only the presented source frame");
                for (int wait = 0; wait < 8; ++wait) {
                    const M11_GameInputResult result =
                        M11_GameView_AdvanceFoodSourceVblank(&view);
                    CHECK(result == (wait == 7 ? M11_GAME_INPUT_REDRAW
                                               : M11_GAME_INPUT_IGNORED),
                          "F31 F0022 consumes exactly eight VSYNC edges per mouth frame");
                }
            }
            CHECK(!view.v1FoodCommandPending &&
                      view.v1FoodCompletionCount == completions_before + 1u &&
                      runtime->audio_runtime.totalRequests == requests_before + 1u &&
                      runtime->audio_runtime.lastPlayedSoundIndex ==
                          CSB_V1_SOUND_SWALLOW,
                  "F31 requests exactly one C08 swallow after the fourth F0022 wait");
            if (view.inventoryPanelActive) {
                (void)M11_GameView_HandlePointerButton(
                    &view, 50, 10, DM1_V1_MOUSE_MASK_LEFT_PC34);
            }
        }
    }

    /* The default English/Japanese F31 MINI.DAT route is also original
     * media. Test C15 water followed by a deterministic C13 mana potion when
     * those authentic records exist in the selected campaign. */
    if (!user_save_path || !user_save_path[0]) {
        (void)check_f31_original_c15_water(&view);
        (void)check_f31_original_c13_mana(&view);
    }

    /* Publish the open candidate's G0299 ordinal to the native F0331 owner,
     * then clear it as soon as the candidate panel closes. */
    {
        CSB_V1_RuntimeProfile *runtime = view.csbBootProfile
            ? &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime : NULL;
        if (runtime && runtime->party_state_valid &&
            runtime->party_state.ChampionCount > 0 && !runtime->game_over &&
            !runtime->victory) {
            view.dialogOverlayActive = 0;
            view.mapOverlayActive = 0;
            view.inventoryPanelActive = 1;
            view.dm1InventoryChampionOrdinal = 1;
            view.candidateMirrorPanelActive = 1;
            view.candidateMirrorPartyIndex = 0;
            view.actingChampionOrdinal = 1;
            M11_GameInputResult candidate_tick = M11_GameView_AdvanceIdleTick(&view);
            if (runtime->candidate_champion_ordinal != 1)
                fprintf(stderr, "F31 G0299 tick=%d active=%d pause=%u utility=%d startup=%d/%d time=%u\n",
                        candidate_tick, view.active, view.pauseReasons,
                        view.csbFmtownsUtilityBound, view.csbState.startup_title_active,
                        view.csbState.startup_entrance_active, runtime->game_time);
            CHECK(runtime->candidate_champion_ordinal == 1,
                  "F31 publishes the open candidate's party ordinal to F0331");
            {
                const CSB_V1_BootProfile *profile =
                    (const CSB_V1_BootProfile *)view.csbBootProfile;
                const M11_AssetSlot *panel;
                int ox, oy, x, y, compared = 0, mismatches = 0;
                csb_v1_boot_viewport_origin_pc34(profile, &ox, &oy);
                memset(framebuffer, 0xee, sizeof(framebuffer));
                f31_draw_source_frame(&view, framebuffer, 320, 200);
                panel = M11_AssetLoader_Load(&view.assetLoader, 40u);
                if (panel && panel->pixels && panel->width == 144 && panel->height == 73) {
                    for (y = 35; y < 73; ++y) for (x = 30; x < 144; ++x) {
                        unsigned char pixel = panel->pixels[y * 144 + x];
                        if (pixel == 6u) continue;
                        ++compared;
                        if (framebuffer[(oy + 52 + y) * 320 + ox + 80 + x] != pixel)
                            ++mismatches;
                    }
                }
                CHECK(compared > 100 && mismatches == 0,
                      "F31 candidate presents native C040 pixels");
            }
            {
                const CSB_V1_BootProfile *profile =
                    (const CSB_V1_BootProfile *)view.csbBootProfile;
                int nx = 0, ny = 0, tx = 0, ty = 0, ox = 0, oy = 0;
                int glyph_matches = 0, glyph_errors = 0;
                int panel_pixels = 0, panel_errors = 0;
                {
                    const int japanese = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
                    CSB_V1_F31InventorySlotRectangle boxes[3] = {0};
                    int vx = 0, vy = 0;
                    const int prior_ordinal = view.candidateMirrorOrdinal;
                    const uint16_t prior_hand = runtime->party_state.LeaderHandThing;
                    CHECK(csb_v1_fmtowns_f0346_candidate_rectangles(
                              profile->fmtowns_layout696_bytes,
                              profile->fmtowns_layout696_size, boxes) &&
                              boxes[0].x == 104 && boxes[0].y == 53 &&
                              boxes[1].x == (japanese ? 104 : 163) &&
                              boxes[1].y == (japanese ? 81 : 53) &&
                              boxes[2].x == 104 && boxes[2].y == (japanese ? 109 : 113),
                          "F31 C696 resolves the edition-specific C040 buttons");
                    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
                    {
                        const int old_map = view.world.party.mapIndex;
                        const int old_x = view.world.party.mapX, old_y = view.world.party.mapY;
                        const int old_dir = view.world.party.direction;
                        const int old_level = runtime->current_level;
                        const int old_rx = runtime->party_x, old_ry = runtime->party_y;
                        const int old_rd = runtime->party_dir;
                        const int old_px = runtime->party_state.PartyMapX;
                        const int old_py = runtime->party_state.PartyMapY;
                        const int old_pd = runtime->party_state.PartyDirection;
                        char expected[sizeof(view.lastOutcome)];
                        runtime->party_state.LeaderHandThing = THING_NONE;
                        view.candidateMirrorOrdinal = 0;
                        CHECK(f31_find_sensor_pose(&view), "F31 has a linked native sensor");
                        runtime->current_level = view.world.party.mapIndex;
                        runtime->party_x = runtime->party_state.PartyMapX = view.world.party.mapX;
                        runtime->party_y = runtime->party_state.PartyMapY = view.world.party.mapY;
                        runtime->party_dir = runtime->party_state.PartyDirection = view.world.party.direction;
                        for (int i = 0; i <= 2; i += 2) {
                            view.lastOutcome[0] = 0;
                            int rejected = i == 0 ? !M11_GameView_ConfirmMirrorCandidate(&view, 0)
                                                  : !M11_GameView_CancelMirrorCandidate(&view);
                            snprintf(expected, sizeof(expected), "%s", view.lastOutcome);
                            view.lastOutcome[0] = 0;
                            M11_GameInputResult result = M11_GameView_HandlePointerButton(
                                &view, vx + boxes[i].x, vy + boxes[i].y,
                                DM1_V1_MOUSE_MASK_LEFT_PC34);
                            CHECK(rejected && expected[0] &&
                                      result == M11_GAME_INPUT_IGNORED &&
                                      strcmp(view.lastOutcome, expected) == 0 &&
                                      view.candidateMirrorPanelActive,
                                  "F31 C570/C573 dispatch to source handlers and reject stale receipt");
                        }
                        view.world.party.mapIndex = old_map;
                        view.world.party.mapX = old_x; view.world.party.mapY = old_y;
                        view.world.party.direction = old_dir;
                        runtime->current_level = old_level;
                        runtime->party_x = old_rx; runtime->party_y = old_ry; runtime->party_dir = old_rd;
                        runtime->party_state.PartyMapX = old_px; runtime->party_state.PartyMapY = old_py;
                        runtime->party_state.PartyDirection = old_pd;
                    }
                    /* F0280 appends the candidate after all existing party
                     * members. A saved campaign can contain several members.
                     * C161 accepts only the last, provisional party slot. */
                    const int saved_candidate_index = view.candidateMirrorPartyIndex;
                    const int candidate_index = view.world.party.championCount - 1;
                    struct ChampionState_Compat saved_candidate;
                    CHECK(candidate_index >= 0 && candidate_index < CHAMPION_MAX_PARTY,
                          "F31 C571 fixture has a last party slot");
                    if (candidate_index >= 0 && candidate_index < CHAMPION_MAX_PARTY)
                        saved_candidate = view.world.party.champions[candidate_index];
                    view.candidateMirrorPartyIndex = candidate_index;
                    view.candidateMirrorOrdinal = candidate_index;
                    CHECK(M11_GameView_HandlePointerButton(
                              &view, vx + boxes[1].x, vy + boxes[1].y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW && view.candidateMirrorRenameActive,
                          "F31 C571 native top-left starts reincarnation rename");
                    view.candidateMirrorRenameActive = 0;
                    if (candidate_index >= 0 && candidate_index < CHAMPION_MAX_PARTY)
                        view.world.party.champions[candidate_index] = saved_candidate;
                    view.candidateMirrorPartyIndex = saved_candidate_index;
                    view.candidateMirrorOrdinal = prior_ordinal;
                    runtime->party_state.LeaderHandThing = prior_hand;
                }
                dm1_v1_resurrection_rename_ui_gate_init_pc34(
                    &view.candidateMirrorRename,
                    DM1_V1_RESURRECTION_RENAME_UI_COMMAND_REINCARNATE_PC34_COMPAT);
                view.candidateMirrorRenameActive = 1;
                {
                    const int japanese = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
                    const int viewport_y = japanese ? 31 : 33;
                    int matched = 0;
                    for (int i = 0; i < 31; ++i) {
                        const int row = i < 11 ? 0 : i < 21 ? 1 : 2;
                        const int col = i - (row == 0 ? 0 : row == 1 ? 11 : 21);
                        const int bx = 107 + 10 * col;
                        const int by = 83 + 10 * row;
                        if (csb_v1_fmtowns_f0281_rename_command_at_point(
                                profile->fmtowns_layout696_bytes,
                                profile->fmtowns_layout696_size, bx, by) == 168 + i)
                            ++matched;
                    }
                    CHECK(matched == 31, "F31 C696 resolves all native rename keys");
                    CHECK(M11_GameView_HandlePointerButton(
                              &view, 107, viewport_y + 83, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW &&
                              strcmp(view.candidateMirrorRename.name, "A") == 0,
                          "F31 C583 native A button accepts its top-left pixel");
                    CHECK(M11_GameView_HandlePointerButton(
                              &view, 207, viewport_y + 93, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                              M11_GAME_INPUT_REDRAW &&
                              view.candidateMirrorRename.fieldMode ==
                                  DM1_V1_RESURRECTION_RENAME_UI_FIELD_TITLE_PC34_COMPAT,
                          "F31 C581 native title button switches fields");
                    dm1_v1_resurrection_rename_ui_gate_init_pc34(
                        &view.candidateMirrorRename,
                        DM1_V1_RESURRECTION_RENAME_UI_COMMAND_REINCARNATE_PC34_COMPAT);
                }
                CHECK(M11_GameView_ApplyMirrorCandidateRenameAscii(&view, 'T') &&
                          M11_GameView_ApplyMirrorCandidateRenameAscii(&view, 'E') &&
                          M11_GameView_ApplyMirrorCandidateRenameAscii(&view, '\r') &&
                          M11_GameView_ApplyMirrorCandidateRenameAscii(&view, 'K') &&
                          strcmp(view.candidateMirrorRename.name, "TE") == 0 &&
                          strcmp(view.candidateMirrorRename.title, "K") == 0,
                      "F31 C161 accepts source name and title keyboard input");
                CHECK(csb_v1_fmtowns_f0281_rename_origin(
                          profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                          0, &nx, &ny) &&
                          csb_v1_fmtowns_f0281_rename_origin(
                          profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                          1, &tx, &ty) && nx == 177 && ny == 58 && tx == 105 && ty == 77,
                      "F31 C696 resolves the C574/C575 rename anchors");
                csb_v1_boot_viewport_origin_pc34(profile, &ox, &oy);
                memset(framebuffer, 0xee, sizeof(framebuffer));
                f31_draw_source_frame(&view, framebuffer, 320, 200);
                {
                    const M11_AssetSlot *panel =
                        M11_AssetLoader_Load(&view.assetLoader, 27u);
                    if (panel && panel->pixels && panel->width == 144 &&
                        panel->height == 73) {
                        for (int row = 35; row < 73; ++row)
                            for (int col = 30; col < 144; ++col) {
                                unsigned char pixel = panel->pixels[row * 144 + col];
                                if (pixel == 4u) continue;
                                ++panel_pixels;
                                if (framebuffer[(oy + 52 + row) * 320 +
                                                ox + 80 + col] != pixel)
                                    ++panel_errors;
                            }
                    }
                }
                CHECK(panel_pixels > 100 && panel_errors == 0,
                      "F31 C161 composites native C027 with cyan transparency");
                for (int row = 0; row < M11_FONT_CHAR_VISIBLE_H; ++row)
                    for (int col = 0; col < M11_FONT_CHAR_VISIBLE_W; ++col) {
                        int expected = M11_Font_GetPixel(&view.originalFont,
                            'T' * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + col, row)
                            ? 13 : 12;
                        int actual = framebuffer[(oy + ny - 4 + row) * 320 +
                                                 ox + nx + col];
                        ++glyph_matches;
                        if (actual != expected) ++glyph_errors;
                    }
                CHECK(glyph_matches > 0 && glyph_errors == 0,
                      "F31 C161 renders the typed name in native M653 pixels");
                view.candidateMirrorRenameActive = 0;
                memset(&view.candidateMirrorRename, 0, sizeof(view.candidateMirrorRename));
            }
            CHECK(view.actingChampionOrdinal == 0,
                  "F31 consumes the F0388 acting-champion clear receipt");
            view.candidateMirrorPanelActive = 0;
            view.candidateMirrorPartyIndex = -1;
            (void)M11_GameView_AdvanceIdleTick(&view);
            CHECK(runtime->candidate_champion_ordinal == 0,
                  "F31 clears the native candidate ordinal after closing");
            view.inventoryPanelActive = 0;
        }
    }

    /* F31 is in MEDIA348: F0326 gates movement in the launch direction
     * for four ticks after a projectile spell. Exercise the live F0407
     * path on the original boot profile, not a standalone launch helper. */
    {
        CSB_V1_RuntimeProfile *runtime = view.csbBootProfile
            ? &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime : NULL;
        if (runtime && runtime->party_state_valid &&
            view.world.party.championCount > 0) {
            struct ProjectileList_Compat saved_projectiles = runtime->projectiles;
            int before = runtime->projectiles.count;
            view.inventoryPanelActive = 0;
            view.dialogOverlayActive = 0;
            view.mapOverlayActive = 0;
            view.world.party.champions[0].mana.current =
                view.world.party.champions[0].mana.maximum;
            view.actionDisabledTicks[0] = 0;
            view.world.projectileDisabledMovementTicks = 0;
            /* The mirror is already facing the party, while the native
             * champion retains a different direction. F0406 must still
             * update the native record before F0326 and subsequent F0231. */
            view.world.party.champions[0].direction = view.world.party.direction;
            runtime->party_state.Champions[0].Direction =
                (uint8_t)((runtime->party_dir + 1) & 3);
            int fired = M11_GameView_TriggerNonMeleeActionByIndex(
                      &view, 0, DM1_ACTION_FIREBALL);
            int bound_spell = 0;
            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot) {
                const struct ProjectileInstance_Compat *p =
                    &runtime->projectiles.entries[slot];
                if (p->reserved3 && p->ownerKind == PROJECTILE_OWNER_CHAMPION &&
                    p->ownerIndex == 0 &&
                    p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                    p->reserved1 == 0xff80) bound_spell = 1;
            }
            /* The public action completes one GAMELOOP iteration, which
             * ages G0311 from 4 to 3 before returning to the caller. */
            CHECK(fired && bound_spell &&
                      runtime->projectiles.count == before + 1 &&
                      view.world.projectileDisabledMovementTicks == 3 &&
                      view.world.lastProjectileDisabledMovementDirection ==
                          view.world.party.direction &&
                      runtime->party_state.Champions[0].Direction ==
                          (runtime->party_dir & 3),
                  "F31 F0326 spell gates movement in the launch direction");
            runtime->projectiles = saved_projectiles;
            view.world.projectileDisabledMovementTicks = 0;
            {
                unsigned char rows[3] = {0xffu, 0xffu, 0xffu};
                int row = -1, i;
                uint8_t damage_facing = (uint8_t)((runtime->party_dir + 1) & 3);
                /* F0402 uses the champion's current direction. A damage
                 * reaction may have turned it away after F0406. */
                runtime->party_state.Champions[0].Direction = damage_facing;
                runtime->party_state.Champions[0].MaximumDamageReceived = 0;
                view.world.party.champions[0].direction = damage_facing;
                /* This isolated F0402 fixture models the C11 enable
                 * event after FIREBALL. F0390 checks the native
                 * DISABLE_ACTION bit, in addition to the host timer. */
                view.actionDisabledTicks[0] = 0;
                runtime->party_state.Champions[0].Attributes &= (uint16_t)~0x0008u;
                if (M11_GameView_SetActingChampion(&view, 0) &&
                    M11_GameView_GetActingActionIndices(&view, rows)) {
                    for (i = 0; i < 3 && rows[i] != 0xffu; ++i) {
                        if (f31_is_melee_contact_action(rows[i])) {
                            row = i;
                            break;
                        }
                    }
                }
                if (row >= 0) {
                    runtime->party_state.Champions[0].ActionIndex = 0xffu;
                    /* F0402 may legitimately return false when the selected
                     * facing has no target. F0407 still records the action. */
                    (void)M11_GameView_TriggerActionRow(&view, row);
                }
                CHECK(row >= 0 &&
                          runtime->party_state.Champions[0].ActionIndex == rows[row] &&
                          runtime->party_state.Champions[0].Direction == damage_facing,
                      "F31 F0402 melee preserves the native damage-facing direction");
            }
        } else {
            CHECK(0, "F31 projectile gate fixture has a live party");
        }
    }

    check_f31_object_panel_indicator(&view);
    check_f31_object_surfaces(&view);
    check_f31_english_statistics(&view);
    check_f31_recent_skill_highlight(&view);
    check_f31_eye_button(&view);
    check_f31_chest_pixels(&view, user_save_path && user_save_path[0]);
    check_f31_english_scroll(&view);
    check_f31j_creature_scroll_edge(&view, user_save_path && user_save_path[0]);
    check_f31_damage_pixels(&view);

    /* Real F31 scroll, native C012/C024, and the M11 inventory dispatch. */
    {
        CSB_V1_BootProfile *bp = (CSB_V1_BootProfile *)view.csbBootProfile;
        CSB_V1_DungeonData *d = bp->runtime.dungeon_handle;
        int found = -1, n, x, y, matches = 0, mismatches = 0, vx, vy;
        char decoded[256];
        const M11_AssetSlot *panel = M11_AssetLoader_Load(&view.assetLoader, 24u);
        const M11_AssetSlot *icons = M11_AssetLoader_Load(&view.assetLoader, 12u);
        for (n = 0; d && n < d->thing_type_counts[7]; ++n) {
            if (csb_v1_runtime_decode_scroll_text_pc34(&bp->runtime,
                    (uint16_t)(0x1c00 | n), decoded, sizeof(decoded)) &&
                (!strcmp(decoded, "MAGICMAP") || !strncmp(decoded, "MAGICMAP\n", 9))) {
                found = n; break;
            }
        }
        CHECK(panel && panel->pixels && panel->width == 144 && panel->height == 73 &&
              icons && icons->pixels && icons->width >= 112 && icons->height >= 42,
              "F31 native C012/C024 magic map graphics");
        /* F31J has no MAGICMAP scroll in this campaign. Supply only the
         * source-encoded text fixture in RAM; C012/C024/C696 and the map
         * itself remain the authentic selected-language media. */
        uint8_t saved_scroll[2], saved_text[2], saved_words[6];
        uint8_t *scroll_word = NULL, *text_word = NULL, *words = NULL;
        if (found < 0 && d && d->text_word_count >= 3 &&
            d->thing_type_counts[7] > 0) {
            int scroll_size = 0, text_size = 0;
            uint8_t *scroll = (uint8_t *)csb_v1_dungeon_get_thing_record(
                d, 0x1c00u, NULL, NULL, &scroll_size);
            uint8_t *text = (uint8_t *)csb_v1_dungeon_get_thing_record(
                d, 0x0800u, NULL, NULL, &text_size);
            if (scroll && text && scroll_size >= 4 && text_size >= 4) {
                unsigned codes[9] = {12, 0, 6, 8, 2, 12, 0, 15, 31};
                scroll_word = scroll + 2; text_word = text + 2;
                words = d->raw_data + d->text_data_base;
                memcpy(saved_scroll, scroll_word, 2);
                memcpy(saved_text, text_word, 2);
                memcpy(saved_words, words, 6);
                memset(scroll_word, 0, 2); memset(text_word, 0, 2);
                for (int k = 0; k < 3; ++k) {
                    unsigned word = (codes[k*3] << 10) |
                        (codes[k*3+1] << 5) | codes[k*3+2];
                    words[k*2] = (uint8_t)word;
                    words[k*2+1] = (uint8_t)(word >> 8);
                }
                if (csb_v1_runtime_decode_scroll_text_pc34(&bp->runtime,
                    0x1c00u, decoded, sizeof(decoded)) && !strcmp(decoded, "MAGICMAP"))
                    found = 0;
            }
        }
        /* F0435 may restore a campaign with no scroll Things at all.
         * The new-game EN/JA cases exercise the map dispatch and pixels.
         * Never fabricate a scroll record beyond the saved Thing table. */
        CHECK(found >= 0 || (user_save_path && *user_save_path && d &&
                             d->thing_type_counts[7] == 0),
              "F31 MAGICMAP scroll decodes when a scroll record exists");
        if (found >= 0 && panel && icons) {
            M11_GameViewState *saved = malloc(sizeof(view));
            if (saved) {
                memcpy(saved, &view, sizeof(view));
                view.dialogOverlayActive = view.mapOverlayActive = 0;
                view.inventoryPanelActive = 1;
                view.dm1InventoryChampionOrdinal = 1;
                view.v1ObjectDescriptionPanelActive = 0;
                view.v1ScrollPanelActive = 0;
                view.world.party.championCount = 1;
                view.world.party.champions[0].present = 1;
                view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
                    (uint16_t)(0x1c00 | found);
                uint16_t prior_action = bp->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND];
                /* A stale UI mirror must not supply a native F0347 scroll. */
                bp->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
                CSB_MagicMapPresentation absent_map = {0};
                CHECK(!M11_GameView_CsbPresentMagicMapEvent(&view, &absent_map,
                          CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE),
                      "F31 F0347 rejects a mirror-only map");
                bp->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
                    (uint16_t)(0x1c00 | found);
                uint8_t prior_priest = bp->runtime.party_state.Champions[0].MagicMapPriestSpellDirectionOrdinal;
                bp->runtime.party_state.Champions[0].MagicMapPriestSpellDirectionOrdinal = 0;
                CSB_MagicMapPresentation session_map = {0};
                view.csbMagicMapPresentation = &session_map;
                view.v1FoodWaterPanelActive = view.v1EyePressActive = 0;
                CHECK(M11_GameView_CsbPresentMagicMapEvent(&view, &session_map,
                          CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE),
                      "F31 F0347 publishes the session map");
                {
                    /* F0342 owns the leader's scroll even when the action
                     * hand contains a different object. F0292 must continue
                     * refreshing that same eye-held C10 panel. */
                    unsigned short action = view.world.party.champions[0]
                        .inventory[CHAMPION_SLOT_ACTION_HAND];
                    int held = view.leaderHandObjectPresent;
                    unsigned short leader = view.leaderHandThing;
                    int eye = view.v1EyePressActive, scroll = view.v1ScrollPanelActive;
                    unsigned short scroll_thing = view.v1ScrollPanelThing;
                    uint16_t attrs = bp->runtime.party_state.Champions[0].Attributes;
                    uint64_t generation = session_map.generation;
                    view.leaderHandObjectPresent = 1;
                    view.leaderHandThing = action;
                    view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = THING_NONE;
                    view.v1EyePressActive = view.v1ScrollPanelActive = 1;
                    view.v1ScrollPanelThing = action;
                    CHECK(M11_GameView_CsbPresentMagicMapEvent(&view, &session_map,
                              CSB_MAGIC_MAP_F0342_DIRECT) &&
                          session_map.generation == generation + 1,
                          "F31 F0342 uses the leader-hand map");
                    bp->runtime.party_state.Champions[0].Attributes |= 0x0800u;
                    CHECK(M11_GameView_CsbPresentMagicMapEvent(&view, &session_map,
                              CSB_MAGIC_MAP_F0292_REFRESH) &&
                          session_map.generation == generation + 2,
                          "F31 F0292 refreshes the eye-held C10 map");
                    view.leaderHandObjectPresent = 0;
                    view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = action;
                    CHECK(!M11_GameView_CsbPresentMagicMapEvent(&view, &session_map,
                              CSB_MAGIC_MAP_F0342_DIRECT),
                          "F31 eye never substitutes the action-hand map");
                    bp->runtime.party_state.Champions[0].Attributes = attrs;
                    view.leaderHandObjectPresent = held; view.leaderHandThing = leader;
                    view.v1EyePressActive = eye; view.v1ScrollPanelActive = scroll;
                    view.v1ScrollPanelThing = scroll_thing;
                    CHECK(M11_GameView_CsbPresentMagicMapEvent(&view, &session_map,
                              CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE),
                          "F31 restores action-hand map after eye release");
                }
                csb_v1_boot_viewport_origin_pc34(bp, &vx, &vy);
                memset(framebuffer, 0x5a, sizeof(framebuffer));
                f31_draw_source_frame(&view, framebuffer, 320, 200);
                for (y = 0; y < 5; ++y) for (x = 0; x < 144; ++x) {
                    unsigned char c = panel->pixels[y * 144 + x];
                    if (c == 8) continue;
                    ++matches;
                    if (framebuffer[(vy + 52 + y) * 320 + vx + 80 + x] != c) ++mismatches;
                }
                CHECK(matches > 50 && mismatches == 0,
                      "F31 live inventory draws native C024 magic map panel");
                /* F0636 C614 is (135,60) in viewport coordinates.
                 * The party marker's 1px margin begins at (158,83). */
                CHECK(framebuffer[(vy + 83) * 320 + vx + 158] == 8,
                      "F31 magic map marks the party square with source red");
                /* Isolate one visible teleporter in the 7x7 view. F0029
                 * advances the source seed once for its icon. Repainting
                 * the same source frame must not advance the gameplay RNG. */
                if (d->square_bytes == 1 && bp->runtime.current_level >= 0 &&
                    bp->runtime.current_level < d->level_count &&
                    d->level_widths[bp->runtime.current_level] >= 7 &&
                    d->level_heights[bp->runtime.current_level] >= 7) {
                    int level = bp->runtime.current_level;
                    int stride = d->level_heights[level], base = d->level_offsets[level];
                    int px = bp->runtime.party_x, py = bp->runtime.party_y;
                    int dir = bp->runtime.party_dir, compared = 0, wrong = 0;
                    uint32_t seed = bp->runtime.csbwin_random_seed;
                    uint8_t saved_squares[49];
                    uint32_t next = UINT32_C(31459) * UINT32_C(0xbb40e62d) + UINT32_C(11);
                    int icon = 6 + (int)((next >> 8) & 3u);
                    for (int xx = 0; xx < 7; ++xx) for (int yy = 0; yy < 7; ++yy) {
                        int offset = base + xx * stride + yy;
                        saved_squares[xx * 7 + yy] = d->raw_data[offset];
                        d->raw_data[offset] = 0;
                    }
                    d->raw_data[base + 4 * stride + 3] = 0xacu;
                    bp->runtime.party_x = 3; bp->runtime.party_y = 3;
                    bp->runtime.party_dir = 0;
                    bp->runtime.csbwin_random_seed = 31459u;
                    {
                        CSB_MagicMapPresentation presentation = {0};
                        uint16_t attributes = bp->runtime.party_state.Champions[0].Attributes;
                        int food = view.v1FoodWaterPanelActive;
                        int eye = view.v1EyePressActive;
                        view.v1FoodWaterPanelActive = view.v1EyePressActive = 0;
                        bp->runtime.party_state.Champions[0].Attributes &= (uint16_t)~0x0800u;
                        CHECK(!M11_GameView_CsbPresentMagicMapEvent(&view, &presentation,
                                  CSB_MAGIC_MAP_F0292_REFRESH) &&
                              bp->runtime.csbwin_random_seed == 31459u,
                              "F0292 without panel dirty does not draw or consume RNG");
                        bp->runtime.party_state.Champions[0].Attributes |= 0x0800u;
                        {
                            int resting = view.resting, mouth = view.dm1PressingMouth;
                            uint64_t generation = presentation.generation;
                            view.resting = 1;
                            CHECK(!M11_GameView_CsbPresentMagicMapEvent(&view, &presentation,
                                      CSB_MAGIC_MAP_F0292_REFRESH) &&
                                  bp->runtime.csbwin_random_seed == 31459u &&
                                  presentation.generation == generation,
                                  "F31 resting skips the map and RNG");
                            view.resting = resting; view.dm1PressingMouth = 1;
                            CHECK(!M11_GameView_CsbPresentMagicMapEvent(&view, &presentation,
                                      CSB_MAGIC_MAP_F0292_REFRESH) &&
                                  bp->runtime.csbwin_random_seed == 31459u &&
                                  presentation.generation == generation,
                                  "F31 mouth panel takes precedence over the map");
                            view.dm1PressingMouth = mouth;
                        }
                        CHECK(M11_GameView_CsbPresentMagicMapEvent(&view, &presentation,
                                  CSB_MAGIC_MAP_F0292_REFRESH) &&
                              bp->runtime.csbwin_random_seed == next &&
                              presentation.generation == 1,
                              "F0292 draws the native map and commits one F0029");
                        memset(framebuffer, 0x5a, sizeof(framebuffer));
                        CHECK(M11_GameView_CsbRepaintMagicMap(&view, &presentation,
                                  framebuffer, 320, 200),
                              "F31 cached map repaint succeeds");
                        for (int yy = 0; yy < 7; ++yy) for (int xx = 0; xx < 7; ++xx) {
                            uint8_t pixel = icons->pixels[((icon >> 4) * 7 + yy) *
                                icons->width + (icon & 15) * 7 + xx];
                            if (pixel != 10u &&
                                framebuffer[(vy + 84 + yy) * 320 + vx + 167 + xx] != pixel)
                                ++wrong;
                        }
                        CHECK(M11_GameView_CsbRepaintMagicMap(&view, &presentation,
                                  framebuffer, 320, 200) && !wrong &&
                              bp->runtime.csbwin_random_seed == next,
                              "F31 cached repaint preserves F0029 and native icon");
                        bp->runtime.party_state.Champions[0].Attributes = attributes;
                        view.v1FoodWaterPanelActive = food; view.v1EyePressActive = eye;
                        bp->runtime.csbwin_random_seed = 31459u;
                        wrong = 0;
                    }
                    /* A real idle tick publishes exactly one F0292
                     * transaction; subsequent Draw calls only repaint it. */
                    {
                        uint64_t generation = session_map.generation;
                        CSB_V1_RuntimeProfile *saved_runtime = malloc(sizeof(*saved_runtime));
                        M11_GameViewState *saved_view = malloc(sizeof(*saved_view));
                        if (saved_runtime && saved_view) {
                            *saved_runtime = bp->runtime;
                            *saved_view = view;
                            (void)M11_GameView_AdvanceIdleTick(&view);
                            CHECK(session_map.valid && session_map.generation == generation + 1,
                                  "F31 idle tick publishes exactly one F0292 map");
                            bp->runtime = *saved_runtime;
                            view = *saved_view;
                        } else {
                            CHECK(0, "F31 allocate runtime snapshot");
                        }
                        free(saved_view);
                        free(saved_runtime);
                        bp->runtime.csbwin_random_seed = 31459u;
                        CHECK(M11_GameView_CsbPresentMagicMapEvent(&view, &session_map,
                                  CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE),
                              "F31 restore controlled map raster");
                        bp->runtime.csbwin_random_seed = 31459u;
                    }
                    for (int repaint = 0; repaint < 2; ++repaint) {
                        memset(framebuffer, 0x5a, sizeof(framebuffer));
                        f31_draw_source_frame(&view, framebuffer, 320, 200);
                        for (int yy = 0; yy < 7; ++yy) for (int xx = 0; xx < 7; ++xx) {
                            uint8_t pixel = icons->pixels[((icon >> 4) * 7 + yy) *
                                icons->width + (icon & 15) * 7 + xx];
                            if (pixel == 10u) continue;
                            ++compared;
                            if (framebuffer[(vy + 84 + yy) * 320 + vx + 167 + xx] != pixel)
                                ++wrong;
                        }
                        if (bp->runtime.csbwin_random_seed != 31459u) ++wrong;
                    }
                    CHECK(compared > 0 && wrong == 0,
                          "F31 F0029 teleporter icon uses a stable source RNG snapshot");
                    for (int xx = 0; xx < 7; ++xx) for (int yy = 0; yy < 7; ++yy)
                        d->raw_data[base + xx * stride + yy] = saved_squares[xx * 7 + yy];
                    bp->runtime.party_x = px; bp->runtime.party_y = py;
                    bp->runtime.party_dir = dir; bp->runtime.csbwin_random_seed = seed;
                    /* F0151 returns an inward-facing wall at the immediate
                     * corridor boundary and plain walls farther out. F0341
                     * must complete the grid even with most cells outside. */
                    {
                        uint8_t corner = d->raw_data[base];
                        int edge_compared = 0, edge_wrong = 0;
                        d->raw_data[base] = 0x20u;
                        CHECK(csb_v1_dungeon_f0151_get_square_pc34(d, level, -1, 0) == 4 &&
                              csb_v1_dungeon_f0151_get_square_pc34(d, level, 0, -1) == 2 &&
                              csb_v1_dungeon_f0151_get_square_pc34(d, level, -3, -3) == 0,
                              "F31 F0151 boundary wall flags follow the source");
                        bp->runtime.party_x = bp->runtime.party_y = 0;
                        bp->runtime.party_dir = 0;
                        CHECK(M11_GameView_CsbPresentMagicMapEvent(&view, &session_map,
                                  CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE),
                              "F31 publish corner map");
                        memset(framebuffer, 0x5a, sizeof(framebuffer));
                        f31_draw_source_frame(&view, framebuffer, 320, 200);
                        for (int yy = 0; yy < 7; ++yy) for (int xx = 0; xx < 7; ++xx) {
                            uint8_t pixel = icons->pixels[yy * icons->width + xx];
                            if (pixel == 10u) continue;
                            ++edge_compared;
                            if (framebuffer[(vy + 60 + yy) * 320 + vx + 135 + xx] != pixel)
                                ++edge_wrong;
                        }
                        CHECK(edge_compared > 0 && edge_wrong == 0,
                              "F31 F0341 draws out-of-map wall tiles at the corner");
                        d->raw_data[base] = corner;
                        bp->runtime.party_x = px; bp->runtime.party_y = py;
                        bp->runtime.party_dir = dir;
                    }
                }
                view.csbMagicMapPresentation = saved->csbMagicMapPresentation;
                view.v1FoodWaterPanelActive = saved->v1FoodWaterPanelActive;
                view.v1EyePressActive = saved->v1EyePressActive;
                view.dialogOverlayActive = saved->dialogOverlayActive;
                view.mapOverlayActive = saved->mapOverlayActive;
                view.inventoryPanelActive = saved->inventoryPanelActive;
                view.dm1InventoryChampionOrdinal = saved->dm1InventoryChampionOrdinal;
                view.v1ObjectDescriptionPanelActive = saved->v1ObjectDescriptionPanelActive;
                view.v1ScrollPanelActive = saved->v1ScrollPanelActive;
                view.world.party.championCount = saved->world.party.championCount;
                view.world.party.champions[0] = saved->world.party.champions[0];
                bp->runtime.party_state.Champions[0].MagicMapPriestSpellDirectionOrdinal = prior_priest;
                bp->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = prior_action;
                free(saved);
            }
        }
        if (scroll_word) {
            memcpy(scroll_word, saved_scroll, 2);
            memcpy(text_word, saved_text, 2);
            memcpy(words, saved_words, 6);
        }
    }

    /* F0002 returns after a fatal F0320 before advancing G0313. M11
     * must publish the death without advancing its corresponding clock. */
    {
        CSB_V1_RuntimeProfile *runtime = view.csbBootProfile
            ? &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime : NULL;
        CHECK(runtime && runtime->party_state_valid &&
                  runtime->party_state.ChampionCount > 0 && !runtime->game_over,
              "F31 final knockout fixture has a live runtime");
        if (runtime && runtime->party_state_valid &&
            runtime->party_state.ChampionCount > 0 && !runtime->game_over) {
            uint32_t source_time = runtime->game_time;
            uint32_t ui_time = view.world.gameTick;
            int movement_lock = view.world.disabledMovementTicks;
            int projectile_lock = view.world.projectileDisabledMovementTicks;
            int i;
            runtime->leader_index = 0;
            runtime->party_state.LeaderIndex = 0;
            for (i = 0; i < runtime->party_state.ChampionCount; ++i) {
                runtime->party_state.Champions[i].CurrentHealth = 1;
                runtime->champion_pending_damage[i] = 1u;
            }
            M11_GameInputResult result;
            runtime->paused = 0;
            runtime->victory = 0;
            view.inventoryPanelActive = 0;
            view.dialogOverlayActive = 0;
            view.mapOverlayActive = 0;
            result = M11_GameView_AdvanceIdleTick(&view);
            CHECK(result == M11_GAME_INPUT_REDRAW &&
                      runtime->game_over && runtime->game_time == source_time &&
                      view.world.gameTick == ui_time &&
                      view.world.disabledMovementTicks == movement_lock &&
                      view.world.projectileDisabledMovementTicks == projectile_lock &&
                      !view.world.party.champions[0].hp.current,
                  "F31 fatal F0320 publishes death without advancing the M11 clock or locks");
        }
    }

    M11_GameView_Shutdown(&view);
    free(materialized_mini);
    if (failures) return 1;
    printf("PASS: real FM Towns SWITCHTW -> %s entrance handoff\n",
           expected_program);
    return 0;
}
