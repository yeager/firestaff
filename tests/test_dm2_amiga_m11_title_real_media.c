/* Opt-in M11 regression for the original DM2 Amiga title route.
 *
 * FIRESTAFF_DM2_AMIGA_LOOSE_ROOT selects an authentic extracted install for
 * the loose-file path. Otherwise FIRESTAFF_DM2_AMIGA_ROOT selects the
 * original ZIP -> ADF -> LZX route. Both paths retain source files in RAM
 * without adding copyrighted media to the repository. */

#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_startup_menu.h"
#include "asset_status_m12.h"
#include "dm2_v1_action_hand_pointer_real_media_check.h"
#include "dm2_shop_stock_census_real_media.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source;
unsigned char *G2160_puc_Bitmap_Destination;

static int failures;

static void expect(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static unsigned int nonzero_pixels(const unsigned char *pixels, size_t size)
{
    unsigned int count = 0u;
    size_t index;
    for (index = 0u; pixels && index < size; ++index) {
        if (pixels[index] != 0u) ++count;
    }
    return count;
}

static int write_indexed_frame_ppm(
    const char *path, const unsigned char *pixels,
    const uint8_t palette[256][3])
{
    FILE *file;
    if (!path || !path[0] || !pixels || !palette ||
        !(file = fopen(path, "wb"))) return 0;
    if (fprintf(file, "P6\n%d %d\n255\n", M11_FB_WIDTH, M11_FB_HEIGHT) < 0) {
        fclose(file);
        return 0;
    }
    for (int i = 0; i < M11_FB_BYTES; ++i) {
        if (fwrite(palette[pixels[i]], 1u, 3u, file) != 3u) {
            fclose(file);
            return 0;
        }
    }
    return fclose(file) == 0;
}

int main(void)
{
    const char *loose_root = getenv("FIRESTAFF_DM2_AMIGA_LOOSE_ROOT");
    const char *root = loose_root && loose_root[0]
        ? loose_root : getenv("FIRESTAFF_DM2_AMIGA_ROOT");
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    M12_AssetStatus asset_status;
    char selected_runtime[M12_ASSET_DATA_DIR_CAPACITY];
    unsigned char framebuffer[M11_FB_BYTES];
    int step;

    if (!root || !root[0]) {
        puts("SKIP: DM2 Amiga original media root is not set");
        return 77;
    }
    /* A shared DM2 root intentionally auto-prefers FM Towns.  Reproduce
     * M12's version-picker handoff so either original media form selects
     * the authenticated Amiga edition. */
    memset(&asset_status, 0, sizeof(asset_status));
    memset(selected_runtime, 0, sizeof(selected_runtime));
    M12_AssetStatus_ScanGame(&asset_status, root, "dm2");
    expect(M12_AssetStatus_ResolveRuntimeDataDirForVersion(
               &asset_status, "dm2", "amiga-en", selected_runtime,
               sizeof(selected_runtime)),
           "the selected Amiga edition retains its verified media handoff");
    if (failures != 0) return 1;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = selected_runtime;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    M11_GameView_Init(&view);
    expect(M11_GameView_Start(&view, &spec) == 1,
           "the selected Amiga media enters the DM2 M11 path");
    expect(view.dm2BootProfile &&
               ((DM2_V1_BootProfile *)view.dm2BootProfile)->amiga_animation_media_verified &&
               ((DM2_V1_BootProfile *)view.dm2BootProfile)->amiga_swsh_bytes &&
               ((DM2_V1_BootProfile *)view.dm2BootProfile)->amiga_titl_bytes &&
               ((DM2_V1_BootProfile *)view.dm2BootProfile)->amiga_enda_bytes,
           "M11 receives all three hash-verified original Amiga startup streams");
    if (view.dm2BootProfile) {
        for (uint16_t slot = 0u; slot < 6u; ++slot) {
            DM2_V1_BootExpandedRectReceipt moneybox_rect;
            expect(dm2_v1_boot_query_expanded_rect_receipt(
                (DM2_V1_BootProfile *)view.dm2BootProfile,
                (uint16_t)(0x00ddu + slot), &moneybox_rect) &&
                       moneybox_rect.valid && moneybox_rect.rect.w > 0 &&
                       moneybox_rect.rect.w == 27 &&
                       moneybox_rect.rect.h == 32 &&
                       moneybox_rect.rect.x == 231 + 30 * (slot % 3) &&
                       moneybox_rect.rect.y == 57 + 35 * (slot / 3),
                   /* The RAW4 rows are (0, 220, dx, dy): 220 is the link
                    * to the 27x32 marker, not a y position. Resolved as in
                    * SKULLWIN c_xrect.cpp DM2_QUERY_BLIT_RECT (commit
                    * bf9f5438dc) the six boxes form a 3x2 grid. */
                   "Amiga moneybox RAW4 hitboxes resolve to the original 3x2 grid");
        }
    }
    expect(view.dm2FmtownsTitleBound && view.dm2FmtownsSwooshActive &&
               view.dm2FmtownsTitleFrameReceipt.valid &&
               view.dm2FmtownsTitleFrameReceipt.requested_frame == 0u &&
               view.dm2FmtownsFrameCount == 19u,
           "M11 begins with Amiga SWSH frame zero from the source stream");
    expect(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) ==
               M11_GAME_INPUT_IGNORED,
           "SWSH does not leak New Game input before the title completes");
    for (step = 0; step < 10000 && view.dm2FmtownsSwooshActive; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsTitleBound && !view.dm2FmtownsSwooshActive &&
               view.dm2FmtownsTitleFrameReceipt.requested_frame == 0u &&
               view.dm2FmtownsFrameCount == 225u,
           "SWSH binds the original Amiga TITL stream without a substitute");
    for (step = 0; step < 20000 && !view.dm2FmtownsTitleFinished; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsTitleFinished && !view.dm2FmtownsTitleBound,
           "all original Amiga TITL frames elapse before the startup menu");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    expect(nonzero_pixels(framebuffer, sizeof(framebuffer)) != 0u,
           "Amiga TITL hands off to original Amiga GDAT menu pixels");
    {
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(
            (DM2_V1_BootProfile *)view.dm2BootProfile);
        DM2_V1_QueryGdatSummaryImageReceipt image;
        const uint8_t *palette_raw;
        uint8_t expected_rgb8[256][3];
        uint8_t presented_rgb8[256][3];
        size_t palette_size = 0u;
        int color;
        int lossy_vga_round_trip = 0;
        memset(&image, 0, sizeof(image));
        memset(expected_rgb8, 0, sizeof(expected_rgb8));
        memset(presented_rgb8, 0, sizeof(presented_rgb8));
        palette_raw = dm2_v1_asset_load_typed_sized(
            loader, DM2_GDAT_CATEGORY_TITLE, 0,
            DM2_GDAT_ENTRY_TYPE_PAL_IRGB, 4, &palette_size);
        expect(palette_raw && palette_size == 16u * 4u &&
                   dm2_v1_query_gdat_summary_image_receipt(
                       loader, DM2_GDAT_CATEGORY_TITLE, 0, 4, &image) &&
                   image.accepted && image.colors == 16u,
               "Amiga menu exposes its real field-4 IRGB and Palette16 pair");
        for (color = 0; palette_raw && color < 16; ++color) {
            const uint8_t physical = image.palette16[color];
            expect(palette_raw[(size_t)color * 4u] == (uint8_t)color,
                   "Amiga menu IRGB retains its source row index");
            expected_rgb8[physical][0] = palette_raw[(size_t)color * 4u + 1u];
            expected_rgb8[physical][1] = palette_raw[(size_t)color * 4u + 2u];
            expected_rgb8[physical][2] = palette_raw[(size_t)color * 4u + 3u];
            if (palette_raw[(size_t)color * 4u + 1u] !=
                    (uint8_t)(((palette_raw[(size_t)color * 4u + 1u] >> 2u) << 2u) |
                              (palette_raw[(size_t)color * 4u + 1u] >> 6u)) ||
                palette_raw[(size_t)color * 4u + 2u] !=
                    (uint8_t)(((palette_raw[(size_t)color * 4u + 2u] >> 2u) << 2u) |
                              (palette_raw[(size_t)color * 4u + 2u] >> 6u)) ||
                palette_raw[(size_t)color * 4u + 3u] !=
                    (uint8_t)(((palette_raw[(size_t)color * 4u + 3u] >> 2u) << 2u) |
                              (palette_raw[(size_t)color * 4u + 3u] >> 6u))) {
                lossy_vga_round_trip = 1;
            }
        }
        expect(lossy_vga_round_trip,
               "Amiga menu contains components changed by a VGA six-bit round trip");
        /* Colours 16-31 hold the interface palette for the load dialog; the
         * menu itself draws with the first 16. */
        expect(M11_Render_CopyIndexedPaletteRgb8(presented_rgb8) &&
                   memcmp(expected_rgb8, presented_rgb8, 16u * 3u) == 0,
               "Amiga menu presents exact full-byte GDAT IRGB components");
    }
    {
        DM2_V1_StartupMenuPointerLayout layout;
        M11_GameInputResult input_result;
        memset(&layout, 0, sizeof(layout));
        expect(dm2_v1_boot_startup_menu_pointer_layout(
                   (DM2_V1_BootProfile *)view.dm2BootProfile, &layout) &&
                   layout.valid && layout.new_game.w > 0 && layout.new_game.h > 0,
               "the Amiga GDAT retains the source New Game rectangle");
        {
            DM2_V1_StartupExecution execution;
            DM2_V1_StartupHostActionReceipt action_receipt;
            memset(&execution, 0, sizeof(execution));
            memset(&action_receipt, 0, sizeof(action_receipt));
            expect(dm2_v1_boot_startup_execute_original_pointer_from_runtime_state(
                       (const DM2_V1_BootProfile *)view.dm2BootProfile,
                       view.dm2State.startup_menu_active,
                       view.dm2State.startup_save_root,
                       view.dm2State.startup_resume_available,
                       view.dm2State.startup_slot_mask,
                       view.dm2State.startup_menu_selected_row,
                       layout.new_game.x + layout.new_game.w / 2,
                       layout.new_game.y + layout.new_game.h / 2,
                       NULL, NULL, &execution, &action_receipt) &&
                       action_receipt.host_menu_route.valid,
                   "the Amiga New Game rectangle resolves the original 0xD7 event");
        }
        input_result = M11_GameView_HandlePointer(
            &view, layout.new_game.x + layout.new_game.w / 2,
            layout.new_game.y + layout.new_game.h / 2, 1);
        expect(input_result == M11_GAME_INPUT_REDRAW &&
                   !view.dm2State.startup_menu_active &&
                   view.dm2State.level_loaded &&
                   view.world.party.championCount > 0 &&
                   view.dm2State.leader_hand_object == 0xffffu,
                "Amiga title New Game hands off to the source runtime without a synthetic party");
        dm2_v1_test_report_shop_stock_census(
            (const DM2_V1_BootProfile *)view.dm2BootProfile, "Amiga");
        {
            const DM2_V1_BootProfile *profile =
                (const DM2_V1_BootProfile *)view.dm2BootProfile;
            const DM2_V1_AssetLoader *loader =
                dm2_v1_boot_asset_loader(profile);
            DM2_V1_RuntimeGraphicsSetSceneReceipt scene;
            DM2_V1_ViewportM11FrameReceipt frame;
            DM2_V1_InterfacePalette expected;
            uint8_t actual[256][3];
            uint8_t actual_rgb8[256][3];
            const uint8_t *source;
            size_t source_size = 0u;
            int palette_ready;
            memset(&scene, 0, sizeof(scene));
            memset(&frame, 0, sizeof(frame));
            memset(&expected, 0, sizeof(expected));
            memset(actual, 0, sizeof(actual));
            memset(actual_rgb8, 0, sizeof(actual_rgb8));
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer,
                              M11_FB_WIDTH, M11_FB_HEIGHT);
            palette_ready = loader &&
                dm2_v1_runtime_graphicsset_scene_receipt(&scene) &&
                scene.ready && scene.map_graphics_style >= 0 &&
                scene.map_graphics_style <= 5 &&
                dm2_v1_runtime_last_m11_frame_receipt(&frame) &&
                frame.valid && frame.c_light_receipt_hash != 0u &&
                frame.c_light_level <= 5u;
            source = palette_ready ? dm2_v1_asset_load_typed_sized(
                loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                scene.map_graphics_style, DM2_GDAT_ENTRY_TYPE_PAL_IRGB,
                DM2_GDAT_GFXSET_FLOOR, &source_size) : NULL;
            palette_ready = palette_ready && source &&
                source_size == 6u * 16u * 4u &&
                dm2_v1_asset_load_physical_lighting_palette(
                    loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                    scene.map_graphics_style, DM2_GDAT_GFXSET_FLOOR,
                    (int)frame.c_light_level, &expected) &&
                expected.hash != 0u;
            for (int color = 0; palette_ready && color < 16; ++color) {
                const uint8_t *row = source +
                    (size_t)frame.c_light_level * 16u * 4u +
                    (size_t)color * 4u;
                for (int channel = 0; channel < 3; ++channel) {
                    if (expected.rgb6[color][channel] !=
                        (uint8_t)(row[channel + 1] >> 2u))
                        palette_ready = 0;
                }
            }
            palette_ready = palette_ready &&
                M11_Render_CopyIndexedPaletteRgb6(actual) == 1 &&
                memcmp(actual, expected.rgb6, 16u * 3u) == 0;
            expect(palette_ready,
                  "Amiga M11 presents the active authentic GRAPHICSSET light palette");
            {
                const char *capture_path =
                    getenv("FIRESTAFF_DM2_AMIGA_CAPTURE_PPM");
                if (capture_path && capture_path[0]) {
                    expect(M11_Render_CopyIndexedPaletteRgb8(actual_rgb8) == 1 &&
                               write_indexed_frame_ppm(
                                   capture_path, framebuffer, actual_rgb8),
                           "optional Amiga runtime frame capture is written");
                }
            }
        }
        {
            M11_GameInputResult inventory_result = M11_GameView_HandleInput(
                &view, M12_MENU_INPUT_INVENTORY_TOGGLE);
            expect(inventory_result ==
                   M11_GAME_INPUT_REDRAW && view.inventoryPanelActive == 1,
               "Amiga opens the authenticated CHARSHEET inventory frame");
        }
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        expect(nonzero_pixels(framebuffer, sizeof(framebuffer)) != 0u,
               "Amiga inventory draw consumes original 16-colour CHARSHEET pixels");
        expect(M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) ==
                   M11_GAME_INPUT_REDRAW && !view.inventoryPanelActive,
               "Amiga closes inventory through the source panel boundary");
    }
    expect(dm2_v1_test_action_hand_pointer_real_media(&view, "Amiga"),
           "Amiga RAW4 hand-zone clicks route every actionable source action");
    expect(dm2_v1_test_spx_v4_command_pointer_real_media(&view, "Amiga"),
           "Amiga SPX v4 command-slot and quit rectangles route through M11");
    M11_GameView_Shutdown(&view);

    /* Amiga's native start-menu Quit does not return immediately.  SKProject
     * returns from SKULL.EXP into AUTOEXEC's ENDA animation, then the host
     * may return to M12 only after that original stream completes.  Reboot
     * the authenticated media so this route starts from the same source
     * title/menu state as a real launch. */
    M11_GameView_Init(&view);
    expect(M11_GameView_Start(&view, &spec) == 1,
           "the authenticated Amiga media can start again for the Quit route");
    for (step = 0; step < 10000 && view.dm2FmtownsSwooshActive; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    for (step = 0; step < 20000 && !view.dm2FmtownsTitleFinished; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsTitleFinished && view.dm2State.startup_menu_active,
           "the original Amiga title reaches its native menu before Quit");
    {
        DM2_V1_StartupMenuAuxPointerLayout aux_layout;
        M11_GameInputResult input_result;
        int quit_x;
        int quit_y;
        memset(&aux_layout, 0, sizeof(aux_layout));
        expect(dm2_v1_boot_startup_menu_aux_pointer_layout(
                   (DM2_V1_BootProfile *)view.dm2BootProfile, &aux_layout) &&
                   aux_layout.valid && aux_layout.quit_game.w > 0 &&
                   aux_layout.quit_game.h > 0,
               "the authenticated Amiga menu exposes its original Quit rectangle");
        quit_x = aux_layout.quit_game.x + aux_layout.quit_game.w / 2;
        quit_y = aux_layout.quit_game.y + aux_layout.quit_game.h / 2;
        input_result = M11_GameView_HandlePointerButton(
            &view, quit_x, quit_y, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (!(input_result == M11_GAME_INPUT_REDRAW &&
              view.dm2FmtownsEndActive && view.dm2FmtownsTitleBound &&
              view.dm2FmtownsTitleFrameReceipt.valid &&
              view.dm2FmtownsTitleFrameReceipt.requested_frame == 0u &&
              view.dm2FmtownsFrameCount == 442u)) {
            fprintf(stderr,
                    "Amiga Quit receipt: input=%d rect=%d,%d %dx%d "
                    "startup=%d end=%d title=%d frame=%u valid=%d count=%u\n",
                    (int)input_result, aux_layout.quit_game.x,
                    aux_layout.quit_game.y, aux_layout.quit_game.w,
                    aux_layout.quit_game.h, view.dm2State.startup_menu_active,
                    view.dm2FmtownsEndActive, view.dm2FmtownsTitleBound,
                    view.dm2FmtownsTitleFrameReceipt.requested_frame,
                    view.dm2FmtownsTitleFrameReceipt.valid,
                    view.dm2FmtownsFrameCount);
        }
        expect(input_result == M11_GAME_INPUT_REDRAW &&
                   view.dm2FmtownsEndActive && view.dm2FmtownsTitleBound &&
                   view.dm2FmtownsTitleFrameReceipt.valid &&
                   view.dm2FmtownsTitleFrameReceipt.requested_frame == 0u &&
                   view.dm2FmtownsFrameCount == 442u,
               "Amiga Quit follows SKULL with AUTOEXEC's original 442-frame ENDA stream");
    }
    for (step = 0; step < 20000 && !view.dm2FmtownsEndComplete; ++step) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    expect(view.dm2FmtownsEndComplete && !view.dm2FmtownsEndActive &&
               !view.dm2FmtownsTitleBound && view.dm2State.startup_menu_active,
           "the Amiga Quit route completes ENDA before returning to the launcher");
    expect(M11_GameView_AdvanceIdleTick(&view) ==
               M11_GAME_INPUT_RETURN_TO_MENU,
           "Amiga returns to the launcher only after its original ENDA completes");
    M11_GameView_Shutdown(&view);
    if (failures) return 1;
    puts("PASS: DM2 Amiga M11 title, New Game, and Quit use authenticated source media");
    return 0;
}
