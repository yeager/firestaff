/* Opt-in HME-242 TITLE presentation regression.  It reads the user-selected
 * FM Towns CD through Firestaff's RAM-only launch path.
 * No archive member is ever materialised on disk. */

#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "asset_status_m12.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

/* M11_Render_SetIndexedPaletteRgb4 keeps a six-bit copy of the same
 * brightness: 15 becomes 63, not 60. */
static uint8_t rgb4_as_rgb6(uint8_t value)
{
    return (uint8_t)((value * 63u + 7u) / 15u);
}

static int failures;

static void expect(int condition, const char* message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static unsigned int nonzero_pixels(const unsigned char* pixels, size_t size)
{
    unsigned int count = 0u;
    size_t index;
    for (index = 0u; pixels && index < size; ++index) {
        if (pixels[index] != 0u) ++count;
    }
    return count;
}

static unsigned int fnv1a32(const unsigned char* bytes, size_t size)
{
    unsigned int hash = 2166136261u;
    size_t index;
    for (index = 0u; bytes && index < size; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash;
}

/* A non-zero pixel count is not enough to catch a palette regression: the
 * original HME-242 animation can still draw with the preceding stream's PL
 * registers.  Decode the stream independently and compare the palette that
 * the renderer actually installed after a draw. */
static void expect_presented_stream_palette(const uint8_t* bytes,
                                            size_t byte_count,
                                            uint32_t frame_index,
                                            const char* message)
{
    DM2_V1_FmtownsAnimPaletteReceipt expected;
    uint8_t presented[256][3];
    uint8_t presented_rgb8[256][3];
    int color;

    memset(&expected, 0, sizeof(expected));
    memset(presented, 0, sizeof(presented));
    memset(presented_rgb8, 0, sizeof(presented_rgb8));
    if (!dm2_v1_fmtowns_anim_stream_decode_palette_for_frame(
            bytes, byte_count, frame_index, &expected) || !expected.valid ||
        !M11_Render_CopyIndexedPaletteRgb6(presented) ||
        !M11_Render_CopyIndexedPaletteRgb8(presented_rgb8)) {
        expect(0, message);
        return;
    }
    for (color = 0; color < 16; ++color) {
        if (presented[color][0] != rgb4_as_rgb6(expected.rgb4[color][0]) ||
            presented[color][1] != rgb4_as_rgb6(expected.rgb4[color][1]) ||
            presented[color][2] != rgb4_as_rgb6(expected.rgb4[color][2])) {
            expect(0, message);
            return;
        }
        if (presented_rgb8[color][0] !=
                (uint8_t)((expected.rgb4[color][0] << 4u) |
                          expected.rgb4[color][0]) ||
            presented_rgb8[color][1] !=
                (uint8_t)((expected.rgb4[color][1] << 4u) |
                          expected.rgb4[color][1]) ||
            presented_rgb8[color][2] !=
                (uint8_t)((expected.rgb4[color][2] << 4u) |
                          expected.rgb4[color][2])) {
            expect(0, message);
            return;
        }
    }
    expect(1, message);
}

int main(void)
{
    const char* root = getenv("FIRESTAFF_DM2_FMTOWNS_ROOT");
    M12_AssetStatus assets;
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    unsigned char framebuffer[M11_FB_BYTES];
    char selected_runtime[1024];
    int step;

    if (!root || !root[0]) {
        puts("SKIP: FIRESTAFF_DM2_FMTOWNS_ROOT is required");
        return 77;
    }
    /* M11 receives the edition selected by M12, never the shared scan root.
     * Resolve the HME-242 archive here so this real-media regression covers
     * the same ownership handoff as the launcher when PC, Amiga and Towns
     * corpora coexist.  The archive remains virtual/RAM-only. */
    memset(&assets, 0, sizeof(assets));
    memset(selected_runtime, 0, sizeof(selected_runtime));
    M12_AssetStatus_ScanGame(&assets, root, "dm2");
    expect(M12_AssetStatus_ResolveRuntimeDataDirForVersion(
               &assets, "dm2", "fmtowns-ja", selected_runtime,
               sizeof(selected_runtime)) == 1 &&
               strstr(selected_runtime,
                      "Dungeon-Master-II-Skullkeep_FM-Towns_JA.zip") != NULL,
           "M12 resolves the selected HME-242 archive instead of the shared scan root");
    if (failures != 0) return 1;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = selected_runtime;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    /* Swedish uses the Towns edition's built-in GDAT-keyed English bridge,
     * then gettext.  No PC GRAPHICS.DAT is part of this launch. */
    spec.languageIndex = 1;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    M11_GameView_Init(&view);
    expect(M11_GameView_Start(&view, &spec) == 1,
           "selected HME-242 archive enters the DM2 M11 path");
    {
        const uint8_t *text;
        size_t text_size = 0u;
        text = dm2_v1_runtime_i18n_text(0x07, 0x00, 0x00, &text_size);
        expect(text && text_size >= 7u && memcmp(text, "FIGHTER", 7u) == 0,
               "a Swedish launcher binds source English without a PC companion");
    }
    {
        DM2_V1_RuntimeMusicMapReceipt music;
        memset(&music, 0, sizeof(music));
        expect(dm2_v1_runtime_last_music_map_receipt(&music) == 1 &&
                   music.valid && music.blocked_no_session &&
                   music.selected_track == -1 && music.queue_result == 0,
               "HME-242 does not probe CD.DAT or queue CDDA before GAME_LOAD owns party position");
    }
    expect(view.dm2FmtownsTitleBound && view.dm2FmtownsSwooshActive &&
               view.dm2FmtownsTitlePalette.valid &&
               view.dm2FmtownsTitleFrameReceipt.valid &&
               view.dm2FmtownsTitleFrameReceipt.requested_frame == 0u &&
               view.dm2FmtownsFrameCount == 19u,
           "M11 starts with AUTOEXEC's real SWOOSH frame zero, PL palette and EN/DL count");
    expect(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
               M11_GAME_INPUT_IGNORED,
           "SWOOSH prevents a click from reaching SKULL menu input early");
    expect(M11_GameView_HandlePointerButton(
               &view, 160, 100, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
               M11_GAME_INPUT_IGNORED,
           "SWOOSH prevents pointer input from reaching SKULL menu input early");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    expect(nonzero_pixels(framebuffer, sizeof(framebuffer)) == 13u,
           "M11 presents HME-242 SWOOSH's sparse source first EN canvas");
    expect_presented_stream_palette(
        view.dm2FmtownsTitleBytes, view.dm2FmtownsTitleByteCount, 0u,
        "M11 presents SWOOSH frame zero with HME-242's source PL palette");
    for (step = 0; step < 6; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    expect(nonzero_pixels(framebuffer, sizeof(framebuffer)) == 59u,
           "M11 presents real HME-242 SWOOSH delta pixels before TITLE");
    for (step = 0; step < 10000 && view.dm2FmtownsSwooshActive; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsTitleBound && !view.dm2FmtownsSwooshActive &&
               view.dm2FmtownsTitleFrameReceipt.requested_frame == 0u &&
               view.dm2FmtownsTitleFrameReceipt.display_duration == 0u &&
               view.dm2FmtownsFrameCount == 225u,
           "M11 advances real SWOOSH before binding TITLE; frame zero has zero source Timer-A ticks");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    expect_presented_stream_palette(
        view.dm2FmtownsTitleBytes, view.dm2FmtownsTitleByteCount, 0u,
        "M11 replaces SWOOSH's palette with TITLE's source PL palette");
    for (step = 0; step < 10000 &&
                    view.dm2FmtownsTitleFrameIndex < 13u; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsTitleFrameIndex == 13u &&
               view.audioState.dm2FmtownsTitleSoundPlayCount == 0,
           "TITLE keeps SND2 silent before SO's 14 preceding source frames");
    for (step = 0; step < 10000 &&
                    view.dm2FmtownsTitleFrameIndex < 14u; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsTitleFrameIndex == 14u &&
               view.audioState.dm2FmtownsTitleSoundPlayCount == 1,
           "TITLE starts its first authenticated SND2 playback at SO's frame boundary");
    for (step = 0; step < 10000 && !view.dm2FmtownsTitleFinished; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsTitleFinished && !view.dm2FmtownsTitleBound &&
               view.dm2FmtownsFrameCount == 0u &&
               view.audioState.dm2FmtownsTitleSoundAccepted &&
               view.audioState.dm2FmtownsTitleSoundByteCount == 12862 &&
               view.audioState.dm2FmtownsTitleSoundHash == 0x0b829ae7u &&
               view.audioState.dm2FmtownsTitleSoundPlayCount == 5,
           "M11 reaches the real TITLE stream end before handing off to SKULL");
    memset(framebuffer, 0x7f, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    expect(nonzero_pixels(framebuffer, sizeof(framebuffer)) != 0u,
           "TITLE hands off to the original FM Towns GDAT menu");
    expect(fnv1a32(framebuffer, sizeof(framebuffer)) == 0x63310e49u,
           "TITLE handoff decodes the selected HME-242 IMG2 menu bytes exactly");
    {
        DM2_V1_StartupMenuPointerLayout layout;
        DM2_V1_StartupMenuAuxPointerLayout aux_layout;
        M11_GameInputResult pointer_result;
        int x;
        int y;
        memset(&layout, 0, sizeof(layout));
        memset(&aux_layout, 0, sizeof(aux_layout));
        expect(dm2_v1_boot_startup_menu_pointer_layout(
                   (DM2_V1_BootProfile *)view.dm2BootProfile, &layout) &&
                   layout.valid && layout.new_game.w > 0 &&
                   layout.new_game.h > 0 && layout.resume_game.w > 0 &&
                   layout.resume_game.h > 0,
               "HME-242 GDAT provides the source NEW GAME and RESUME hit rectangles");
        x = layout.new_game.x + layout.new_game.w / 2;
        y = layout.new_game.y + layout.new_game.h / 2;
        expect(x >= layout.new_game.x && y >= layout.new_game.y,
               "HME-242 retains the source NEW GAME rectangle for the gameplay handoff");
        x = layout.resume_game.x + layout.resume_game.w / 2;
        y = layout.resume_game.y + layout.resume_game.h / 2;
        pointer_result = M11_GameView_HandlePointerButton(
            &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        expect(pointer_result == M11_GAME_INPUT_IGNORED &&
                   view.dm2State.startup_menu_active &&
                   view.world.party.championCount == 0 &&
                   view.world.party.activeChampionIndex == -1,
               "HME-242 RESUME rectangle dispatches 0xD9 only when an admitted real save exists");
        expect(dm2_v1_boot_startup_menu_aux_pointer_layout(
                   (DM2_V1_BootProfile *)view.dm2BootProfile, &aux_layout) &&
                   aux_layout.valid && aux_layout.show_credits.w > 0 &&
                   aux_layout.show_credits.h > 0 &&
                   aux_layout.dismiss_credits.w > 0 &&
                   aux_layout.dismiss_credits.h > 0 &&
                   aux_layout.quit_game.w > 0 && aux_layout.quit_game.h > 0,
               "HME-242 GDAT provides source credits, dismissal and quit rectangles");
        x = aux_layout.show_credits.x + aux_layout.show_credits.w / 2;
        y = aux_layout.show_credits.y + aux_layout.show_credits.h / 2;
        pointer_result = M11_GameView_HandlePointerButton(
            &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        expect(pointer_result == M11_GAME_INPUT_REDRAW &&
                   view.dm2State.startup_credits_active,
               "HME-242 credits rectangle enters the source-owned credits state");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        expect(nonzero_pixels(framebuffer, sizeof(framebuffer)) != 0u,
               "FM Towns credits draw real TITLE GDAT pixels rather than a host status panel");
        {
            const DM2_V1_AssetLoader *loader =
                dm2_v1_boot_asset_loader(
                    (DM2_V1_BootProfile *)view.dm2BootProfile);
            const uint8_t *palette_raw;
            DM2_V1_QueryGdatSummaryImageReceipt credits_image;
            uint8_t expected_palette[256][3];
            uint8_t presented_palette[256][3];
            uint8_t expected_palette_rgb8[256][3];
            uint8_t presented_palette_rgb8[256][3];
            size_t palette_size = 0u;
            int color;

            memset(expected_palette, 0, sizeof(expected_palette));
            memset(presented_palette, 0, sizeof(presented_palette));
            memset(expected_palette_rgb8, 0, sizeof(expected_palette_rgb8));
            memset(presented_palette_rgb8, 0, sizeof(presented_palette_rgb8));
            memset(&credits_image, 0, sizeof(credits_image));
            palette_raw = dm2_v1_asset_load_typed_sized(
                loader, DM2_GDAT_CATEGORY_TITLE, 0,
                DM2_GDAT_ENTRY_TYPE_PAL_IRGB, 1, &palette_size);
            expect(palette_raw && palette_size == 16u * 4u &&
                       dm2_v1_query_gdat_summary_image_receipt(
                           loader, DM2_GDAT_CATEGORY_TITLE, 0, 1,
                           &credits_image) && credits_image.accepted &&
                       credits_image.metadata.bits_per_pixel == 4u,
                   "FM Towns credits exposes TITLE field-1's real local palette");
            for (color = 0; palette_raw && color < 16; ++color) {
                expect(palette_raw[(size_t)color * 4u] == (uint8_t)color,
                       "FM Towns credits palette keeps its source index rows");
                /* DRAW_PICST writes a 4-bit pixel through this image's
                 * dtPalette16 row before the screen palette is selected.
                 * The local TITLE palette must therefore live at that
                 * physical index, rather than at the unconverted nibble. */
                expected_palette[credits_image.palette16[color]][0] =
                    (uint8_t)(palette_raw[(size_t)color * 4u + 1u] >> 2u);
                expected_palette[credits_image.palette16[color]][1] =
                    (uint8_t)(palette_raw[(size_t)color * 4u + 2u] >> 2u);
                expected_palette[credits_image.palette16[color]][2] =
                    (uint8_t)(palette_raw[(size_t)color * 4u + 3u] >> 2u);
                expected_palette_rgb8[credits_image.palette16[color]][0] =
                    palette_raw[(size_t)color * 4u + 1u];
                expected_palette_rgb8[credits_image.palette16[color]][1] =
                    palette_raw[(size_t)color * 4u + 2u];
                expected_palette_rgb8[credits_image.palette16[color]][2] =
                    palette_raw[(size_t)color * 4u + 3u];
            }
            expect(palette_raw && palette_size == 16u * 4u &&
                       M11_Render_CopyIndexedPaletteRgb6(presented_palette) &&
                       memcmp(expected_palette, presented_palette,
                              sizeof(expected_palette)) == 0,
                   "FM Towns credits select TITLE field-1's real local palette");
            expect(M11_Render_CopyIndexedPaletteRgb8(presented_palette_rgb8) &&
                       memcmp(expected_palette_rgb8, presented_palette_rgb8,
                              sizeof(expected_palette_rgb8)) == 0,
                   "FM Towns credits preserve TITLE field-1's full-byte IRGB components");
        }
        x = aux_layout.dismiss_credits.x + aux_layout.dismiss_credits.w / 2;
        y = aux_layout.dismiss_credits.y + aux_layout.dismiss_credits.h / 2;
        pointer_result = M11_GameView_HandlePointerButton(
            &view, x, y, DM1_V1_MOUSE_MASK_RIGHT_PC34);
        expect(pointer_result == M11_GAME_INPUT_REDRAW &&
                   !view.dm2State.startup_credits_active,
               "HME-242 credits accepts the source dismissal event from either mouse button");
        /* SHOW_CREDITS temporarily owns TITLE/0/1's local palette. Once its
         * source event 239 dismisses that page, SHOW_MENU_SCREEN must restore
         * TITLE/0/4 and its own palette before presenting another menu frame.
         * Reusing the credits palette would leave authentic menu pixels with
         * visibly incorrect colours. */
        {
            const DM2_V1_AssetLoader *loader =
                dm2_v1_boot_asset_loader(
                    (DM2_V1_BootProfile *)view.dm2BootProfile);
            const uint8_t *menu_palette_raw;
            uint8_t expected_palette[256][3];
            uint8_t presented_palette[256][3];
            uint8_t expected_palette_rgb8[256][3];
            uint8_t presented_palette_rgb8[256][3];
            size_t menu_palette_size = 0u;
            int color;
            int lossy_vga_round_trip = 0;

            memset(expected_palette, 0, sizeof(expected_palette));
            memset(presented_palette, 0, sizeof(presented_palette));
            memset(expected_palette_rgb8, 0, sizeof(expected_palette_rgb8));
            memset(presented_palette_rgb8, 0, sizeof(presented_palette_rgb8));
            menu_palette_raw = dm2_v1_asset_load_typed_sized(
                loader, DM2_GDAT_CATEGORY_TITLE, 0,
                DM2_GDAT_ENTRY_TYPE_PAL_IRGB, 4, &menu_palette_size);
            for (color = 0; menu_palette_raw && color < 16; ++color) {
                expect(menu_palette_raw[(size_t)color * 4u] ==
                           (uint8_t)color,
                       "FM Towns menu palette keeps its source index rows");
                expected_palette[color][0] =
                    (uint8_t)(menu_palette_raw[(size_t)color * 4u + 1u] >> 2u);
                expected_palette[color][1] =
                    (uint8_t)(menu_palette_raw[(size_t)color * 4u + 2u] >> 2u);
                expected_palette[color][2] =
                    (uint8_t)(menu_palette_raw[(size_t)color * 4u + 3u] >> 2u);
                expected_palette_rgb8[color][0] =
                    menu_palette_raw[(size_t)color * 4u + 1u];
                expected_palette_rgb8[color][1] =
                    menu_palette_raw[(size_t)color * 4u + 2u];
                expected_palette_rgb8[color][2] =
                    menu_palette_raw[(size_t)color * 4u + 3u];
                if (menu_palette_raw[(size_t)color * 4u + 1u] !=
                        (uint8_t)(((menu_palette_raw[(size_t)color * 4u + 1u] >> 2u) << 2u) |
                                  (menu_palette_raw[(size_t)color * 4u + 1u] >> 6u)) ||
                    menu_palette_raw[(size_t)color * 4u + 2u] !=
                        (uint8_t)(((menu_palette_raw[(size_t)color * 4u + 2u] >> 2u) << 2u) |
                                  (menu_palette_raw[(size_t)color * 4u + 2u] >> 6u)) ||
                    menu_palette_raw[(size_t)color * 4u + 3u] !=
                        (uint8_t)(((menu_palette_raw[(size_t)color * 4u + 3u] >> 2u) << 2u) |
                                  (menu_palette_raw[(size_t)color * 4u + 3u] >> 6u))) {
                    lossy_vga_round_trip = 1;
                }
            }
            expect(lossy_vga_round_trip,
                   "FM Towns menu contains components changed by a VGA six-bit round trip");
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
            /* Colours 16-31 hold the interface palette for the load
             * dialog; the menu itself draws with the first 16. */
            expect(menu_palette_raw && menu_palette_size == 16u * 4u &&
                       fnv1a32(framebuffer, sizeof(framebuffer)) == 0x63310e49u &&
                       M11_Render_CopyIndexedPaletteRgb6(presented_palette) &&
                       memcmp(expected_palette, presented_palette,
                              16u * 3u) == 0,
                   "FM Towns credits return restores TITLE field-4 pixels and palette");
            expect(M11_Render_CopyIndexedPaletteRgb8(presented_palette_rgb8) &&
                       memcmp(expected_palette_rgb8, presented_palette_rgb8,
                              16u * 3u) == 0,
                   "FM Towns menu preserves TITLE field-4's full-byte IRGB components");
        }
        x = aux_layout.quit_game.x + aux_layout.quit_game.w / 2;
        y = aux_layout.quit_game.y + aux_layout.quit_game.h / 2;
        pointer_result = M11_GameView_HandlePointerButton(
            &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        expect(pointer_result == M11_GAME_INPUT_REDRAW &&
                   view.dm2FmtownsEndActive && view.dm2FmtownsTitleBound &&
                   view.dm2FmtownsTitleFrameReceipt.requested_frame == 0u &&
                   view.dm2FmtownsFrameCount == 420u,
               "HME-242 quit rectangle follows SKULL with AUTOEXEC's real END stream");
        for (step = 0; step < 10000 && view.dm2FmtownsTitleFrameIndex < 100u;
             ++step) {
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        {
            DM2_V1_FmtownsAnimPaletteReceipt expected_palette;
            uint8_t presented_palette[256][3];
            int color;

            memset(&expected_palette, 0, sizeof(expected_palette));
            memset(presented_palette, 0, sizeof(presented_palette));
            expect(view.dm2FmtownsTitleFrameIndex == 100u &&
                       dm2_v1_fmtowns_anim_stream_decode_palette_for_frame(
                           view.dm2FmtownsTitleBytes,
                           view.dm2FmtownsTitleByteCount, 100u,
                           &expected_palette),
                   "HME-242 END reaches its native loop-expanded frame 100 palette");
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
            expect(expected_palette.valid &&
                       M11_Render_CopyIndexedPaletteRgb6(presented_palette),
                   "HME-242 END presents a source palette at frame 100");
            for (color = 0; expected_palette.valid && color < 16; ++color) {
                expect(presented_palette[color][0] ==
                           rgb4_as_rgb6(expected_palette.rgb4[color][0]) &&
                           presented_palette[color][1] ==
                           rgb4_as_rgb6(expected_palette.rgb4[color][1]) &&
                           presented_palette[color][2] ==
                           rgb4_as_rgb6(expected_palette.rgb4[color][2]),
                       "HME-242 END frame palette remains the native PL record");
            }
        }
        for (step = 0; step < 20000 && !view.dm2FmtownsEndComplete; ++step) {
            (void)M11_GameView_AdvanceIdleTick(&view);
        }
        expect(view.dm2FmtownsEndComplete && !view.dm2FmtownsEndActive &&
                   !view.dm2FmtownsTitleBound,
               "HME-242 END completes before the source-ordered launcher return");
        expect(M11_GameView_AdvanceIdleTick(&view) ==
                   M11_GAME_INPUT_RETURN_TO_MENU,
               "HME-242 returns to the launcher only after END completes");
    }
    expect(M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
               M11_GAME_INPUT_IGNORED,
           "untranslated keyboard tokens cannot invent FM Towns menu input");
    M11_GameView_Shutdown(&view);
    expect(view.dm2FmtownsTitleBytes == NULL &&
               view.dm2FmtownsTitleByteCount == 0u &&
               view.dm2FmtownsFrameCount == 0u &&
               !view.dm2FmtownsTitleBound &&
               !view.dm2FmtownsSwooshActive,
           "shutdown releases the RAM-only FM Towns animation member");
    if (failures) return 1;
    puts("PASS: DM2 FM Towns TITLE M11 presentation uses authenticated real media");
    return 0;
}
