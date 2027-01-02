#include "m11_game_view.h"
#include "m11_qol_runtime.h"
#include "config_m12.h"
#include "render_sdl_m11.h"
#include "csb_v2_filter_config_pc34.h"
#include "csb_v2_texture_upscale_pc34.h"
#include "csb_v2_presentation_mode_pc34.h"
#include "dm1_v2_presentation_mode_pc34.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
#include <unistd.h>
#endif

static void set_test_home(void) {
#if defined(_WIN32)
    (void)_putenv("APPDATA=.firestaff-runtime-graphics-popup-test");
#else
    /* Keep test fixtures within CTest's working tree.  Firestaff must not
     * depend on /tmp: it is often a small tmpfs and is not a suitable home
     * for either real-game media or build verification artefacts. */
    char path[] = ".firestaff-runtime-graphics-popup-XXXXXX";
    char* home = mkdtemp(path);
    (void)home;
    assert(home != NULL);
    assert(setenv("HOME", home, 1) == 0);
    unsetenv("XDG_CONFIG_HOME");
    unsetenv("XDG_DATA_HOME");
#endif
}

int main(void) {
    M11_GameViewState state;
    M12_Config config;
    unsigned char framebuffer[320 * 200];
    M11_GameInputResult result;
    (void)result;
    size_t i;
    int nonzero = 0;
    (void)nonzero;
    int savedScanlineStrength;
    (void)savedScanlineStrength;
    int savedPhosphor;
    (void)savedPhosphor;

    set_test_home();
    M12_Config_SetDefaults(&config);
    config.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    config.scaleModeIndex = M11_SCALE_FIT;
    assert(M12_Config_Save(&config) == 1);
    M11_GameView_Init(&state);
    state.active = 1;
    state.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    state.world.party.championCount = CHAMPION_MAX_PARTY;
    for (int slot = 0; slot < CHAMPION_MAX_PARTY; ++slot) {
        state.world.party.champions[slot].present = 1;
        state.world.party.champions[slot].hp.current = 100;
        state.world.party.champions[slot].hp.maximum = 100;
    }
    dm1_v2_presentation_mode_set_modern_pack_available(1);

    result = M11_GameView_HandleInput(&state,
                                      M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 1);
    assert(state.graphicsPopupSelectedRow == 0);

    /* All advertised presentation modes must be reachable in the live F10
     * menu, with the game-specific renderer allowed to report a fallback. */
    for (int expected = M12_PRESENTATION_V20_FILTERED;
         expected <= M12_PRESENTATION_V22_MODERN; ++expected) {
        result = M11_GameView_HandleInput(
            &state, M12_MENU_INPUT_VALUE_RIGHT);
        assert(result == M11_GAME_INPUT_REDRAW);
        assert(state.presentationMode == expected);
        assert(M12_Config_Load(&config, NULL) == 1);
        assert(config.graphicsIndex == expected);
    }
    result = M11_GameView_HandleInput(
        &state, M12_MENU_INPUT_VALUE_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.presentationMode == M12_PRESENTATION_V1_ORIGINAL);

    /* Without the Modern pack the choice goes round after Upscaled. In play
     * the arrow keys arrive as turns, and Left goes the other way. */
    dm1_v2_presentation_mode_set_modern_pack_available(0);
    for (int step = 1; step <= 3; ++step) {
        result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_TURN_RIGHT);
        assert(result == M11_GAME_INPUT_REDRAW);
        assert(state.presentationMode == step % 3);
    }
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_TURN_LEFT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.presentationMode == M12_PRESENTATION_V21_UPSCALED);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_TURN_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.presentationMode == M12_PRESENTATION_V1_ORIGINAL);
    dm1_v2_presentation_mode_set_modern_pack_available(1);

    /* Every visible F10 control has a mouse path.  Exercise the tabs, a
     * value row and the close button through the same source-space pointer
     * dispatcher used by the SDL frontend. */
    result = M11_GameView_HandlePointerButton(&state, 220, 34,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 1);
    result = M11_GameView_HandlePointerButton(&state, 220, 58,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupSelectedRow == 1);
    /* Mouse controls are bidirectional: clicking the selected value with
     * Button II is the pointer equivalent of the keyboard LEFT key. */
    /* DISPLAY is the first named 44px tab in the readable F10 layout. */
    result = M11_GameView_HandlePointerButton(&state, 150, 34,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 0);
    result = M11_GameView_HandlePointerButton(&state, 220, 58,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupSelectedRow == 1);
    result = M11_GameView_HandlePointerButton(&state, 220, 58,
                                               DM1_V1_MOUSE_MASK_RIGHT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.scaleModeIndex == M11_SCALE_4X);
    /* Keep the remainder of this long regression on its documented FIT
     * baseline; the assertion above has already proved the pointer route. */
    config.scaleModeIndex = M11_SCALE_FIT;
    assert(M12_Config_Save(&config) == 1);
    result = M11_GameView_HandlePointerButton(&state, 306, 14,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 0);

    result = M11_GameView_HandleInput(&state,
                                      M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 1);
    assert(state.graphicsPopupPage == 0);
    assert(state.graphicsPopupSelectedRow == 0);

    /* The modal backdrop consumes pointer input before world/HUD hit tests. */
    state.world.party.mapX = 7;
    state.world.party.mapY = 9;
    state.world.party.direction = 1;
    result = M11_GameView_HandlePointerButton(&state, 2, 2,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 1);
    assert(state.world.party.mapX == 7);
    assert(state.world.party.mapY == 9);
    assert(state.world.party.direction == 1);

    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.presentationMode == M12_PRESENTATION_V20_FILTERED);

    /* Close the F10 modal and exercise the V2 HUD that is actually drawn
     * after the live mode change. Champion four's portrait is deliberately
     * outside the old V1 C007..C010 geometry. */
    result = M11_GameView_HandleInput(&state,
                                      M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 0);
    result = M11_GameView_HandlePointerButton(
        &state, 12 + 3 * 77 + 24, 14, DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.inventoryPanelActive == 1);
    /* DM1 keeps the selected leader (CLIKCHAM.C G0411) distinct from the
     * champion whose panel is open (PANEL.C G0423).  The visible V2 HUD
     * click must therefore select champion four through the latter without
     * spuriously changing the former. */
    assert(state.dm1InventoryChampionOrdinal == 4);
    assert(state.world.party.activeChampionIndex == 0);
    state.inventoryPanelActive = 0;
    result = M11_GameView_HandleInput(&state,
                                      M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 1);

    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupSelectedRow == 1);

    /* Live changes are serialized through the M12 config owner. */
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.graphicsIndex == M12_PRESENTATION_V20_FILTERED);
    assert(config.scaleModeIndex == M11_SCALE_STRETCH);

    /* FPS is a presentation diagnostic: it is persisted and sampled from
     * actual host presents without touching game/source tick ownership. */
    for (int i = 0; i < 5; ++i) {
        result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
        assert(result == M11_GAME_INPUT_REDRAW);
    }
    assert(state.graphicsPopupSelectedRow == 6);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.fpsOverlayEnabled == 1);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.showFpsOverlay == 1);
    M11_GameView_RecordPresentedFrame(&state, 1000U);
    M11_GameView_RecordPresentedFrame(&state, 1500U);
    assert(state.fpsOverlayValue == 2U);
    memset(framebuffer, 0x5a, sizeof(framebuffer));
    M11_GameView_DrawFpsOverlay(&state, framebuffer, 320, 200);
    assert(framebuffer[4 * 320 + 4] != 0x5a);

    /* Tab is already the shared runtime CYCLE_CHAMPION token; while the
     * graphics panel owns input it advances to the advanced filter page
     * instead of reaching the game. */
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 1);
    /* Filters update their persisted/live renderer configuration while the
     * panel remains modal. */
    savedScanlineStrength = config.dm1V2CrtScanlineStrength;
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.dm1V2CrtScanlinesEnabled == 1);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.dm1V2CrtScanlineStrength ==
           (savedScanlineStrength + 1) % 101);

    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 2);
    savedPhosphor = config.dm1V2PhosphorPersistenceEnabled;
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.dm1V2PhosphorPersistenceEnabled != savedPhosphor);

    /* The CHEATS page is still available between enhancement and the base
     * presentation controls. */
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 3);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 0);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.presentationMode == M12_PRESENTATION_V21_UPSCALED);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    savedScanlineStrength = config.dm1V2CrtScanlinesEnabled;
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.dm1V2CrtScanlinesEnabled == savedScanlineStrength);

    /* The compact panel lives at the right edge and must not dim or obscure
     * the live dungeon viewport while the user adjusts a setting. */
    memset(framebuffer, 0x5a, sizeof(framebuffer));
    M11_GameView_DrawGraphicsPopup(&state, framebuffer, 320, 200);
    assert(framebuffer[90 * 320 + 20] == 0x5a);
    assert(framebuffer[20 * 320 + 180] != 0x5a);
    for (i = 0; i < sizeof(framebuffer); ++i) {
        if (framebuffer[i] != 0) {
            nonzero = 1;
            break;
        }
    }
    assert(nonzero == 1);

    result = M11_GameView_HandlePointerButton(&state, 300, 20,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 0);

    result = M11_GameView_HandleInput(&state,
                                      M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 1);

    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 0);

    /* An unrelated art pack must not expose CSB's V2.2 selector without a
     * finished CSB-owned material set. */
    config.graphicsIndex = M12_PRESENTATION_V21_UPSCALED;
    /* A legacy global flag or another game's art pack cannot satisfy the
     * CSB-owned material gate. */
    config.v22_modern_assets_installed = 1;
    snprintf(config.artpackPath, sizeof(config.artpackPath),
             "%s", "/tmp/other-game.fsart");
    assert(M12_Config_Save(&config) == 1);
    state.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    state.presentationMode = M12_PRESENTATION_V21_UPSCALED;
    result = M11_GameView_HandleInput(&state,
                                      M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 1);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.presentationMode == M12_PRESENTATION_V1_ORIGINAL);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 0);

    /* V2.2 art activation stays independently gated by real CSB materials. */

    /* CSB owns a separate V2 filter contract. The in-game F10 panel must
     * persist and apply CSB's filter settings, not mutate DM1's settings
     * while claiming that it changed the active CSB renderer. */
    config.dm1V2CrtScanlinesEnabled = 0;
    config.dm1V2PaletteCorrectionEnabled = 0;
    config.dm1V2DitherCleanupEnabled = 0;
    config.csbV2CrtScanlinesEnabled = 0;
    config.csbV2CrtScanlineStrength = 35;
    config.csbV2PaletteCorrectionEnabled = 0;
    config.csbV2DitherCleanupEnabled = 0;
    config.csbV2ScalePercent = 200;
    config.csbV2BilinearEnabled = 0;
    assert(M12_Config_Save(&config) == 1);
    state.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    state.presentationMode = M12_PRESENTATION_V21_UPSCALED;
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 1);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.csbV2CrtScanlinesEnabled == 1);
    assert(config.dm1V2CrtScanlinesEnabled == 0);
    assert(csb_v2_filter_config_get()->crtScanlinesEnabled == 1);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.csbV2CrtScanlineStrength == 36);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.csbV2PaletteCorrectionEnabled == 1);
    assert(csb_v2_filter_config_get()->paletteCorrectionEnabled == 1);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.csbV2DitherCleanupEnabled == 1);
    assert(csb_v2_filter_config_get()->ditherCleanupEnabled == 1);
    /* The remaining CSB-only rows are real V2.1 presentation controls.
     * They must update the independent CSB EPX runtime, not merely persist
     * decoration in M12's config. */
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.csbV2ScalePercent == 400);
    assert(csb_v2_upscale_get_scale() == 4);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.csbV2BilinearEnabled == 1);
    assert(csb_v2_upscale_get_bilinear() == 1);

    /* The fourth F10 page is backed by the same real cheat settings exposed
     * by the launcher. It must work in the live CSB slot without affecting
     * DM1's slot, and speed must reach the live scheduler immediately. */
    config.gameCheatsEnabled[0] = 0;
    config.gameSpeed[0] = 1;
    config.gameCheatsEnabled[1] = 0;
    config.gameSpeed[1] = 1;
    config.gameSpeedMultiplier = 100;
    assert(M12_Config_Save(&config) == 1);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 2);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 3);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.gameCheatsEnabled[1] == 1);
    assert(config.gameCheatsEnabled[0] == 0);
    assert(M11_QolRuntime_GetSpeedMultiplier() == 100);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.gameGodMode[1] == 1);
    for (int cheat_row = 0; cheat_row < 3; ++cheat_row) {
        result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
        assert(result == M11_GAME_INPUT_REDRAW);
    }
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.gameSpeed[1] == 2);
    assert(config.gameSpeedMultiplier == 150);
    assert(M11_QolRuntime_GetSpeedMultiplier() == 150);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupActive == 0);

    /* Every non-DM1 runtime source owns the same modal F10 contract.  Keep
     * this as a source-kind matrix so a new game cannot accidentally inherit
     * the popup only through the DM1 built-in catalog path.  The clicks use
     * the real popup coordinates and therefore cover the mouse path too. */
    {
        static const M11_GameSourceKind otherSources[] = {
            M11_GAME_SOURCE_CSB_BOOT,
            M11_GAME_SOURCE_DM2_BOOT,
            M11_GAME_SOURCE_THERON_TRACK02,
            M11_GAME_SOURCE_NEXUS_DGN
        };
        static const int otherSlots[] = { 1, 2, 4, 3 };
        size_t sourceIndex;
        config.gameCheatsEnabled[1] = 0;
        config.gameCheatsEnabled[2] = 0;
        config.gameCheatsEnabled[3] = 0;
        config.gameCheatsEnabled[4] = 0;
        config.gameSpeed[1] = 1;
        config.gameSpeed[2] = 1;
        config.gameSpeed[3] = 1;
        config.gameSpeed[4] = 1;
        assert(M12_Config_Save(&config) == 1);
        for (sourceIndex = 0;
             sourceIndex < sizeof(otherSources) / sizeof(otherSources[0]);
             ++sourceIndex) {
            int slot = otherSlots[sourceIndex];
            state.sourceKind = otherSources[sourceIndex];
            state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
            state.graphicsPopupActive = 0;
            state.graphicsPopupPage = 0;
            state.graphicsPopupSelectedRow = 0;

            result = M11_GameView_HandleInput(
                &state, M12_MENU_INPUT_GRAPHICS_POPUP);
            assert(result == M11_GAME_INPUT_REDRAW);
            assert(state.graphicsPopupActive == 1);
            result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
            assert(result == M11_GAME_INPUT_REDRAW);
            assert(state.presentationMode == M12_PRESENTATION_V20_FILTERED);

            /* Click CHEATS, then its master toggle and SPEED row. */
            result = M11_GameView_HandlePointerButton(
                &state, 286, 31, DM1_V1_MOUSE_MASK_LEFT_PC34);
            assert(result == M11_GAME_INPUT_REDRAW);
            assert(state.graphicsPopupPage == 3);
            result = M11_GameView_HandlePointerButton(
                &state, 180, 48, DM1_V1_MOUSE_MASK_LEFT_PC34);
            assert(result == M11_GAME_INPUT_REDRAW);
            assert(M12_Config_Load(&config, NULL) == 1);
            assert(config.gameCheatsEnabled[slot] == 1);
            result = M11_GameView_HandlePointerButton(
                &state, 180, 88, DM1_V1_MOUSE_MASK_LEFT_PC34);
            assert(result == M11_GAME_INPUT_REDRAW);
            result = M11_GameView_HandlePointerButton(
                &state, 180, 88, DM1_V1_MOUSE_MASK_LEFT_PC34);
            assert(result == M11_GAME_INPUT_REDRAW);
            assert(M12_Config_Load(&config, NULL) == 1);
            assert(config.gameSpeed[slot] == 2);
            assert(M11_QolRuntime_GetSpeedMultiplier() == 150);
            result = M11_GameView_HandlePointerButton(
                &state, 300, 20, DM1_V1_MOUSE_MASK_LEFT_PC34);
            assert(result == M11_GAME_INPUT_REDRAW);
            assert(state.graphicsPopupActive == 0);
        }
    }

    /* Source-specific filter ownership: Theron must use its own admitted
     * settings bridge, while DM2/Nexus must not silently mutate DM1 values
     * through a generic host filter path. */
    config.dm1V2CrtScanlinesEnabled = 0;
    config.theronV2CrtScanlinesEnabled = 0;
    config.theronV2ScalePercent = 200;
    assert(M12_Config_Save(&config) == 1);
    state.sourceKind = M11_GAME_SOURCE_THERON_TRACK02;
    state.presentationMode = M12_PRESENTATION_V20_FILTERED;
    state.graphicsPopupActive = 0;
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 1);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.theronV2CrtScanlinesEnabled == 1);
    assert(config.dm1V2CrtScanlinesEnabled == 0);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_RIGHT);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.theronV2ScalePercent == 400);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK);
    assert(result == M11_GAME_INPUT_REDRAW);

    config.dm1V2CrtScanlinesEnabled = 0;
    state.sourceKind = M11_GAME_SOURCE_DM2_BOOT;
    state.presentationMode = M12_PRESENTATION_V20_FILTERED;
    state.graphicsPopupActive = 0;
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_CYCLE_CHAMPION);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(state.graphicsPopupPage == 1);
    result = M11_GameView_HandlePointerButton(&state, 180, 48,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
    assert(result == M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&config, NULL) == 1);
    assert(config.dm1V2CrtScanlinesEnabled == 0);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK);
    assert(result == M11_GAME_INPUT_REDRAW);

    /* The native owner is opaque here. Opening and closing the host popup
     * only tests its presence and must leave the guest owner untouched. */
    state.sourceKind = M11_GAME_SOURCE_THERON_TRACK02;
    state.theronNativeFrontend = &state;
    state.graphicsPopupActive = 0;
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_GRAPHICS_POPUP);
    assert(result == M11_GAME_INPUT_REDRAW && state.graphicsPopupActive);
    result = M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK);
    assert(result == M11_GAME_INPUT_REDRAW && !state.graphicsPopupActive);
    state.theronNativeFrontend = NULL;

    /* DM1 Modern keeps its dungeon behind the panel: the page is set aside
     * before the panel covers it, once for each drawing. */
    {
        int box[4] = {0}, dimmed = 1;
        const unsigned char *behind;
        state.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
        snprintf(state.sourceId, sizeof(state.sourceId), "dm1");
        state.presentationMode = M12_PRESENTATION_V22_MODERN;
        state.graphicsPopupActive = 1;
        memset(framebuffer, 7, sizeof(framebuffer));
        M11_GameView_DrawGraphicsPopup(&state, framebuffer, 320, 200);
        M11_GameView_DrawGraphicsPopup(&state, framebuffer, 320, 200);
        behind = M11_GameView_PageBehindBox(&state, box, &dimmed);
        assert(behind && !dimmed && box[0] > 0 && box[2] > 0 && box[3] > 0);
        for (i = 0; i < sizeof(framebuffer); ++i) {
            const int x = (int)(i % 320), y = (int)(i / 320);
            assert(behind[i] == 7);
            /* Nothing of the panel stands outside its frame, "X" included. */
            if (x < box[0] || x >= box[0] + box[2] ||
                y < box[1] || y >= box[1] + box[3]) assert(framebuffer[i] == 7);
        }
        state.resting = 1;
        assert(!M11_GameView_PageBehindBox(&state, box, &dimmed));
        state.resting = 0;
        state.graphicsPopupActive = 0;
        assert(!M11_GameView_PageBehindBox(&state, box, &dimmed));
        (void)behind;
    }

    puts("m11 runtime graphics popup: ok");
    return 0;
}
