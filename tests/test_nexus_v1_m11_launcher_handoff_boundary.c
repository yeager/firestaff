/*
 * test_nexus_v1_m11_launcher_handoff_boundary.c
 *
 * M12 -> M11 Nexus V1 launcher handoff boundary.
 *
 * The direct M11 Nexus startup gate proves M11_GameView_Start(). This
 * companion gate proves the production launcher entry path:
 * M12_StartupMenu_GetLaunchIntent() -> M11_GameView_OpenSelectedMenuEntry().
 * It is skip-clean without user-supplied Saturn data and becomes a real
 * title/startup handoff proof when ~/.firestaff/data/nexus is staged.
 */

#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_title.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <direct.h>
#include <process.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_RMDIR(path) _rmdir(path)
#define TEST_PATH_SEP "\\"
#define TEST_GETPID() _getpid()
#else
#include <sys/stat.h>
#include <unistd.h>
#define TEST_MKDIR(path) mkdir((path), 0700)
#define TEST_RMDIR(path) rmdir(path)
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

static void expect_skip(const char* message) {
    fprintf(stderr, "SKIP: %s\n", message);
    ++g_skipped;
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

static int count_diff_pixels(const unsigned char* a,
                             const unsigned char* b,
                             size_t count) {
    size_t i;
    int diff = 0;
    if (!a || !b) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        if (a[i] != b[i]) {
            ++diff;
        }
    }
    return diff;
}

static void test_nexus_keyboard_pause_toggle(void) {
    M11_GameViewState view;

    M11_GameView_Init(&view);
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_NEXUS_DGN;
    view.nexusState.level_loaded = 1;

    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) ==
                    M11_GAME_INPUT_REDRAW &&
                    (view.pauseReasons & M11_GAME_PAUSE_REASON_INPUT) != 0u &&
                    M11_GameView_IsPaused(&view) &&
                    (!view.audioState.initialized || view.audioState.hostPaused),
                "Nexus ACTION pauses the live dungeon and host audio");
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                    M11_GAME_INPUT_IGNORED,
                "Nexus gameplay input stays blocked while keyboard-paused");
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) ==
                    M11_GAME_INPUT_REDRAW && view.pauseReasons == 0u &&
                    !M11_GameView_IsPaused(&view) &&
                    (!view.audioState.initialized || !view.audioState.hostPaused),
                "Nexus ACTION resumes the live dungeon and host audio");

    view.nexusState.hand_pointer_active = 1;
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_FREEZE_TOGGLE) ==
                    M11_GAME_INPUT_REDRAW && M11_GameView_IsPaused(&view) &&
                    view.nexusState.hand_pointer_active,
                "Nexus Start pauses even with the hand pointer active");
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_FREEZE_TOGGLE) ==
                    M11_GAME_INPUT_REDRAW && !M11_GameView_IsPaused(&view) &&
                    view.nexusState.hand_pointer_active,
                "Nexus Start resumes without changing pointer mode");

    M11_GameView_Shutdown(&view);
}

static void make_empty_data_dir(char out[512]) {
    int rc = snprintf(out, 512, "firestaff_nexus_launcher_empty_%ld",
                      (long)TEST_GETPID());
    if (rc > 0 && rc < 512) {
        (void)TEST_MKDIR(out);
    } else {
        out[0] = '\0';
    }
}

static void remove_empty_data_dir(const char* path) {
    if (path && path[0]) {
        (void)TEST_RMDIR(path);
    }
}

static const char* default_nexus_data_dir(char fallback[512]) {
    const char* home = getenv("HOME");
    if (!home || !home[0]) {
        return NULL;
    }
    snprintf(fallback, 512, "%s/.firestaff/data/nexus", home);
    return fallback;
}

static void run_empty_launcher_boundary(void) {
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;
    const M12_MenuEntry* entry;
    char empty_dir[512];

    make_empty_data_dir(empty_dir);
    expect_true(empty_dir[0] != '\0',
                "Nexus launcher handoff empty data dir path was created");

    init_menu_without_gallery(&menu, empty_dir, "nexus");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 3);
    expect_true(entry != NULL,
                "M12 exposes a Nexus menu entry at game slot 3");
    expect_true(entry && entry->gameId && strcmp(entry->gameId, "nexus") == 0,
                "M12 game slot 3 gameId is \"nexus\"");
    expect_true(entry && entry->available == 0,
                "Nexus entry is unavailable when no Nexus assets are present");

    menu.selectedIndex = 3;
    menu.activatedIndex = 3;
    menu.launchRequested = 1;
    menu.settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.gameId && strcmp(intent.gameId, "nexus") == 0,
                "Nexus launch intent carries gameId=\"nexus\"");
    expect_true(intent.valid == 0,
                "Nexus launch intent is invalid when assets are absent");
    M12_StartupMenu_Destroy(&menu);
    remove_empty_data_dir(empty_dir);
}

static void run_nexus_runtime_path_resolution(void) {
    M11_GameLaunchSpec spec;
    char out[512];

    memset(&spec, 0, sizeof(spec));
    spec.gameId = "nexus";
    spec.dataDir = "/firestaff/data";
    spec.verifiedAssetPath = "/firestaff/data/nexus/DM.BIN";
    expect_true(M11_GameView_ResolveNexusRuntimeDataDir(&spec, out, sizeof(out)) == 1,
                "Nexus runtime resolver accepts extracted DM.BIN marker");
    expect_true(strcmp(out, "/firestaff/data/nexus") == 0,
                "Nexus extracted marker resolves to its parent directory");

    spec.verifiedAssetPath = "/firestaff/data/nexus/disc.bin::DM.BIN";
    expect_true(M11_GameView_ResolveNexusRuntimeDataDir(&spec, out, sizeof(out)) == 1,
                "Nexus runtime resolver accepts virtual BIN marker");
    expect_true(strcmp(out, "/firestaff/data/nexus/disc.bin") == 0,
                "Nexus virtual BIN marker resolves to the physical BIN image");

    spec.verifiedAssetPath = "/firestaff/data/nexus/disc.iso::LEV00.DGN";
    expect_true(M11_GameView_ResolveNexusRuntimeDataDir(&spec, out, sizeof(out)) == 1,
                "Nexus runtime resolver accepts virtual ISO marker");
    expect_true(strcmp(out, "/firestaff/data/nexus/disc.iso") == 0,
                "Nexus virtual ISO marker resolves to the physical ISO image");

    spec.verifiedAssetPath = "";
    spec.dungeonPath = "";
    expect_true(M11_GameView_ResolveNexusRuntimeDataDir(&spec, out, sizeof(out)) == 1,
                "Nexus runtime resolver falls back to dataDir");
    expect_true(strcmp(out, "/firestaff/data") == 0,
                "Nexus runtime resolver keeps broad dataDir fallback");
}

static void seed_synthetic_nexus_available(M12_StartupMenuState* menu,
                                           const char* data_dir) {
    const int gi = 3;
    M12_AssetVersionStatus* version;

    init_menu_without_gallery(menu, data_dir, "nexus");
    dismiss_initial_message(menu);

    menu->assetStatus.nexusAvailable = 1;
    menu->assetStatus.originalFileCandidateFound = 1;
    menu->entries[gi].available = 1;
    menu->entries[gi].gameId = "nexus";
    menu->entries[gi].kind = M12_MENU_ENTRY_GAME;
    menu->settings.rendererBackendIndex = M12_RENDERER_BACKEND_SOFTWARE;
    menu->selectedIndex = gi;
    menu->activatedIndex = gi;
    menu->gameOptSelectedRow = M12_GAME_OPT_ROW_COUNT;

    version = &menu->assetStatus.versions[gi][0];
    memset(version, 0, sizeof(*version));
    version->gameId = "nexus";
    version->versionId = "nexus-saturn-jp";
    version->label = "Saturn JP";
    version->shortLabel = "Saturn JP";
    version->matched = 1;
    menu->gameOptions[gi].versionIndex = 0;
}

static void expect_nexus_launch_intent_mode(M12_StartupMenuState* menu,
                                            int mode,
                                            int expectedResolvedMode,
                                            const char* label) {
    M12_LaunchIntent intent;
    const int gi = 3;

    menu->settings.graphicsIndex = mode;
    menu->gameOptions[gi].presentationModeIndex = mode;
    menu->launchRequested = 1;
    intent = M12_StartupMenu_GetLaunchIntent(menu);
    expect_true(intent.valid == 1, label);
    expect_true(intent.gameId && strcmp(intent.gameId, "nexus") == 0,
                "Nexus launch intent keeps gameId in V2 mode");
    expect_true(intent.presentationMode == expectedResolvedMode, label);
}

static void run_synthetic_nexus_v2_launch_modes(void) {
    M12_StartupMenuState menu;
    char empty_dir[512];

    make_empty_data_dir(empty_dir);
    expect_true(empty_dir[0] != '\0',
                "Nexus synthetic launch data dir path was created");
    seed_synthetic_nexus_available(&menu, empty_dir);

    expect_nexus_launch_intent_mode(&menu,
                                    M12_PRESENTATION_V1_ORIGINAL,
                                    M12_PRESENTATION_V1_ORIGINAL,
                                    "Nexus V1 original launch intent remains valid");
    expect_nexus_launch_intent_mode(&menu,
                                    M12_PRESENTATION_V20_FILTERED,
                                    M12_PRESENTATION_V20_FILTERED,
                                    "Nexus V2.0 launch intent is valid with full startup graphics fallback");
    expect_nexus_launch_intent_mode(&menu,
                                    M12_PRESENTATION_V21_UPSCALED,
                                    M12_PRESENTATION_V21_UPSCALED,
                                    "Nexus V2.1 launch intent is valid with full startup graphics fallback");
    expect_nexus_launch_intent_mode(&menu,
                                    M12_PRESENTATION_V22_MODERN,
                                    M12_PRESENTATION_V21_UPSCALED,
                                    "Nexus V2.2 launch intent falls back to V2.1 until modern art is admitted");
}

static void run_real_launcher_handoff_if_available(void) {
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;
    M11_GameViewState view;
    const M12_MenuEntry* entry;
    char real_dir[512];
    const char* data_dir = default_nexus_data_dir(real_dir);
    unsigned char framebuffer[320 * 200];
    unsigned char framebuffer_later[320 * 200];

    if (!data_dir || !data_dir[0]) {
        expect_skip("HOME is unset; no default Nexus data dir");
        return;
    }

    init_menu_without_gallery(&menu, data_dir, "nexus");
    dismiss_initial_message(&menu);
    entry = M12_StartupMenu_GetEntry(&menu, 3);
    if (!entry || !entry->available ||
        !M12_AssetStatus_GameAvailable(&menu.assetStatus, "nexus")) {
        expect_skip("no launchable Nexus data under default data dir");
        return;
    }

    menu.selectedIndex = 3;
    menu.activatedIndex = 3;
    menu.launchRequested = 1;
    menu.settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    /* Keep assertions stable across host locales. */
    menu.settings.languageIndex = 0;
    menu.languageExplicit = 1;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.valid == 1,
                "M12 Nexus launch intent is valid with real staged data");
    expect_true(strcmp(M12_StartupMenu_GetEntryLaunchStatusLabel(&menu, 3),
                       "TITLE START AVAILABLE") == 0,
                "M12 labels a verified Nexus title handoff without claiming full readiness");
    expect_true(strcmp(M12_StartupMenu_GetDataStatusValue(&menu),
                       "TITLE START AVAILABLE: 1") == 0,
                "data summary counts the title-only route without claiming full readiness");
    {
        M12_StartupLaunchGate gate;
        expect_true(M12_StartupMenu_GetLaunchGate(&menu, 3, &gate) == 1 &&
                        gate.canLaunch == 1 &&
                        gate.fullStartGraphicsReady == 0 &&
                        gate.startupContractReady == 0 &&
                        gate.packagedCaptureReady == 0,
                    "Nexus launch gate admits title handoff while retaining menu/capture blockers");
    }
    expect_true(intent.presentationMode == M12_PRESENTATION_V1_ORIGINAL,
                "M12 Nexus launch intent uses V1 original presentation");
    if (!intent.valid) {
        return;
    }

    /* The real title/menu is independent of the unbound LEV00 party pose.
     * M11 must therefore enter the verified Saturn title route, while
     * keeping dungeon placement absent rather than manufacturing a pose. */
    M11_GameView_Init(&view);
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                "M11 Nexus launcher handoff reaches the verified title route");
    expect_true(view.startedFromLauncher == 1,
                "M11 marks the title route as launcher-started");
    expect_true(view.active == 1 && view.sourceKind == M11_GAME_SOURCE_NEXUS_DGN,
                "M11 retains the authenticated Nexus runtime while title is active");
    expect_true(view.nexusEngine != NULL && view.nexusState.level_loaded == 0 &&
                view.nexusState.party_x == -1 && view.nexusState.party_y == -1,
                "Nexus title startup leaves the unproven dungeon pose absent");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    (void)framebuffer_later;
    (void)count_nonzero_pixels;
    (void)count_diff_pixels;
    M11_GameView_Shutdown(&view);
    nexus_v1_launcher_shutdown();
}

int main(void) {
    printf("=== Nexus V1 M12/M11 launcher handoff boundary ===\n");

    test_nexus_keyboard_pause_toggle();
    run_empty_launcher_boundary();
    run_nexus_runtime_path_resolution();
    run_synthetic_nexus_v2_launch_modes();
    run_real_launcher_handoff_if_available();

    printf("\nNexus V1 M12/M11 launcher handoff boundary: %d passed, %d failed, %d skipped\n",
           g_passed, g_failures, g_skipped);
    if (g_failures) {
        fprintf(stderr,
                "Nexus V1 M12/M11 launcher handoff boundary FAILED (%d failures)\n",
                g_failures);
        return 1;
    }
    puts("ok: Nexus V1 M12/M11 launcher handoff boundary is wired");
    return 0;
}
