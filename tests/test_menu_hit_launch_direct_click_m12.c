#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "menu_hit_m12.h"
#include "menu_startup_m12.h"
#include "config_m12.h"
#include "fs_portable_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if defined(_WIN32)
#include <direct.h>
#include <process.h>
static int test_mkdir(const char* path) { return _mkdir(path) == 0; }
static int test_setenv(const char* name, const char* value) {
    return _putenv_s(name, value ? value : "") == 0;
}
static char* test_mkdtemp(char* templ) {
    char* marker = strstr(templ, "XXXXXX");
    int i;
    if (!marker) return NULL;
    for (i = 0; i < 1000; ++i) {
        snprintf(marker, 7, "%06ld", ((long)_getpid() + i) % 1000000L);
        if (_mkdir(templ) == 0) return templ;
    }
    return NULL;
}
#else
#include <unistd.h>
static int test_mkdir(const char* path) { return mkdir(path, 0777) == 0; }
static int test_setenv(const char* name, const char* value) {
    return value ? setenv(name, value, 1) == 0 : unsetenv(name) == 0;
}
static char* test_mkdtemp(char* templ) { return mkdtemp(templ); }
#endif

static int test_file_exists(const char* path) {
    struct stat st;
    return path && stat(path, &st) == 0;
}

static void force_dm1_available(M12_StartupMenuState* state) {
    state->entries[0].title = "DUNGEON MASTER";
    state->entries[0].gameId = "dm1";
    state->entries[0].kind = M12_MENU_ENTRY_GAME;
    state->entries[0].sourceKind = M12_MENU_SOURCE_BUILTIN_CATALOG;
    state->entries[0].available = 1;
    state->assetStatus.dm1Available = 1;
    state->assetStatus.versions[0][0].gameId = "dm1";
    state->assetStatus.versions[0][0].versionId = "pc34-en";
    state->assetStatus.versions[0][0].label = "PC 3.4 English";
    state->assetStatus.versions[0][0].shortLabel = "PC 3.4 EN";
    state->assetStatus.versions[0][0].matched = 1;
    state->gameOptions[0].versionIndex = 0;
    state->settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    state->settings.rendererBackendIndex = M12_RENDERER_BACKEND_SOFTWARE;
}

static int expect(int cond, const char* msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        return 0;
    }
    return 1;
}

int main(void) {
    M12_StartupMenuState state;
    M12_MouseHit hit;
    M12_Config config;
    int changed;
    char homeTemplate[] = ".firestaff-m12-hit-home-XXXXXX";
    char* homeDir = test_mkdtemp(homeTemplate);
    char configPath[512];
    char homePhysicalDir[512];
    char manualDir[512];
    char manualPhysicalDir[512];
    const int gridLeft = 42 + 390 + 44;
    const int cardW = (1920 - gridLeft - 48 - 18 * 3) / 4;
    const int cardH = ((1080 - 130) - 40 - 18) / 2;
    const int dm1CardCenterX = gridLeft + cardW / 2;
    const int cardCenterY = 40 + cardH / 2;
    const int launchCenterX = 960;
    const int launchCenterY = 190 + 780 - 54 - 24 + 27;
    const int platformCardCenterX = 160 + 250;
    const int presentationCardCenterY = 280 + 125;
    const int originalCardCenterX = 210 + 240;
    const int modernCardCenterX = 210 + 480 + 24 + 240;
    const int customCardCenterX = 210 + 2 * (480 + 24) + 240;
    const int settingsColumnW = (1920 - 2 * 96 - 2 * 36 - 24) / 2;
    const int settingsLeftColumnCycleX = 132 + settingsColumnW * 4 / 5;
    const int settingsRightColumnCycleX = 132 + settingsColumnW + 24 + settingsColumnW * 4 / 5;
    /* Graphics publishes twelve rows. Smooth Turn Pan is the final row in
     * the second six-row column. */
    const int settingsSmoothTurnPanCenterY = 260 + 36 + 5 * 70 + 25;
    const int settingsLanguageCenterY = 260 + 36 + 25;
    const int settingsDataDirCenterY = 260 + 36 + 1 * 70 + 25;
    const int settingsExportCenterY = 260 + 36 + 3 * 70 + 25;
    const int settingsImportCenterY = 260 + 36 + 4 * 70 + 25;
    const int gameTileX = 132;
    const int gameTileW = (1656 - 3 * 16) / 4;
    const int gameTileY = 190 + 220;

    if (!homeDir) {
        fprintf(stderr, "FAIL: temporary HOME creation failed\n");
        return 1;
    }
    if (!FSP_ResolvePhysicalPath(homePhysicalDir, sizeof(homePhysicalDir),
                                 homeDir)) {
        fprintf(stderr, "FAIL: temporary HOME path resolution failed\n");
        return 1;
    }
    snprintf(configPath, sizeof(configPath), "%s/startup-menu.toml", homeDir);
    if (!test_setenv("HOME", homeDir) ||
        !test_setenv("APPDATA", homePhysicalDir) ||
        !test_setenv("FIRESTAFF_CONFIG_PATH", configPath) ||
        !test_setenv("FIRESTAFF_DATA", NULL) ||
        !test_setenv("SDL_VIDEODRIVER", "dummy")) {
        fprintf(stderr, "FAIL: temporary HOME setup failed\n");
        return 1;
    }
    snprintf(manualDir, sizeof(manualDir), "%s/manual-data-root", homeDir);
    if (!test_mkdir(manualDir)) {
        fprintf(stderr, "FAIL: temporary manual data directory setup failed\n");
        return 1;
    }
    if (!FSP_ResolvePhysicalPath(manualPhysicalDir, sizeof(manualPhysicalDir),
                                 manualDir)) {
        fprintf(stderr, "FAIL: temporary manual data directory resolution failed\n");
        return 1;
    }

    M12_StartupMenu_InitWithDataDir(&state, "firestaff-test-no-assets", NULL);
    if (state.view == M12_MENU_VIEW_MESSAGE) {
        M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    }
    {
        int csbPlatforms[M12_ARCH_COUNT] = {0};
        int platformCount = M12_StartupMenu_GetPlatformCardArchitectures(
            "csb", csbPlatforms);
        if (!expect(platformCount == 3 &&
                    csbPlatforms[0] == M12_ARCH_FM_TOWNS &&
                    csbPlatforms[1] == M12_ARCH_AMIGA &&
                    csbPlatforms[2] == M12_ARCH_ATARI_ST,
                    "CSB platform cards contain only Towns, Amiga and Atari ST")) return 1;
        if (!expect(M12_StartupMenu_GetPlatformCardArchitectures("csb", NULL) ==
                        platformCount,
                    "renderer and hit testing can query the same CSB card count")) return 1;

        /* Every rendered CSB platform card must map to its matching pointer
         * index. PC3.4 compatibility catalog entries must not shift Atari or
         * Amiga hit targets. */
        state.view = M12_MENU_VIEW_GAME_OPTIONS;
        state.activatedIndex = 1;
        state.gameCardFlowStage = 0;
        for (int platformIndex = 0; platformIndex < platformCount;
             ++platformIndex) {
            int col = platformIndex % 3;
            int row = platformIndex / 3;
            hit = M12_ModernMenu_HitTest(
                &state, 160 + col * (500 + 24) + 250,
                280 + row * (250 + 24) + 125);
            if (!expect(hit.kind == M12_HIT_GAMEOPT_ROW &&
                        hit.index == platformIndex,
                        "CSB rendered platform card and mouse hit index disagree")) return 1;
        }
        state.view = M12_MENU_VIEW_MAIN;
        state.activatedIndex = 0;
        state.gameCardFlowStage = 0;
    }
    force_dm1_available(&state);

    state.quickResumeAvailable = 1;
    hit = M12_ModernMenu_HitTest(&state,
                                 42 + 24 + (390 - 48) / 2,
                                 40 + (1080 - 132) - 184 + 29);
    if (!expect(hit.kind == M12_HIT_QUICK_RESUME,
                "visible Continue rail control should have a dedicated hit target")) return 1;
    state.quickResumeAvailable = 0;
    {
        int cardIndex;
        for (cardIndex = 0; cardIndex < 7; ++cardIndex) {
            int cardX = gridLeft + (cardIndex % 4) * (cardW + 18) + cardW / 2;
            int cardY = 40 + (cardIndex / 4) * (cardH + 18) + cardH / 2;
            hit = M12_ModernMenu_HitTest(&state, cardX, cardY);
            if (!expect(hit.kind == M12_HIT_MAIN_CARD && hit.index == cardIndex,
                        "each visible game and CSB tool card should have a matching hit target")) return 1;
        }
    }

    changed = M12_ModernMenu_HandlePointer(&state, dm1CardCenterX, cardCenterY, 0, NULL);
    if (!expect(changed == 0 || state.selectedIndex == 0, "DM1 hover should keep/select DM1 card")) return 1;

    changed = M12_ModernMenu_HandlePointer(&state, dm1CardCenterX, cardCenterY, 1, NULL);
    if (!expect(changed == 1, "DM1 card direct click should change menu state")) return 1;
    if (!expect(state.view == M12_MENU_VIEW_GAME_OPTIONS, "DM1 card direct click should enter game options")) return 1;
    if (!expect(state.activatedIndex == 0, "DM1 direct click should activate DM1")) return 1;
    hit = M12_ModernMenu_HitTest(&state,
                                 160 + 2 * (500 + 24) + 250,
                                 280 + 250 + 24 + 125);
    if (!expect(hit.kind == M12_HIT_NONE,
                "empty platform-picker cells must not be clickable")) return 1;

    /* The public launch path is cards all the way through: game cover,
     * scanner-verified platform, then Original/Modern/Custom. */
    hit = M12_ModernMenu_HitTest(&state, platformCardCenterX, presentationCardCenterY);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_ROW && hit.index == 0,
                "first rendered platform card should be clickable")) return 1;
    state.gameCardSelected = 1;
    changed = M12_ModernMenu_HandlePointer(&state, platformCardCenterX,
                                           presentationCardCenterY, 0, NULL);
    if (!expect(changed == 1 && state.gameCardSelected == 0,
                "platform-card hover should move the visible card selection")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, platformCardCenterX,
                                           presentationCardCenterY, 1, NULL);
    if (!expect(changed == 1 && state.gameCardFlowStage == 1 &&
                state.launchRequested == 0,
                "verified platform card should open presentation cards without launching")) return 1;
    hit = M12_ModernMenu_HitTest(&state, originalCardCenterX, presentationCardCenterY);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_ROW && hit.index == 0,
                "Original presentation card should be clickable")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, originalCardCenterX,
                                           presentationCardCenterY, 1, NULL);
    if (!expect(changed == 1 && state.launchRequested == 1 &&
                state.view == M12_MENU_VIEW_MESSAGE,
                "Original card should launch with the preservation preset")) return 1;
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_BACK);
    if (!expect(state.view == M12_MENU_VIEW_MAIN,
                "Original ready message should return through detailed options")) return 1;

    /* Re-enter and use the Modern card.  This keeps pointer input on the
     * same route as keyboard navigation, rather than bypassing launch gates. */
    changed = M12_ModernMenu_HandlePointer(&state, dm1CardCenterX, cardCenterY, 1, NULL);
    if (!expect(changed == 1 && state.gameCardFlowStage == 0,
                "DM1 card should re-enter the platform picker")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, platformCardCenterX,
                                           presentationCardCenterY, 1, NULL);
    if (!expect(changed == 1 && state.gameCardFlowStage == 1,
                "platform card should re-open presentation cards")) return 1;
    hit = M12_ModernMenu_HitTest(&state, modernCardCenterX, presentationCardCenterY);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_ROW && hit.index == 1,
                "Modern presentation card should be clickable")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, modernCardCenterX,
                                           presentationCardCenterY, 1, NULL);
    if (!expect(changed == 1 && state.launchRequested == 1 &&
                state.gameOptions[0].presentationModeIndex == M12_PRESENTATION_V21_UPSCALED,
                "Modern card should launch with the V2.x preset")) return 1;
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_BACK);

    changed = M12_ModernMenu_HandlePointer(&state, dm1CardCenterX, cardCenterY, 1, NULL);
    if (!expect(changed == 1 && state.gameCardFlowStage == 0,
                "DM1 card should support another card-selection pass")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, platformCardCenterX,
                                           presentationCardCenterY, 1, NULL);
    hit = M12_ModernMenu_HitTest(&state, customCardCenterX, presentationCardCenterY);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_ROW && hit.index == 2,
                "Custom presentation card should be clickable")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, customCardCenterX,
                                           presentationCardCenterY, 1, NULL);
    if (!expect(changed == 1 && state.gameCardFlowStage == 2 &&
                state.launchRequested == 0,
                "Custom card should open detailed options without launching")) return 1;

    /* The rendered game-options grid has independent tiles. Patch remains a
     * visible, disabled row until an original-edition patch set has verified
     * semantics; Language remains an active independent control. */
    hit = M12_ModernMenu_HitTest(&state, gameTileX + 2 * (gameTileW + 16) + gameTileW / 2,
                                 gameTileY + 32);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_CYCLE &&
                hit.index == M12_GAME_OPT_ROW_PATCH,
                "Patch tile should map to the patch control")) return 1;
    state.gameOptions[0].usePatch = 0;
    changed = M12_ModernMenu_HandlePointer(
        &state, gameTileX + 2 * (gameTileW + 16) + gameTileW / 2,
        gameTileY + 32, 1, NULL);
    if (!expect(changed == 1 && state.gameOptions[0].usePatch == 0,
                "unavailable Patch tile must not claim a runtime change")) return 1;
    /* Simulate a legacy config containing use_patch=1. It must not leak into
     * a new launch receipt as if a patch had actually been applied. */
    state.gameOptions[0].usePatch = 1;
    hit = M12_ModernMenu_HitTest(&state, gameTileX + 3 * (gameTileW + 16) + gameTileW / 2,
                                 gameTileY + 32);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_CYCLE &&
                hit.index == M12_GAME_OPT_ROW_LANGUAGE,
                "Language tile should map to the language control")) return 1;
    hit = M12_ModernMenu_HitTest(&state, gameTileX + gameTileW / 2,
                                 gameTileY + 80 + 32);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_CYCLE &&
                hit.index == M12_GAME_OPT_ROW_CHEATS,
                "Cheats tile should map to the cheats control")) return 1;
    hit = M12_ModernMenu_HitTest(&state, gameTileX + gameTileW / 2,
                                 gameTileY + 160 + 32);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_CYCLE &&
                hit.index == M12_GAME_OPT_ROW_ASPECT,
                "Aspect tile should map to the aspect control")) return 1;

    hit = M12_ModernMenu_HitTest(&state, launchCenterX, launchCenterY);
    if (!expect(hit.kind == M12_HIT_GAMEOPT_LAUNCH, "visible centered V1 Launch button should hit launch action")) return 1;

    changed = M12_ModernMenu_HandlePointer(&state, launchCenterX, launchCenterY, 1, NULL);
    if (!expect(changed == 1, "Launch direct click should be applied")) return 1;
    if (!expect(state.launchRequested == 1, "Launch direct click should request launch")) return 1;
    if (!expect(state.view == M12_MENU_VIEW_MESSAGE, "Launch direct click should show ready-to-launch message")) return 1;
    {
        const M12_LaunchIntent intent = M12_StartupMenu_GetLaunchIntent(&state);
        if (!expect(intent.valid && intent.options.usePatch == 0,
                    "legacy Patch setting must not reach the launch intent")) return 1;
    }

    M12_StartupMenu_InitWithDataDir(&state, "/tmp/firestaff-test-no-assets", NULL);
    while (state.view == M12_MENU_VIEW_MESSAGE) {
        M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    }
    /* This part exercises the main-view geometry, independently of a saved
     * startup focus from the earlier card-preset checks. */
    state.view = M12_MENU_VIEW_MAIN;
    state.selectedIndex = 0;
    {
        const int settingsCenterX = gridLeft + 3 * (cardW + 18) + cardW / 2;
        const int settingsCenterY = 40 + cardH + 18 + cardH / 2;
        changed = M12_ModernMenu_HandlePointer(&state, settingsCenterX, settingsCenterY, 0, NULL);
        if (!expect(changed == 1 &&
                    state.selectedIndex == M12_StartupMenu_GetEntryCount() - 1,
                    "Firestaff hover should navigate to global settings card")) return 1;
        changed = M12_ModernMenu_HandlePointer(&state, settingsCenterX, settingsCenterY, 1, NULL);
        if (!expect(changed == 1 && state.view == M12_MENU_VIEW_SETTINGS, "Firestaff click should open settings view")) return 1;
    }

    /* AUTO stores the resolved system locale internally.  Opening the
     * language popup must still highlight the AUTO policy entry so a mouse
     * click does not accidentally convert it into an explicit locale. */
    state.settingsTabIndex = M12_SETTINGS_TAB_GAME;
    state.settingsSelectedIndex = M12_STARTUP_SETTINGS_ROW_LANGUAGE;
    state.languageExplicit = 0;
    changed = M12_ModernMenu_HandlePointer(&state, settingsLeftColumnCycleX,
                                           settingsLanguageCenterY, 1, NULL);
    if (!expect(changed == 1 && state.languagePopupOpen == 1,
                "Language settings click should open the popup")) return 1;
    if (!expect(state.languagePopupSelectedIndex ==
                    M12_StartupMenu_GetLanguageCount() - 1,
                "AUTO language popup should highlight AUTO")) return 1;
    hit = M12_ModernMenu_HitTest(&state, 900,
                                 settingsSmoothTurnPanCenterY);
    if (!expect(hit.kind == M12_HIT_NONE,
                "open language popup should keep settings behind it mouse-inert")) return 1;
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_BACK);

    state.settings.dm1V2SmoothTurnPanEnabled = 0;
    state.settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    state.settingsTabIndex = M12_SETTINGS_TAB_GRAPHICS;
    hit = M12_ModernMenu_HitTest(&state, settingsRightColumnCycleX,
                                 settingsSmoothTurnPanCenterY);
    if (!expect(hit.kind == M12_HIT_SETTINGS_CYCLE && hit.index == 14,
                "visible Smooth Turn Pan settings row should hit the V2 turn-pan toggle")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, settingsRightColumnCycleX,
                                           settingsSmoothTurnPanCenterY, 1, NULL);
    if (!expect(changed == 1 && state.settings.dm1V2SmoothTurnPanEnabled == 1,
                "Smooth Turn Pan click should toggle the V2 turn-pan setting on")) return 1;
    M12_StartupMenu_SaveConfig(&state);
    M12_Config_Load(&config, NULL);
    if (!expect(config.dm1V2SmoothTurnPanEnabled == 1,
                "Smooth Turn Pan click should persist through M12 config")) return 1;
    if (!expect(config.graphicsIndex == M12_PRESENTATION_V1_ORIGINAL,
                "Smooth Turn Pan persistence should preserve original graphics mode")) return 1;

    state.settingsTabIndex = M12_SETTINGS_TAB_GAME;
    hit = M12_ModernMenu_HitTest(&state, settingsLeftColumnCycleX, settingsDataDirCenterY);
    if (!expect(hit.kind == M12_HIT_SETTINGS_CYCLE && hit.index == 15,
                "visible Data Directory settings row should hit the browse action")) return 1;
    hit = M12_ModernMenu_HitTest(&state, settingsRightColumnCycleX, settingsExportCenterY);
    if (!expect(hit.kind == M12_HIT_SETTINGS_CYCLE && hit.index == 48,
                "visible Export Settings row should hit the save action")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, settingsRightColumnCycleX, settingsExportCenterY, 1, NULL);
    if (!expect(changed == 1 && state.view == M12_MENU_VIEW_MESSAGE,
                "Export Settings click should show a public result message")) return 1;
    if (!expect(test_file_exists(M12_Config_GetSaveExportPath()) == 1,
                "Export Settings click should create the default save manifest")) return 1;
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    state.view = M12_MENU_VIEW_SETTINGS;
    hit = M12_ModernMenu_HitTest(&state, settingsRightColumnCycleX, settingsImportCenterY);
    if (!expect(hit.kind == M12_HIT_SETTINGS_CYCLE && hit.index == 49,
                "visible Import Settings row should hit the load action")) return 1;
    changed = M12_ModernMenu_HandlePointer(&state, settingsRightColumnCycleX, settingsImportCenterY, 1, NULL);
    if (!expect(changed == 1 && state.view == M12_MENU_VIEW_MESSAGE,
                "Import Settings click should show a public result message")) return 1;
    if (!expect(strcmp(state.messageLine1,
                       M12_StartupMenu_TranslateForLocale(
                           state.settings.languageIndex,
                           "SAVE MANIFEST IMPORTED")) == 0,
                "Import Settings click should load the default save manifest")) return 1;
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    state.view = M12_MENU_VIEW_SETTINGS;
    if (!expect(M12_StartupMenu_SetDataDirectory(&state, manualDir) == 1,
                "manual data directory setter should accept an existing arbitrary folder")) return 1;
    if (!expect(strcmp(M12_AssetStatus_GetDataDir(&state.assetStatus), manualPhysicalDir) == 0,
                "manual data directory setter should preserve the resolved physical folder")) return 1;
    M12_Config_Load(&config, NULL);
    if (!expect(strcmp(config.dataDir, manualPhysicalDir) == 0,
                "manual data directory setter should persist the resolved physical folder")) return 1;
    M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    state.view = M12_MENU_VIEW_SETTINGS;
    remove(M12_Config_GetSaveExportPath());
    changed = M12_ModernMenu_HandlePointer(&state, settingsRightColumnCycleX, settingsImportCenterY, 1, NULL);
    if (!expect(changed == 1 && state.view == M12_MENU_VIEW_MESSAGE,
                "Import Settings missing-file click should show a public result message")) return 1;
    if (!expect(strcmp(state.messageLine1,
                       M12_StartupMenu_TranslateForLocale(
                           state.settings.languageIndex,
                           "IMPORT FAILED")) == 0,
                "Import Settings missing-file click should report import failure")) return 1;
    if (!expect(strcmp(M12_AssetStatus_GetDataDir(&state.assetStatus), manualPhysicalDir) == 0,
                "failed settings import should preserve the active data directory")) return 1;
    M12_Config_Load(&config, NULL);
    if (!expect(strcmp(config.dataDir, manualPhysicalDir) == 0,
                "failed settings import should preserve the persisted data directory")) return 1;

    /* Museum is rendered in the left Firestaff rail and remains clickable. */
    M12_StartupMenu_InitWithDataDir(&state, "/tmp/firestaff-test-no-assets", NULL);
    while (state.view == M12_MENU_VIEW_MESSAGE) {
        M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
    }
    state.view = M12_MENU_VIEW_MAIN;
    state.selectedIndex = 0;
    changed = M12_ModernMenu_HandlePointer(&state, 42 + 24 + (390 - 48) / 2,
                                           40 + (1080 - 132) - 106 + 29,
                                           1, NULL);
    if (!expect(changed == 1 && state.view == M12_MENU_VIEW_MUSEUM,
                "Museum rail button should open Museum of Lore with a click")) return 1;

    /* Document and list views use a shared pointer grammar: the upper/lower
     * quarter of the middle third scrolls, side thirds change a category or
     * page, and the centre activates.
     * This keeps every keyboard-navigable menu usable without a keyboard. */
    state.view = M12_MENU_VIEW_CHANGELOG;
    M12_Changelog_Init(&state.changelog);
    /* The changelog scroll route follows rendered row bounds. Its visible
     * rows end well above the bottom of the 1080px canvas, so click the
     * second row instead of treating the whole lower canvas as a scroll zone. */
    hit = M12_ModernMenu_HitTest(&state, 960, 340);
    if (!expect(hit.kind == M12_HIT_VIEW_INPUT && hit.index == M12_MENU_INPUT_DOWN,
                "changelog lower-centre region should provide mouse scrolling")) return 1;
    changed = M12_ModernMenu_ApplyHit(&state, hit);
    if (!expect(changed == 1 && state.changelog.scrollOffset > 0,
                "changelog pointer input should scroll through entries")) return 1;
    hit = M12_ModernMenu_HitTest(&state, 960, 540);
    if (!expect(hit.kind == M12_HIT_VIEW_INPUT && hit.index == M12_MENU_INPUT_DOWN,
                "visible changelog row click should advance the selected entry")) return 1;
    state.view = M12_MENU_VIEW_BESTIARY;
    M12_Bestiary_Init(&state.bestiary);
    hit = M12_ModernMenu_HitTest(&state, 1800, 180);
    if (!expect(hit.kind == M12_HIT_VIEW_INPUT && hit.index == M12_MENU_INPUT_RIGHT,
                "bestiary right region should provide mouse category navigation")) return 1;
    changed = M12_ModernMenu_ApplyHit(&state, hit);
    if (!expect(changed == 1 && state.bestiary.categoryFilter == M12_BESTIARY_CAT_HUMANOID,
                "bestiary pointer input should change category")) return 1;

    /* Generic document/list renderers share this pointer grammar. Views
     * with row-specific routing or no body activation are covered above or
     * by their own selection tests. */
    {
        static const M12_MenuView pointerViews[] = {
            M12_MENU_VIEW_DATA_VALIDATOR,
            M12_MENU_VIEW_AUDIO_SETTINGS,
            M12_MENU_VIEW_ACCESSIBILITY,
            M12_MENU_VIEW_THEME,
            M12_MENU_VIEW_INPUT_REMAP,
            M12_MENU_VIEW_CUSTOM_DUNGEON,
            M12_MENU_VIEW_CAMPAIGN,
            M12_MENU_VIEW_SPELL_REFERENCE,
            M12_MENU_VIEW_MAP_VIEWER,
            M12_MENU_VIEW_TOUCH_LAYOUT,
            M12_MENU_VIEW_PRESENTATION_PREVIEW
        };
        size_t viewIndex;
        for (viewIndex = 0;
             viewIndex < sizeof(pointerViews) / sizeof(pointerViews[0]);
             ++viewIndex) {
            state.view = pointerViews[viewIndex];
            hit = M12_ModernMenu_HitTest(&state, 960, 540);
            if (!expect(hit.kind == M12_HIT_VIEW_INPUT &&
                        hit.index == M12_MENU_INPUT_ACCEPT,
                        "every document/list view should accept centre mouse clicks")) return 1;
            hit = M12_ModernMenu_HitTest(&state, 960, 900);
            if (!expect(hit.kind == M12_HIT_VIEW_INPUT &&
                        hit.index == M12_MENU_INPUT_DOWN,
                        "every document/list view should accept mouse scrolling")) return 1;
            hit = M12_ModernMenu_HitTest(&state, 30, 130);
            if (!expect(hit.kind == M12_HIT_BACK,
                        "every document/list view should expose a mouse Back button")) return 1;
        }
    }

    /* The DM1 ready path above uses a deliberately forced match so this
     * asset-free UI contract can reach presentation options. Separately,
     * keep the real no-media behavior covered for each in-scope game: a
     * pointer-selected game and its first platform must report that game's
     * own missing-data diagnostic and must never request launch. */
    {
        static const struct {
            int entryIndex;
            int cardColumn;
            const char* gameId;
        } missingDataCases[] = {
            {0, 0, "dm1"},
            {1, 1, "csb"},
            {2, 2, "dm2"}
        };
        size_t caseIndex;
        for (caseIndex = 0;
             caseIndex < sizeof(missingDataCases) / sizeof(missingDataCases[0]);
             ++caseIndex) {
            const int cardX = gridLeft + missingDataCases[caseIndex].cardColumn *
                                          (cardW + 18) + cardW / 2;
            M12_LaunchIntent blockedIntent;
            M12_StartupMenu_InitWithDataDir(&state, manualDir, NULL);
            while (state.view == M12_MENU_VIEW_MESSAGE) {
                M12_StartupMenu_HandleInput(&state, M12_MENU_INPUT_ACCEPT);
            }
            state.view = M12_MENU_VIEW_MAIN;
            state.selectedIndex = 0;
            hit = M12_ModernMenu_HitTest(&state, cardX, cardCenterY);
            if (!expect(hit.kind == M12_HIT_MAIN_CARD &&
                        hit.index == missingDataCases[caseIndex].entryIndex,
                        "DM1/CSB/DM2 cover clicks should resolve to their own launcher entry")) return 1;
            changed = M12_ModernMenu_ApplyHit(&state, hit);
            if (!expect(changed == 1 &&
                        state.view == M12_MENU_VIEW_GAME_OPTIONS &&
                        state.activatedIndex == missingDataCases[caseIndex].entryIndex,
                        "DM1/CSB/DM2 cover clicks should open the selected game's platform picker")) return 1;
            hit = M12_ModernMenu_HitTest(&state, platformCardCenterX,
                                         presentationCardCenterY);
            if (!expect(hit.kind == M12_HIT_GAMEOPT_ROW && hit.index == 0,
                        "first platform card should remain visible when original game data is absent")) return 1;
            changed = M12_ModernMenu_ApplyHit(&state, hit);
            blockedIntent = M12_StartupMenu_GetLaunchIntent(&state);
            if (!expect(changed == 1 && state.view == M12_MENU_VIEW_MESSAGE &&
                        state.launchRequested == 0 && state.messageIsMissingGameData == 1 &&
                        blockedIntent.valid == 0 &&
                        strcmp(state.messageGameId,
                               missingDataCases[caseIndex].gameId) == 0,
                        "unverified DM1/CSB/DM2 platform clicks should show a game-specific blocker without launching")) return 1;
        }
    }

    puts("ok: DM1/CSB/DM2 mouse cards and media gates; mouse cards launch DM1 through platform/preset choices; every launcher menu has mouse navigation");
    return 0;
}
