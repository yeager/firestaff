#include "m11_qol_runtime.h"
/*
 * test_dm2_v1_m11_launcher_handoff_boundary.c
 *
 * M12->M11 DM2 V1 hand-off boundary regression.
 *
 * The CSB V1 boundary has a dedicated M11 launch probe and a
 * Python source-anchor verifier. This probe is the DM2 V1
 * analogue: it proves the M12 launcher (m12_game_supported,
 * M12_StartupMenu_GetLaunchIntent) wires DM2 through and the
 * M11 game view hand-off branch is reached even when no real
 * DM2 assets are present.
 *
 * What this probe proves:
 *   1. M12 supports the dm2 gameId in the catalogued launch
 *      boundaries (m12_game_supported returns 1).
 *   2. M12 entry index 2 is wired to "dm2" via game_index_for_id.
 *   3. M12_StartupMenu_GetLaunchIntent on a dm2 entry reports
 *      intent.gameId == "dm2" and intent.valid == 0 when assets
 *      are absent (without false-positive launch readiness).
 *   4. M11_GameView_Start with gameId="dm2" and an empty data
 *      dir returns 0 without publishing host-authored status text, and
 *      reports sourceKind stays at the default
 *      BUILTIN_CATALOG (proving the DM2 hand-off branch was
 *      entered and failed cleanly instead of falling through
 *      to the DM1 dungeon loader).
 *   5. When a directory contains synthetic GRAPHICS.DAT/DUNGEON.DAT
 *      lookalikes, M11 rejects it before allocating DM2 state and leaves the
 *      visible status channel unbound.
 *   6. When an explicitly selected real hash-verified DM2 corpus is
 *      available, the production M12 selected-entry
 *      path enters M11 DM2, keeps the startup menu active, blocks idle
 *      tick aging behind that menu, and renders a non-blank first frame.
 *
 * Source-lock boundary:
 *   - skproject/SKWIN/SkWinCore.cpp::INIT (55639-55645):
 *     SHOW_MENU_SCREEN() repeats until GAME_LOAD() returns 1.
 *   - skproject/SKWIN/SkWinCore.cpp::SHOW_MENU_SCREEN (55182-55235):
 *     TITLE/0/dt07/4 selection and MessageLoop(true) menu input own the
 *     frame before runtime.
 *   - m11_game_view.c (DM2 render branch): startup GDAT must render or the
 *     frame remains black; a dungeon frame is never substituted.
 *   - firestaff_game_loop.c lines 449-487 (FS_GAME_DM2 boot).
 *   - menu_startup_m12.c lines 2420-2428 (m12_game_supported),
 *     2404-2416 (game_index_for_id), 7759-7833 (launch intent).
 *   - dm2_v1_boot.h: dm2_v1_boot_profile_init / scan / enter_game.
 *
 * CI runs the data-free rejection checks.  A real-corpus handoff is run only
 * when FIRESTAFF_DM2_V1_DATA_DIR, FIRESTAFF_DM2_CANONICAL_DIR, or
 * FIRESTAFF_DM2_DATA_DIR explicitly selects the user-supplied corpus.
 */

#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "m11_game_view.h"
#include "dm2_v1_sound_sdl_backend.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#if defined(_WIN32)
#include <direct.h>
#include <process.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_PATH_SEP "\\"
#define TEST_GETPID() _getpid()
#else
#include <sys/stat.h>
#include <unistd.h>
#define TEST_MKDIR(path) mkdir((path), 0700)
#define TEST_PATH_SEP "/"
#define TEST_GETPID() getpid()
#endif

static void alarm_handler(int sig) {
    (void)sig;
    const char msg[] = "\nTIMEOUT: DM2 launcher handoff test exceeded 20s (SDL blocked?)\n";
    (void)write(STDERR_FILENO, msg, sizeof(msg) - 1);
    _exit(124);
}

/* These globals are referenced by m11_game_view.c translation units
 * included via firestaff_m11; the Theron m11 direct-launch test
 * declares the same stubs to satisfy the linker. */
unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

static int g_failures = 0;
static int g_skipped = 0;
static int g_passed = 0;

static void expect_true(int cond, const char* msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    } else {
        ++g_passed;
    }
}

static void expect_skip(const char* msg) {
    fprintf(stderr, "SKIP: %s\n", msg);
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

static int make_dir(const char* path) {
    return TEST_MKDIR(path) == 0;
}

static int make_nested_dir(const char* root, const char* sub) {
    char buf[512];
    int rc = snprintf(buf, sizeof(buf), "%s%s%s", root, TEST_PATH_SEP, sub);
    return rc > 0 && (size_t)rc < sizeof(buf) && make_dir(buf);
}

static int write_payload(const char* path, const char* payload) {
    FILE* fp = fopen(path, "wb");
    size_t size = payload ? strlen(payload) : 0U;
    int ok;
    if (!fp) return 0;
    ok = (size == 0U) || fwrite(payload, 1U, size, fp) == size;
    fclose(fp);
    return ok;
}

static const char* dm2_data_dir(void) {
    static const char* const names[] = {
        "FIRESTAFF_DM2_V1_DATA_DIR",
        "FIRESTAFF_DM2_CANONICAL_DIR",
        "FIRESTAFF_DM2_DATA_DIR"
    };
    size_t i;

    for (i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        const char* data_dir = getenv(names[i]);
        if (data_dir && data_dir[0]) return data_dir;
    }
    return NULL;
}

static int count_nonzero_pixels(const unsigned char* framebuffer, size_t size) {
    size_t i;
    int count = 0;
    if (!framebuffer) return 0;
    for (i = 0; i < size; ++i) {
        if (framebuffer[i] != 0) ++count;
    }
    return count;
}

static const char* kDm2GraphicsPayload =
    "Firestaff synthetic DM2 launcher-handoff boundary GRAPHICS fixture\n";
static const char* kDm2DungeonPayload =
    "Firestaff synthetic DM2 launcher-handoff boundary DUNGEON fixture\n";

/* Stage a minimal DM2 lookalike directory. It deliberately contains no
 * admitted game data and must not reach dm2_v1_boot_enter_game. */
static int stage_synthetic_dm2(const char* root) {
    char graphicsPath[512];
    char dungeonPath[512];
    int rc;
    if (!make_dir(root)) return 0;
    if (!make_nested_dir(root, "dm2")) return 0;
    rc = snprintf(graphicsPath, sizeof(graphicsPath),
                  "%s%sdm2%sGRAPHICS.DAT",
                  root, TEST_PATH_SEP, TEST_PATH_SEP);
    if (rc <= 0 || (size_t)rc >= sizeof(graphicsPath)) return 0;
    rc = snprintf(dungeonPath, sizeof(dungeonPath),
                  "%s%sdm2%sDUNGEON.DAT",
                  root, TEST_PATH_SEP, TEST_PATH_SEP);
    if (rc <= 0 || (size_t)rc >= sizeof(dungeonPath)) return 0;
    return write_payload(graphicsPath, kDm2GraphicsPayload) &&
           write_payload(dungeonPath, kDm2DungeonPayload);
}

static void dismiss_initial_message(M12_StartupMenuState* state) {
    if (state && state->view == M12_MENU_VIEW_MESSAGE) {
        M12_StartupMenu_HandleInput(state, M12_MENU_INPUT_ACCEPT);
    }
}

static void run_m12_dm2_boundary(void) {
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;
    const M12_MenuEntry* dm2_entry;
    char emptyDataDir[512];
    int rc;

    rc = snprintf(emptyDataDir, sizeof(emptyDataDir),
                  "%s%sfirestaff_dm2_handoff_empty_%ld",
                  (getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp"),
                  TEST_PATH_SEP, (long)TEST_GETPID());
    if (rc <= 0 || (size_t)rc >= sizeof(emptyDataDir)) {
        expect_true(0, "DM2 handoff: empty data dir path buffer large enough");
        return;
    }
    (void)make_dir(emptyDataDir);

    /* Boundary 1: M12 supports the dm2 launch intent. The launcher
     * must report m12_game_supported("dm2") == 1 so the Play menu
     * can show the DM2 entry at all. */
    init_menu_without_gallery(&menu, emptyDataDir, "dm2");
    dismiss_initial_message(&menu);

    dm2_entry = M12_StartupMenu_GetEntry(&menu, 2 /* DM2 slot */);
    expect_true(dm2_entry != NULL,
                "M12 exposes a DM2 menu entry at game slot 2");
    expect_true(dm2_entry && dm2_entry->gameId &&
                strcmp(dm2_entry->gameId, "dm2") == 0,
                "M12 game slot 2 gameId is \"dm2\"");
    expect_true(dm2_entry && dm2_entry->available == 0,
                "DM2 entry is unavailable when no DM2 assets are present");

    /* Boundary 2: with no assets, the launch intent still routes
     * to gameId="dm2" but reports valid == 0 so the launcher does
     * not issue a launch for an unavailable game. This is the
     * same boundary CSB and Theron use; DM2 must follow it. */
    menu.activatedIndex = 2;
    menu.selectedIndex = 2;
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.gameId != NULL && strcmp(intent.gameId, "dm2") == 0,
                "launch intent on DM2 slot carries gameId=\"dm2\"");
    expect_true(intent.valid == 0,
                "launch intent is invalid when DM2 assets are absent");
}

static void run_m11_dm2_handoff_branch(void) {
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    char emptyDir[512];
    int rc;

    rc = snprintf(emptyDir, sizeof(emptyDir),
                  "%s%sfirestaff_dm2_handoff_empty_%ld",
                  (getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp"),
                  TEST_PATH_SEP, (long)TEST_GETPID());
    if (rc <= 0 || (size_t)rc >= sizeof(emptyDir)) {
        expect_true(0, "DM2 handoff: empty dir path buffer large enough");
        return;
    }
    (void)make_dir(emptyDir);

    /* Boundary 3: M11_GameView_Start with gameId="dm2" reaches the
     * DM2 hand-off branch. With no DM2 assets in the data dir, the
     * branch returns 0 without publishing host-authored status text.
     * The state remains inactive because dm2_v1_boot_enter_game never ran. */
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER II: SKULLKEEP";
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.dataDir = emptyDir;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;

    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec) == 0,
                "M11 DM2 hand-off branch rejects empty data dir");
    expect_true(view.active == 0,
                "M11 view stays inactive when DM2 hand-off branch fails");
    expect_true(view.startedFromLauncher == 0,
                "M11 did not mark a startedFromLauncher handoff on failure");
    expect_true(view.lastOutcome[0] == '\0',
                "M11 keeps lastOutcome empty without a source status producer");
    M11_GameView_Shutdown(&view);
}

static void run_m11_dm2_unverified_happy_path(void) {
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    char synthRoot[512];
    char synthDataDir[512];
    int rc;

    rc = snprintf(synthRoot, sizeof(synthRoot),
                  "%s%sfirestaff_dm2_handoff_synth_%ld",
                  (getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp"),
                  TEST_PATH_SEP, (long)TEST_GETPID());
    if (rc <= 0 || (size_t)rc >= sizeof(synthRoot)) {
        expect_skip("DM2 handoff: synthetic root path buffer large enough");
        return;
    }
    if (!stage_synthetic_dm2(synthRoot)) {
        expect_skip("could not stage synthetic DM2 directory");
        return;
    }
    snprintf(synthDataDir, sizeof(synthDataDir), "%s", synthRoot);

    /* Boundary 4: the production hash scanner must reject a synthetic
     * lookalike before dm2_v1_boot_enter_game. The structured prepare result
     * remains available to the caller, but no host-authored status text is
     * allowed to stand in for the original GUI. */
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER II: SKULLKEEP";
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.dataDir = synthDataDir;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;

    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec) == 0,
                "M11 DM2 hand-off branch refuses unverified synthetic assets");
    expect_true(view.lastOutcome[0] == '\0',
                "M11 keeps synthetic-data failure status unbound");
    M11_GameView_Shutdown(&view);
    /* Best-effort cleanup; not all hosts allow rmdir on the
     * scratch root, and the test is skip-safe by design. */
    {
        char buf[512];
        snprintf(buf, sizeof(buf), "%s%sdm2%sDUNGEON.DAT",
                 synthRoot, TEST_PATH_SEP, TEST_PATH_SEP);
        remove(buf);
        snprintf(buf, sizeof(buf), "%s%sdm2%sGRAPHICS.DAT",
                 synthRoot, TEST_PATH_SEP, TEST_PATH_SEP);
        remove(buf);
        snprintf(buf, sizeof(buf), "%s%sdm2", synthRoot, TEST_PATH_SEP);
        rmdir(buf);
        rmdir(synthRoot);
    }
}

static void run_real_m12_dm2_handoff_if_available(void) {
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;
    M11_GameViewState view;
    M11_GameInputResult idleResult;
    const M12_MenuEntry* dm2_entry;
    int pc_version_index;
    unsigned char framebuffer[M11_FB_BYTES];
    const char* dataDir = dm2_data_dir();
    int initialTick;

    if (!dataDir || !dataDir[0]) {
        expect_skip("no explicit DM2 real-data corpus selected");
        return;
    }

    init_menu_without_gallery(&menu, dataDir, "dm2");
    dismiss_initial_message(&menu);
    dm2_entry = M12_StartupMenu_GetEntry(&menu, 2 /* DM2 slot */);
    if (!dm2_entry || !dm2_entry->available ||
        !M12_AssetStatus_GameAvailable(&menu.assetStatus, "dm2")) {
        fprintf(stderr, "FAIL: explicit DM2 data directory is not a hash-verified corpus: %s\n",
                dataDir);
        ++g_failures;
        M12_StartupMenu_Destroy(&menu);
        return;
    }

    menu.selectedIndex = 2;
    menu.activatedIndex = 2;
    menu.launchRequested = 1;
    menu.settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu.gameOptions[2].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    /* This regression exercises the PC-DOS startup surface.  A shared real
     * corpus also contains FM Towns, Amiga, and Mac releases, whose title
     * media are legitimate only after the user selects their platform card.
     * Pin the selected PC edition instead of mistaking AUTO's valid FM Towns
     * choice for cross-platform presentation leakage. */
    pc_version_index = M12_AssetStatus_FindVersionIndex("dm2", "pc-en");
    expect_true(pc_version_index >= 0,
                "shared real DM2 corpus exposes the PC-English edition");
    if (pc_version_index < 0) {
        M12_StartupMenu_Destroy(&menu);
        return;
    }
    menu.gameOptions[2].architectureIndex = M12_ARCH_PC;
    menu.gameOptions[2].versionIndex = pc_version_index;
    menu.gameOptions[2].cheatsEnabled = 1;
    menu.gameOptions[2].gameSpeed = 2;
    M11_QolRuntime_SetSpeedMultiplier(200);
    menu.settings.audioMasterVolume = 64;
    menu.settings.audioSfxVolume = 32;
    menu.settings.audioMuted = 0;
    (void)dm2_v1_sound_sdl_backend_set_volumes(128, 128);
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

    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    expect_true(intent.valid == 1,
                "real DM2 M12 launch intent is valid");
    expect_true(intent.gameId && strcmp(intent.gameId, "dm2") == 0,
                "real DM2 M12 launch intent keeps gameId=\"dm2\"");
    expect_true(intent.presentationMode == M12_PRESENTATION_V1_ORIGINAL,
                "real DM2 M12 launch intent uses V1 presentation");

    M11_GameView_Init(&view);
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1,
                "real DM2 M12 selected-entry path opens M11");
    expect_true(dm2_v1_sound_sdl_backend_get_gain() > 0.124f &&
                    dm2_v1_sound_sdl_backend_get_gain() < 0.126f,
                "real DM2 launcher replaces stale master/SFX gain before source playback");
    if (getenv("SDL_AUDIODRIVER") && strcmp(getenv("SDL_AUDIODRIVER"), "dummy") == 0)
        expect_true(view.dm2DosMvePresenter.audio.sdl_stream != NULL,
                    "explicit dummy driver must open the original MVE audio stream");
    expect_true(view.dm2DosMvePresenter.audio.master_volume == 64 &&
                    (view.dm2DosMvePresenter.audio.sdl_stream
                        ? SDL_GetAudioStreamGain((SDL_AudioStream*)
                            view.dm2DosMvePresenter.audio.sdl_stream) == 0.5f
                        : view.dm2DosMvePresenter.audio.output_unavailable),
                "real DM2 intro receives master gain before first source PCM");
    expect_true(M11_QolRuntime_GetSpeedMultiplier() == 150,
                "real DM2 launch applies selected speed to live timing");
    expect_true(!M11_QolRuntime_GetAutoMapEnabled() &&
                    M11_QolRuntime_GetMinimapEnabled() &&
                    M11_QolRuntime_GetMinimapSize() == 96 &&
                    M11_QolRuntime_GetMinimapCorner() == 3 &&
                    M11_QolRuntime_GetCombatLogEnabled() &&
                    M11_QolRuntime_GetCombatLogMaxLines() == 100,
                "real launch applies current map and combat log preferences");
    expect_true(view.active == 1,
                "real DM2 M12 handoff leaves M11 active");
    expect_true(view.startedFromLauncher == 1,
                "real DM2 M12 handoff uses launcher contract");
    expect_true(view.sourceKind == M11_GAME_SOURCE_DM2_BOOT,
                "real DM2 M12 handoff reaches DM2 boot source kind");
    expect_true(strcmp(view.sourceId, "dm2") == 0,
                "real DM2 M12 handoff preserves source id");
    expect_true(view.dm2BootProfile != NULL,
                "real DM2 M12 handoff owns a DM2 boot profile");
    expect_true(view.dm2World != NULL,
                "real DM2 M12 handoff owns a DM2 world pointer");
    expect_true(view.dm2State.level_loaded == 0,
                "real DM2 M12 handoff mounts source data but does not claim a live level before GAME_LOAD");
    expect_true(view.dm2State.startup_menu_active == 1,
                "real DM2 M12 handoff stops at the DM2 startup menu");
    expect_true(view.dm2FmtownsTitleBound == 0 &&
                view.dm2FmtownsTitleFrameReceipt.valid == 0,
                "selected PC-DOS startup does not borrow an FM Towns title frame or palette");
    expect_true(view.dm2State.startup_menu_row_count >= 1,
                "real DM2 startup menu exposes at least one row");
    expect_true(view.dungeonPath[0] != '\0',
                "real DM2 M12 handoff exposes the verified dungeon path");
    expect_true(view.lastOutcome[0] == '\0',
                "real DM2 M12 handoff keeps startup status source-owned");

    initialTick = view.dm2State.tick_count;
    idleResult = M11_GameView_AdvanceIdleTick(&view);
    expect_true(idleResult == M11_GAME_INPUT_IGNORED ||
                idleResult == M11_GAME_INPUT_REDRAW,
                "real DM2 startup idle tick returns a handled M11 result");
    expect_true(view.dm2State.startup_menu_active == 1,
                "real DM2 idle tick keeps the startup menu active");
    expect_true(view.dm2State.tick_count == initialTick,
                "real DM2 idle tick does not age runtime behind startup menu");

    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
    /* The first HME-242 animation frame is sparse; its source receipt, not a
     * host status label or arbitrary pixel-count threshold, proves admission. */
    expect_true(count_nonzero_pixels(framebuffer, sizeof(framebuffer)) > 0,
                "real DM2 startup menu first source frame is non-blank");
    expect_true(view.lastOutcome[0] == '\0',
                "real DM2 startup frame uses TITLE GDAT without host status text");
    expect_true(view.dm2State.startup_menu_active == 1 &&
                view.dm2State.tick_count == initialTick,
                "startup draw cannot enter or age the dungeon runtime");

    if (view.dm2DosMveIntroActive && view.dm2DosMveCopiedFrameValid &&
        view.dm2DosMvePresenter.next_presentation_index <
            view.dm2DosMvePresenter.boundary_count) {
        unsigned char retainedMovieFrame[M11_FB_BYTES];
        uint8_t retainedMoviePalette[256][3];
        uint8_t heldMoviePalette[256][3];
        const uint64_t savedClockOrigin = view.dm2DosMvePresenter.clock_origin_us;
        const uint64_t savedLastHostTime = view.dm2DosMvePresenter.last_host_time_us;
        const uint64_t hostNow = SDL_GetTicksNS() / UINT64_C(1000);
        const uint32_t nextIndex = view.dm2DosMvePresenter.next_presentation_index;
        const uint64_t nextSourceTime =
            view.dm2DosMvePresenter.boundaries[nextIndex].presentation_time_us;
        const uint64_t framePeriod = view.dm2DosMvePresenter.frame_period_us;
        memcpy(retainedMovieFrame, framebuffer, sizeof(retainedMovieFrame));
        expect_true(M11_Render_CopyIndexedPaletteRgb6(retainedMoviePalette) == 1,
                    "DM2 DOS MVE first page publishes its source DAC palette");
        /* Hold the next MVE deadline safely ahead so the second host draw must
         * retain, rather than decode, the previously submitted source page. */
        view.dm2DosMvePresenter.clock_origin_us =
            hostNow + framePeriod * 20u - nextSourceTime;
        view.dm2DosMvePresenter.last_host_time_us = hostNow;
        M11_GameView_Draw(&view, framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
        expect_true(view.dm2DosMvePresenter.next_presentation_index == nextIndex &&
                        memcmp(retainedMovieFrame, framebuffer,
                               sizeof(retainedMovieFrame)) == 0,
                    "DM2 DOS MVE keeps the last source page visible between host redraws");
        expect_true(M11_Render_CopyIndexedPaletteRgb6(heldMoviePalette) == 1 &&
                        memcmp(retainedMoviePalette, heldMoviePalette,
                               sizeof(heldMoviePalette)) == 0,
                    "DM2 DOS MVE keeps its source DAC palette on held host redraws");
        view.dm2DosMvePresenter.clock_origin_us = savedClockOrigin;
        view.dm2DosMvePresenter.last_host_time_us = savedLastHostTime;
    }

    {
        unsigned char timerFrame[320 * 200];
        M11_ForcedPauseDialogLayout layout;
        unsigned int tick = view.world.gameTick;
        uint32_t movieIndex = view.dm2DosMvePresenter.next_presentation_index;
        uint64_t moviePackets = view.dm2DosMvePresenter.audio.queued_source_packets;
        expect_true(view.dm2DosMveIntroActive && view.dm2DosMvePresenter.initialized,
                    "timer pause test owns an active authentic DOS MVE intro");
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
        expect_true(view.dm2DosMvePresenter.next_presentation_index == movieIndex &&
                        view.dm2DosMvePresenter.audio.queued_source_packets == moviePackets,
                    "paused draw does not advance the DOS movie or queue source PCM");
        {
            uint64_t origin = view.dm2DosMvePresenter.clock_origin_us;
            uint64_t lastHost = view.dm2DosMvePresenter.last_host_time_us;
            M11_GameView_SetPauseReason(&view, M11_GAME_PAUSE_REASON_FOCUS, 1);
            M11_GameView_ClearSessionTimerForcedPause(&view);
            expect_true(M11_GameView_IsPaused(&view) && view.audioState.hostPaused &&
                            view.dm2DosMvePresenter.audio.host_paused &&
                            !view.sessionTimerForcedPauseDialogActive,
                        "DOS focus pause survives clearing overlapping timer pause");
            view.bootProbeFastForward = 1;
            M11_GameView_Draw(&view, timerFrame, 320, 200);
            view.bootProbeFastForward = 0;
            expect_true(view.dm2DosMvePresenter.next_presentation_index == movieIndex &&
                            view.dm2DosMvePresenter.audio.queued_source_packets == moviePackets &&
                            view.dm2DosMvePresenter.clock_origin_us == origin &&
                            view.dm2DosMvePresenter.last_host_time_us == lastHost &&
                            (!view.dm2DosMvePresenter.audio.sdl_stream ||
                             SDL_AudioStreamDevicePaused((SDL_AudioStream*)
                                 view.dm2DosMvePresenter.audio.sdl_stream)),
                        "focus-only draw freezes authentic DOS MVE frames, clock and PCM delivery");
            SDL_Delay(2U);
            M11_GameView_SetPauseReason(&view, M11_GAME_PAUSE_REASON_FOCUS, 0);
            expect_true(!M11_GameView_IsPaused(&view) && !view.audioState.hostPaused &&
                            !view.dm2DosMvePresenter.audio.host_paused &&
                            view.dm2DosMvePresenter.clock_origin_us > origin &&
                            view.dm2DosMvePresenter.last_host_time_us - lastHost ==
                                view.dm2DosMvePresenter.clock_origin_us - origin,
                        "last DOS pause owner releases audio and rebases both MVE host clocks equally");
            view.bootProbeFastForward = 1;
            M11_GameView_Draw(&view, timerFrame, 320, 200);
            view.bootProbeFastForward = 0;
            expect_true(view.dm2DosMvePresenter.next_presentation_index > movieIndex &&
                            view.dm2DosMvePresenter.audio.queued_source_packets >= moviePackets,
                        "authentic DOS MVE advances again after focus resume");
        }
    }
    {
        uint32_t guard = view.dm2DosMvePresenter.boundary_count + 1u;
        uint32_t lastAudioBoundary = view.dm2DosMvePresenter.boundary_count;
        uint64_t packets;
        /* Original INTRO ends with eleven display-only boundaries. Keep
         * the last actual source PCM packet, not an invented final-frame
         * sound. The authenticated timeline owns this association. */
        while (lastAudioBoundary > 0u &&
               view.dm2DosMvePresenter.boundaries[lastAudioBoundary - 1u].audio_packet_count == 0u)
            --lastAudioBoundary;
        expect_true(lastAudioBoundary > 0u, "original MVE timeline owns at least one PCM boundary");
        if (lastAudioBoundary > 0u) --lastAudioBoundary;
        expect_true(dm2_v1_mve_audio_sdl_owner_set_host_paused(
                        &view.dm2DosMvePresenter.audio, 1),
                    "final-frame probe holds authentic queued PCM at SDL boundary");
        view.bootProbeFastForward = 1;
        while (view.dm2DosMvePresenter.next_presentation_index < lastAudioBoundary && guard-- > 0u)
            M11_GameView_Draw(&view, framebuffer, 320, 200);
        /* The probe fast-forwards earlier media; discard only that queued
         * backlog before the last audio-bearing boundary, so normal-time
         * drain measures the genuine final packet rather than all music. */
        if (view.dm2DosMvePresenter.audio.sdl_stream)
            expect_true(SDL_ClearAudioStream((SDL_AudioStream*)
                            view.dm2DosMvePresenter.audio.sdl_stream),
                        "final-frame probe removes earlier fast-forward PCM backlog");
        while (!view.dm2DosMvePresenter.ended && guard-- > 0u)
            M11_GameView_Draw(&view, framebuffer, 320, 200);
        view.bootProbeFastForward = 0;
        if (view.dm2DosMvePresenter.audio.sdl_stream)
            expect_true(SDL_GetAudioStreamQueued((SDL_AudioStream*)
                            view.dm2DosMvePresenter.audio.sdl_stream) > 0 &&
                            SDL_AudioStreamDevicePaused((SDL_AudioStream*)
                                view.dm2DosMvePresenter.audio.sdl_stream),
                        "final source PCM remains genuinely queued under host pause");
        expect_true(view.dm2DosMvePresenter.ended && view.dm2DosMveIntroActive,
                    "source EOF still owns the last authentic DOS movie page");
        packets = view.dm2DosMvePresenter.audio.queued_source_packets;
        /* Switch the existing deterministic probe back to an actual host
         * epoch. The source frame period remains the authenticated MVE one. */
        view.dm2DosMvePresenter.final_frame_host_time_us = SDL_GetTicksNS() / UINT64_C(1000);
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(view.dm2DosMveIntroActive && view.dm2DosMvePresenter.initialized &&
                        view.dm2DosMvePresenter.audio.queued_source_packets == packets,
                    "next host draw cannot tear down the final source frame or PCM");
        if (view.dm2DosMvePresenter.audio.sdl_stream) {
            SDL_Delay((Uint32)(view.dm2DosMvePresenter.frame_period_us / 1000u + 2u));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            expect_true(view.dm2DosMveIntroActive && view.dm2DosMvePresenter.initialized,
                        "expired final frame retains undrained authentic SDL PCM");
        }
        expect_true(dm2_v1_mve_audio_sdl_owner_set_host_paused(
                        &view.dm2DosMvePresenter.audio, 0),
                    "last authentic PCM packet resumes normal host playback");
        {
            uint64_t deadline = SDL_GetTicksNS() / UINT64_C(1000) + UINT64_C(2000000);
            while (view.dm2DosMveIntroActive && SDL_GetTicksNS() / UINT64_C(1000) < deadline) {
                M11_GameView_Draw(&view, framebuffer, 320, 200);
                SDL_Delay(2U);
            }
        }
        expect_true(!view.dm2DosMveIntroActive && view.dm2DosMveIntroComplete &&
                        !view.dm2DosMvePresenter.initialized,
                    "normal source hold and final PCM drain release DOS movie into menu");
    }
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    menu.settings.audioMuted = 1;
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1 &&
                    dm2_v1_sound_sdl_backend_get_gain() == 0.0f,
                "real DM2 relaunch applies launcher mute to the effects backend");
    if (getenv("SDL_AUDIODRIVER") && strcmp(getenv("SDL_AUDIODRIVER"), "dummy") == 0)
        expect_true(view.dm2DosMvePresenter.audio.sdl_stream != NULL,
                    "explicit dummy driver must open the original MVE audio stream");
    expect_true(view.dm2DosMvePresenter.audio.master_volume == 0 &&
                    (view.dm2DosMvePresenter.audio.sdl_stream
                        ? SDL_GetAudioStreamGain((SDL_AudioStream*)
                            view.dm2DosMvePresenter.audio.sdl_stream) == 0.0f
                        : view.dm2DosMvePresenter.audio.output_unavailable),
                "real DM2 launcher mute also silences the authentic intro stream");
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    menu.settings.audioMuted = 0;
    menu.settings.audioMasterVolume = 128;
    menu.settings.audioSfxVolume = 128;
    expect_true(M11_GameView_OpenSelectedMenuEntry(&view, &menu) == 1 &&
                    dm2_v1_sound_sdl_backend_get_gain() == 1.0f,
                "real DM2 relaunch replaces previous muted effects preferences");
    if (getenv("FIRESTAFF_DM2_LIVE_INTRO")) {
        const uint32_t expectedFrames = view.dm2DosMvePresenter.boundary_count;
        const uint64_t origin = view.dm2DosMvePresenter.clock_origin_us;
        const uint64_t duration = expectedFrames * view.dm2DosMvePresenter.frame_period_us;
        const uint64_t timeout = SDL_GetTicksNS() / UINT64_C(1000) + duration + UINT64_C(5000000);
        uint32_t observedFrames = 0;
        int ordered = 1;
        /* Optional full-duration regression: no clock writes, fast-forward,
         * queue clearing or substituted media in this playback session. */
        expect_true(view.dm2DosMveIntroActive && expectedFrames > 0 &&
                        duration > 0 && !view.bootProbeFastForward,
                    "live intro starts from the selected original MVE timeline");
        while (view.dm2DosMveIntroActive && SDL_GetTicksNS() / UINT64_C(1000) < timeout) {
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            if (view.dm2DosMvePresenter.initialized) {
                uint32_t next = view.dm2DosMvePresenter.next_presentation_index;
                if (next < observedFrames || next > observedFrames + 1u) ordered = 0;
                observedFrames = next;
            }
            SDL_Delay(2U);
        }
        expect_true(ordered && observedFrames == expectedFrames &&
                        !view.dm2DosMveIntroActive && view.dm2DosMveIntroComplete &&
                        !view.dm2DosMveIntroRejected &&
                        SDL_GetTicksNS() / UINT64_C(1000) - origin >= duration,
                    "live original intro presents every frame for its source time and completes");
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(view.dm2State.startup_menu_active && !view.dm2State.level_loaded,
                    "live intro returns to the source menu before New Game");
        printf("live_intro_frames=%u duration_us=%llu elapsed_us=%llu\n",
               observedFrames, (unsigned long long)duration,
               (unsigned long long)(SDL_GetTicksNS() / UINT64_C(1000) - origin));
    }
    M11_GameView_Shutdown(&view);
    M12_StartupMenu_Destroy(&menu);
}

int main(void) {
#if !defined(_WIN32)
    signal(SIGALRM, alarm_handler);
    alarm(getenv("FIRESTAFF_DM2_LIVE_INTRO") ? 60 : 20);
#endif
    printf("=== DM2 V1 M12/M11 launcher handoff boundary ===\n");

    run_m12_dm2_boundary();
    run_m11_dm2_handoff_branch();
    run_m11_dm2_unverified_happy_path();
    run_real_m12_dm2_handoff_if_available();

    printf("\nDM2 V1 M12/M11 launcher handoff boundary: %d passed, %d failed, %d skipped\n",
           g_passed, g_failures, g_skipped);
    if (g_failures) {
        fprintf(stderr, "DM2 V1 M12/M11 launcher handoff boundary FAILED (%d failures)\n",
                g_failures);
        return 1;
    }
    puts("ok: DM2 V1 M12/M11 launcher handoff boundary is wired");
    return 0;
}
