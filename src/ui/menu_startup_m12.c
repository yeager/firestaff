#include "menu_startup_m12.h"
#include <SDL3/SDL.h>
#include "firestaff_l10n.h"
#include "m11_game_text_ttf_renderer_pc34_compat.h"
#include "artpack_admission_m12.h"
#include "firestaff_po_loader.h"
#include "firestaff_startup.h"
#include "firestaff_retroachievements.h"
#include "menu_startup_a11y_m12.h"

/* Version string comes from the CMake-generated firestaff_version.h
 * (derived from project(Firestaff VERSION ...) in CMakeLists.txt). */
#include "firestaff_version.h"
#include "firestaff_bestiary.h"
#include "screenshot_gallery_m12.h"
#include "firestaff_spell_ref.h"
#include "firestaff_item_encyclopedia.h"
#include "menu_unicode_glyphs_m12.h"

#include "branding_logo_m12.h"
#include "config_m12.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v1_new_adventure_pc34_compat.h"
#include "csb_f31_3d_launch_gate.h"
#include "csb_v22_finished_art_material_gate_pc34.h"
#include "csb_v22_modern_assets_pc34.h"
#include "entrance_frontend_pc34_compat.h"
#include "firestaff/dm1/v1/startup_sequence_pc34_compat.h"
#include "dm1_v1_save_load.h"
#include "dm1_v1_original_save_amiga_handoff.h"
#include "dm1_v22_real_art_runtime_gate_pc34.h"
#include "dm2_v1_save_load.h"
#include "dm2_v1_startup_menu.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "memory_world_snapshot_pc34_compat.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_save.h"
#include "render_sdl_m11.h"
#include "save_browser_m12.h"
#include "theron_v1_save_load.h"
#include "theron_v1_srm_classifier.h"
#include "color_presets_m11.h"
#include "ui_scale_m11.h"
#include "ambient_layer_m11.h"
#include "m11_high_contrast_overlay_pc34_compat.h"
#include "fs_portable_compat.h"
#include "menu_row_metrics_m12.h"
#include "menu_data_root_policy_m12.h"
#include "manual_docs_m12.h"
#include "cloud_sync_m12.h"
#include "asset_find_by_hash.h"
#include "dm1_v1_native_dungeon_compat.h"

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_misc.h>
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_thread.h>
#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if !defined(_WIN32)
#include <unistd.h>
#else
#include <io.h>
#endif

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

void m12_update_game_availability(const FS_GameAvailability *avail);
static int m12_data_directory_dialog_token_is_placeholder(const char* path);
static const char* m12_translate_for_locale(int localeIndex, const char* english);
static int m12_ascii_equal_ci(const char* a, const char* b);
static int m12_show_access_denied_popup(M12_StartupMenuState* state);
static int m12_asset_ready_game_count(const M12_AssetStatus* status);
static void m12_parent_game_data_root(const char* dataDir,
                                      char* outPath,
                                      size_t outPathSize);
static void m12_common_game_data_root(const char* dataDir,
                                      char* outPath,
                                      size_t outPathSize);
static void m12_cancel_deferred_startup_scan_and_join(
    M12_StartupMenuState* state);
static void SDLCALL m12_unicode_font_dialog_callback(
    void* userdata, const char* const* filelist, int filter);
static void SDLCALL m12_artpack_dialog_callback(
    void* userdata, const char* const* filelist, int filter);

typedef struct M12_DataDirScanJob {
    SDL_Thread* thread;
    SDL_Mutex* mutex;
    SDL_AtomicInt cancelRequested;
    SDL_AtomicInt done;
    int result;
    int dm1DungeonLanguage;
    int languageRescan;
    int returnView;
    int returnNavLevel;
    char dataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char selectedDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    M12_AssetStatus assetStatus;
    M12_AssetScanProgress progress;
} M12_DataDirScanJob;

typedef struct M12_DeferredStartupScanJob {
    SDL_Thread* thread;
    SDL_Mutex* mutex;
    SDL_AtomicInt cancelRequested;
    SDL_AtomicInt done;
    int result;
    uint64_t startedMs;
    int hasExplicitDataDir;
    int scanAllGames;
    int looseFilesOnly;
    unsigned int publishedGameMask;
    char gameId[16];
    M12_Config config;
    /* The worker receives a deliberately small, isolated scan state. It must
     * never mutate the live menu state while the launcher is drawing or
     * handling input. */
    M12_StartupMenuState scanState;
    M12_AssetStatus publishedStatus;
    M12_AssetScanProgress progress;
} M12_DeferredStartupScanJob;

enum {
    M12_DEFERRED_SCAN_DM1 = 1U << 0,
    M12_DEFERRED_SCAN_CSB = 1U << 1,
    M12_DEFERRED_SCAN_DM2 = 1U << 2,
    M12_DEFERRED_SCAN_NEXUS = 1U << 3,
    M12_DEFERRED_SCAN_THERON = 1U << 4,
    M12_DEFERRED_SCAN_ALL = (1U << M12_ASSET_GAME_COUNT) - 1U
};

static unsigned int m12_deferred_game_bit(const char* gameId) {
    if (!gameId) return 0U;
    if (strcmp(gameId, "dm1") == 0) return M12_DEFERRED_SCAN_DM1;
    if (strcmp(gameId, "csb") == 0) return M12_DEFERRED_SCAN_CSB;
    if (strcmp(gameId, "dm2") == 0) return M12_DEFERRED_SCAN_DM2;
    if (strcmp(gameId, "nexus") == 0) return M12_DEFERRED_SCAN_NEXUS;
    if (strcmp(gameId, "theron") == 0) return M12_DEFERRED_SCAN_THERON;
    return 0U;
}

typedef struct M12_FolderDialogJob {
    SDL_AtomicInt refs;
    SDL_AtomicInt done;
    int kind;
    int result;
    char path[M12_ASSET_DATA_DIR_CAPACITY];
} M12_FolderDialogJob;

enum {
    M12_FOLDER_DIALOG_CUSTOM_MUSIC = 1,
    M12_FOLDER_DIALOG_DATA_DIRECTORY = 2,
    M12_FOLDER_DIALOG_UNICODE_FONT = 3,
    M12_FOLDER_DIALOG_ARTPACK = 4
};

enum {
    M12_FOLDER_DIALOG_CANCELLED = 0,
    M12_FOLDER_DIALOG_SELECTED = 1,
    M12_FOLDER_DIALOG_PATH_TOO_LONG = 2
};

enum {
    M12_COLOR_BLACK = 0,
    M12_COLOR_NAVY = 1,
    M12_COLOR_GREEN = 2,
    M12_COLOR_CYAN = 3,
    M12_COLOR_MAROON = 4,
    M12_COLOR_BROWN = 6,
    M12_COLOR_LIGHT_GRAY = 7,
    M12_COLOR_DARK_GRAY = 8,
    M12_COLOR_LIGHT_BLUE = 9,
    M12_COLOR_LIGHT_GREEN = 10,
    M12_COLOR_LIGHT_CYAN = 11,
    M12_COLOR_LIGHT_RED = 12,
    M12_COLOR_MAGENTA = 13,
    M12_COLOR_YELLOW = 14,
    M12_COLOR_WHITE = 15
};

enum {
    M12_SETTINGS_ROW_LANGUAGE = 0,
    M12_SETTINGS_ROW_GRAPHICS,
    M12_SETTINGS_ROW_RENDERER_BACKEND,
    M12_SETTINGS_ROW_WINDOW_MODE,
    M12_SETTINGS_ROW_SCALE_MODE,
    M12_SETTINGS_ROW_DISPLAY_ASPECT,
    M12_SETTINGS_ROW_INTEGER_SCALING,
    M12_SETTINGS_ROW_SCALING_FILTER,
    M12_SETTINGS_ROW_VSYNC,
    M12_SETTINGS_ROW_VIEWPORT_STYLE,
    M12_SETTINGS_ROW_INPUT_MODE,
    /* v2.9.x: M12_SETTINGS_ROW_WASD_MOVEMENT was removed.
     * Per Daniel's request, WASD is now an unconditional alias
     * for the arrow keys; the toggle has no meaning any more.
     * The enum slot is kept reserved (M12_SETTINGS_ROW_RESERVED_WAS)
     * below the active rows so any persisted config or external
     * tooling that referenced the old ordinal is benign. */
    M12_SETTINGS_ROW_RESERVED_WAS,
    M12_SETTINGS_ROW_TOUCH_CONTROLS,
    M12_SETTINGS_ROW_MOVEMENT_MODE,
    M12_SETTINGS_ROW_SMOOTH_TURN_PAN,
    M12_SETTINGS_ROW_DATA_DIR,
    M12_SETTINGS_ROW_DATA_STATUS,
    M12_SETTINGS_ROW_DEBUG_OVERLAY,
    M12_SETTINGS_ROW_DEVELOPER_GATES,
    M12_SETTINGS_ROW_AUDIO_MASTER,
    M12_SETTINGS_ROW_AUDIO_MUSIC,
    M12_SETTINGS_ROW_AUDIO_SFX,
    M12_SETTINGS_ROW_AUDIO_MUTED,
    M12_SETTINGS_ROW_FONT_SCALE,
    M12_SETTINGS_ROW_HIGH_CONTRAST,
    M12_SETTINGS_ROW_COLORBLIND_MODE,
    M12_SETTINGS_ROW_AUTO_PAUSE,
    M12_SETTINGS_ROW_THEME,
    M12_SETTINGS_ROW_BACKGROUND,
    M12_SETTINGS_ROW_QUICK_RESUME,
    M12_SETTINGS_ROW_RETROACHIEVEMENTS,
    M12_SETTINGS_ROW_RA_HARDCORE,
    M12_SETTINGS_ROW_RA_USERNAME,
    M12_SETTINGS_ROW_RA_TOKEN,
    M12_SETTINGS_ROW_RA_ENDPOINT,
    M12_SETTINGS_ROW_SAVE_BROWSER,
    M12_SETTINGS_ROW_SESSION_TIMER,
    M12_SETTINGS_ROW_MINIMAP,
    M12_SETTINGS_ROW_AUTOMAP,
    M12_SETTINGS_ROW_COMBAT_LOG,
    M12_SETTINGS_ROW_SOUNDTRACK,
    M12_SETTINGS_ROW_AMBIENT,
    M12_SETTINGS_ROW_AMBIENT_VOLUME,
    M12_SETTINGS_ROW_UI_SCALE,
    M12_SETTINGS_ROW_CUSTOM_MUSIC_PATH,
    M12_SETTINGS_ROW_CUSTOM_DUNGEON_PATH,
    M12_SETTINGS_ROW_SCREENSHOT_PATH,
    M12_SETTINGS_ROW_STREAMER_MODE,
    M12_SETTINGS_ROW_EXPORT,
    M12_SETTINGS_ROW_IMPORT,
    M12_SETTINGS_ROW_SYNC_NOW,
    M12_SETTINGS_ROW_SYNC_STATUS,
    M12_SETTINGS_ROW_UNICODE_FONT,
    M12_SETTINGS_ROW_ARTPACK,
    M12_SETTINGS_ROW_UNICODE_FONT_PATH,
    M12_SETTINGS_ROW_ARTPACK_PATH,
    /* Kept at the end so old persisted row identities stay stable. */
    M12_SETTINGS_ROW_FPS_OVERLAY,
    M12_SETTINGS_ROW_AUDIO_DEVICE,
    M12_SETTINGS_ROW_DISPLAY_BRIGHTNESS,
    M12_SETTINGS_ROW_COUNT
};

#define M12_ASSERT_SETTINGS_ROW_SYNC(startup_row, settings_row, label) \
    _Static_assert((int)(startup_row) == (int)(settings_row), \
                   "settings row contract: " label)

M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_LANGUAGE,
                             M12_SETTINGS_ROW_LANGUAGE, "language");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_AUDIO_MUSIC,
                             M12_SETTINGS_ROW_AUDIO_MUSIC, "music audio");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_GRAPHICS,
                             M12_SETTINGS_ROW_GRAPHICS, "graphics");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_WINDOW_MODE,
                             M12_SETTINGS_ROW_WINDOW_MODE, "window mode");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_SMOOTH_TURN_PAN,
                             M12_SETTINGS_ROW_SMOOTH_TURN_PAN, "smooth turn pan");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_DATA_DIR,
                             M12_SETTINGS_ROW_DATA_DIR, "data dir");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_DATA_STATUS,
                             M12_SETTINGS_ROW_DATA_STATUS, "data status");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_RETROACHIEVEMENTS,
                             M12_SETTINGS_ROW_RETROACHIEVEMENTS,
                             "retroachievements");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_RA_HARDCORE,
                             M12_SETTINGS_ROW_RA_HARDCORE, "RA hardcore");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_RA_USERNAME,
                             M12_SETTINGS_ROW_RA_USERNAME, "RA username");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_RA_TOKEN,
                             M12_SETTINGS_ROW_RA_TOKEN, "RA token");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_RA_ENDPOINT,
                             M12_SETTINGS_ROW_RA_ENDPOINT, "RA endpoint");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_SESSION_TIMER,
                             M12_SETTINGS_ROW_SESSION_TIMER, "session timer");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_EXPORT,
                             M12_SETTINGS_ROW_EXPORT, "export");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_IMPORT,
                             M12_SETTINGS_ROW_IMPORT, "import");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_UNICODE_FONT,
                             M12_SETTINGS_ROW_UNICODE_FONT, "unicode font");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_ARTPACK,
                             M12_SETTINGS_ROW_ARTPACK, "artpack");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_AUDIO_DEVICE,
                             M12_SETTINGS_ROW_AUDIO_DEVICE, "audio device");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_DISPLAY_BRIGHTNESS,
                             M12_SETTINGS_ROW_DISPLAY_BRIGHTNESS,
                             "display brightness");
M12_ASSERT_SETTINGS_ROW_SYNC(M12_STARTUP_SETTINGS_ROW_FPS_OVERLAY,
                             M12_SETTINGS_ROW_FPS_OVERLAY, "fps overlay");

#undef M12_ASSERT_SETTINGS_ROW_SYNC

enum {
    M12_MUSEUM_CATEGORY_DM1 = 0,
    M12_MUSEUM_CATEGORY_CSB,
    M12_MUSEUM_CATEGORY_DM2,
    M12_MUSEUM_CATEGORY_FIRESTAFF,
    M12_MUSEUM_CATEGORY_TECH_ARCHIVE,
    M12_MUSEUM_CATEGORY_COUNT
};

/* ── Settings tabs (V2.1/V2.2) ──────────────────────────────────────
 * M12_SettingsTab enum lives in include/menu_startup_m12.h so
 * menu_hit_m12.c can reference M12_SETTINGS_TAB_COUNT. */

static const char *m12_settings_tab_labels[M12_SETTINGS_TAB_COUNT] = {
    _("GAME"), _("GRAPHICS"), _("CONTROLS"), _("AUDIO"), _("ACCESSIBILITY"),
    _("ONLINE")
};

/* ── Extended settings rows per tab ───────────────────────────────── */
typedef struct {
    const char *label;
    const char *value;
    int implemented; /* 1 = active, 0 = grayed out */
    int tab;         /* M12_SETTINGS_TAB_* */
} M12_ExtSettingsRow;

static M12_ExtSettingsRow m12_ext_settings[] = {
    /* ── GAME tab ── */
    {_("Graphics Mode"),       _("Original"),  1, M12_SETTINGS_TAB_GAME},
    {_("Game Version"),        _("V1"),           1, M12_SETTINGS_TAB_GAME},
    {_("Language"),            _("English"),      1, M12_SETTINGS_TAB_GAME},
    {_("Game Speed"),          _("Normal"),       1, M12_SETTINGS_TAB_GAME},
    {_("Movement Mode"),       _("Classic"),      1, M12_SETTINGS_TAB_GAME},
    {_("Cheats"),              _("Off"),          1, M12_SETTINGS_TAB_GAME},
    {"Auto-Save",           "Off",          0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    {"Minimap",             "Off",          0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    {"Journal",             "Off",          0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    /* ── GRAPHICS tab ── */
    {_("Window Mode"),         _("Maximized"),    1, M12_SETTINGS_TAB_GRAPHICS},
    {_("Display Format"),      _("16:9"),         1, M12_SETTINGS_TAB_GRAPHICS},
    {_("VSync"),               _("On"),           1, M12_SETTINGS_TAB_GRAPHICS},
    {_("Integer Scaling"),     _("On"),           1, M12_SETTINGS_TAB_GRAPHICS},
    {_("Viewport Style"),      _("Original"),     1, M12_SETTINGS_TAB_GRAPHICS},
    {_("Palette Mode"),        _("Original VGA"), 1, M12_SETTINGS_TAB_GRAPHICS},
    {"CRT Filter",          "Off",          1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 */
    {"Palette Correction",  "Off",          1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 */
    {"Dither Cleanup",      "Off",          1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 */
    {"Sharpening",          "Off",          1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 */
    {"Phosphor Persistence","Off",          1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 visual extras */
    {"Color Preset",        "Original",     1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 visual extras */
    {"Pixel Grid",          "Off",          1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 visual extras */
    {"Motion Blur",         "Off",          1, M12_SETTINGS_TAB_GRAPHICS},   /* V2.0 visual extras */
    {"AI Upscale (10x)",    "Off",          0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.1 */
    {"Smooth Movement",     "Off",          0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.1 */
    {"Smooth Turning",      "Off",          0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.1 */
    {"Animation Interpolation","Off",       0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.1 */
    {"Dynamic Lighting",    "Off",          0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.2 */
    {"Particle Effects",    "Off",          0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.2 */
    {"Weather FX",          "Off",          0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.2 */
    {"Camera Easing",       "Off",          0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.2 */
    {"Screen Transitions",  "Fade",         0, M12_SETTINGS_TAB_GRAPHICS},   /* V2.2 */
    /* ── CONTROLS tab ── */
    {"Control Scheme",      "Original",     1, M12_SETTINGS_TAB_CONTROLS},
    {"Input Mode",          "Keyboard",     1, M12_SETTINGS_TAB_CONTROLS},
    {"Touch Controls",      "Auto",         1, M12_SETTINGS_TAB_CONTROLS},
    {"Gamepad",             "Auto-detect",  1, M12_SETTINGS_TAB_CONTROLS},
    {"Key Bindings",        "Default",      0, M12_SETTINGS_TAB_CONTROLS},   /* V2.2 */
    {"Auto-Pause on Focus Loss","On",       1, M12_SETTINGS_TAB_CONTROLS},
    /* ── AUDIO tab ── */
    {"Master Volume",       "100%",         1, M12_SETTINGS_TAB_AUDIO},
    {"Music Volume",        "80%",          1, M12_SETTINGS_TAB_AUDIO},
    {"SFX Volume",          "100%",         1, M12_SETTINGS_TAB_AUDIO},
    {"Muted",               "No",           1, M12_SETTINGS_TAB_AUDIO},
    {"Audio Mixer",         "Stereo",       1, M12_SETTINGS_TAB_AUDIO},
    {"Soundtrack",          "Original",     1, M12_SETTINGS_TAB_AUDIO},   /* V2.0 audio extra */
    {"Ambient Sounds",      "Off",          1, M12_SETTINGS_TAB_AUDIO},   /* V2.0 audio extra */
    {"Ambient Volume",      "40%",          1, M12_SETTINGS_TAB_AUDIO},   /* V2.0 audio extra */
    {"Footstep Audio",      "Off",          0, M12_SETTINGS_TAB_AUDIO},   /* V2.2 */
    {"Creature Voices",     "Off",          0, M12_SETTINGS_TAB_AUDIO},   /* V2.2 */
    {"PC Speaker Emulation","Off",          0, M12_SETTINGS_TAB_AUDIO},   /* V2.1 */
    /* ── ACCESSIBILITY tab ── */
    {"Font Scale",          "100%",         1, M12_SETTINGS_TAB_ACCESSIBILITY},
    {"UI Scale",            "100%",         1, M12_SETTINGS_TAB_ACCESSIBILITY},   /* V2.0 a11y extra */
    {"High Contrast",       "Off",          1, M12_SETTINGS_TAB_ACCESSIBILITY},
    {"Colorblind Mode",     "Off",          1, M12_SETTINGS_TAB_ACCESSIBILITY},
    {"Large Touch Targets", "Off",          1, M12_SETTINGS_TAB_ACCESSIBILITY},
    {"Damage Numbers",      "Off",          0, M12_SETTINGS_TAB_ACCESSIBILITY},  /* V2.2 */
    {"Screenshot Key",      "F12",          0, M12_SETTINGS_TAB_ACCESSIBILITY},  /* V2.2 */
    {"Message Log",         "Off",       0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    {"Tooltip",             "Off",       0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    /* ── ONLINE tab ── */
    {"RetroAchievements",   "Off",       1, M12_SETTINGS_TAB_ONLINE},
    {"RetroAchievements Hardcore", "On",      1, M12_SETTINGS_TAB_ONLINE},
    {"RetroAchievements Username", "Not Set", 1, M12_SETTINGS_TAB_ONLINE},
    {"RetroAchievements API Token","Not Set", 1, M12_SETTINGS_TAB_ONLINE},
    {"RetroAchievements Endpoint", "retroachievements.org", 1, M12_SETTINGS_TAB_ONLINE},
    {"Stat Tracker",        "Off",       0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    {"Pathfinding Overlay", "Off",       0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    {"Inventory Sort",      "Off",       0, M12_SETTINGS_TAB_GAME},   /* V2.2 */
    {"Data Status",         "OK",        1, M12_SETTINGS_TAB_GAME},
    {"Debug Overlay",       "Off",       1, M12_SETTINGS_TAB_GAME},
    {"Developer Gates",     "Off",       1, M12_SETTINGS_TAB_GAME},
    {NULL, NULL, 0, 0}
};

#define M12_EXT_SETTINGS_COUNT (sizeof(m12_ext_settings) / sizeof(m12_ext_settings[0]) - 1)

static int m12_ext_settings_count_for_tab(int tab) {
    int i, count = 0;
    for (i = 0; m12_ext_settings[i].label; i++) {
        if (m12_ext_settings[i].tab == tab) count++;
    }
    return count;
}

static const M12_ExtSettingsRow *m12_ext_settings_get_in_tab(int tab, int index) {
    int i, count = 0;
    for (i = 0; m12_ext_settings[i].label; i++) {
        if (m12_ext_settings[i].tab == tab) {
            if (count == index) return &m12_ext_settings[i];
            count++;
        }
    }
    return NULL;
}


static int m12_cycle_index(int value, int delta, int count);
static int m12_clamp_index(int value, int count);
static const char* m12_session_timer_label_for_index(int index);
static int m12_game_slot_from_id(const char* gameId);
static const char* m12_game_select_game_id(int index);
static int m12_game_supported(const char* gameId);
static int m12_game_version_count(const M12_StartupMenuState* state, int gameIndex);
static void m12_normalize_game_version_index(M12_StartupMenuState* state, int gameIndex, int recoverMissingEdition);
static void m12_sanitize_runtime_state(M12_StartupMenuState* state);
static const M12_AssetVersionStatus* m12_selected_version_status(const M12_StartupMenuState* state,
                                                                 int gameIndex);
static const char* m12_selected_version_label(const M12_StartupMenuState* state,
                                              int gameIndex,
                                              int shortLabel);
static void m12_init_game_options(M12_GameOptions* opts);
static void m12_cycle_game_opt_with_mode(M12_GameOptions* opts, int row, int delta, int presentationMode, int gameSlot);
static void m12_enforce_mode_constraints(M12_GameOptions* opts, int presentationMode);
static void m12_probe_quick_resume(M12_StartupMenuState* state);
static int m12_is_csb_original_save_basename(const char* name);
static void m12_save_config(M12_StartupMenuState* state);
static void m12_scan_startup_asset_status(M12_StartupMenuState* state,
                                          M12_Config* config,
                                          int hasExplicitDataDirOverride,
                                          const char* gameId,
                                          int scanAllGames,
                                          int looseFilesOnlyAssetScan,
                                          M12_AssetStatusScanProgressFn progressFn,
                                          void* progressUserData);
static int m12_startup_data_dir_is_game_leaf(const char* dataDir);
static void m12_apply_loaded_config(M12_StartupMenuState* state,
                                    const char* dataDirOverride,
                                    const char* gameId,
                                    const M12_StartupMenuInitOptions* options);
static void m12_begin_data_dir_browse(M12_StartupMenuState* state);
static void m12_begin_unicode_font_browse(M12_StartupMenuState* state);
static void m12_begin_artpack_browse(M12_StartupMenuState* state);
static void m12_export_save_manifest_json(M12_StartupMenuState* state);
static void m12_export_save_settings_action(M12_StartupMenuState* state);
static void m12_export_save_browser_settings_action(M12_StartupMenuState* state);
static void m12_import_save_manifest_json(M12_StartupMenuState* state);
static void m12_draw_game_card_flow_view(const M12_StartupMenuState* state,
                                         unsigned char* framebuffer,
                                         int framebufferWidth,
                                         int framebufferHeight,
                                         const M12_MenuEntry* entry);
int M11_GameView_ExportQuickSaveAsDM1PC34(const char* quickSavePath,
                                          const char* exportPath);
const char *m12_localized_main_label(int index);
const char *m12_localized_extras_label(int index);

static const char* g_aspectRatios[] = {_("ORIGINAL"), "4:3", "16:9", "16:10", "32:9", "21:9"};
typedef struct {
    int width;
    int height;
    const char* label;
} M12_ResolutionSize;

#define M12_RES_SIZE(w, h) {w, h, #w "x" #h}
static const M12_ResolutionSize g_resolutionSizes[] = {
    M12_RES_SIZE(320, 200),
    M12_RES_SIZE(640, 400),
    M12_RES_SIZE(800, 600),
    M12_RES_SIZE(1024, 768),
    M12_RES_SIZE(1280, 960),
    M12_RES_SIZE(1600, 1000),
    M12_RES_SIZE(1920, 1080),
    M12_RES_SIZE(2560, 1440),
    M12_RES_SIZE(3200, 2000),
    M12_RES_SIZE(3840, 2160),
    M12_RES_SIZE(3840, 1080),
    M12_RES_SIZE(5120, 1440),
    M12_RES_SIZE(7680, 2160),
    M12_RES_SIZE(2560, 1080),
    M12_RES_SIZE(3440, 1440),
    M12_RES_SIZE(4096, 2160),
    M12_RES_SIZE(1920, 1200),
    M12_RES_SIZE(2560, 1600),
    M12_RES_SIZE(3840, 1600),
    M12_RES_SIZE(5120, 2160)
};
#undef M12_RES_SIZE
_Static_assert(sizeof(g_resolutionSizes) / sizeof(g_resolutionSizes[0]) == M12_RES_COUNT,
               "Every stored resolution needs a launcher entry");
/* UI language cycle.  Order = display order in the LANGUAGE row.
 * Codes are also used to resolve `po/startup-menu.<code>.po` at runtime.
 * Codes match the second column of the dm1.<lang>.po locale list.
 *
 * Fallback behaviour (see m12_resolve_catalog_path):
 *   - localeIndex 0 (EN) and missing .po files fall through to the English
 *     source string; we don't crash, just show the key.
 *   - SV is the only language with substantial translations today; other
 *     locales get populated as the i18n sweep progresses.
 */
static const char* g_languages[] = {
    _("EN"), _("SV"), _("FR"), _("DE"), _("JA"), _("ZH"),
    _("CS"), _("DA"), _("ES"), _("FI"), _("HU"), _("IT"),
    _("KO"), _("NL"), _("NO"), _("PL"), _("PT"), _("RU"), _("TR"), _("ID"),
    _("AUTO")
};
static const char* g_languageNames[] = {
    _("ENGLISH"), _("SVENSKA"), _("FRANÇAIS"), _("DEUTSCH"), _("日本語"), _("简体中文"),
    _("ČEŠTINA"), _("DANSK"), _("ESPAÑOL"), _("SUOMI"), _("MAGYAR"), _("ITALIANO"),
    _("한국어"), _("NEDERLANDS"), _("NORSK BOKMÅL"), _("POLSKI"), _("PORTUGUÊS"),
    _("РУССКИЙ"), _("TÜRKÇE"), _("BAHASA INDONESIA"), _("AUTO")
};
enum { M12_UI_LANGUAGE_COUNT = (int)(sizeof(g_languages) / sizeof(g_languages[0])) };
enum { M12_UI_LANGUAGE_AUTO_INDEX = M12_UI_LANGUAGE_COUNT - 1 };
static const char* g_cheatsToggle[] = {_("OFF"), _("ON")};
static const char* g_speedLabels[] = {_("SLOWER"), _("NORMAL"), _("FASTER")};
/* M11_SCALE_STRETCH is a legacy ABI name.  Its implementation still computes
 * an aspect-preserving FIT rectangle; it merely bypasses integer snapping.
 * Do not expose it as "STRETCH" — that suggests a distorted presentation
 * Firestaff deliberately never performs. */
static const char* g_scaleModes[] = {
    "1X", "2X", "3X", "4X", _("FIT"), _("FIT SMOOTH")
};
/* Keep this in the renderer enum's order.  "ORIGINAL" means the actual
 * source framebuffer ratio (for example 320x200 = 8:5), not a request to
 * stretch it.  M11_Render_ComputePresentationRect FITs every one of these
 * choices and leaves bars rather than distorting the game picture. */
static const char* g_displayAspectModes[] = {
    "4:3", "16:9", _("ORIGINAL"), "16:10", "32:9"
};
static const char* g_toggleModes[] = {_("OFF"), _("ON")};
static const char* g_scalingFilters[] = {_("NEAREST"), _("LINEAR"), "FSR 1", "REAL-ESRGAN"};
static const char* g_rendererBackendLabels[] = {_("AUTO"), _("SOFTWARE"), _("SDL"), _("OPENGL"), _("VULKAN")};
static const char* g_rendererBackendAvailable[] = {_("AVAILABLE"), _("AVAILABLE"), _("AVAILABLE"), _("UNAVAILABLE"), _("UNAVAILABLE")};
static const char* g_viewportStyleLabels[] = {_("ORIGINAL"), _("EXPANDED"), _("WIDESCREEN")};
static const char* g_inputModeLabels[] = {_("AUTO"), _("KEYBOARD+MOUSE"), _("TOUCH"), _("GAMEPAD")};
static const char* g_touchControlsLabels[] = {_("OFF"), _("MINIMAL"), _("FULL"), _("LARGE")};
static const char* g_movementModeLabels[] = {_("ORIGINAL"), _("FAST"), _("SMOOTH")};
static const char* g_debugOverlayLabels[] = {_("OFF"), _("COORDS"), _("QUEUE"), _("DRAW ORDER")};
static const char* g_developerGatesLabels[] = {_("OFF"), _("QUICK"), _("FULL")};
static const char* g_colorblindModes[] = {_("OFF"), _("DEUT"), _("PROT"), _("TRIT")};
static const char* g_themeLabels[] = {_("CLASSIC"), _("DARK"), _("AMIGA"), _("CGA")};
static const char* g_bgPresetLabels[] = {_("STATIC"), _("DUNGEON"), _("TORCH"), _("STARS")};
static const char* g_soundtrackLabels[] = {_("ORIGINAL"), _("REMASTERED"), _("CUSTOM")};

int M12_GameOptions_SpeedHotkeysEnabled(const M12_GameOptions* opts) {
    if (!opts) {
        return 0;
    }
    return opts->cheatsEnabled ? 1 : 0;
}

/* A direct disk image is an explicit media choice, not an AUTO-platform
 * inventory root.  In particular a CSB Atari ST image often sits beside an
 * authentic FM Towns archive.  Scanning the image needs its parent directory
 * for the native container reader, but retaining AUTO afterwards lets the
 * cross-platform priority select that sibling archive and violates the
 * user's selected source ownership. */
static void m12_apply_explicit_media_architecture(M12_StartupMenuState* state,
                                                  const char* dataDir,
                                                  const char* gameId) {
    const char* extension;
    int versionIndex;
    size_t i;
    static const char* const atariExtensions[] = { ".st", ".stx", ".msa" };

    if (!state || !dataDir || !gameId || strcmp(gameId, "csb") != 0 ||
        !FSP_FileExists(dataDir) || FSP_DirExists(dataDir)) {
        return;
    }
    extension = strrchr(dataDir, '.');
    if (!extension) {
        return;
    }
    for (i = 0U; i < sizeof(atariExtensions) / sizeof(atariExtensions[0]); ++i) {
        if (SDL_strcasecmp(extension, atariExtensions[i]) == 0) {
            versionIndex = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                &state->assetStatus, "csb", M12_ARCH_ATARI_ST);
            if (versionIndex >= 0) {
                state->gameOptions[1].architectureIndex = M12_ARCH_ATARI_ST;
                state->gameOptions[1].versionIndex = versionIndex;
            }
            return;
        }
    }
}

int M12_PresentationMode_AllowsResolutionChoice(int presentationMode) {
    /* These modes share a 640x400 minimum at launch. Original mode
     * retains native game rendering with the selected host output size. */
    return presentationMode == M12_PRESENTATION_V20_FILTERED ||
           presentationMode == M12_PRESENTATION_V21_UPSCALED ||
           presentationMode == M12_PRESENTATION_V22_MODERN;
}

int M12_CycleAspect(int aspect, int delta, int allowWide) {
    /* Keep the persisted 32:9 index and cycle 21:9 before it. */
    static const int wideOrder[] = { M12_ASPECT_ORIGINAL, M12_ASPECT_4_3,
        M12_ASPECT_16_9, M12_ASPECT_16_10, M12_ASPECT_21_9, M12_ASPECT_32_9 };
    if (!allowWide) {
        if (aspect < 0 || aspect >= M12_ASPECT_21_9) aspect = M12_ASPECT_ORIGINAL;
        return m12_cycle_index(aspect, delta, M12_ASPECT_21_9);
    }
    int index=0;
    for (int i=0;i<M12_ASPECT_COUNT;i++) if (wideOrder[i]==aspect) index=i;
    return wideOrder[m12_cycle_index(index,delta,M12_ASPECT_COUNT)];
}

/* 21:9, 32:9 and DCI 4K targets need a Modern presenter that keeps the
 * HUD proportions. Nexus has no authenticated Modern presenter. */
int M12_AllowsWideOutput(int gameSlot, int presentationMode) {
    return presentationMode == M12_PRESENTATION_V22_MODERN &&
           (gameSlot == M12_GAME_SELECT_DM1 || gameSlot == M12_GAME_SELECT_CSB ||
            gameSlot == M12_GAME_SELECT_DM2 || gameSlot == M12_GAME_SELECT_THERON);
}

static int m12_theron_modern_limit(int resolution);
int M12_Resolution_ForGame(int resolution, int gameSlot, int presentationMode) {
    resolution = m12_clamp_index(resolution, M12_RES_COUNT);
    if (!M12_AllowsWideOutput(gameSlot, presentationMode)) {
        return resolution >= M12_RES_3840x1080 ? M12_RES_3840x2160 : resolution;
    }
    if (g_resolutionSizes[resolution].height > 2160 ||
        g_resolutionSizes[resolution].width * g_resolutionSizes[resolution].height > 7680 * 2160 ||
        g_resolutionSizes[resolution].width * 9 > g_resolutionSizes[resolution].height * 32) {
        return M12_RES_3840x1080;
    }
    return gameSlot == M12_GAME_SELECT_THERON ? m12_theron_modern_limit(resolution) : resolution;
}

int M12_CycleResolution(int resolution, int delta, int gameSlot, int presentationMode) {
    resolution = M12_Resolution_ForGame(resolution, gameSlot, presentationMode);
    if (M12_AllowsWideOutput(gameSlot, presentationMode)) {
        /* Cycle DCI 4K after UHD without changing persisted resolution IDs. */
        static const int order[] = {
            M12_RES_320x200, M12_RES_640x400, M12_RES_800x600, M12_RES_1024x768,
            M12_RES_1280x960, M12_RES_1600x1000, M12_RES_1920x1080, M12_RES_1920x1200,
            M12_RES_2560x1440, M12_RES_2560x1600,
            M12_RES_3200x2000, M12_RES_3840x2160, M12_RES_4096x2160, M12_RES_3840x1080,
            M12_RES_5120x1440, M12_RES_7680x2160, M12_RES_2560x1080, M12_RES_3440x1440,
            M12_RES_3840x1600, M12_RES_5120x2160
        };
        _Static_assert(sizeof order / sizeof order[0] == M12_RES_COUNT, "Resolution cycle must be complete");
        for (int i=0; i<M12_RES_COUNT; i++) {
            if (order[i]==resolution) {
                int next = i;
                do {
                    next = m12_cycle_index(next,delta,M12_RES_COUNT);
                } while (M12_Resolution_ForGame(order[next], gameSlot, presentationMode) != order[next]);
                return order[next];
            }
        }
    }
    do {
        resolution = m12_cycle_index(resolution, delta, M12_RES_COUNT);
    } while (M12_Resolution_ForGame(resolution, gameSlot, presentationMode) != resolution);
    return resolution;
}

const char* M12_AspectRatio_Label(int aspect) {
    return g_aspectRatios[m12_clamp_index(aspect, M12_ASPECT_COUNT)];
}

const char* M12_Resolution_Label(int resolution) {
    return g_resolutionSizes[m12_clamp_index(resolution, M12_RES_COUNT)].label;
}

int M12_Resolution_Dimensions(int resolution, int* outWidth, int* outHeight) {
    resolution = m12_clamp_index(resolution, M12_RES_COUNT);
    if (outWidth) {
        *outWidth = g_resolutionSizes[resolution].width;
    }
    if (outHeight) {
        *outHeight = g_resolutionSizes[resolution].height;
    }
    return 1;
}

int M12_GameOptions_RowLockedByMode(int row, int presentationMode) {
    (void)row;
    (void)presentationMode;
    /* Aspect ratio and output resolution are host-presentation choices, not
     * changes to the game data.  They remain available in Original mode;
     * the renderer always FITs the source image into that target rectangle,
     * preserving its native geometry with letter/pillarboxing as needed. */
    return 0;
}

static int m12_cycle_presentation_mode(int presentationMode, int delta) {
    int count = M12_PRESENTATION_MODE_COUNT;
    int next = m12_clamp_index(presentationMode, count) +
               (delta < 0 ? -1 : 1);
    if (next < 0) next = count - 1;
    if (next >= count) next = 0;
    return next;
}

/* Presentation cards are promises, not merely labels.  Their policy affects
 * only host presentation, never simulation, source pixels, or game data.
 * Original uses source geometry, integer pixels and nearest sampling; Modern
 * retains source geometry but permits a smooth high-resolution viewport.
 * Custom intentionally never calls this helper, preserving user choices. */
static void m12_apply_presentation_card_preset(M12_StartupMenuState* state,
                                               int presentationMode) {
    if (!state) return;
    if (presentationMode == M12_PRESENTATION_V1_ORIGINAL) {
        state->settings.scaleModeIndex = 4;      /* FIT */
        state->settings.displayAspectMode = 2;   /* source/content */
        state->settings.integerScaling = 1;
        state->settings.scalingFilterIndex = 0;  /* nearest */
    } else {
        state->settings.scaleModeIndex = 5;      /* FIT SMOOTH */
        state->settings.displayAspectMode = 2;   /* source/content */
        state->settings.integerScaling = 0;
        state->settings.scalingFilterIndex = 1;  /* linear */
    }
}

static void m12_init_game_options(M12_GameOptions* opts) {
    if (!opts) {
        return;
    }
    opts->presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    opts->versionIndex = 0;
    opts->usePatch = 0;
    opts->languageIndex = 0;
    opts->cheatsEnabled = 0;
    opts->gameSpeed = 1; /* index into g_speedLabels: NORMAL */
    opts->aspectRatio = 0;
    opts->resolution = 0;
}

static FS_Language m12_fs_language_from_menu_index(int index) {
    switch (m12_clamp_index(index, M12_UI_LANGUAGE_COUNT)) {
        case 1: return FS_LANG_SV;
        case 2: return FS_LANG_FR;
        case 3: return FS_LANG_DE;
        case 4: return FS_LANG_JA;
        case 5: return FS_LANG_ZH;
        case 6: return FS_LANG_CS;
        case 7: return FS_LANG_DA;
        case 8: return FS_LANG_ES;
        case 9: return FS_LANG_FI;
        case 10: return FS_LANG_HU;
        case 11: return FS_LANG_IT;
        case 12: return FS_LANG_KO;
        case 13: return FS_LANG_NL;
        case 14: return FS_LANG_NO;
        case 15: return FS_LANG_PL;
        case 16: return FS_LANG_PT;
        case 17: return FS_LANG_RU;
        case 18: return FS_LANG_TR;
        case 19: return FS_LANG_ID;
        case M12_UI_LANGUAGE_AUTO_INDEX:
            return fs_l10n_detect_system_language();
        case 0:
        default: return FS_LANG_EN;
    }
}

static int m12_menu_index_from_fs_language(FS_Language language) {
    int index;
    for (index = 0; index < M12_UI_LANGUAGE_COUNT; ++index) {
        if (m12_fs_language_from_menu_index(index) == language) {
            return index;
        }
    }
    return 0;
}

static int m12_resolved_locale_index(int index) {
    if (index == M12_UI_LANGUAGE_AUTO_INDEX) {
        return m12_menu_index_from_fs_language(
            fs_l10n_detect_system_language());
    }
    return m12_clamp_index(index, M12_UI_LANGUAGE_COUNT);
}

static int m12_language_popup_index(const M12_StartupMenuState* state) {
    if (state && !state->languageExplicit) {
        return M12_UI_LANGUAGE_AUTO_INDEX;
    }
    return state ? m12_clamp_index(state->settings.languageIndex,
                                   M12_UI_LANGUAGE_COUNT) : 0;
}

static void m12_sync_l10n_language(const M12_StartupMenuState* state) {
    int index = state ? state->settings.languageIndex : 0;
    /* AUTO is a policy, not the last concrete language previously stored in
     * the settings struct.  Resolve it from the operating-system locale each
     * time the menu state is synchronised; otherwise switching back to AUTO
     * can leave the renderer in the previously selected language. */
    if (state && !state->languageExplicit) {
        index = M12_UI_LANGUAGE_AUTO_INDEX;
    }
    fs_l10n_set_language(m12_fs_language_from_menu_index(index));
}

/* ReDMCSB FILENAME.C:44-52,84-104 selects EN/FR/DE native worlds.
 * UI locale indexes are independent of this three-way media policy. */
static int m12_dm1_dungeon_language(const M12_StartupMenuState* state) {
    int index=state ? state->gameOptions[0].languageIndex : 0;
    if (index==M12_UI_LANGUAGE_AUTO_INDEX) index=m12_resolved_locale_index(index);
    return index==2 ? 1 : index==3 ? 2 : 0;
}

static void m12_request_dm1_language_scan(M12_StartupMenuState* state);

static void m12_cycle_game_opt_with_mode(M12_GameOptions* opts, int row, int delta, int presentationMode, int gameSlot) {
    if (!opts) {
        return;
    }
    (void)presentationMode;
    switch (row) {
        case M12_GAME_OPT_ROW_PRESENTATION:
            opts->presentationModeIndex = m12_cycle_presentation_mode(
                opts->presentationModeIndex, delta);
            break;
        case M12_GAME_OPT_ROW_ARCHITECTURE:
            break;
        case M12_GAME_OPT_ROW_VERSION:
            break;
        case M12_GAME_OPT_ROW_PATCH:
            /* No source-backed patch set is defined for the supported game
             * editions yet. Keep legacy config readable, but do not let the
             * menu claim that runtime behavior changed when it did not. */
            (void)delta;
            break;
        case M12_GAME_OPT_ROW_LANGUAGE:
            opts->languageIndex = m12_cycle_index(opts->languageIndex,
                                                  delta,
                                                  M12_UI_LANGUAGE_COUNT);
            break;
        case M12_GAME_OPT_ROW_CHEATS:
            opts->cheatsEnabled = m12_cycle_index(opts->cheatsEnabled, delta, 2);
            if (!opts->cheatsEnabled) {
                opts->gameSpeed = 1; /* reset to NORMAL when cheats disabled */
            }
            break;
        case M12_GAME_OPT_ROW_SPEED:
            if (opts->cheatsEnabled) {
                opts->gameSpeed = m12_cycle_index(opts->gameSpeed, delta, 3);
            }
            break;
        case M12_GAME_OPT_ROW_ASPECT:
            opts->aspectRatio = M12_CycleAspect(opts->aspectRatio, delta,
                M12_AllowsWideOutput(gameSlot, opts->presentationModeIndex));
            break;
        case M12_GAME_OPT_ROW_RESOLUTION:
            opts->resolution = M12_CycleResolution(opts->resolution, delta, gameSlot,
                opts->presentationModeIndex);
            break;
        default:
            break;
    }
    opts->resolution = M12_Resolution_ForGame(opts->resolution, gameSlot,
                                               opts->presentationModeIndex);
}

static void m12_enforce_mode_constraints(M12_GameOptions* opts, int presentationMode) {
    if (!opts) {
        return;
    }
    (void)presentationMode;
    /* Original mode preserves source data and native rendering.  Do not
     * overwrite the player's output aspect/resolution: both are safe FIT
     * presentation controls and never stretch the source framebuffer. */
    /* Game-specific launch gates live in M12_StartupMenu_GetLaunchIntent().
     * Nexus V2 presentation has no authenticated retail owner in the supplied
     * corpus; keep the V1/source state separate and leave Saturn presentation
     * capture-gated rather than selecting a generated fallback. */
}

static void m12_clamp_game_options(M12_GameOptions* opts) {
    if (!opts) {
        return;
    }
    opts->presentationModeIndex = m12_clamp_index(
        opts->presentationModeIndex, M12_PRESENTATION_MODE_COUNT);
    opts->architectureIndex = m12_clamp_index(
        opts->architectureIndex, M12_ARCH_COUNT);
    if (opts->versionIndex < 0) {
        opts->versionIndex = 0;
    }
    opts->usePatch = m12_clamp_index(opts->usePatch, 2);
    opts->languageIndex = m12_clamp_index(opts->languageIndex,
                                          M12_UI_LANGUAGE_COUNT);
    opts->cheatsEnabled = m12_clamp_index(opts->cheatsEnabled, 2);
    if (opts->cheatsEnabled) {
        opts->gameSpeed = m12_clamp_index(opts->gameSpeed, 3);
    } else {
        opts->gameSpeed = 1;
    }
    opts->aspectRatio = m12_clamp_index(opts->aspectRatio, M12_ASPECT_COUNT);
    opts->resolution = m12_clamp_index(opts->resolution, M12_RES_COUNT);
}

static const M12_MenuEntry g_entryTemplate[] = {
    {.title = _("DUNGEON MASTER"), .gameId = "dm1", .kind = M12_MENU_ENTRY_GAME, .sourceKind = M12_MENU_SOURCE_BUILTIN_CATALOG, .available = 0},
    {.title = _("CHAOS STRIKES BACK"), .gameId = "csb", .kind = M12_MENU_ENTRY_GAME, .sourceKind = M12_MENU_SOURCE_BUILTIN_CATALOG, .available = 0},
    {.title = _("DUNGEON MASTER II"), .gameId = "dm2", .kind = M12_MENU_ENTRY_GAME, .sourceKind = M12_MENU_SOURCE_BUILTIN_CATALOG, .available = 0},
    {.title = _("DUNGEON MASTER NEXUS"), .gameId = "nexus", .kind = M12_MENU_ENTRY_GAME, .sourceKind = M12_MENU_SOURCE_BUILTIN_CATALOG, .available = 0},
    /* PC Engine release; availability is based on authentic Track 02 media. */
    {.title = _("THERON'S QUEST"), .gameId = "theron", .kind = M12_MENU_ENTRY_GAME, .sourceKind = M12_MENU_SOURCE_BUILTIN_CATALOG, .available = 0},
    {.title = _("CSB UTILITY DISK (FM TOWNS)"), .gameId = "csb", .kind = M12_MENU_ENTRY_CSB_FMTOWNS_UTILITY, .sourceKind = M12_MENU_SOURCE_SYSTEM, .available = 1},
    {.title = _("CSB UTILITY DISK — HINT ORACLE"), .gameId = "csb-hint-oracle", .kind = M12_MENU_ENTRY_CSB_HINT_ORACLE, .sourceKind = M12_MENU_SOURCE_SYSTEM, .available = 0},
    {.title = _("MUSEUM OF LORE"), .gameId = NULL, .kind = M12_MENU_ENTRY_MUSEUM, .sourceKind = M12_MENU_SOURCE_SYSTEM, .available = 1},
    {.title = _("SETTINGS"), .gameId = NULL, .kind = M12_MENU_ENTRY_SETTINGS, .sourceKind = M12_MENU_SOURCE_SYSTEM, .available = 1}
};

typedef struct {
    const char* title;
    const char* subtitle;
    const char* pages[3][5];
    int pageCount;
} M12_MuseumCategory;

static const M12_MuseumCategory g_museumCategories[M12_MUSEUM_CATEGORY_COUNT] = {
    {
        _("DUNGEON MASTER"),
        _("THE ORIGINAL DUNGEON CRAWL"),
        {
            {_("1987 FTL GAMES"), _("CHAMPIONS ENTER THE DUNGEON"), _("FOUR PORTRAITS BECOME A PARTY"), _("THE FIRESTAFF IS THE CENTRAL RELIC"), _("REAL TIME PRESSURE DEFINES THE LEGEND")},
            {_("KEY LORE THREADS"), _("LORD CHAOS SHATTERS ORDER"), _("THE GREY LORD IS DIVIDED"), _("RA RETURNS AS MASTER OF BALANCE"), _("THE DUNGEON IS BOTH TEST AND PRISON")},
            {_("PRESERVATION NOTES"), _("PC AND ATARI ST LINEAGE MATTERS"), _("GRAPHICS DAT AND DUNGEON DAT ARE VERIFIED"), _("HASHED ORIGINAL DATA STAYS USER SUPPLIED"), _("FIRESTAFF RECORDS EVIDENCE NOT GUESSWORK")}
        },
        3
    },
    {
        _("CHAOS STRIKES BACK"),
        _("THE CHAMPIONS RETURN"),
        {
            {_("EXPANSION AND SEQUEL DESIGN"), _("DUNGEON MASTER SYSTEMS BECOME DENSER"), _("THE CORBUM QUEST REPLACES SIMPLE DESCENT"), _("FOUR PATHS TEST MASTERY"), _("CSB REWARDS MAP MEMORY AND NERVE")},
            {_("LORE SHAPE"), _("CHAOS STILL CASTS A LONG SHADOW"), _("THE PLAYER HUNTS CORBUM MATERIAL"), _("RETURNING CHAMPIONS FACE A HARDER MAZE"), _("THE WORLD FEELS OLDER AND LESS SAFE")},
            {_("ARCHIVE STATUS"), _("CSBGRAPH DAT AND CSB DAT ARE TRACKED"), _("VERSION SLOTS USE HASH EVIDENCE"), _("LAUNCHER SHOWS READY ONLY WHEN MATCHED"), _("MUSEUM CONTENT STAYS STATIC AND BOUNDED")}
        },
        3
    },
    {
        _("DUNGEON MASTER II"),
        _("THE LEGEND OUTSIDE THE FIRST DUNGEON"),
        {
            {_("THE SKULLKEEP ERA"), _("THE SERIES MOVES BEYOND THE ORIGINAL MAZE"), _("OUTDOOR AND SHOP SPACES EXPAND THE FORM"), _("MINIONS AND WEATHER CHANGE THE RHYTHM"), _("DM2 KEEPS THE PARTY SURVIVAL CORE")},
            {_("LORE SHAPE"), _("TECHNOLOGY AND MAGIC SHARE THE STAGE"), _("THE WORLD IS BROADER THAN MOUNT ANAIAS"), _("THE PLAYER ASSEMBLES AND SURVIVES"), _("THE TONE IS STRANGER AND MORE MECHANICAL")},
            {_("ARCHIVE STATUS"), _("DM2GRAPHICS DAT AND DM2DUNGEON DAT ARE TRACKED"), _("SUPPORTED VERSIONS CAN GROW OVER TIME"), _("CONTENT HERE IS A GUIDE NOT A DATA DUMP"), _("BINARY ASSETS REMAIN OUTSIDE THIS PASS")}
        },
        3
    },
    {
        _("FIRESTAFF PROJECT"),
        _("ABOUT AND CREDITS"),
        {
            {_("PROJECT PURPOSE"), _("OPEN DUNGEON MASTER ENGINE"), _("DETERMINISTIC MODULAR MUSEUM GRADE"), _("ORIGINAL DATA IS VERIFIED NOT BUNDLED"), _("V1 PRESERVES BASELINE BEHAVIOUR")},
            {_("CREDITS"), _("DANIEL NYLANDER 2026 GITHUB.COM/YEAGER/FIRESTAFF"), _("FTL GAMES AND SOFTWARE HEAVEN CREATED THE ORIGINALS"), _("CHRISTOPHE FONTANEL DOCUMENTED VITAL HISTORY"), _("REDMCSB SKPROJECT SDL3 ZLIB DMWEB")},
            {_("PROJECT BOUNDARIES"), _("NO CLAIM OF OFFICIAL AFFILIATION"), _("USER SUPPLIED RETAIL DATA IS REQUIRED"), _("REGRESSION PROBES GUARD MENU STABILITY"), _("TRACKED TEXT STAYS ENGLISH IN THE REPO")}
        },
        3
    },
    {
        _("TECHNICAL ARCHIVE"),
        _("SOURCE EVIDENCE AND VERIFICATION"),
        {
            {_("EVIDENCE MODEL"), _("KNOWN FILES ARE MATCHED BY HASH"), _("VERSION MATRICES STAY EXPLICIT"), _("RUNTIME PATHS REPORT MISSING DATA SAFELY"), _("NO SILENT FALLBACK TO UNKNOWN ORIGINALS")},
            {_("STARTUP MENU"), _("KEYBOARD INPUT IS BOUNDED"), _("MOUSE HITS ROUTE THROUGH SHARED STATE"), _("UNKNOWN KEYS ARE NO OPS"), _("ESCAPE RETURNS BEFORE EXITING")},
            {_("FUTURE MUSEUM WORK"), _("ADD MANUAL EXCERPT REFERENCES"), _("ADD INTERVIEW AND TIMELINE SOURCES"), _("ADD SMALL CURATED SCREEN PANELS"), _("KEEP LARGE ASSETS OUT UNTIL LICENSED")}
        },
        3
    }
};

typedef struct {
    char ch;
    unsigned char rows[7];
} M12_Glyph;

typedef struct {
    int scale;
    int tracking;
    unsigned char color;
    int shadowDx;
    int shadowDy;
    unsigned char shadowColor;
} M12_TextStyle;

static const M12_Glyph g_font[] = {
    {' ', {0, 0, 0, 0, 0, 0, 0}},
    {'-', {0, 0, 0, 31, 0, 0, 0}},
    {'.', {0, 0, 0, 0, 0, 12, 12}},
    {':', {0, 12, 12, 0, 12, 12, 0}},
    {'%', {25, 26, 2, 4, 8, 11, 19}},
    {'/', {1, 1, 2, 4, 8, 16, 16}},
    {'>', {1, 2, 4, 8, 4, 2, 1}},
    {'0', {14, 17, 19, 21, 25, 17, 14}},
    {'1', {4, 12, 4, 4, 4, 4, 14}},
    {'2', {14, 17, 1, 2, 4, 8, 31}},
    {'3', {30, 1, 1, 14, 1, 1, 30}},
    {'4', {2, 6, 10, 18, 31, 2, 2}},
    {'5', {31, 16, 16, 30, 1, 1, 30}},
    {'6', {14, 16, 16, 30, 17, 17, 14}},
    {'7', {31, 1, 2, 4, 8, 8, 8}},
    {'8', {14, 17, 17, 14, 17, 17, 14}},
    {'9', {14, 17, 17, 15, 1, 1, 14}},
    {'A', {14, 17, 17, 31, 17, 17, 17}},
    {'B', {30, 17, 17, 30, 17, 17, 30}},
    {'C', {14, 17, 16, 16, 16, 17, 14}},
    {'D', {30, 17, 17, 17, 17, 17, 30}},
    {'E', {31, 16, 16, 30, 16, 16, 31}},
    {'F', {31, 16, 16, 30, 16, 16, 16}},
    {'G', {14, 17, 16, 23, 17, 17, 14}},
    {'H', {17, 17, 17, 31, 17, 17, 17}},
    {'I', {31, 4, 4, 4, 4, 4, 31}},
    {'J', {7, 2, 2, 2, 18, 18, 12}},
    {'K', {17, 18, 20, 24, 20, 18, 17}},
    {'L', {16, 16, 16, 16, 16, 16, 31}},
    {'M', {17, 27, 21, 17, 17, 17, 17}},
    {'N', {17, 25, 21, 19, 17, 17, 17}},
    {'O', {14, 17, 17, 17, 17, 17, 14}},
    {'P', {30, 17, 17, 30, 16, 16, 16}},
    {'Q', {14, 17, 17, 17, 21, 18, 13}},
    {'R', {30, 17, 17, 30, 20, 18, 17}},
    {'S', {15, 16, 16, 14, 1, 1, 30}},
    {'T', {31, 4, 4, 4, 4, 4, 4}},
    {'U', {17, 17, 17, 17, 17, 17, 14}},
    {'V', {17, 17, 17, 17, 17, 10, 4}},
    {'W', {17, 17, 17, 17, 21, 27, 17}},
    {'X', {17, 17, 10, 4, 10, 17, 17}},
    {'Y', {17, 17, 10, 4, 4, 4, 4}},
    {'Z', {31, 1, 2, 4, 8, 16, 31}}
};

static const char* g_presentationModes[] = {
    "ORIGINAL (V1)",
    "FILTERED (V2.0)",
    "UPSCALED (V2.1)",
    "MODERN ART (V2.2)"
};
static const char* g_windowModes[] = {_("WINDOWED"), _("MAXIMIZED"), _("FULLSCREEN")};

static const M12_TextStyle g_textSmall = {1, 1, M12_COLOR_WHITE, 0, 0, M12_COLOR_BLACK};
static const M12_TextStyle g_textSmallMuted = {1, 1, M12_COLOR_LIGHT_GRAY, 0, 0, M12_COLOR_BLACK};
static const M12_TextStyle g_textSmallAccent = {1, 1, M12_COLOR_LIGHT_CYAN, 0, 0, M12_COLOR_BLACK};
static const M12_TextStyle g_textSmallShadow = {1, 1, M12_COLOR_WHITE, 1, 1, M12_COLOR_BLACK};
static const M12_TextStyle g_textMediumShadow = {2, 1, M12_COLOR_WHITE, 1, 1, M12_COLOR_BLACK};
static const M12_TextStyle g_textTitleShadow = {4, 1, M12_COLOR_YELLOW, 2, 2, M12_COLOR_MAROON};

static int g_m12_active_font_scale = 1;
static int g_m12_active_high_contrast = 0;

/* Group 7: M12 extras views (bestiary / item encyclopedia / screenshot
 * gallery) draw a small subtitle in the hero area.  The hero is then
 * overpainted by m12_apply_graphics_overlay mode 1 (LCYAN border +
 * BLACK fill frame at y=34-680), so the subtitle needs to be re-drawn
 * AFTER the overlay.  The view_modern functions store the subtitle
 * text in these static buffers; M12_StartupMenu_Draw calls
 * m12_draw_extras_subtitle_overlay after m12_apply_graphics_overlay
 * to redraw it on top.  Buffer size matches the largest subBuf/tabBuf
 * declared in the per-view draw functions (256 bytes for tabBuf). */
static char g_m12_extras_subtitle_buf[256];
static int  g_m12_extras_subtitle_active = 0;
static int  g_m12_extras_subtitle_x_offset = 14;
static int  g_m12_extras_subtitle_y_offset = 14;
static const M12_TextStyle* g_m12_extras_subtitle_style = &g_textSmallShadow;

/* Optional right-aligned subtitle text (e.g. screenshot gallery index) */
static char g_m12_extras_subtitle_right_buf[32];
static int  g_m12_extras_subtitle_right_active = 0;

static int m12_effective_text_scale(int baseScale) {
    int scale = baseScale;
    if (scale <= 0) {
        return 1;
    }
    if (g_m12_active_font_scale > 1 && scale < 4) {
        scale += g_m12_active_font_scale - 1;
        if (scale > 4) {
            scale = 4;
        }
    }
    return scale;
}

static unsigned char m12_presented_color(unsigned char color) {
    if (!g_m12_active_high_contrast) {
        return color;
    }
    switch (color) {
        case M12_COLOR_BLACK:
            return M12_COLOR_BLACK;
        case M12_COLOR_NAVY:
        case M12_COLOR_MAROON:
        case M12_COLOR_BROWN:
        case M12_COLOR_DARK_GRAY:
            return M12_COLOR_BLACK;
        case M12_COLOR_YELLOW:
            return M12_COLOR_YELLOW;
        case M12_COLOR_LIGHT_CYAN:
        case M12_COLOR_CYAN:
            return M12_COLOR_LIGHT_CYAN;
        default:
            return M12_COLOR_WHITE;
    }
}

typedef enum {
    M12_TEXT_EYEBROW = 0,
    M12_TEXT_SELECT_DESTINATION,
    M12_TEXT_SETTINGS_TITLE,
    M12_TEXT_STATUS,
    M12_TEXT_LAUNCHER_DESTINATIONS,
    M12_TEXT_DATA_DIR,
    M12_TEXT_MAIN_FOOTER,
    M12_TEXT_PERSISTED_OPTIONS,
    M12_TEXT_LANGUAGE,
    M12_TEXT_PRESENTATION_MODE,
    M12_TEXT_RENDERER_BACKEND,
    M12_TEXT_RENDERER_BACKEND_UNAVAILABLE,
    M12_TEXT_WINDOW_MODE,
    M12_TEXT_SETTINGS_SAVED,
    M12_TEXT_SETTINGS_FOOTER,
    M12_TEXT_MESSAGE_FOOTER,
    M12_TEXT_READY_TO_LAUNCH,
    M12_TEXT_ESC_RETURNS_TO_MENU,
    M12_TEXT_VALIDATOR_SCAFFOLD_ONLY,
    M12_TEXT_ADD_VERIFIED_RETAIL_HASHES,
    M12_TEXT_GAME_DATA_NOT_FOUND,
    M12_TEXT_CHECK_FIRESTAFF_DATA_DIR,
    M12_TEXT_ORIGINAL_FILES_NOT_FOUND,
    M12_TEXT_COPY_RETAIL_FILES_INTO,
    M12_TEXT_ART_SLOT_READY,
    M12_TEXT_ART_SLOT_EMPTY,
    M12_TEXT_DROP_ART_INTO_SLOT,
    M12_TEXT_CARD_ART_ACTIVE,
    M12_TEXT_CARD_ART_SLOT,
    M12_TEXT_ARCHIVE_TOOL_REQUIRED,
    M12_TEXT_ARCHIVE_TOOL_DETAILS,
    M12_TEXT_RESCAN_GAME_DATA,
    M12_TEXT_ARCHIVE_SCAN_DISABLED,
    M12_TEXT_ARCHIVE_SCAN_DISABLED_DETAILS,
    M12_TEXT_ARCHIVE_SCAN_DISABLED_RESTART,
    M12_TEXT_COUNT
} M12_TextId;

typedef struct {
    unsigned char bandColor;
    unsigned char stripeColor;
    unsigned char glowColor;
    unsigned char titleBorder;
    int overlayMode;
} M12_GraphicsTheme;

enum {
    M12_RUNTIME_CATALOG_MAX_ENTRIES = 512,
    M12_RUNTIME_CATALOG_MSGID_CAPACITY = 128,
    M12_RUNTIME_CATALOG_MSGSTR_CAPACITY = 256
};

typedef struct {
    char msgid[M12_RUNTIME_CATALOG_MSGID_CAPACITY];
    char msgstr[M12_RUNTIME_CATALOG_MSGSTR_CAPACITY];
} M12_RuntimeCatalogEntry;

typedef struct {
    int attempted;
    int loaded;
    int entryCount;
    M12_RuntimeCatalogEntry entries[M12_RUNTIME_CATALOG_MAX_ENTRIES];
} M12_RuntimeCatalog;

static const char* const g_localeTextEnglish[M12_TEXT_COUNT] = {
    _("FRONTEND PREVIEW"),
    _("SELECT A DESTINATION"),
    "SETTINGS",
    _("STATUS"),
    _("LAUNCHER DESTINATIONS"),
    _("DATA DIR"),
    _("UP/DOWN MOVE   ENTER OPEN   ESC EXIT"),
    _("PERSISTED OPTIONS"),
    _("LANGUAGE"),
    _("GRAPHICS MODE"),
    _("RENDERER BACKEND"),
    _("RENDERER BACKEND UNAVAILABLE"),
    _("WINDOW MODE"),
    _("CHANGES SAVE IMMEDIATELY TO CONFIG"),
    _("LEFT/RIGHT CYCLE   ENTER ADVANCE   ESC BACK"),
    _("ENTER OR ESC RETURNS TO MENU"),
    _("READY TO LAUNCH"),
    _("ESC RETURNS TO MENU"),
    _("VALIDATOR SCAFFOLD ONLY"),
    _("ADD VERIFIED RETAIL HASHES"),
    _("GAME DATA NOT FOUND"),
    _("CHECK FIRESTAFF DATA DIR"),
    _("ORIGINAL FILES NOT FOUND"),
    _("COPY YOUR RETAIL GAME FILES INTO:"),
    _("ART SLOT READY"),
    _("ART SLOT EMPTY"),
    _("DROP ART INTO SLOT"),
    _("CARD ART ACTIVE"),
    _("CARD ART SLOT"),
    _("GAME DATA ARCHIVE NEEDS A TOOL"),
    _("ARCHIVE: %s  INSTALL: %s"),
    _("INSTALL IT, THEN RESCAN GAME DATA"),
    _("ARCHIVE SCANNING IS DISABLED"),
    _("ARCHIVE: %s  OPTION: %s"),
    _("RESTART WITH THE OPTION, THEN RESCAN GAME DATA")
};

static M12_RuntimeCatalog g_runtimeCatalogs[M12_UI_LANGUAGE_COUNT];

static const M12_GraphicsTheme g_graphicsThemes[] = {
    {M12_COLOR_NAVY, M12_COLOR_DARK_GRAY, M12_COLOR_BROWN, M12_COLOR_YELLOW, 0},
    {M12_COLOR_LIGHT_BLUE, M12_COLOR_NAVY, M12_COLOR_LIGHT_CYAN, M12_COLOR_WHITE, 1},
    {M12_COLOR_MAGENTA, M12_COLOR_LIGHT_BLUE, M12_COLOR_YELLOW, M12_COLOR_LIGHT_CYAN, 2}
};

enum {
    M12_MODERN_MIN_WIDTH = 400,
    M12_MODERN_MIN_HEIGHT = 240
};

static int m12_entry_count(void) {
    return (int)(sizeof(g_entryTemplate) / sizeof(g_entryTemplate[0]));
}

int M12_StartupMenu_GetEntryCount(void) {
    return m12_entry_count();
}

/* Recover a published source owner when a dialog exposes a display token.
 * Runtime paths can be archive members or temporarily offline; their owner
 * comes from admitted scan metadata, never the user's directory preference. */
static const char* m12_published_runtime_root(const M12_StartupMenuState* state) {
    int first;
    if (!state) return NULL;
    first = state->selectedGameId >= 0 && state->selectedGameId < M12_ASSET_GAME_COUNT
        ? state->selectedGameId : 0;
    for (int i = 0; i < M12_ASSET_GAME_COUNT; ++i) {
        const int game = (first + i) % M12_ASSET_GAME_COUNT;
        const char* runtime = state->assetStatus.runtimeDataDirs[game];
        if (M12_AssetStatus_GameAvailable(&state->assetStatus,
                                         m12_game_select_game_id(game)) &&
            runtime[0] && !m12_data_directory_dialog_token_is_placeholder(runtime))
            return runtime;
    }
    return NULL;
}

const char* M12_StartupMenu_AssetDataDir(const M12_StartupMenuState* state) {
    const char* scanned;
    /* Authenticated fallback media retain their scanner-owned runtime root;
     * the separately remembered selection may be temporarily offline. */
    if (!state) return NULL;
    scanned = M12_AssetStatus_GetDataDir(&state->assetStatus);
    if (scanned && scanned[0] &&
        !m12_data_directory_dialog_token_is_placeholder(scanned)) return scanned;
    scanned = m12_published_runtime_root(state);
    if (scanned) return scanned;
    return M12_StartupMenu_GetVisibleDataDir(state);
}

const M12_AssetVersionStatus* M12_StartupMenu_AssetVersion(
    const M12_StartupMenuState* state,
    const char* gameId,
    int index) {
    return state ? M12_AssetStatus_GetVersion(&state->assetStatus, gameId, index)
                 : NULL;
}

const M12_MenuEntry* M12_StartupMenu_GetEntry(const M12_StartupMenuState* state,
                                              int index) {
    if (!state || index < 0 || index >= m12_entry_count()) {
        return NULL;
    }
    return &state->entries[index];
}

int M12_StartupMenu_GetPlatformCardArchitectures(
    const char* gameId,
    int outArchitectures[M12_ARCH_COUNT]) {
    int seenArchitectures[M12_ARCH_COUNT];
    size_t versionCount;
    size_t i;
    int count = 0;

    if (!gameId || gameId[0] == '\0') return 0;
    versionCount = M12_AssetStatus_GetVersionCount(gameId);
    for (i = 0; i < versionCount; ++i) {
        int architecture = M12_AssetStatus_GetVersionArchitecture(gameId, i);
        int seen = 0;
        int j;

        if (architecture <= M12_ARCH_AUTO ||
            architecture == M12_ARCH_PC98 ||
            architecture == M12_ARCH_X68000 ||
            /* CSB's PC3.4 assets are a compatibility reference, not a
             * shipped DOS edition. Keep them out of the platform picker. */
            (strcmp(gameId, "csb") == 0 && architecture == M12_ARCH_PC)) {
            continue;
        }
        for (j = 0; j < count; ++j) {
            if (seenArchitectures[j] == architecture) {
                seen = 1;
                break;
            }
        }
        if (seen || count >= M12_ARCH_COUNT) continue;
        seenArchitectures[count] = architecture;
        if (outArchitectures) outArchitectures[count] = architecture;
        ++count;
    }
    return count;
}

const char* M12_StartupMenu_GetUnicodeFontPath(const M12_StartupMenuState* state) {
    return state ? state->settings.unicodeFontPath : "";
}

const char* M12_StartupMenu_GetArtpackPath(const M12_StartupMenuState* state) {
    return state ? state->settings.artpackPath : "";
}

int M12_StartupMenu_SetCustomMusicPath(M12_StartupMenuState* state,
                                      const char* path) {
    char resolved[M12_CONFIG_DATA_DIR_CAPACITY];
    size_t pathLength;
    if (!state || !path || path[0] == '\0') {
        return 0;
    }
    pathLength = strlen(path);
    if (pathLength >= sizeof(state->settings.customMusicPath) ||
        !FSP_DirExists(path) ||
        !FSP_ResolvePhysicalPath(resolved, sizeof(resolved), path)) {
        return 0;
    }
    memcpy(state->settings.customMusicPath, resolved, strlen(resolved) + 1U);
    return 1;
}

int M12_StartupMenu_SelectArtpackPath(M12_StartupMenuState* state,
                                      const char* path,
                                      M12_ArtpackAdmissionReceipt* outReceipt) {
    M12_ArtpackAdmissionReceipt localReceipt;
    M12_ArtpackAdmissionReceipt* receipt =
        outReceipt ? outReceipt : &localReceipt;
    if (!state) {
        return 0;
    }
    if (!M12_ArtpackAdmission_Check(path, receipt)) {
        return 0;
    }
    snprintf(state->settings.artpackPath,
             sizeof(state->settings.artpackPath),
             "%s",
             path ? path : "");
    return 1;
}

static int m12_entry_index_for_game_id(const M12_StartupMenuState* state,
                                       const char* gameId) {
    int i;
    if (!state || !gameId || gameId[0] == '\0') {
        return -1;
    }
    for (i = 0; i < m12_entry_count(); ++i) {
        if (state->entries[i].kind == M12_MENU_ENTRY_GAME &&
            state->entries[i].gameId &&
            strcmp(state->entries[i].gameId, gameId) == 0) {
            return i;
        }
    }
    return -1;
}

/* Language cycle accessors.  g_languages[] / g_languageNames[] are
 * file-local to this module; these getters expose just the count
 * and the per-index strings so probes can drive the 20-locale picker
 * cycle from the production source of truth without hardcoding 19
 * (or the locale codes) inline. */
int M12_StartupMenu_GetLanguageCount(void) {
    return M12_UI_LANGUAGE_COUNT;
}

const char* M12_StartupMenu_GetLanguageCode(int index) {
    if (index < 0 || index >= M12_UI_LANGUAGE_COUNT) {
        return NULL;
    }
    return g_languages[index];
}

const char* M12_StartupMenu_GetLanguageName(int index) {
    if (index < 0 || index >= M12_UI_LANGUAGE_COUNT) {
        return NULL;
    }
    /* Keep callers such as the accessibility manifest on the same catalog
     * path as the renderer.  The raw table is the msgid; the returned
     * pointer may refer to the loaded locale catalog. */
    return m12_translate_for_locale(
        m12_menu_index_from_fs_language(fs_l10n_get_language()),
        g_languageNames[index]);
}

static int m12_cycle_index(int value, int delta, int count) {
    if (count <= 0) {
        return 0;
    }
    value = (value + delta) % count;
    if (value < 0) {
        value += count;
    }
    return value;
}

static int m12_clamp_index(int value, int count) {
    if (count <= 0) {
        return 0;
    }
    if (value < 0) {
        return 0;
    }
    if (value >= count) {
        return count - 1;
    }
    return value;
}

const int* M12_StartupMenu_GetSettingsRowsForTab(int tab, int* outCount) {
    static const int gameRows[] = {
        M12_SETTINGS_ROW_LANGUAGE,
        M12_SETTINGS_ROW_DATA_DIR,
        M12_SETTINGS_ROW_DATA_STATUS,
        M12_SETTINGS_ROW_SESSION_TIMER,
        M12_SETTINGS_ROW_MINIMAP,
        M12_SETTINGS_ROW_AUTOMAP,
        M12_SETTINGS_ROW_COMBAT_LOG,
        M12_SETTINGS_ROW_QUICK_RESUME,
        M12_SETTINGS_ROW_SAVE_BROWSER,
        M12_SETTINGS_ROW_EXPORT,
        M12_SETTINGS_ROW_IMPORT
    };
    static const int graphicsRows[] = {
        M12_SETTINGS_ROW_GRAPHICS,
        M12_SETTINGS_ROW_RENDERER_BACKEND,
        M12_SETTINGS_ROW_WINDOW_MODE,
        M12_SETTINGS_ROW_ARTPACK,
        M12_SETTINGS_ROW_SCALE_MODE,
        M12_SETTINGS_ROW_DISPLAY_ASPECT,
        M12_SETTINGS_ROW_INTEGER_SCALING,
        M12_SETTINGS_ROW_SCALING_FILTER,
        M12_SETTINGS_ROW_VSYNC,
        M12_SETTINGS_ROW_DISPLAY_BRIGHTNESS,
        M12_SETTINGS_ROW_FPS_OVERLAY,
        M12_SETTINGS_ROW_VIEWPORT_STYLE,
        M12_SETTINGS_ROW_SMOOTH_TURN_PAN
    };
    static const int controlsRows[] = {
        M12_SETTINGS_ROW_INPUT_MODE,
        M12_SETTINGS_ROW_TOUCH_CONTROLS,
        M12_SETTINGS_ROW_MOVEMENT_MODE,
        M12_SETTINGS_ROW_DEBUG_OVERLAY,
        M12_SETTINGS_ROW_DEVELOPER_GATES,
        M12_SETTINGS_ROW_ARTPACK_PATH,
        M12_SETTINGS_ROW_UNICODE_FONT_PATH
    };
    static const int audioRows[] = {
        M12_SETTINGS_ROW_AUDIO_DEVICE,
        M12_SETTINGS_ROW_AUDIO_MASTER,
        M12_SETTINGS_ROW_AUDIO_MUSIC,
        M12_SETTINGS_ROW_AUDIO_SFX,
        M12_SETTINGS_ROW_AUDIO_MUTED,
        M12_SETTINGS_ROW_SOUNDTRACK,
        M12_SETTINGS_ROW_AMBIENT,
        M12_SETTINGS_ROW_AMBIENT_VOLUME
    };
    static const int accessibilityRows[] = {
        M12_SETTINGS_ROW_FONT_SCALE,
        M12_SETTINGS_ROW_HIGH_CONTRAST,
        M12_SETTINGS_ROW_COLORBLIND_MODE,
        M12_SETTINGS_ROW_AUTO_PAUSE,
        M12_SETTINGS_ROW_THEME,
        M12_SETTINGS_ROW_BACKGROUND,
        M12_SETTINGS_ROW_UI_SCALE,
        M12_SETTINGS_ROW_UNICODE_FONT,
        M12_SETTINGS_ROW_STREAMER_MODE
    };
    static const int onlineRows[] = {
        M12_SETTINGS_ROW_RETROACHIEVEMENTS,
        M12_SETTINGS_ROW_RA_HARDCORE,
        M12_SETTINGS_ROW_RA_USERNAME,
        M12_SETTINGS_ROW_RA_TOKEN,
        M12_SETTINGS_ROW_RA_ENDPOINT
    };
    const int* rows = gameRows;
    int count = (int)(sizeof(gameRows) / sizeof(gameRows[0]));
    switch (tab) {
        case M12_SETTINGS_TAB_GRAPHICS:
            rows = graphicsRows;
            count = (int)(sizeof(graphicsRows) / sizeof(graphicsRows[0]));
            break;
        case M12_SETTINGS_TAB_CONTROLS:
            rows = controlsRows;
            count = (int)(sizeof(controlsRows) / sizeof(controlsRows[0]));
            break;
        case M12_SETTINGS_TAB_AUDIO:
            rows = audioRows;
            count = (int)(sizeof(audioRows) / sizeof(audioRows[0]));
            break;
        case M12_SETTINGS_TAB_ACCESSIBILITY:
            rows = accessibilityRows;
            count = (int)(sizeof(accessibilityRows) / sizeof(accessibilityRows[0]));
            break;
        case M12_SETTINGS_TAB_ONLINE:
            rows = onlineRows;
            count = (int)(sizeof(onlineRows) / sizeof(onlineRows[0]));
            break;
        case M12_SETTINGS_TAB_GAME:
        default:
            break;
    }
    if (outCount) {
        *outCount = count;
    }
    return rows;
}

static int m12_first_visible_settings_row_for_tab(int tab) {
    int count = 0;
    const int* rows = M12_StartupMenu_GetSettingsRowsForTab(tab, &count);
    return (rows && count > 0) ? rows[0] : M12_SETTINGS_ROW_LANGUAGE;
}

static int m12_cycle_visible_settings_row(const M12_StartupMenuState* state, int row, int delta) {
    int count = 0;
    const int* visibleRows = M12_StartupMenu_GetSettingsRowsForTab(
        state ? state->settingsTabIndex : M12_SETTINGS_TAB_GAME, &count);
    int i;
    int selected = 0;
    int found = 0;
    for (i = 0; i < count; ++i) {
        if (visibleRows[i] == row) {
            selected = i;
            found = 1;
            break;
        }
    }
    if (!found) {
        return delta < 0 ? visibleRows[count - 1] : visibleRows[0];
    }
    selected = m12_cycle_index(selected, delta, count);
    return visibleRows[selected];
}

int M12_SessionTimer_MinutesForIndex(int index) {
    static const int minutes[] = {0, 15, 30, 60, 120};
    if (index < 0 || index >= (int)(sizeof(minutes) / sizeof(minutes[0]))) {
        return 0;
    }
    return minutes[index];
}

int M12_SessionTimer_IndexForMinutes(int minutes) {
    static const int values[] = {0, 15, 30, 60, 120};
    int i;
    for (i = 0; i < (int)(sizeof(values) / sizeof(values[0])); ++i) {
        if (minutes == values[i]) {
            return i;
        }
    }
    return 0;
}

static const char* m12_session_timer_label_for_index(int index) {
    static const char* const labels[] = {"OFF", "15 min", "30 min", "60 min", "120 min"};
    index = m12_clamp_index(index, (int)(sizeof(labels) / sizeof(labels[0])));
    return labels[index];
}

int M12_StartupMenu_SessionTimerLimitMinutes(const M12_StartupMenuState* state) {
    return M12_SessionTimer_MinutesForIndex(state ? state->settings.sessionTimerIndex : 0);
}

int M12_StartupMenu_SessionTimerRemainingSeconds(const M12_StartupMenuState* state,
                                                 int elapsedSeconds) {
    int limitMinutes = M12_StartupMenu_SessionTimerLimitMinutes(state);
    int limitSeconds;
    if (limitMinutes <= 0) {
        return -1;
    }
    if (elapsedSeconds < 0) {
        elapsedSeconds = 0;
    }
    limitSeconds = limitMinutes * 60;
    if (elapsedSeconds >= limitSeconds) {
        return 0;
    }
    return limitSeconds - elapsedSeconds;
}

/* Jobb F2: launcher-options runtime handoff.  Builds one bounded value
 * snapshot of the launcher-owned options the M11 runtime consumes at
 * game start.  Applies the same clamps the settings loader applies
 * (m12_load_settings_from_config) so an out-of-range persisted value
 * cannot leak past the launcher/runtime boundary. */
void M12_StartupMenu_ExportLauncherRuntimeOptions(
    const M12_StartupMenuState* state,
    int gameSlot,
    M12_LauncherRuntimeOptions* out)
{
    const M12_MenuSettingsState* s;
    if (!out) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (!state) {
        return;
    }
    s = &state->settings;
    if (gameSlot >= 0 && gameSlot < M12_CONFIG_GAME_COUNT) {
        const M12_GameOptions* opts = &state->gameOptions[gameSlot];
        out->languageIndex = opts->languageIndex;
        out->cheatsEnabled = opts->cheatsEnabled ? 1 : 0;
        out->gameSpeed = opts->gameSpeed;
    }
    out->quickResumeEnabled = s->quickResumeEnabled ? 1 : 0;
    out->minimapEnabled = s->minimapEnabled ? 1 : 0;
    out->minimapSize = s->minimapSize;
    if (out->minimapSize < 64) out->minimapSize = 64;
    if (out->minimapSize > 256) out->minimapSize = 256;
    out->minimapCorner = s->minimapCorner;
    if (out->minimapCorner < 0 || out->minimapCorner > 3) {
        out->minimapCorner = 0;
    }
    out->autoMapEnabled = s->autoMapEnabled ? 1 : 0;
    out->combatLogEnabled = s->combatLogEnabled ? 1 : 0;
    out->combatLogMaxLines = s->combatLogMaxLines;
    if (out->combatLogMaxLines < 50) out->combatLogMaxLines = 50;
    if (out->combatLogMaxLines > 500) out->combatLogMaxLines = 500;
    out->soundtrackMode = s->soundtrackMode;
    out->ambientEnabled = s->ambientEnabled ? 1 : 0;
    out->ambientVolume = s->ambientVolume;
    out->uiScale = s->uiScale;
    out->streamerMode = s->streamerMode ? 1 : 0;
    out->audioMasterVolume = s->audioMasterVolume;
    out->audioMusicVolume = s->audioMusicVolume;
    out->audioSfxVolume = s->audioSfxVolume;
    out->audioMuted = s->audioMuted ? 1 : 0;
    out->displayBrightness = s->displayBrightness < 50 ? 50 :
        (s->displayBrightness > 150 ? 150 : s->displayBrightness);
    snprintf(out->audioDeviceName, sizeof(out->audioDeviceName), "%s",
             s->audioDeviceName);
    out->wasdMovementEnabled = s->wasdMovementEnabled ? 1 : 0;
    out->controlSchemeIndex = s->controlSchemeIndex;
    out->gameSpeedMultiplier = s->gameSpeedMultiplier;
    out->fontScale = s->fontScale;
    if (out->fontScale < 1) out->fontScale = 1;
    if (out->fontScale > 3) out->fontScale = 3;
    out->sessionTimerIndex = s->sessionTimerIndex;
    out->sessionTimerLimitMinutes = M12_StartupMenu_SessionTimerLimitMinutes(state);
    snprintf(out->customMusicPath, sizeof(out->customMusicPath),
             "%s", s->customMusicPath);
    snprintf(out->customDungeonPath, sizeof(out->customDungeonPath),
             "%s", s->customDungeonPath);
    snprintf(out->screenshotPath, sizeof(out->screenshotPath),
             "%s", s->screenshotPath);
}

static void m12_copy_string(char* out, size_t outSize, const char* value) {
    if (!out || outSize == 0U) {
        return;
    }
    if (!value) {
        value = "";
    }
    snprintf(out, outSize, "%s", value);
}

static int m12_starts_with(const char* text, const char* prefix) {
    size_t i;
    if (!text || !prefix) {
        return 0;
    }
    for (i = 0U; prefix[i] != '\0'; ++i) {
        if (text[i] != prefix[i]) {
            return 0;
        }
    }
    return 1;
}

static int m12_parse_po_quoted(char* out, size_t outSize, const char* text) {
    size_t src = 0U;
    size_t dst = 0U;
    if (!out || outSize == 0U || !text) {
        return 0;
    }
    while (text[src] != '\0' && isspace((unsigned char)text[src])) {
        ++src;
    }
    if (text[src] != '"') {
        return 0;
    }
    ++src;
    while (text[src] != '\0') {
        unsigned char ch = (unsigned char)text[src++];
        if (ch == '"') {
            out[dst] = '\0';
            return 1;
        }
        if (ch == '\\' && text[src] != '\0') {
            unsigned char esc = (unsigned char)text[src++];
            switch (esc) {
                case 'n': ch = '\n'; break;
                case 'r': ch = '\r'; break;
                case 't': ch = '\t'; break;
                case '\\': ch = '\\'; break;
                case '"': ch = '"'; break;
                default: ch = esc; break;
            }
        }
        if (dst + 1U >= outSize) {
            break;
        }
        out[dst++] = (char)ch;
    }
    out[dst] = '\0';
    return 1;
}

static void m12_append_string(char* out, size_t outSize, const char* value) {
    size_t len;
    if (!out || outSize == 0U || !value) {
        return;
    }
    len = strlen(out);
    if (len >= outSize - 1U) {
        return;
    }
    snprintf(out + len, outSize - len, "%s", value);
}

static int m12_store_catalog_entry(M12_RuntimeCatalog* catalog,
                                   const char* msgid,
                                   const char* msgstr) {
    if (!catalog || !msgid || !msgstr || msgid[0] == '\0' || msgstr[0] == '\0' ||
        catalog->entryCount >= M12_RUNTIME_CATALOG_MAX_ENTRIES) {
        return 0;
    }
    m12_copy_string(catalog->entries[catalog->entryCount].msgid,
                    sizeof(catalog->entries[catalog->entryCount].msgid),
                    msgid);
    m12_copy_string(catalog->entries[catalog->entryCount].msgstr,
                    sizeof(catalog->entries[catalog->entryCount].msgstr),
                    msgstr);
    catalog->entryCount += 1;
    return 1;
}

static int m12_resolve_catalog_path(int localeIndex, char* out, size_t outSize) {
    char filename[64];
    char path[FSP_PATH_MAX];
    const char* localeDir;
    const char* basePath;
    localeIndex = m12_resolved_locale_index(localeIndex);
    if (!out || outSize == 0U || localeIndex < 0 || localeIndex >= M12_UI_LANGUAGE_COUNT) {
        return 0;
    }
    if (snprintf(filename, sizeof(filename), "startup-menu.%s.po",
                 g_languages[localeIndex]) <= 0) {
        return 0;
    }
    filename[sizeof(filename) - 1U] = '\0';
    for (size_t i = 0U; filename[i] != '\0'; ++i) {
        filename[i] = (char)tolower((unsigned char)filename[i]);
    }

    /* Release packages install the catalog outside the mutable game-data
     * root. FIRESTAFF_LOCALE_DIR is set by AppRun; the FHS path covers DEB,
     * RPM and Steam Deck packages. The relative path keeps source-tree
     * builds and developer tests working. */
    localeDir = getenv("FIRESTAFF_LOCALE_DIR");
    if (localeDir && localeDir[0] != '\0' &&
        snprintf(path, sizeof(path), "%s/%s", localeDir, filename) > 0 &&
        FSP_FileExists(path)) {
        m12_copy_string(out, outSize, path);
        return 1;
    }
    if (snprintf(path, sizeof(path), "/usr/share/firestaff/po/%s", filename) > 0 &&
        FSP_FileExists(path)) {
        m12_copy_string(out, outSize, path);
        return 1;
    }
    basePath = SDL_GetBasePath();
    if (basePath) {
        int found = snprintf(path, sizeof(path), "%s../po/%s", basePath,
                             filename) > 0 && FSP_FileExists(path);
#if !SDL_VERSION_ATLEAST(3, 0, 0)
        /* SDL2 allocates the base path; SDL3 returns a library-owned path. */
        SDL_free((void*)basePath);
#endif
        if (found) {
            m12_copy_string(out, outSize, path);
            return 1;
        }
    }
    if (snprintf(path, sizeof(path), "po/%s", filename) > 0 &&
        FSP_FileExists(path)) {
        m12_copy_string(out, outSize, path);
        return 1;
    }
    return 0;
}

static void m12_load_runtime_catalog(int localeIndex) {
    M12_RuntimeCatalog* catalog;
    char path[FSP_PATH_MAX];
    FILE* fp;
    char line[1024];
    char msgid[M12_RUNTIME_CATALOG_MSGID_CAPACITY] = "";
    char msgstr[M12_RUNTIME_CATALOG_MSGSTR_CAPACITY] = "";
    int inMsgid = 0;
    int inMsgstr = 0;
    localeIndex = m12_resolved_locale_index(localeIndex);
    if (localeIndex < 0 || localeIndex >= M12_UI_LANGUAGE_COUNT) {
        return;
    }
    catalog = &g_runtimeCatalogs[localeIndex];
    if (catalog->attempted) {
        return;
    }
    catalog->attempted = 1;
    catalog->loaded = 0;
    catalog->entryCount = 0;
    if (localeIndex == 0 || !m12_resolve_catalog_path(localeIndex, path, sizeof(path))) {
        return;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char parsed[M12_RUNTIME_CATALOG_MSGSTR_CAPACITY];
        char* trimmed = line;
        while (*trimmed != '\0' && isspace((unsigned char)*trimmed)) {
            ++trimmed;
        }
        if (m12_starts_with(trimmed, "msgid ")) {
            if (msgid[0] != '\0' && msgstr[0] != '\0') {
                m12_store_catalog_entry(catalog, msgid, msgstr);
            }
            msgid[0] = '\0';
            msgstr[0] = '\0';
            inMsgid = m12_parse_po_quoted(parsed, sizeof(parsed), trimmed + 5);
            inMsgstr = 0;
            if (inMsgid) {
                m12_append_string(msgid, sizeof(msgid), parsed);
            }
        } else if (m12_starts_with(trimmed, "msgstr ")) {
            msgstr[0] = '\0';
            inMsgstr = m12_parse_po_quoted(parsed, sizeof(parsed), trimmed + 6);
            inMsgid = 0;
            if (inMsgstr) {
                m12_append_string(msgstr, sizeof(msgstr), parsed);
            }
        } else if (trimmed[0] == '"') {
            if (m12_parse_po_quoted(parsed, sizeof(parsed), trimmed)) {
                if (inMsgid) {
                    m12_append_string(msgid, sizeof(msgid), parsed);
                } else if (inMsgstr) {
                    m12_append_string(msgstr, sizeof(msgstr), parsed);
                }
            }
        }
    }
    if (msgid[0] != '\0' && msgstr[0] != '\0') {
        m12_store_catalog_entry(catalog, msgid, msgstr);
    }
    fclose(fp);
    catalog->loaded = catalog->entryCount > 0 ? 1 : 0;
}

static const char* m12_translate_for_locale(int localeIndex, const char* english) {
    int i;
    M12_RuntimeCatalog* catalog;
    if (!english || english[0] == '\0') {
        return "";
    }
    localeIndex = m12_resolved_locale_index(localeIndex);
    if (localeIndex <= 0 || localeIndex >= M12_UI_LANGUAGE_COUNT) {
        return english;
    }
    m12_load_runtime_catalog(localeIndex);
    catalog = &g_runtimeCatalogs[localeIndex];
    if (!catalog->loaded) {
        return english;
    }
    for (i = 0; i < catalog->entryCount; ++i) {
        if (strcmp(catalog->entries[i].msgid, english) == 0) {
            return catalog->entries[i].msgstr;
        }
    }
    return english;
}

static int m12_locale_index(const M12_StartupMenuState* state) {
    if (!state) {
        return 0;
    }
    if (!state->languageExplicit) {
        return m12_menu_index_from_fs_language(
            fs_l10n_detect_system_language());
    }
    return m12_resolved_locale_index(state->settings.languageIndex);
}

static const char* m12_text(const M12_StartupMenuState* state, M12_TextId id) {
    int locale = m12_locale_index(state);
    if (id < 0 || id >= M12_TEXT_COUNT) {
        return "";
    }
    return m12_translate_for_locale(locale, g_localeTextEnglish[id]);
}

static const char* m12_tr(const M12_StartupMenuState* state, const char* english) {
    return m12_translate_for_locale(m12_locale_index(state), english);
}

static const M12_GraphicsTheme* m12_theme(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.graphicsIndex,
                                        (int)(sizeof(g_graphicsThemes) / sizeof(g_graphicsThemes[0])))
                      : 0;
    return &g_graphicsThemes[index];
}

static void m12_sync_card_art(M12_StartupMenuState* state) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < m12_entry_count(); ++i) {
        M12_CardArt_Resolve(&state->cardArt[i],
                            state->entries[i].gameId,
                            M12_AssetStatus_GetDataDir(&state->assetStatus));
    }
}

static void m12_sync_entries_from_assets(M12_StartupMenuState* state) {
    int i;
    if (!state) {
        return;
    }
    for (i = 0; i < m12_entry_count(); ++i) {
        state->entries[i] = g_entryTemplate[i];
        if (state->entries[i].kind == M12_MENU_ENTRY_GAME) {
            state->entries[i].available =
                m12_game_supported(state->entries[i].gameId) &&
                M12_AssetStatus_GameAvailable(&state->assetStatus,
                                              state->entries[i].gameId);
        } else if (state->entries[i].kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
            /* It is a separately distributed Utility Disk program, not a
             * normal CSB game corpus. Keep the entry visible and let the
             * shared M11 handoff hash-admit its exact R1 files on activation. */
            state->entries[i].available = 1;
        } else if (state->entries[i].kind == M12_MENU_ENTRY_CSB_FMTOWNS_UTILITY) {
            /* C06 belongs only to a verified F31 package.  Keep the entry
             * visible so its activation can report the exact missing route. */
            state->entries[i].available = 1;
        }
    }
}

/* PC 3.4 English and the French/German multilingual pack share a platform but
 * have different authenticated graphics/world ownership. When the launcher's
 * effective game language is French or German, use the matching original
 * multilingual package if it was found. This keeps AUTO platform priority
 * intact while preventing the first English PC row from masking the selected
 * DM1 world language. */
static int m12_dm1_language_preferred_version_index(
    const M12_StartupMenuState* state, int architecture) {
    const char* versionId = NULL;
    const M12_AssetVersionStatus* version;
    int languageIndex;
    int versionIndex;
    if (!state) return -1;
    languageIndex = m12_resolved_locale_index(
        state->gameOptions[0].languageIndex);
    if (languageIndex != 2 && languageIndex != 3) return -1;
    if (architecture == M12_ARCH_PC) {
        versionId = "pc34-multi";
    } else if (architecture == M12_ARCH_AMIGA) {
        versionId = "amiga36-multi";
    }
    if (!versionId) return -1;
    versionIndex = M12_AssetStatus_FindVersionIndex("dm1", versionId);
    if (versionIndex < 0 ||
        M12_AssetStatus_GetVersionArchitecture("dm1",
                                                (size_t)versionIndex) != architecture) {
        return -1;
    }
    version = M12_AssetStatus_GetVersion(&state->assetStatus, "dm1",
                                         (size_t)versionIndex);
    return version && version->matched ? versionIndex : -1;
}

/* The version row is a persisted index, whereas AUTO is a source-platform
 * policy. Refresh AUTO after each real-data scan so an old PC index cannot
 * mask a newly found FM Towns corpus. Explicit platform choices are left
 * untouched. */
static void m12_apply_auto_platform_versions(M12_StartupMenuState* state) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    int gameIndex;

    if (!state) return;
    for (gameIndex = 0; gameIndex < M12_CONFIG_GAME_COUNT; ++gameIndex) {
        int versionIndex;
        if (state->gameOptions[gameIndex].architectureIndex != M12_ARCH_AUTO) {
            continue;
        }
        versionIndex = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            &state->assetStatus, gameIds[gameIndex], M12_ARCH_AUTO);
        if (versionIndex >= 0) {
            if (gameIndex == 0) {
                int architecture = M12_AssetStatus_GetVersionArchitecture(
                    gameIds[gameIndex], (size_t)versionIndex);
                int preferred = m12_dm1_language_preferred_version_index(
                    state, architecture);
                if (preferred >= 0) versionIndex = preferred;
            }
            state->gameOptions[gameIndex].versionIndex = versionIndex;
        }
    }
}

/* Version indices are catalogue positions and may change between releases.
 * Resolve persisted IDs after each scan, while keeping legacy index-only
 * configurations usable. */
static void m12_apply_persisted_version_ids(
    M12_StartupMenuState* state, const M12_Config* config) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    int gi;
    if (!state || !config) return;
    for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
        const char* versionId = config->gameVersionId[gi];
        int architecture = state->gameOptions[gi].architectureIndex;
        int versionIndex;
        if (architecture == M12_ARCH_AUTO || !versionId[0]) continue;
        versionIndex = M12_AssetStatus_FindVersionIndex(gameIds[gi], versionId);
        if (versionIndex >= 0 &&
            M12_AssetStatus_GetVersionArchitecture(
                gameIds[gi], (size_t)versionIndex) == architecture) {
            state->gameOptions[gi].versionIndex = versionIndex;
        } else {
            /* A removed catalogue entry must not leave the old ordinal free
             * to select an unrelated edition after the catalogue changes. */
            versionIndex = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                &state->assetStatus, gameIds[gi], architecture);
            if (versionIndex >= 0)
                state->gameOptions[gi].versionIndex = versionIndex;
        }
    }
}

static M12_NavLevel g_nav_level = M12_NAV_MAIN;

static void m12_set_buffered_message(M12_StartupMenuState* state,
                                     const char* line1,
                                     const char* line2,
                                     const char* line3) {
    if (!state) {
        return;
    }
    state->messageIsMissingGameData = 0;
    state->messageGameId[0] = '\0';
    snprintf(state->messageLine1Storage, sizeof(state->messageLine1Storage), "%s", line1 ? line1 : "");
    snprintf(state->messageLine2Storage, sizeof(state->messageLine2Storage), "%s", line2 ? line2 : "");
    snprintf(state->messageLine3Storage, sizeof(state->messageLine3Storage), "%s", line3 ? line3 : "");
    state->messageLine1 = state->messageLine1Storage;
    state->messageLine2 = state->messageLine2Storage;
    state->messageLine3 = state->messageLine3Storage;
}

static int m12_message_return_view_valid(M12_MenuView view) {
    return view == M12_MENU_VIEW_MAIN ||
           view == M12_MENU_VIEW_SETTINGS ||
           view == M12_MENU_VIEW_GAME_OPTIONS ||
           view == M12_MENU_VIEW_MUSEUM ||
           view == M12_MENU_VIEW_MANUAL_DOCS ||
           view == M12_MENU_VIEW_CHANGELOG ||
           view == M12_MENU_VIEW_BESTIARY ||
           view == M12_MENU_VIEW_ITEM_ENCYCLOPEDIA ||
           view == M12_MENU_VIEW_SCREENSHOT_GALLERY ||
           view == M12_MENU_VIEW_SAVE_BROWSER;
}

static int m12_nav_level_valid(int navLevel) {
    return navLevel >= M12_NAV_MAIN && navLevel <= M12_NAV_EXTRAS;
}

static void m12_enter_message_view(M12_StartupMenuState* state) {
    if (!state) {
        return;
    }
    if (state->view != M12_MENU_VIEW_MESSAGE) {
        if (state->view == M12_MENU_VIEW_GAME_OPTIONS ||
            state->view == M12_MENU_VIEW_SETTINGS ||
            state->view == M12_MENU_VIEW_SAVE_BROWSER) {
            state->messageReturnView = state->view;
            state->messageReturnNavLevel = (int)g_nav_level;
        } else {
            state->messageReturnView = M12_MENU_VIEW_MAIN;
            state->messageReturnNavLevel = (int)M12_NAV_MAIN;
        }
    }
    state->view = M12_MENU_VIEW_MESSAGE;
}

static void m12_clear_message_view(M12_StartupMenuState* state) {
    if (!state) {
        return;
    }
    state->messageLine1 = "";
    state->messageLine2 = "";
    state->messageLine3 = "";
    state->messageIsMissingGameData = 0;
    state->messageRescanAllGamesOnDismiss = 0;
    state->messageGameId[0] = '\0';
    state->messageReturnView = M12_MENU_VIEW_MAIN;
    state->saveBrowserReturnView = M12_MENU_VIEW_SETTINGS;
    state->messageReturnNavLevel = (int)M12_NAV_MAIN;
}

/* Launcher-visible game names are deliberately separate from the stable
 * internal ids used by the asset scanner.  Never expose ids such as "dm1"
 * while the first-run scan is in progress. */
static const char* m12_game_display_title_for_locale(int localeIndex,
                                                      const char* gameId);

static const char* m12_game_display_title(const M12_StartupMenuState* state,
                                          const char* gameId) {
    return m12_game_display_title_for_locale(m12_locale_index(state), gameId);
}

static const char* m12_scan_game_display_title_for_locale(int localeIndex,
                                                            const char* gameId);

static const char* m12_game_display_title_for_locale(int localeIndex,
                                                      const char* gameId) {
    int locale = m12_clamp_index(localeIndex, M12_UI_LANGUAGE_COUNT);
    if (!gameId) return m12_translate_for_locale(locale, "GAME");
    if (strcmp(gameId, "dm1") == 0)
        return m12_translate_for_locale(locale, "Dungeon Master");
    if (strcmp(gameId, "csb") == 0)
        return m12_translate_for_locale(locale, "Chaos Strikes Back");
    if (strcmp(gameId, "dm2") == 0)
        return m12_translate_for_locale(locale,
                                        "Dungeon Master II: The Legend of Skullkeep");
    if (strcmp(gameId, "nexus") == 0)
        return m12_translate_for_locale(locale, "Dungeon Master Nexus");
    if (strcmp(gameId, "theron") == 0)
        return m12_translate_for_locale(locale, "Theron's Quest");
    return m12_translate_for_locale(locale, "GAME");
}

const char* M12_StartupMenu_GameDisplayTitleForLocale(int languageIndex,
                                                       const char* gameId) {
    return m12_scan_game_display_title_for_locale(languageIndex, gameId);
}

const char* M12_StartupMenu_TranslateForLocale(int languageIndex,
                                                const char* english) {
    return m12_translate_for_locale(languageIndex, english);
}

static const char* m12_scan_task_for_locale(int localeIndex,
                                             const char* task) {
    int locale = m12_clamp_index(localeIndex, M12_UI_LANGUAGE_COUNT);
    if (!task || !task[0]) {
        return "";
    }
    if (strcmp(task, "starting") == 0)
        return m12_translate_for_locale(locale, "STARTING");
    if (strcmp(task, "checking cached resume paths") == 0)
        return m12_translate_for_locale(locale, "CHECKING CACHED RESUME PATHS");
    if (strcmp(task, "checking direct launch path") == 0)
        return m12_translate_for_locale(locale, "CHECKING DIRECT LAUNCH PATH");
    if (strcmp(task, "checking explicit file request") == 0)
        return m12_translate_for_locale(locale, "CHECKING EXPLICIT FILE REQUEST");
    if (strcmp(task, "building search roots") == 0)
        return m12_translate_for_locale(locale, "BUILDING SEARCH ROOTS");
    if (strcmp(task, "checking original file candidates") == 0 ||
        strcmp(task, "search root") == 0 || strcmp(task, "enumerating ZIP candidates") == 0)
        return m12_translate_for_locale(locale, "CHECKING ORIGINAL FILE CANDIDATES");
    if (strcmp(task, "reading original DM2 disc image") == 0)
        return m12_translate_for_locale(locale, "CHECKING ORIGINAL FILE CANDIDATES");
    if (strcmp(task, "matching editions") == 0 ||
        strcmp(task, "matching game versions") == 0 ||
        strcmp(task, "authenticating ZIP candidate") == 0 ||
        strcmp(task, "authenticating Atari ZIP") == 0 ||
        strcmp(task, "authenticating CSB FM Towns image") == 0 ||
        strcmp(task, "reusing verified FM Towns media receipt") == 0)
        return m12_translate_for_locale(locale, "MATCHING GAME VERSIONS");
    if (strcmp(task, "matching required files") == 0)
        return m12_translate_for_locale(locale, "MATCHING REQUIRED FILES");
    if (strcmp(task, "preparing runtime media") == 0)
        return m12_translate_for_locale(locale, "SCANNING GAME DATA");
    if (strcmp(task, "refreshing media metadata") == 0)
        return m12_translate_for_locale(locale, "REFRESHING MEDIA METADATA");
    if (strcmp(task, "ZIP directory incomplete") == 0 ||
        strcmp(task, "ZIP inventory incomplete") == 0)
        return m12_translate_for_locale(locale, "SCANNING GAME DATA");
    if (strcmp(task, "complete") == 0)
        return m12_translate_for_locale(locale, "SCAN COMPLETE");
    if (strcmp(task, "cancelled") == 0)
        return m12_translate_for_locale(locale, "DATA SCAN CANCELLED");
    return task;
}

const char* M12_StartupMenu_ScanTaskDisplayForLocale(int languageIndex,
                                                      const char* task) {
    return m12_scan_task_for_locale(languageIndex, task);
}

/* The scan status line is the one launcher surface that must identify the
 * full retail title. Keep this normalization local to scanning: card/menu
 * labels may retain their established catalogue wording. */
static const char* m12_scan_game_display_title_for_locale(int localeIndex,
                                                            const char* gameId) {
    return m12_game_display_title_for_locale(localeIndex, gameId);
}

static void m12_append_text(char* out, size_t outSize, const char* text) {
    size_t len;
    if (!out || outSize == 0U || !text || text[0] == '\0') {
        return;
    }
    len = strlen(out);
    if (len >= outSize - 1U) {
        return;
    }
    snprintf(out + len, outSize - len, "%s", text);
}

static void m12_format_data_dir_line(const M12_StartupMenuState* state,
                                     char* out,
                                     size_t outSize) {
    const char* dir = state ? M12_StartupMenu_GetVisibleDataDir(state) : "";
    const char* label;
    size_t prefixLen;
    size_t len;
    if (!out || outSize == 0U) {
        return;
    }
    if (!dir || dir[0] == '\0') {
        dir = m12_tr(state, "NOT SET");
    }
    label = m12_text(state, M12_TEXT_DATA_DIR);
    prefixLen = strlen(label) + 2U;
    len = strlen(dir);
    if (len + prefixLen < outSize) {
        snprintf(out, outSize, "%s: %s", label, dir);
    } else if (outSize > prefixLen + 8U) {
        size_t keep = outSize - prefixLen - 5U;
        snprintf(out, outSize, "%s: ...%s", label, dir + len - keep);
    } else {
        snprintf(out, outSize, "%s", label);
    }
}

static const char* m12_path_basename_local(const char* path);

static void m12_format_missing_files_for_game(const M12_StartupMenuState* state,
                                              const char* gameId,
                                              char* out,
                                              size_t outSize) {
    size_t count;
    size_t i;
    int added = 0;
    if (!out || outSize == 0U) {
        return;
    }
    out[0] = '\0';
    if (!state || !gameId) {
        snprintf(out, outSize, "MISSING: GAME DATA");
        return;
    }
    if (strcmp(gameId, "theron") == 0) {
        snprintf(out, outSize, "MISSING: TRACK 02 JP/US .BIN/.ISO - DATA DIR BELOW");
        return;
    }
    if (strcmp(gameId, "nexus") == 0) {
        snprintf(out, outSize, "MISSING: NEXUS ISO/BIN/CUE OR EXTRACTED DM.BIN");
        return;
    }
    snprintf(out, outSize, "%s: ", m12_text(state, M12_TEXT_GAME_DATA_NOT_FOUND));
    count = M12_AssetStatus_GetRequiredFileCount(&state->assetStatus, gameId);
    for (i = 0U; i < count; ++i) {
        const M12_AssetRequiredFileStatus* file =
            M12_AssetStatus_GetRequiredFile(&state->assetStatus, gameId, i);
        if (!file || !file->required || file->matched) {
            continue;
        }
        if (added) {
            m12_append_text(out, outSize, ", ");
        }
        m12_append_text(out, outSize, file->label ? file->label : "GAME DATA");
        added = 1;
    }
    if (!added) {
        snprintf(out, outSize, "%s: VERIFIED GAME DATA", m12_text(state, M12_TEXT_GAME_DATA_NOT_FOUND));
    }
}

static void m12_show_missing_game_data_file_popup(M12_StartupMenuState* state,
                                                  const char* gameId,
                                                  const char* filename) {
    char line1[128];
    char line2[256];
    char line3[160];
    int gameIndex;
    if (!state) {
        return;
    }
    /* A deferred startup scan publishes availability only when its complete
     * snapshot is ready. Do not turn that temporary empty snapshot into a
     * missing-media error if the player reaches a game card early. Leave the
     * card in place so scan progress remains visible and the choice can be
     * retried against the finished snapshot. */
    if ((state->deferredScanPending || state->deferredScanActive) &&
        !(state->deferredScanCompletedGameMask &
          m12_deferred_game_bit(gameId))) {
        if (state->debugStartup) {
            fprintf(stderr,
                    "firestaff: launch gate game=%s result=deferred reason=startup-scan-incomplete completed-mask=0x%08x\n",
                    gameId ? gameId : "(none)",
                    state->deferredScanCompletedGameMask);
        }
        return;
    }
    gameIndex = m12_entry_index_for_game_id(state, gameId);
    snprintf(line1, sizeof(line1), "%s %s", m12_game_display_title(state, gameId), m12_text(state, M12_TEXT_GAME_DATA_NOT_FOUND));
    if (filename) snprintf(line2, sizeof(line2), "%s", filename);
    else m12_format_missing_files_for_game(state, gameId, line2, sizeof(line2));
    m12_format_data_dir_line(state, line3, sizeof(line3));
    m12_enter_message_view(state);
    if (gameIndex >= 0) {
        state->activatedIndex = gameIndex;
    }
    state->launchRequested = 0;
    state->quickResumeLaunchRequested = 0;
    state->csbImportDm1LaunchRequested = 0;
    state->csbImportDm1SavePath[0] = '\0';
    state->csbImportDm1ConfirmActive = 0;
    state->csbNewAdventureConfirmActive = 0;
    state->csbImportDm1ConfirmPath[0] = '\0';
    state->csbImportDm1ConfirmFilename[0] = '\0';
    m12_set_buffered_message(state, line1, line2, line3);
    state->messageIsMissingGameData = 1;
    snprintf(state->messageGameId,
             sizeof(state->messageGameId),
             "%s",
             gameId ? gameId : "");
}

static void m12_show_missing_game_data_popup(M12_StartupMenuState* state,
                                             const char* gameId) {
    m12_show_missing_game_data_file_popup(state, gameId, NULL);
}

static const char* m12_platform_data_instructions(const M12_StartupMenuState* state) {
#if defined(__ANDROID__)
    return m12_tr(state, "COPY GAME FILES TO Documents/Firestaff/data USING A FILE MANAGER");
#elif defined(__APPLE__) && TARGET_OS_IOS
    return m12_tr(state, "USE THE FILES APP TO COPY GAME FILES TO Firestaff/data IN THIS APP");
#else
    return m12_tr(state, "COPY ORIGINAL GAME FILES INTO THE DATA DIRECTORY");
#endif
}

static void m12_show_no_game_data_popup(M12_StartupMenuState* state) {
    char line3[256];
    const char* dataDir;
    const char* instructions;
    if (!state || M12_AssetStatus_HasOriginalFileCandidate(&state->assetStatus)) {
        return;
    }
    if (m12_show_access_denied_popup(state)) {
        return;
    }
    dataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    if (dataDir && dataDir[0] != '\0' && !FSP_DirExists(dataDir)) {
        char defaultOriginals[M12_ASSET_DATA_DIR_CAPACITY];
        char selectedPath[M12_ASSET_DATA_DIR_CAPACITY];
        const char* originalsOverride = getenv("FIRESTAFF_ORIGINALS_DIR");
        /* Bootstrap only the built-in default. A missing selected path or
         * process override may belong to an unplugged volume or be an
         * archive; a diagnostic must not create a replacement directory. */
        if ((!originalsOverride || !originalsOverride[0]) &&
            FSP_GetDefaultOriginalsDir(defaultOriginals, sizeof(defaultOriginals))) {
            snprintf(selectedPath, sizeof(selectedPath), "%s", dataDir);
            FSP_NormalizeSeparators(selectedPath);
            FSP_NormalizeSeparators(defaultOriginals);
            if (strcmp(selectedPath, defaultOriginals) == 0)
                (void)FSP_CreateDirectoryRecursive(dataDir);
        }
    }
    instructions = m12_platform_data_instructions(state);
    m12_format_data_dir_line(state, line3, sizeof(line3));
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_tr(state, "NO GAME DATA FOUND"),
                             instructions,
                             line3);
}

static int m12_show_missing_archive_tool_popup(M12_StartupMenuState* state) {
    const char* archivePath;
    const char* tools;
    char line2[256];
    if (!state || asset_scan_missing_extractor_count() <= 0) {
        return 0;
    }
    tools = asset_scan_missing_extractor_tools(0);
    if (!tools || tools[0] == '\0') {
        return 0;
    }
    archivePath = asset_scan_missing_extractor_path(0);
    if (asset_external_archive_tool_available(archivePath)) {
        snprintf(line2, sizeof(line2),
                 m12_text(state, M12_TEXT_ARCHIVE_SCAN_DISABLED_DETAILS),
                 m12_path_basename_local(archivePath),
                 "--enable-external-archive-tools");
        m12_enter_message_view(state);
        m12_set_buffered_message(
            state, m12_text(state, M12_TEXT_ARCHIVE_SCAN_DISABLED), line2,
            m12_text(state, M12_TEXT_ARCHIVE_SCAN_DISABLED_RESTART));
        return 1;
    }
    snprintf(line2, sizeof(line2),
             m12_text(state, M12_TEXT_ARCHIVE_TOOL_DETAILS),
             m12_path_basename_local(archivePath), tools);
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_text(state, M12_TEXT_ARCHIVE_TOOL_REQUIRED),
                             line2,
                             m12_text(state, M12_TEXT_RESCAN_GAME_DATA));
    return 1;
}

static int m12_show_access_denied_popup(M12_StartupMenuState* state) {
    const char* path;
    char line1[128];
    int count;
    if (!state || asset_scan_access_denied_directory_count() <= 0) {
        return 0;
    }
    count = asset_scan_access_denied_directory_count();
    path = asset_scan_access_denied_directory_path(0);
    snprintf(line1, sizeof(line1),
             m12_tr(state, count == 1 ? "%d FOLDER REQUIRES ACCESS"
                                      : "%d FOLDERS REQUIRE ACCESS"),
             count);
    m12_enter_message_view(state);
    state->messageReturnView = M12_MENU_VIEW_MAIN;
    state->messageReturnNavLevel = (int)M12_NAV_MAIN;
    m12_set_buffered_message(
        state, line1, path ? path : "(unknown path)",
        m12_tr(state, "ALLOW ACCESS IN SYSTEM SETTINGS, THEN RESCAN"));
    state->messageRescanAllGamesOnDismiss = 1;
    return 1;
}

static int m12_ready_game_count(const M12_StartupMenuState* state) {
    int ready = 0;
    int gi;
    if (!state) {
        return 0;
    }
    for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
        M12_StartupLaunchGate gate;
        if (M12_StartupMenu_GetLaunchGate(state, gi, &gate) &&
            gate.handled &&
            gate.canLaunch) {
            ready += 1;
        }
    }
    return ready;
}

static const char* m12_scan_feedback_value(const M12_StartupMenuState* state) {
    static char text[32];
    int ready = m12_ready_game_count(state);
    if (!state) {
        return "UNKNOWN";
    }
    if (ready > 0) {
        snprintf(text, sizeof(text), "%s: %d",
                 m12_tr(state, "TITLE START AVAILABLE"), ready);
        return text;
    }
    if (M12_AssetStatus_HasOriginalFileCandidate(&state->assetStatus)) {
        return "FILES FOUND";
    }
    return "NO VERIFIED DATA";
}

static void m12_publish_game_availability(M12_StartupMenuState* state) {
    FS_GameAvailability avail;
    if (!state) {
        return;
    }
    avail.dm1_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "dm1");
    avail.csb_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "csb");
    avail.dm2_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "dm2");
    avail.nexus_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "nexus");
    avail.theron_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "theron");
    avail.data_dir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    m12_update_game_availability(&avail);
}

static int m12_asset_ready_game_count(const M12_AssetStatus* status) {
    if (!status) {
        return 0;
    }
    return (M12_AssetStatus_GameAvailable(status, "dm1") ? 1 : 0) +
           (M12_AssetStatus_GameAvailable(status, "csb") ? 1 : 0) +
           (M12_AssetStatus_GameAvailable(status, "dm2") ? 1 : 0) +
           (M12_AssetStatus_GameAvailable(status, "nexus") ? 1 : 0) +
           (M12_AssetStatus_GameAvailable(status, "theron") ? 1 : 0);
}

static void m12_show_data_dir_result_popup(M12_StartupMenuState* state,
                                           int changed) {
    char line3[160];
    if (!state) {
        return;
    }
    m12_format_data_dir_line(state, line3, sizeof(line3));
    m12_enter_message_view(state);
    if (!m12_message_return_view_valid(state->messageReturnView)) {
        state->messageReturnView = M12_MENU_VIEW_MAIN;
        state->messageReturnNavLevel = (int)M12_NAV_MAIN;
    }
    m12_set_buffered_message(state,
                             changed ? m12_tr(state, "DATA DIRECTORY UPDATED")
                                     : m12_tr(state, "DATA DIRECTORY UNCHANGED"),
                             m12_scan_feedback_value(state),
                             line3);
}

static void m12_format_data_scan_progress_line(
    const M12_StartupMenuState* state,
    const M12_AssetScanProgress* progress,
    char* out,
    size_t outSize) {
    size_t pct = 0U;
    if (!out || outSize == 0U) {
        return;
    }
    if (progress && progress->totalSteps > 0U) {
        pct = (progress->completedSteps * 100U +
               progress->currentStepPercent) / progress->totalSteps;
        if (pct > 100U) {
            pct = 100U;
        }
    }
    if (progress && progress->currentGameId[0] != '\0') {
        snprintf(out, outSize, "%s  %zu%%",
                 m12_scan_game_display_title_for_locale(
                     m12_locale_index(state), progress->currentGameId), pct);
    } else {
        snprintf(out, outSize, "%zu%%", pct);
    }
}

static int m12_data_dir_scan_progress_callback(
    const M12_AssetScanProgress* progress,
    void* userData) {
    M12_StartupMenuState* state = (M12_StartupMenuState*)userData;
    char line2[256];
    char line3[160];
    if (!state || !progress) {
        return 1;
    }
    state->dataDirScanProgress = *progress;
    m12_format_data_scan_progress_line(state, progress, line2, sizeof(line2));
    m12_format_data_dir_line(state, line3, sizeof(line3));
    m12_set_buffered_message(state,
                             m12_tr(state, "SCANNING GAME DATA"),
                             line2,
                             line3);
    return state->dataDirScanCancelRequested ? 0 : 1;
}

static int m12_data_dir_scan_job_progress_callback(
    const M12_AssetScanProgress* progress,
    void* userData) {
    M12_DataDirScanJob* job = (M12_DataDirScanJob*)userData;
    if (!job || !progress) {
        return 1;
    }
    if (job->mutex) {
        SDL_LockMutex(job->mutex);
    }
    job->progress = *progress;
    if (job->mutex) {
        SDL_UnlockMutex(job->mutex);
    }
    return SDL_GetAtomicInt(&job->cancelRequested) ? 0 : 1;
}

static int SDLCALL m12_data_dir_scan_thread(void* data) {
    M12_DataDirScanJob* job = (M12_DataDirScanJob*)data;
    M12_AssetStatusScanOptions scanOptions;
    if (!job) {
        return 1;
    }
    memset(&scanOptions, 0, sizeof(scanOptions));
    scanOptions.progressFn = m12_data_dir_scan_job_progress_callback;
    scanOptions.progressUserData = job;
    scanOptions.honorRequestedDataDir = 1;
    scanOptions.dm1DungeonLanguage = job->dm1DungeonLanguage;
    job->result = M12_AssetStatus_ScanWithOptions(&job->assetStatus,
                                                  job->dataDir,
                                                  &scanOptions);
    if (job->mutex) {
        SDL_LockMutex(job->mutex);
    }
    job->progress = *M12_AssetStatus_GetScanProgress(&job->assetStatus);
    if (job->mutex) {
        SDL_UnlockMutex(job->mutex);
    }
    SDL_SetAtomicInt(&job->done, 1);
    return job->result ? 0 : 1;
}

static void m12_free_data_dir_scan_job(M12_DataDirScanJob* job) {
    if (!job) {
        return;
    }
    if (job->mutex) {
        SDL_DestroyMutex(job->mutex);
    }
    free(job);
}

static void m12_apply_completed_asset_scan(M12_StartupMenuState* state) {
    int gameIndex;
    M12_Config config;
    if (!state) {
        return;
    }
    m12_sync_entries_from_assets(state);
    m12_apply_auto_platform_versions(state);
    (void)M12_Config_Load(&config, NULL);
    m12_apply_persisted_version_ids(state, &config);
    /* A data-directory rescan can invalidate a persisted release index while
     * leaving its explicit platform selection intact.  Repair the selected
     * version just as InitWithOptions does after a synchronous scan, so the
     * options panel and the launch gate describe the same matched edition. */
    for (gameIndex = 0; gameIndex < M12_CONFIG_GAME_COUNT; ++gameIndex) {
        m12_normalize_game_version_index(state, gameIndex, 1);
    }
    m12_apply_persisted_version_ids(state, &config);
    for (gameIndex = 0; gameIndex < M12_CONFIG_GAME_COUNT; ++gameIndex)
        m12_normalize_game_version_index(state, gameIndex, 1);
    m12_publish_game_availability(state);
    m12_sync_card_art(state);
    M12_CreatureArt_Init(&state->creatureArt,
                         M12_AssetStatus_GetDataDir(&state->assetStatus),
                         (unsigned int)time(NULL));
    m12_probe_quick_resume(state);
    m12_save_config(state);
}

static void m12_show_completed_data_dir_scan_message(M12_StartupMenuState* state) {
    /* Keep actionable scan results intact for both synchronous selection and
     * a dialog's asynchronous completion. Candidates without a ready edition
     * still need the directory result's incomplete-data explanation. */
    if (m12_show_access_denied_popup(state) ||
        m12_show_missing_archive_tool_popup(state)) return;
    if (m12_asset_ready_game_count(&state->assetStatus) == 0 &&
        !M12_AssetStatus_HasOriginalFileCandidate(&state->assetStatus)) {
        m12_show_no_game_data_popup(state);
        return;
    }
    m12_show_data_dir_result_popup(state, 1);
}

static void m12_update_data_dir_scan_message(M12_StartupMenuState* state) {
    char line2[256];
    char line3[160];
    if (!state || !state->dataDirScanActive) {
        return;
    }
    m12_format_data_scan_progress_line(state, &state->dataDirScanProgress,
                                       line2,
                                       sizeof(line2));
    m12_format_data_dir_line(state, line3, sizeof(line3));
    m12_set_buffered_message(
        state,
        state->dataDirScanCancelRequested
            ? m12_tr(state, "CANCELLING DATA SCAN")
            : m12_tr(state, "SCANNING GAME DATA"),
        state->dataDirScanCancelRequested
            ? m12_tr(state, "WAITING FOR CURRENT FILE CHECK TO FINISH")
            : line2,
        line3);
}

static void m12_cancel_data_dir_scan(M12_StartupMenuState* state) {
    M12_DataDirScanJob* job;
    if (!state || !state->dataDirScanActive) {
        return;
    }
    state->dataDirScanCancelRequested = 1;
    job = (M12_DataDirScanJob*)state->dataDirScanJob;
    if (job) {
        SDL_SetAtomicInt(&job->cancelRequested, 1);
    } else {
        M12_AssetStatus_RequestCancel(&state->assetStatus);
    }
    m12_update_data_dir_scan_message(state);
}

/* SDL's macOS folder dialog has returned these relative display tokens after
 * a selection. They do not identify the folder the player picked, and must
 * never replace the persisted game-data root. */
static int m12_data_directory_dialog_token_is_placeholder(const char* path) {
    const char* cursor;
    int sawDot = 0;
    if (!path || path[0] == '\0') {
        return 0;
    }
    /* Accept only a sequence of single-dot path components. This catches
     * SDL/macOS variants such as "./." and ".//" without rejecting the
     * valid parent-directory selection ".." or "../Games/DM". */
    cursor = path;
    while (*cursor) {
        const char* component;
        size_t componentLength;
        while (*cursor == '/' || *cursor == '\\') {
            ++cursor;
        }
        if (!*cursor) {
            break;
        }
        component = cursor;
        while (*cursor && *cursor != '/' && *cursor != '\\') {
            ++cursor;
        }
        componentLength = (size_t)(cursor - component);
        if (componentLength != 1U || component[0] != '.') {
            return 0;
        }
        sawDot = 1;
    }
    return sawDot;
}

/* stat-based directory checks collapse EACCES into "not found". Probe path
 * visibility separately so a denied parent (including macOS folder access)
 * is not reported as a missing game-data directory. */
static int m12_data_directory_access_denied(const char* path) {
    if (!path || path[0] == '\0') {
        return 0;
    }
    errno = 0;
    if (FSP_DirExists(path)) {
#if defined(_WIN32)
        if (_access(path, 4) == 0) {
#else
        if (access(path, R_OK | X_OK) == 0) {
#endif
            return 0;
        }
#if defined(_WIN32)
    } else if (_access(path, 0) == 0) {
#else
    } else if (access(path, F_OK) == 0) {
#endif
        /* The path exists but is not a directory. */
        return 0;
    }
    return errno == EACCES || errno == EPERM;
}

static void m12_show_selected_directory_access_denied(
    M12_StartupMenuState* state, const char* path) {
    char line1[128];
    if (!state || !path || path[0] == '\0') {
        return;
    }
    snprintf(line1, sizeof(line1), m12_tr(state, "%d FOLDER REQUIRES ACCESS"),
             1);
    m12_enter_message_view(state);
    state->messageReturnView = M12_MENU_VIEW_MAIN;
    state->messageReturnNavLevel = (int)M12_NAV_MAIN;
    m12_set_buffered_message(
        state, line1, path,
        m12_tr(state, "ALLOW ACCESS IN SYSTEM SETTINGS, THEN RESCAN"));
    state->messageRescanAllGamesOnDismiss = 1;
}

/* SDL's native folder dialog may return a relative path (notably "." on
 * some macOS dialog backends). Store the resolved directory, never that
 * display token, so the next launcher run scans the folder the user chose
 * rather than silently treating the working directory as game data. */
static int m12_canonicalize_data_directory(const char* input,
                                           char* out,
                                           size_t outSize) {
    char normalized[FSP_PATH_MAX];

    if (!input || input[0] == '\0' || !out || outSize == 0U ||
        m12_data_directory_dialog_token_is_placeholder(input) ||
        strlen(input) >= sizeof(normalized)) {
        return 0;
    }
    snprintf(normalized, sizeof(normalized), "%s", input);
    FSP_NormalizeSeparators(normalized);
    return FSP_DirExists(normalized) &&
           FSP_ResolvePhysicalPath(out, outSize, normalized) &&
           FSP_DirExists(out);
}

/* Persist the resolved directory rather than a dialog's relative token or
 * symlink spelling, so future scans keep targeting the same physical folder. */
static void m12_copy_persisted_data_directory(const char* canonical,
                                              char* out,
                                              size_t outSize) {
    if (!out || outSize == 0U) {
        return;
    }
    snprintf(out, outSize, "%s", canonical ? canonical : "");
    FSP_NormalizeSeparators(out);
}

/* A folder choice is valid independently of whether the first scan finds a
 * recognised game file. Keep that physical path visible and persistent when
 * the scanner returns an otherwise empty status record. */
static void m12_preserve_selected_data_directory(M12_StartupMenuState* state,
                                                 const char* selectedDataDir) {
    const char* scannedDataDir;
    if (!state || !selectedDataDir || selectedDataDir[0] == '\0') {
        return;
    }
    scannedDataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    /* The scan is allowed to resolve individual game leaves for discovery,
     * but the directory selected in the native dialog is the user's durable
     * launcher root.  In particular, never let a backend's "." result win
     * over that canonical selection. */
    if (strcmp(scannedDataDir, selectedDataDir) != 0) {
        snprintf(state->assetStatus.dataDir, sizeof(state->assetStatus.dataDir),
                 "%s", selectedDataDir);
    }
    snprintf(state->selectedDataDir, sizeof(state->selectedDataDir), "%s",
             selectedDataDir);
}

static void m12_show_language_scan_result(M12_StartupMenuState* state, int cancelled,
                                           int returnView, int returnNavLevel) {
    char line3[160];
    state->dataDirScanActive=0;
    state->dataDirScanCancelRequested=0;
    state->dataDirScanCancelled=cancelled;
    state->dm1LanguageRescanPending=0;
    state->dataDirScanProgress.cancelled=cancelled;
    m12_format_data_dir_line(state,line3,sizeof(line3));
    m12_enter_message_view(state);
    state->messageReturnView=returnView;
    state->messageReturnNavLevel=returnNavLevel;
    m12_set_buffered_message(state,
        m12_tr(state,cancelled ? "DATA SCAN CANCELLED" : "DATA SCAN FAILED"),
        m12_tr(state,"GAME AVAILABILITY WAS NOT UPDATED"),line3);
}

static int m12_begin_async_data_dir_scan(M12_StartupMenuState* state,
                                         const char* dataDir, int languageRescan) {
    M12_DataDirScanJob* job;
    char canonicalDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    int returnView, returnNavLevel;
    if (!state) return 0;
    returnView=state->view;
    returnNavLevel=(int)g_nav_level;
    if (!dataDir || dataDir[0] == '\0') {
        if (languageRescan) m12_show_language_scan_result(state,0,returnView,returnNavLevel);
        return 0;
    }
    if (m12_data_directory_dialog_token_is_placeholder(dataDir)) {
        m12_show_data_dir_result_popup(state, 0);
        return 0;
    }
    if (languageRescan && state->deferredScanActive) {
        state->dm1LanguageRescanPending = 1;
        return 1;
    }
    if (languageRescan) {
        if (strlen(dataDir)>=sizeof(canonicalDataDir)) {
            m12_show_language_scan_result(state,0,returnView,returnNavLevel);
            return 0;
        }
        snprintf(canonicalDataDir,sizeof(canonicalDataDir),"%s",dataDir);
    } else if (!m12_canonicalize_data_directory(dataDir, canonicalDataDir,
                                         sizeof(canonicalDataDir))) {
        if (m12_data_directory_access_denied(dataDir)) {
            m12_show_selected_directory_access_denied(state, dataDir);
            return 0;
        }
        char line3[160];
        m12_format_data_dir_line(state, line3, sizeof(line3));
        m12_enter_message_view(state);
        state->messageReturnView = M12_MENU_VIEW_MAIN;
        state->messageReturnNavLevel = (int)M12_NAV_MAIN;
        m12_set_buffered_message(state,
                                 m12_tr(state, "DATA DIRECTORY NOT FOUND"),
                                 m12_tr(state, "CHOOSE AN EXISTING FOLDER"),
                                 line3);
        return 0;
    }
    m12_cancel_deferred_startup_scan_and_join(state);
    if (state->dataDirScanActive || state->dataDirScanJob) {
        m12_cancel_data_dir_scan(state);
        return 0;
    }
    job = (M12_DataDirScanJob*)calloc(1U, sizeof(*job));
    if (!job) {
        if (languageRescan) {
            m12_show_language_scan_result(state,0,returnView,returnNavLevel);
            return 0;
        }
        return M12_StartupMenu_SetDataDirectory(state, canonicalDataDir);
    }
    job->mutex = SDL_CreateMutex();
    if (!job->mutex) {
        m12_free_data_dir_scan_job(job);
        if (languageRescan) {
            m12_show_language_scan_result(state,0,returnView,returnNavLevel);
            return 0;
        }
        return M12_StartupMenu_SetDataDirectory(state, canonicalDataDir);
    }
    job->dm1DungeonLanguage=m12_dm1_dungeon_language(state);
    job->languageRescan=languageRescan;
    job->returnView=state->view;
    job->returnNavLevel=(int)g_nav_level;
    snprintf(job->dataDir, sizeof(job->dataDir), "%s", canonicalDataDir);
    /* Folder picks retain their resolved path. A language rescan keeps the
     * existing file, virtual member or offline root without parent promotion. */
    m12_copy_persisted_data_directory(canonicalDataDir,
                                      job->selectedDataDir,
                                      sizeof(job->selectedDataDir));
    SDL_SetAtomicInt(&job->cancelRequested, 0);
    SDL_SetAtomicInt(&job->done, 0);
    state->dataDirScanActive = 1;
    state->dataDirScanCancelRequested = 0;
    state->dataDirScanCancelled = 0;
    memset(&state->dataDirScanProgress, 0, sizeof(state->dataDirScanProgress));
    state->dataDirScanJob = job;
    m12_enter_message_view(state);
    state->messageReturnView = M12_MENU_VIEW_MAIN;
    state->messageReturnNavLevel = (int)M12_NAV_MAIN;
    m12_set_buffered_message(state,
                             m12_tr(state, "SCANNING GAME DATA"),
                             m12_tr(state, "STARTING"),
                             canonicalDataDir);
    job->thread = SDL_CreateThread(m12_data_dir_scan_thread,
                                   "m12-data-dir-scan",
                                   job);
    if (!job->thread) {
        state->dataDirScanJob = NULL;
        state->dataDirScanActive = 0;
        m12_free_data_dir_scan_job(job);
        if (languageRescan) {
            m12_show_language_scan_result(state,0,returnView,returnNavLevel);
            return 0;
        }
        return M12_StartupMenu_SetDataDirectory(state, dataDir);
    }
    return 1;
}

static void m12_request_dm1_language_scan(M12_StartupMenuState* state) {
    const char* root;
    if (!state || state->deferredScanPending ||
        (state->assetStatus.dm1DungeonLanguage==m12_dm1_dungeon_language(state) &&
         !state->dataDirScanJob)) return;
    if (state->deferredScanActive) {
        state->dm1LanguageRescanPending = 1;
        return;
    }
    if (state->dataDirScanJob) {
        const M12_DataDirScanJob* job=(const M12_DataDirScanJob*)state->dataDirScanJob;
        if (job->dm1DungeonLanguage==m12_dm1_dungeon_language(state) &&
            !state->dm1LanguageRescanPending) return;
        state->dm1LanguageRescanPending=1;
        m12_cancel_data_dir_scan(state);
        return;
    }
    root=state->selectedDataDir[0] ? state->selectedDataDir :
        M12_AssetStatus_GetDataDir(&state->assetStatus);
    (void)m12_begin_async_data_dir_scan(state,root,1);
}

/* A cancelled language request stays selected. Only an explicit start action
 * retries it; returning from its message or drawing a frame never scans. */
static int m12_retry_dm1_language_scan(M12_StartupMenuState* state, int entryIndex,
                                       int returnToOptions) {
    const M12_MenuEntry* entry;
    if (!state) return 0;
    entry=M12_StartupMenu_GetEntry(state,entryIndex);
    if (!entry || entry->kind!=M12_MENU_ENTRY_GAME ||
        entry->sourceKind!=M12_MENU_SOURCE_BUILTIN_CATALOG ||
        !entry->gameId || strcmp(entry->gameId,"dm1")!=0 ||
        state->assetStatus.dm1DungeonLanguage==m12_dm1_dungeon_language(state)) return 0;
    state->launchRequested=0;
    state->quickResumeLaunchRequested=0;
    if (!state->dataDirScanJob) {
        /* Resume/Load keeps its original view and selected save. The player
         * repeats that action after scanning; it must not become New Game. */
        if (returnToOptions) {
            state->activatedIndex=entryIndex;
            state->view=M12_MENU_VIEW_GAME_OPTIONS;
            state->gameCardFlowStage=2;
            state->gameOptSelectedRow=M12_GAME_OPT_ROW_COUNT;
        }
        m12_request_dm1_language_scan(state);
    }
    return 1;
}

int M12_StartupMenu_SetDataDirectory(M12_StartupMenuState* state,
                                     const char* dataDir) {
    M12_AssetStatusScanOptions scanOptions;
    M12_AssetStatus scannedAssetStatus;
    char canonicalDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char selectedDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    int scanOk;
    if (!state || !dataDir || dataDir[0] == '\0') {
        return 0;
    }
    if (m12_data_directory_dialog_token_is_placeholder(dataDir)) {
        m12_show_data_dir_result_popup(state, 0);
        return 0;
    }
    if (!m12_canonicalize_data_directory(dataDir, canonicalDataDir,
                                         sizeof(canonicalDataDir))) {
        if (m12_data_directory_access_denied(dataDir)) {
            m12_show_selected_directory_access_denied(state, dataDir);
            return 0;
        }
        char line3[160];
        m12_format_data_dir_line(state, line3, sizeof(line3));
        m12_enter_message_view(state);
        m12_set_buffered_message(state,
                                 m12_tr(state, "DATA DIRECTORY NOT FOUND"),
                                 m12_tr(state, "CHOOSE AN EXISTING FOLDER"),
                                 line3);
        return 0;
    }
    m12_cancel_deferred_startup_scan_and_join(state);
    /* Keep the resolved physical path in the settings row and config. The
     * dialog may return a relative path or an alias such as /tmp, while the
     * scanner and future launches must target the same resolved directory. */
    m12_copy_persisted_data_directory(canonicalDataDir, selectedDataDir,
                                      sizeof(selectedDataDir));
    state->dataDirScanActive = 1;
    state->dataDirScanCancelRequested = 0;
    state->dataDirScanCancelled = 0;
    memset(&state->dataDirScanProgress, 0, sizeof(state->dataDirScanProgress));
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_tr(state, "SCANNING GAME DATA"),
                             m12_tr(state, "STARTING"),
                             canonicalDataDir);
    memset(&scanOptions, 0, sizeof(scanOptions));
    scanOptions.progressFn = m12_data_dir_scan_progress_callback;
    scanOptions.progressUserData = state;
    scanOptions.cancelFlag = &state->dataDirScanCancelRequested;
    scanOptions.honorRequestedDataDir = 1;
    scanOptions.dm1DungeonLanguage = m12_dm1_dungeon_language(state);
    /* Keep the currently admitted game set live until the replacement scan
     * completes.  ScanWithOptions publishes an empty cancelled status on
     * cancellation, so scanning directly into state->assetStatus would make
     * the message below false and discard the previous usable data set. */
    scanOk = M12_AssetStatus_ScanWithOptions(&scannedAssetStatus,
                                             canonicalDataDir,
                                             &scanOptions);
    state->dataDirScanProgress =
        *M12_AssetStatus_GetScanProgress(&scannedAssetStatus);
    state->dataDirScanActive = 0;
    state->dataDirScanCancelled = state->dataDirScanProgress.cancelled;
    if (!scanOk) {
        char line3[160];
        m12_format_data_dir_line(state, line3, sizeof(line3));
        m12_enter_message_view(state);
        state->messageReturnView = M12_MENU_VIEW_MAIN;
        state->messageReturnNavLevel = (int)M12_NAV_MAIN;
        m12_set_buffered_message(state,
                                 state->dataDirScanCancelled
                                     ? m12_tr(state, "DATA SCAN CANCELLED")
                                     : m12_tr(state, "DATA SCAN FAILED"),
                                 state->dataDirScanCancelled
                                     ? m12_tr(state, "GAME AVAILABILITY WAS NOT UPDATED")
                                     : m12_tr(state, "CHOOSE AN EXISTING FOLDER"),
                                 line3);
        return 0;
    }
    state->assetStatus = scannedAssetStatus;
    m12_preserve_selected_data_directory(state, selectedDataDir);
    m12_apply_completed_asset_scan(state);
    m12_show_completed_data_dir_scan_message(state);
    return 1;
}

static void m12_export_save_manifest_json(M12_StartupMenuState* state) {
    M12_Config config;
    if (!state) {
        return;
    }
    m12_save_config(state);
    M12_Config_Load(&config, NULL);
    m12_enter_message_view(state);
    if (M12_Config_ExportSaveManifestJSON(&config, NULL)) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "SAVE MANIFEST EXPORTED"),
                                 m12_tr(state, "SAVE FILES ARE NOT COPIED"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    } else {
        m12_set_buffered_message(state,
                                 m12_tr(state, "EXPORT FAILED"),
                                 m12_tr(state, "CHECK YOUR SETTINGS FOLDER"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    }
}

static int m12_file_exists_regular(const char* path) {
    FILE* fp;
    if (!path || path[0] == '\0') {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    fclose(fp);
    return 1;
}

static const char* m12_path_basename_local(const char* path) {
    const char* slash;
    const char* backslash;
    if (!path) {
        return "";
    }
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    if (backslash && (!slash || backslash > slash)) {
        slash = backslash;
    }
    return slash ? slash + 1 : path;
}

static int m12_build_pc34_export_path_for_quickresume(
    const char* quickSavePath,
    char* outPath,
    int outPathSize)
{
    const char* base;
    const char* slash;
    const char* backslash;
    int dirLen;
    int stemLen;

    if (!quickSavePath || quickSavePath[0] == '\0' ||
        !outPath || outPathSize <= 0) {
        return 0;
    }
    outPath[0] = '\0';
    base = m12_path_basename_local(quickSavePath);
    if (!base || base[0] == '\0') {
        return 0;
    }
    slash = strrchr(quickSavePath, '/');
    backslash = strrchr(quickSavePath, '\\');
    if (backslash && (!slash || backslash > slash)) {
        slash = backslash;
    }
    dirLen = slash ? (int)(slash - quickSavePath) : 0;
    stemLen = (int)strlen(base);
    if (stemLen > 4 && strcmp(base + stemLen - 4, ".sav") == 0) {
        stemLen -= 4;
    }
    if (dirLen > 0) {
        return snprintf(outPath, (size_t)outPathSize, "%.*s/%.*s-pc34.sav",
                        dirLen, quickSavePath, stemLen, base) < outPathSize;
    }
    return snprintf(outPath, (size_t)outPathSize, "%.*s-pc34.sav",
                    stemLen, base) < outPathSize;
}

int M12_StartupMenu_ExportQuickResumeDM1PC34(M12_StartupMenuState* state,
                                             char* outPath,
                                             int outPathSize)
{
    char exportPath[512];

    if (outPath && outPathSize > 0) {
        outPath[0] = '\0';
    }
    if (!state || !state->quickResumeAvailable ||
        strcmp(state->quickResumeGameId, "dm1") != 0 ||
        state->quickResumeSavePath[0] == '\0') {
        return -1;
    }
    if (!m12_build_pc34_export_path_for_quickresume(
            state->quickResumeSavePath, exportPath, (int)sizeof(exportPath))) {
        return -1;
    }
    if (m12_file_exists_regular(exportPath)) {
        return -1;
    }
    if (!M11_GameView_ExportQuickSaveAsDM1PC34(
            state->quickResumeSavePath, exportPath)) {
        return -1;
    }
    if (outPath && outPathSize > 0) {
        snprintf(outPath, (size_t)outPathSize, "%s", exportPath);
    }
    return 0;
}

static void m12_export_save_settings_action(M12_StartupMenuState* state) {
    char outPath[512];

    if (!state) {
        return;
    }
    if (state->quickResumeAvailable &&
        strcmp(state->quickResumeGameId, "dm1") == 0) {
        m12_enter_message_view(state);
        if (M12_StartupMenu_ExportQuickResumeDM1PC34(
                state, outPath, (int)sizeof(outPath)) == 0) {
            m12_set_buffered_message(
                state,
                m12_tr(state, "DM1 PC34 SAVE EXPORTED"),
                m12_path_basename_local(outPath),
                m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        } else {
            m12_set_buffered_message(
                state,
                m12_tr(state, "PC34 EXPORT FAILED"),
                m12_tr(state, "CHECK QUICK RESUME SAVE"),
                m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        }
        return;
    }
    m12_export_save_manifest_json(state);
}

int M12_StartupMenu_OpenSaveBrowser(M12_StartupMenuState* state)
{
    const char* dataDir;
    int count;

    if (!state) {
        return -1;
    }
    dataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    if (state->view == M12_MENU_VIEW_MAIN ||
        state->view == M12_MENU_VIEW_SETTINGS) {
        state->saveBrowserReturnView = state->view;
    } else {
        state->saveBrowserReturnView = M12_MENU_VIEW_SETTINGS;
    }
    count = M12_SaveBrowser_Scan(&state->saveBrowser, dataDir);
    if (count <= 0) {
        m12_enter_message_view(state);
        m12_set_buffered_message(state,
                                 m12_tr(state, "NO SAVES FOUND"),
                                 m12_tr(state, "SAVE A GAME FIRST"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return -1;
    }
    state->view = M12_MENU_VIEW_SAVE_BROWSER;
    return 0;
}

int M12_StartupMenu_ExportSelectedSaveBrowserDM1PC34(M12_StartupMenuState* state,
                                                     char* outPath,
                                                     int outPathSize)
{
    const char* dataDir;

    if (outPath && outPathSize > 0) {
        outPath[0] = '\0';
    }
    if (!state || state->view != M12_MENU_VIEW_SAVE_BROWSER) {
        return -1;
    }
    dataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    return M12_SaveBrowser_ExportSelectedAsDM1PC34(&state->saveBrowser,
                                                   dataDir,
                                                   outPath,
                                                   outPathSize);
}

int M12_StartupMenu_ExportSaveBrowserDM1PC34CorpusReceipt(
    M12_StartupMenuState* state,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt)
{
    const char* dataDir;

    if (!state || !outReceipt || state->view != M12_MENU_VIEW_SAVE_BROWSER) {
        return -1;
    }
    dataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    /*
     * ReDMCSB SAVEHEAD.C F0430 lines ~57-109 and CEDTINCD.C F7057
     * lines ~266-294 are consumed in the save-browser corpus receipt.
     * M12 routes launcher export through that receipt instead of
     * rebuilding DM1 PC34 readiness from selected-entry diagnostics.
     */
    return M12_SaveBrowser_ExportDM1PC34CorpusReceipt(&state->saveBrowser,
                                                      dataDir,
                                                      outReceipt);
}

int M12_StartupMenu_ImportDM1PC34CorpusReceipt(
    M12_StartupMenuState* state,
    const char* importDir,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt)
{
    const char* dataDir;

    if (!state || !importDir || !*importDir || !outReceipt) {
        return -1;
    }
    dataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    /*
     * ReDMCSB SAVEHEAD.C F0429 lines ~30-54 and CEDTINCD.C F7057
     * lines ~266-294 remain the DM1 corpus import gate.  The launcher
     * consumes the save-browser receipt so arbitrary filenames are not
     * accepted unless the original save-parts pass that gate.
     */
    return M12_SaveBrowser_ImportDM1PC34CorpusReceipt(dataDir,
                                                      importDir,
                                                      outReceipt);
}

/* The newest CSB prison party is the usual one to take to the main game. */
static int m12_save_browser_select_csb_prison_party(
    M12_StartupMenuState* state) {
    int i;
    for (i = 0; i < state->saveBrowser.entryCount; ++i) {
        if (state->saveBrowser.entries[i].csbNewAdventureReady) {
            state->saveBrowser.selectedIndex = i;
            state->saveBrowser.scrollOffset = i > 7 ? i - 7 : 0;
            return 1;
        }
    }
    return 0;
}

static void m12_export_save_browser_settings_action(M12_StartupMenuState* state) {
    char outPath[512];

    if (!state) {
        return;
    }
    if (M12_StartupMenu_ExportSelectedSaveBrowserDM1PC34(
            state, outPath, (int)sizeof(outPath)) == 0) {
        m12_enter_message_view(state);
        m12_set_buffered_message(
            state,
            m12_tr(state, "DM1 PC34 SAVE EXPORTED"),
            m12_path_basename_local(outPath),
            m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    } else {
        m12_enter_message_view(state);
        m12_set_buffered_message(
            state,
            m12_tr(state, "PC34 EXPORT FAILED"),
            m12_tr(state, "SELECT A VALID DM1 SAVE"),
            m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    }
}

int M12_StartupMenu_ImportSaveManifestPath(M12_StartupMenuState* state,
                                           const char* path) {
    M12_Config config;
    if (!state) {
        return 0;
    }
    M12_Config_Load(&config, NULL);
    m12_enter_message_view(state);
    if (M12_Config_ImportSaveManifestJSON(&config, path)) {
        M12_Config_Save(&config);
        m12_apply_loaded_config(state, config.dataDir, NULL, NULL);
        m12_sync_entries_from_assets(state);
        m12_publish_game_availability(state);
        m12_sync_card_art(state);
        M12_CreatureArt_Init(&state->creatureArt,
                             M12_AssetStatus_GetDataDir(&state->assetStatus),
                             (unsigned int)time(NULL));
        m12_probe_quick_resume(state);
        /* Probe owns the final save identity, including a validated fallback.
         * Persist that identity instead of restoring rejected manifest input. */
        m12_save_config(state);
        m12_set_buffered_message(state,
                                 m12_tr(state, "SAVE MANIFEST IMPORTED"),
                                 m12_tr(state, "QUICK RESUME PATH UPDATED"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return 1;
    } else {
        m12_set_buffered_message(state,
                                 m12_tr(state, "IMPORT FAILED"),
                                 m12_tr(state, "EXPORT A SAVE MANIFEST FIRST"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    }
    return 0;
}

static void m12_import_save_manifest_json(M12_StartupMenuState* state) {
    (void)M12_StartupMenu_ImportSaveManifestPath(state, NULL);
}

static void SDLCALL m12_data_dir_dialog_callback(void* userdata,
                                                 const char* const* filelist,
                                                 int filter) {
    (void)filter;
    M12_StartupMenu_CompleteDataDirDialog(
        userdata,
        filelist && filelist[0] && filelist[0][0] != '\0'
            ? filelist[0] : NULL);
}

static void m12_begin_data_dir_browse(M12_StartupMenuState* state) {
    const char* current;
    void* callbackToken;
    char line3[160];
    if (!state || state->dataDirPickerActive || state->dataDirDialogJob) {
        return;
    }
    /* Use the same defensive value shown in Settings.  SDL's macOS dialog
     * can briefly leave assetStatus at its current-directory token (".");
     * feeding that straight back into the next dialog makes the bad display
     * state self-perpetuating. */
    current = M12_StartupMenu_GetVisibleDataDir(state);
    if (!current || current[0] == '\0') {
        current = NULL;
    }
    m12_enter_message_view(state);
    m12_format_data_dir_line(state, line3, sizeof(line3));
    m12_set_buffered_message(state,
                             m12_tr(state, "CHOOSE GAME DATA FOLDER"),
                             m12_tr(state, "THE LAUNCHER WILL RESCAN AFTER SELECTION"),
                             line3);
    callbackToken = M12_StartupMenu_BeginDataDirDialog(state);
    if (!callbackToken) {
        m12_show_data_dir_result_popup(state, 0);
        return;
    }
    SDL_ShowOpenFolderDialog(m12_data_dir_dialog_callback,
                             callbackToken,
                             NULL,
                             current,
                             false);
    if (!state->dataDirPickerActive &&
        state->view == M12_MENU_VIEW_MESSAGE &&
        state->messageLine1 &&
        strcmp(state->messageLine1,
               m12_tr(state, "DATA DIRECTORY UNCHANGED")) == 0) {
        state->messageReturnView = M12_MENU_VIEW_MAIN;
        state->messageReturnNavLevel = (int)M12_NAV_MAIN;
    }
}

static int m12_native_dialogs_disabled_for_test(void) {
    const char* driver = getenv("SDL_VIDEODRIVER");
    const char* activeDriver = SDL_GetCurrentVideoDriver();
    if (driver && strcmp(driver, "dummy") == 0) {
        return 1;
    }
    if (activeDriver && strcmp(activeDriver, "dummy") == 0) {
        return 1;
    }
    return 0;
}

static void m12_release_folder_dialog_job(M12_FolderDialogJob* job) {
    if (job && SDL_AtomicDecRef(&job->refs)) {
        SDL_free(job);
    }
}

static void* m12_begin_folder_dialog_job(M12_StartupMenuState* state,
                                         int kind) {
    M12_FolderDialogJob* job;
    void** stateJob;
    if (!state || state->dataDirPickerActive) {
        return NULL;
    }
    switch (kind) {
        case M12_FOLDER_DIALOG_CUSTOM_MUSIC:
            stateJob = &state->customMusicDirDialogJob;
            break;
        case M12_FOLDER_DIALOG_DATA_DIRECTORY:
            stateJob = &state->dataDirDialogJob;
            break;
        case M12_FOLDER_DIALOG_UNICODE_FONT:
            stateJob = &state->unicodeFontDialogJob;
            break;
        case M12_FOLDER_DIALOG_ARTPACK:
            stateJob = &state->artpackDialogJob;
            break;
        default:
            return NULL;
    }
    if (*stateJob) {
        return NULL;
    }
    job = (M12_FolderDialogJob*)SDL_calloc(1U, sizeof(*job));
    if (!job) {
        return NULL;
    }
    job->kind = kind;
    SDL_SetAtomicInt(&job->refs, 2);
    SDL_SetAtomicInt(&job->done, 0);
    *stateJob = job;
    state->dataDirPickerActive = 1;
    return job;
}

static void m12_complete_folder_dialog_job(void* callbackToken,
                                           const char* selectedPath,
                                           int expectedKind) {
    M12_FolderDialogJob* job = (M12_FolderDialogJob*)callbackToken;
    size_t pathLength;
    if (!job || job->kind != expectedKind) {
        return;
    }
    if (selectedPath && selectedPath[0] != '\0') {
        pathLength = strlen(selectedPath);
        if (pathLength >= sizeof(job->path)) {
            job->result = M12_FOLDER_DIALOG_PATH_TOO_LONG;
        } else {
            memcpy(job->path, selectedPath, pathLength + 1U);
            job->result = M12_FOLDER_DIALOG_SELECTED;
        }
    } else {
        job->result = M12_FOLDER_DIALOG_CANCELLED;
    }
    /* Publish the bounded result before dropping the callback's reference.
     * SDL atomics provide the cross-thread visibility required by Update. */
    SDL_SetAtomicInt(&job->done, 1);
    m12_release_folder_dialog_job(job);
}

void* M12_StartupMenu_BeginCustomMusicDirDialog(
    M12_StartupMenuState* state) {
    return m12_begin_folder_dialog_job(
        state, M12_FOLDER_DIALOG_CUSTOM_MUSIC);
}

void M12_StartupMenu_CompleteCustomMusicDirDialog(
    void* callbackToken,
    const char* selectedPath) {
    m12_complete_folder_dialog_job(callbackToken, selectedPath,
                                   M12_FOLDER_DIALOG_CUSTOM_MUSIC);
}

void* M12_StartupMenu_BeginDataDirDialog(M12_StartupMenuState* state) {
    return m12_begin_folder_dialog_job(
        state, M12_FOLDER_DIALOG_DATA_DIRECTORY);
}

void M12_StartupMenu_CompleteDataDirDialog(void* callbackToken,
                                           const char* selectedPath) {
    m12_complete_folder_dialog_job(callbackToken, selectedPath,
                                   M12_FOLDER_DIALOG_DATA_DIRECTORY);
}

void* M12_StartupMenu_BeginUnicodeFontDialog(M12_StartupMenuState* state) {
    return m12_begin_folder_dialog_job(
        state, M12_FOLDER_DIALOG_UNICODE_FONT);
}

void M12_StartupMenu_CompleteUnicodeFontDialog(void* callbackToken,
                                               const char* selectedPath) {
    m12_complete_folder_dialog_job(callbackToken, selectedPath,
                                   M12_FOLDER_DIALOG_UNICODE_FONT);
}

void* M12_StartupMenu_BeginArtpackDialog(M12_StartupMenuState* state) {
    return m12_begin_folder_dialog_job(state, M12_FOLDER_DIALOG_ARTPACK);
}

void M12_StartupMenu_CompleteArtpackDialog(void* callbackToken,
                                          const char* selectedPath) {
    m12_complete_folder_dialog_job(callbackToken, selectedPath,
                                   M12_FOLDER_DIALOG_ARTPACK);
}

static void SDLCALL m12_custom_music_dir_dialog_callback(
    void* userdata,
    const char* const* filelist,
    int filter) {
    (void)filter;
    M12_StartupMenu_CompleteCustomMusicDirDialog(
        userdata,
        filelist && filelist[0] && filelist[0][0] != '\0'
            ? filelist[0] : NULL);
}

static void m12_begin_custom_music_dir_browse(M12_StartupMenuState* state) {
    const char* current = NULL;
    M12_FolderDialogJob* job;
    if (!state || state->dataDirPickerActive ||
        state->customMusicDirDialogJob) {
        return;
    }
    if (state->settings.customMusicPath[0] != '\0' &&
        FSP_DirExists(state->settings.customMusicPath)) {
        current = state->settings.customMusicPath;
    }
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_tr(state, "CUSTOM MUSIC"),
                             current ? current : m12_tr(state, "NOT SET"),
                             m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    if (m12_native_dialogs_disabled_for_test()) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "CUSTOM MUSIC FOLDER UNCHANGED"),
                                 m12_tr(state, "NATIVE FILE DIALOG DISABLED"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return;
    }
    job = (M12_FolderDialogJob*)
        M12_StartupMenu_BeginCustomMusicDirDialog(state);
    if (!job) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "CUSTOM MUSIC FOLDER UNCHANGED"),
                                 m12_tr(state, "NOT ENOUGH MEMORY"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return;
    }
    SDL_ShowOpenFolderDialog(m12_custom_music_dir_dialog_callback,
                             job,
                             NULL,
                             current,
                             false);
}

static void m12_begin_unicode_font_browse(M12_StartupMenuState* state) {
    static const SDL_DialogFileFilter filters[] = {
        {"Font files", "ttf;otf;ttc"},
        {"All files", "*"}
    };
    void* callbackToken;
    if (!state || state->dataDirPickerActive || state->unicodeFontDialogJob) {
        return;
    }
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_tr(state, "CHOOSE UNICODE FONT"),
                             m12_tr(state, "SELECT A BROAD TTF OR OTF FONT"),
                             m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    if (m12_native_dialogs_disabled_for_test()) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "UNICODE FONT UNCHANGED"),
                                 m12_tr(state, "NATIVE FILE DIALOG DISABLED"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return;
    }
    callbackToken = M12_StartupMenu_BeginUnicodeFontDialog(state);
    if (!callbackToken) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "UNICODE FONT UNCHANGED"),
                                 m12_tr(state, "NOT ENOUGH MEMORY"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return;
    }
    SDL_ShowOpenFileDialog(m12_unicode_font_dialog_callback,
                           callbackToken,
                           NULL,
                           filters,
                           (int)(sizeof(filters) / sizeof(filters[0])),
                           state->settings.unicodeFontPath[0] ? state->settings.unicodeFontPath : NULL,
                           false);
}

static void SDLCALL m12_unicode_font_dialog_callback(void* userdata,
                                                     const char* const* filelist,
                                                     int filter) {
    (void)filter;
    M12_StartupMenu_CompleteUnicodeFontDialog(
        userdata,
        filelist && filelist[0] && filelist[0][0] != '\0'
            ? filelist[0] : NULL);
}

static void SDLCALL m12_artpack_dialog_callback(void* userdata,
                                                const char* const* filelist,
                                                int filter) {
    (void)filter;
    M12_StartupMenu_CompleteArtpackDialog(
        userdata,
        filelist && filelist[0] && filelist[0][0] != '\0'
            ? filelist[0] : NULL);
}

static void m12_begin_artpack_browse(M12_StartupMenuState* state) {
    static const SDL_DialogFileFilter filters[] = {
        {"Firestaff artpack", "fsart"},
        {"All files", "*"}
    };
    void* callbackToken;
    if (!state || state->dataDirPickerActive || state->artpackDialogJob) {
        return;
    }
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_tr(state, "CHOOSE V2.2 ARTPACK"),
                             m12_tr(state, "SELECT A .FSART FILE"),
                             m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    if (m12_native_dialogs_disabled_for_test()) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "V2.2 ARTPACK UNCHANGED"),
                                 m12_tr(state, "NATIVE FILE DIALOG DISABLED"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return;
    }
    callbackToken = M12_StartupMenu_BeginArtpackDialog(state);
    if (!callbackToken) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "V2.2 ARTPACK UNCHANGED"),
                                 m12_tr(state, "NOT ENOUGH MEMORY"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return;
    }
    SDL_ShowOpenFileDialog(m12_artpack_dialog_callback,
                           callbackToken,
                           NULL,
                           filters,
                           (int)(sizeof(filters) / sizeof(filters[0])),
                           state->settings.artpackPath[0] ? state->settings.artpackPath : NULL,
                           false);
}


static int m12_is_valid_dm1_firestaff_quicksave_path(const char* path) {
    static const unsigned char quicksaveMagic[8] = {
        'F', 'S', 'M', '1', '1', 'Q', 'S', '1'
    };
    enum { M12_QUICKSAVE_HEADER_SIZE = 16 };
    FILE* fp;
    unsigned char header[M12_QUICKSAVE_HEADER_SIZE];
    long fileSize;
    unsigned int blobSize;

    if (!path || path[0] == '\0') {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fread(header, 1U, sizeof(header), fp) != sizeof(header) ||
        memcmp(header, quicksaveMagic, sizeof(quicksaveMagic)) != 0) {
        fclose(fp);
        return 0;
    }
    blobSize = ((unsigned int)header[8]) |
               ((unsigned int)header[9] << 8) |
               ((unsigned int)header[10] << 16) |
               ((unsigned int)header[11] << 24);
    if (blobSize == 0U || fseek(fp, 0L, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    fileSize = ftell(fp);
    fclose(fp);
    return fileSize == (long)(M12_QUICKSAVE_HEADER_SIZE + blobSize);
}

/* The complete save that the running game writes, or its backup when
 * the file itself is missing or damaged. */
static int m12_is_valid_dm1_snapshot_path(const char* path) {
    struct PartyState_Compat party;
    char backup[M12_ASSET_DATA_DIR_CAPACITY + 8];
    uint8_t* bytes = NULL;
    size_t size = 0u;
    int valid;

    if (!path || path[0] == '\0') return 0;
    valid = asset_read_path_alloc(path, &bytes, &size) &&
        WorldSnapshot_ReadParty(bytes, size, &party) == WORLD_SNAPSHOT_OK;
    free(bytes);
    if (valid) return 1;
    bytes = NULL;
    valid = snprintf(backup, sizeof(backup), "%s.bak", path) <
            (int)sizeof(backup) &&
        asset_read_path_alloc(backup, &bytes, &size) &&
        WorldSnapshot_ReadParty(bytes, size, &party) == WORLD_SNAPSHOT_OK;
    free(bytes);
    return valid;
}

static int m12_is_valid_dm1_quicksave_path(const char* path) {
    struct GameWorld_Compat world;
    struct DM1SaveHeader header;
    Dm1V1AmigaSaveF0435Receipt amigaReceipt;
    uint8_t* virtualBytes = NULL;
    size_t virtualByteCount = 0u;
    int rc;

    if (m12_is_valid_dm1_firestaff_quicksave_path(path) ||
        m12_is_valid_dm1_snapshot_path(path)) {
        return 1;
    }
    if (!path || path[0] == '\0') {
        return 0;
    }

    /* ReDMCSB LOADSAVE.C F0435:2665-2827 authenticates the Amiga format.
     * A loose original copy and its ZIP/ADF member use the same receipt.
     * PC34/native saves retain their established validation below. */
    if (asset_read_path_alloc(path, &virtualBytes, &virtualByteCount)) {
        memset(&amigaReceipt, 0, sizeof(amigaReceipt));
        rc = dm1_v1_original_save_amiga_f0435_receipt_bytes(
            virtualBytes, virtualByteCount, &amigaReceipt);
        free(virtualBytes);
        if (rc == DM1_V1_AMIGA_SAVE_F0435_OK &&
            amigaReceipt.header_authenticated &&
            amigaReceipt.body_authenticated &&
            amigaReceipt.tail_authenticated) return 1;
    } else {
        char *backupPath =
            dm1_v1_original_save_amiga_backup_sibling_path(path);
        if (backupPath && asset_read_path_alloc(
                backupPath, &virtualBytes, &virtualByteCount)) {
            memset(&amigaReceipt, 0, sizeof(amigaReceipt));
            rc = dm1_v1_original_save_amiga_f0435_receipt_bytes(
                virtualBytes, virtualByteCount, &amigaReceipt);
            free(virtualBytes);
            if (rc == DM1_V1_AMIGA_SAVE_F0435_OK &&
                amigaReceipt.header_authenticated &&
                amigaReceipt.body_authenticated &&
                amigaReceipt.tail_authenticated) {
                free(backupPath);
                return 1;
            }
        }
        free(backupPath);
    }

    memset(&world, 0, sizeof(world));
    memset(&header, 0, sizeof(header));
    /*
     * ReDMCSB LOADSAVE.C F0435 is the authoritative DM1 load gate.
     * M11 resumes through DM1_LoadGameWithBackup(), whose loader accepts
     * both Firestaff-native saves and original PC34 handoff saves.
     * Keep M12 Continue on that same runtime gate so the launcher does not
     * hide a save that the game view can start.
     */
    rc = DM1_LoadGameWithBackup(path, &world, &header, NULL);
    if (rc == DM1_SAVE_OK) {
        F0883_WORLD_Free_Compat(&world);
        return 1;
    }
    return 0;
}

static int m12_is_valid_csb_quick_resume_path(const char* path) {
    if (!path || path[0] == '\0') {
        return 0;
    }
    /* M11 has a second BOOT F0435 admission gate after M12 hands it a
     * savePath.  Keep the launcher on that exact predicate: a parser may
     * recognize a CSBWin GAMEBLOCK body for corpus inspection, but cannot
     * offer Continue until its complete dungeon/world handoff exists.
     * Otherwise M12 displays Resume and BOOT rejects that same selection.
     * ReDMCSB LOADSAVE.C F0433/F0435 pairs writer and restorer as one
     * campaign transaction. */
    return csb_v1_runtime_can_load_resume_path(path);
}

static int m12_is_valid_csb_fmtowns_quick_resume_path(
    const M12_StartupMenuState* state, const char* path)
{
    const M12_AssetVersionStatus* version;
    CSB_V1_BootStartupLaunch_PC34 launch;
    CSB_V1_FmtownsGameHandoffReceipt game;
    CSB_V1_FmtownsUserSaveReceipt save;
    char runtime_dir[M12_ASSET_DATA_DIR_CAPACITY];
    size_t version_index;
    CSB_V1_FmtownsSwitchLanguage language;
    const char* basename;

    if (!state || !path || !path[0]) {
        return 0;
    }
    basename = strrchr(path, '/');
    if (!basename || (strrchr(path, '\\') && strrchr(path, '\\') > basename))
        basename = strrchr(path, '\\');
    basename = basename ? basename + 1 : path;
    if (strcmp(basename, "CSBGAME.DAT") != 0 &&
        strcmp(basename, "CSBGAME-JP.DAT") != 0) {
        return 0;
    }
    version_index = (size_t)state->gameOptions[1].versionIndex;
    version = M12_AssetStatus_GetVersion(&state->assetStatus, "csb",
                                         version_index);
    if (!version || !version->matched || !version->versionId ||
        (strcmp(version->versionId, "fmtowns-en") != 0 &&
         strcmp(version->versionId, "fmtowns-ja") != 0) ||
        !M12_AssetStatus_PrepareCSBRuntimeVersion(
            &state->assetStatus, version->versionId, runtime_dir,
            sizeof(runtime_dir))) {
        return 0;
    }
    language = strcmp(version->versionId, "fmtowns-ja") == 0
        ? CSB_FMTOWNS_SWITCH_JAPANESE : CSB_FMTOWNS_SWITCH_ENGLISH;
    if ((language == CSB_FMTOWNS_SWITCH_JAPANESE &&
         strcmp(basename, "CSBGAME-JP.DAT") != 0) ||
        (language == CSB_FMTOWNS_SWITCH_ENGLISH &&
         strcmp(basename, "CSBGAME.DAT") != 0)) {
        return 0;
    }
    /* ReDMCSB STARTUP1.C F0435 and LOADSAVE.C F0435 make the selected
     * language-owned C03 program the authority for the C5 save transaction.
     * Reuse that native reader so a recognized filename alone cannot expose
     * an incoherent slot as Quick Resume. */
    memset(&launch, 0, sizeof(launch));
    memset(&game, 0, sizeof(game));
    memset(&save, 0, sizeof(save));
    if (!csb_v1_boot_startup_launch_alloc_with_variant_pc34(
            runtime_dir, NULL, NULL, NULL, NULL,
            language == CSB_FMTOWNS_SWITCH_JAPANESE
                ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN,
            &launch)) {
        csb_v1_boot_startup_launch_cleanup_pc34(&launch);
        return 0;
    }
    if (!launch.profile ||
        !csb_v1_fmtowns_game_handoff_open(launch.profile, language, &game) ||
        !csb_v1_fmtowns_game_user_save_open(launch.profile, &game, path,
                                            &save)) {
        csb_v1_boot_startup_launch_cleanup_pc34(&launch);
        return 0;
    }
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    return save.valid;
}

static int m12_is_valid_nexus_quick_resume_path(const char* path) {
    Nexus_V1_SaveHeader header;
    unsigned char* champion_buf;
    unsigned char* world_buf;
    size_t champion_cap;
    size_t world_cap;
    size_t champion_read = 0u;
    size_t world_read = 0u;
    char diagnostic[256];
    Nexus_SaveResult result;

    if (!path || path[0] == '\0') {
        return 0;
    }

    champion_cap = nexus_v1_save_max_champion_pool_size();
    world_cap = nexus_v1_save_max_world_size();
    champion_buf = (unsigned char*)malloc(champion_cap);
    world_buf = (unsigned char*)malloc(world_cap);
    if (!champion_buf || !world_buf) {
        free(champion_buf);
        free(world_buf);
        return 0;
    }

    memset(&header, 0, sizeof(header));
    memset(diagnostic, 0, sizeof(diagnostic));
    /*
     * Nexus M11 resume consumes Firestaff-native FNXS saves through
     * nexus_v1_load_full_from_path_with_runtime().  Use the same
     * header/data/CRC envelope here so Continue never offers an
     * unsupported Saturn memory-card body or random Firestaff-named file.
     */
    result = nexus_v1_load_from_path(path,
                                     &header,
                                     champion_buf,
                                     champion_cap,
                                     &champion_read,
                                     world_buf,
                                     world_cap,
                                     &world_read,
                                     diagnostic,
                                     sizeof(diagnostic));
    free(champion_buf);
    free(world_buf);
    (void)header;
    (void)champion_read;
    (void)world_read;
    return result == NEXUS_SAVE_OK;
}

#if !defined(FIRESTAFF_THERON_PRODUCTION)
static int m12_theron_tqsv_root_and_slot_from_path(const char* path,
                                                   char* outRoot,
                                                   size_t outRootCap,
                                                   int* outSlot) {
    const char* slash;
    const char* base;
    size_t len;
    int slot;

    if (!path || !outRoot || outRootCap == 0u || !outSlot) {
        return 0;
    }
    slash = strrchr(path, '/');
#ifdef _WIN32
    {
        const char* backslash = strrchr(path, '\\');
        if (!slash || (backslash && backslash > slash)) {
            slash = backslash;
        }
    }
#endif
    base = slash ? slash + 1 : path;
    if (!base ||
        base[0] != 's' ||
        base[1] != 'l' ||
        base[2] != 'o' ||
        base[3] != 't' ||
        base[4] < '0' || base[4] > '7' ||
        strcmp(base + 5, ".tqsv") != 0) {
        return 0;
    }
    slot = base[4] - '0';
    if (slot < 0 || slot >= THERON_SAVE_SLOT_COUNT) {
        return 0;
    }
    if (!slash || slash == path) {
        if (outRootCap < 2u) {
            return 0;
        }
        outRoot[0] = '.';
        outRoot[1] = '\0';
    } else {
        len = (size_t)(slash - path);
        if (len >= outRootCap) {
            return 0;
        }
        memcpy(outRoot, path, len);
        outRoot[len] = '\0';
    }
    *outSlot = slot;
    return 1;
}

static int m12_theron_srm_root_and_slot_from_path(const char* path,
                                                  char* outRoot,
                                                  size_t outRootCap,
                                                  int* outSlot) {
    const char* slash;
    const char* base;
    size_t len;
    int slot;

    if (!path || !outRoot || outRootCap == 0u || !outSlot) {
        return 0;
    }
    slash = strrchr(path, '/');
#ifdef _WIN32
    {
        const char* backslash = strrchr(path, '\\');
        if (!slash || (backslash && backslash > slash)) {
            slash = backslash;
        }
    }
#endif
    base = slash ? slash + 1 : path;
    if (!base ||
        base[0] != 's' ||
        base[1] != 'l' ||
        base[2] != 'o' ||
        base[3] != 't' ||
        base[4] < '0' ||
        base[4] >= (char)('0' + THERON_V1_SRM_DISK_SLOT_COUNT) ||
        strcmp(base + 5, ".srm") != 0) {
        return 0;
    }
    slot = base[4] - '0';
    if (slot < 0 || slot >= THERON_V1_SRM_DISK_SLOT_COUNT) {
        return 0;
    }
    if (!slash || slash == path) {
        if (outRootCap < 2u) {
            return 0;
        }
        outRoot[0] = '.';
        outRoot[1] = '\0';
    } else {
        len = (size_t)(slash - path);
        if (len >= outRootCap) {
            return 0;
        }
        memcpy(outRoot, path, len);
        outRoot[len] = '\0';
    }
    *outSlot = slot;
    return 1;
}

static int m12_is_valid_theron_quick_resume_path(const char* path) {
    char saveRoot[512];
    int slot = -1;
    if (!m12_theron_tqsv_root_and_slot_from_path(path,
                                                saveRoot,
                                                sizeof(saveRoot),
                                                &slot)) {
        char srmRoot[THERON_V1_SRM_PATH_MAX];
        char srmPath[THERON_V1_SRM_PATH_MAX];
        uint8_t scratch[THERON_V1_SRM_BODY_DECODE_MAX_BYTES];
        Theron_V1SrmEnvelopeReceipt envelope;
        Theron_V1SrmEnvelopeKind kind;
        if (!m12_theron_srm_root_and_slot_from_path(path,
                                                    srmRoot,
                                                    sizeof(srmRoot),
                                                    &slot) ||
            !theron_v1_srm_slot_path(srmRoot, slot, srmPath)) {
            return 0;
        }
        memset(scratch, 0, sizeof(scratch));
        memset(&envelope, 0, sizeof(envelope));
        kind = theron_v1_srm_decode_path(srmPath,
                                         slot,
                                         scratch,
                                         sizeof(scratch),
                                         &envelope);
        return (kind == THERON_V1_SRM_ENVELOPE_KIND_PROGRESSION ||
                kind == THERON_V1_SRM_ENVELOPE_KIND_PROGRESSION_PARTY) &&
               envelope.progression.restored;
    }
    return theron_v1_save_verify_slot(saveRoot, slot) ? 1 : 0;
}
#endif

static int m12_is_valid_dm2_quick_resume_path(const char* path) {
    DM2_SKSaveCorpusReceipt corpus;
    char root[512];
    uint8_t slot = 0u;
    int last_session = 0;

    if (!path || !dm2_v1_startup_save_path_to_root_slot(
            path, root, (int)sizeof(root), &slot, &last_session) ||
        !dm2_v1_sksave_corpus_scan(root, &corpus)) {
        return 0;
    }
    if (last_session) {
        return corpus.has_last_session || corpus.has_last_session_backup;
    }
    return slot < DM2_SLOT_MAX &&
           ((corpus.valid_slot_mask | corpus.valid_slot_backup_mask) & (uint16_t)(1u << slot)) != 0u;
}

static int m12_dm2_resume_uses_pc_platform(
    const M12_StartupMenuState* state) {
    int architecture;
    if (!state) return 0;
    architecture = state->gameOptions[2].architectureIndex;
    if (architecture == M12_ARCH_AUTO) {
        int versionIndex =
            M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                &state->assetStatus, "dm2", M12_ARCH_AUTO);
        if (versionIndex >= 0) {
            architecture = M12_AssetStatus_GetVersionArchitecture(
                "dm2", (size_t)versionIndex);
        }
    }
    /* m12_is_valid_dm2_quick_resume_path admits the DOS SKSave container.
     * Mac has a separate big-endian GAME_LOAD owner, and Amiga/FM Towns
     * retain distinct native save owners; none may consume the DOS save via
     * the shared menu path. */
    return architecture == M12_ARCH_PC;
}

int M12_StartupMenu_DM2ResumeSupportedOnSelectedPlatform(
    const M12_StartupMenuState* state) {
    return state && m12_dm2_resume_uses_pc_platform(state);
}

static int m12_is_quick_resume_game_supported(const char* gameId) {
    return gameId && (strcmp(gameId, "dm1") == 0 ||
                      strcmp(gameId, "csb") == 0 ||
                      strcmp(gameId, "dm2") == 0 ||
                      strcmp(gameId, "nexus") == 0
#if !defined(FIRESTAFF_THERON_PRODUCTION)
                      || strcmp(gameId, "theron") == 0
#endif
                      );
}

static int m12_is_valid_quick_resume_path_for_game(
                                                   const M12_StartupMenuState* state,
                                                   const char* gameId,
                                                   const char* path) {
    if (!m12_is_quick_resume_game_supported(gameId)) {
        return 0;
    }
    if (strcmp(gameId, "dm1") == 0) {
        return m12_is_valid_dm1_quicksave_path(path);
    }
    if (strcmp(gameId, "csb") == 0) {
        /* F31's C5 save must be checked against the exact language-owned
         * C03 program selected by M12. The legacy CSB gate covers its native
         * Firestaff/Atari/CSBWin containers, not F31E/F31J. */
        if (m12_is_valid_csb_fmtowns_quick_resume_path(state, path)) {
            return 1;
        }
        return m12_is_valid_csb_quick_resume_path(path);
    }
    if (strcmp(gameId, "dm2") == 0) {
        /* Mac header parsing is preservation evidence, not Resume support.
         * SKProject SKWINSPX/SKSVGAME.CPP DM2_GAME_LOAD (1392-1487) still
         * owns full record/possession reconstruction; see
         * docs/dm2/dm2_save_format.md. */
        if (!M12_StartupMenu_DM2ResumeSupportedOnSelectedPlatform(state)) {
            return 0;
        }
        return m12_is_valid_dm2_quick_resume_path(path);
    }
    if (strcmp(gameId, "nexus") == 0) {
        return m12_is_valid_nexus_quick_resume_path(path);
    }
#if !defined(FIRESTAFF_THERON_PRODUCTION)
    if (strcmp(gameId, "theron") == 0) {
        return m12_is_valid_theron_quick_resume_path(path);
    }
#endif
    return 0;
}

static int m12_ascii_lower(int c) {
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static int m12_ascii_equal_ci(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (m12_ascii_lower((unsigned char)*a) !=
            m12_ascii_lower((unsigned char)*b)) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int m12_is_csb_original_save_basename(const char* name) {
    static const char* const names[] = {
        /* DMWeb Saved Game Files: Amiga multilingual CSB utility media
         * names its original campaign saves MINIF.DAT and MINIG.DAT.  They
         * use the same authenticated native save path as MINI.DAT. */
        "MINI.DAT", "MINIF.DAT", "MINIG.DAT",
        "CSBGAME.DAT", "CSBGAME.BAK", "CSBGAME-JP.DAT",
        "CSBGAME1.DAT", "CSBGAME1.BAK",
        "CSBGAME2.DAT", "CSBGAME2.BAK",
        "CSBGAME3.DAT", "CSBGAME3.BAK",
        "CSBGAME4.DAT", "CSBGAME4.BAK",
        "DMSAVE.DAT", "DMSAVE.BAK"
    };
    size_t i;
    if (!name) {
        return 0;
    }
    for (i = 0U; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (m12_ascii_equal_ci(name, names[i])) {
            return 1;
        }
    }
    return 0;
}

static int m12_is_nexus_save_slot_basename(const char* name) {
    int slot;
    if (!name ||
        m12_ascii_lower((unsigned char)name[0]) != 'n' ||
        m12_ascii_lower((unsigned char)name[1]) != 'e' ||
        m12_ascii_lower((unsigned char)name[2]) != 'x' ||
        m12_ascii_lower((unsigned char)name[3]) != 'u' ||
        m12_ascii_lower((unsigned char)name[4]) != 's' ||
        name[5] != '_' ||
        m12_ascii_lower((unsigned char)name[6]) != 's' ||
        m12_ascii_lower((unsigned char)name[7]) != 'a' ||
        m12_ascii_lower((unsigned char)name[8]) != 'v' ||
        m12_ascii_lower((unsigned char)name[9]) != 'e' ||
        name[10] != '_' ||
        name[11] < '0' || name[11] > '9' ||
        name[12] < '0' || name[12] > '9' ||
        name[13] != '.' ||
        m12_ascii_lower((unsigned char)name[14]) != 'd' ||
        m12_ascii_lower((unsigned char)name[15]) != 'a' ||
        m12_ascii_lower((unsigned char)name[16]) != 't' ||
        name[17] != '\0') {
        return 0;
    }
    slot = (name[11] - '0') * 10 + (name[12] - '0');
    return slot >= 0 && slot < NEXUS_SAVE_MAX_SLOTS;
}

static int m12_parse_firestaff_save_game_id(const char* base,
                                            char* outId,
                                            int outSize) {
    const char* prefix = "firestaff-";
    const char* start;
    const char* end;
    int len;

    if (!base || !outId || outSize <= 0) {
        return 0;
    }
    outId[0] = '\0';
    if (strncmp(base, prefix, strlen(prefix)) != 0) {
        return 0;
    }
    start = base + strlen(prefix);
    end = strchr(start, '-');
    if (!end) {
        end = strstr(start, ".sav");
    }
    if (!end) {
        return 0;
    }
    len = (int)(end - start);
    if (len <= 0 || len >= outSize) {
        return 0;
    }
    memcpy(outId, start, (size_t)len);
    outId[len] = '\0';
    return 1;
}

static int m12_try_quick_resume_candidate(const M12_StartupMenuState* state,
                                          const char* gameId,
                                          const char* path,
                                          char* outId,
                                          int outSize) {
    if (!gameId || !path || !outId || outSize <= 0) {
        return 0;
    }
    if (!m12_is_valid_quick_resume_path_for_game(state, gameId, path)) {
        return 0;
    }
    snprintf(outId, (size_t)outSize, "%s", gameId);
    return 1;
}

static int m12_is_known_firestaff_game_id(const char* gameId) {
    return gameId && (strcmp(gameId, "dm1") == 0 ||
                      strcmp(gameId, "csb") == 0 ||
                      strcmp(gameId, "dm2") == 0 ||
                      strcmp(gameId, "nexus") == 0 ||
                      strcmp(gameId, "theron") == 0);
}

static int m12_infer_quick_resume_game_id(const M12_StartupMenuState* state,
                                          const char* path,
                                          char* outId,
                                          int outSize) {
    const char* base;
    char firestaffId[32];

    if (!path || !outId || outSize <= 0) {
        return 0;
    }
    outId[0] = '\0';
    base = strrchr(path, '/');
    if (!base) {
        base = path;
    } else {
        ++base;
    }

    if (m12_parse_firestaff_save_game_id(base, firestaffId,
                                         (int)sizeof(firestaffId))) {
        if (m12_is_quick_resume_game_supported(firestaffId)) {
            return m12_try_quick_resume_candidate(state, firestaffId, path,
                                                  outId, outSize);
        }
        if (m12_is_known_firestaff_game_id(firestaffId)) {
            return 0;
        }
    }

    if (m12_is_csb_original_save_basename(base) &&
        m12_try_quick_resume_candidate(state, "csb", path, outId, outSize)) {
        return 1;
    }
    if (m12_is_nexus_save_slot_basename(base) &&
        m12_try_quick_resume_candidate(state, "nexus", path, outId, outSize)) {
        return 1;
    }
#if !defined(FIRESTAFF_THERON_PRODUCTION)
    {
        char tqsvRoot[512];
        int tqsvSlot = -1;
        if (m12_theron_tqsv_root_and_slot_from_path(path,
                                                   tqsvRoot,
                                                   sizeof(tqsvRoot),
                                                   &tqsvSlot) &&
            m12_try_quick_resume_candidate(state, "theron", path, outId, outSize)) {
            (void)tqsvRoot;
            (void)tqsvSlot;
            return 1;
        }
    }
    {
        char srmRoot[THERON_V1_SRM_PATH_MAX];
        int srmSlot = -1;
        if (m12_theron_srm_root_and_slot_from_path(path,
                                                  srmRoot,
                                                  sizeof(srmRoot),
                                                  &srmSlot) &&
            m12_try_quick_resume_candidate(state, "theron", path, outId, outSize)) {
            (void)srmRoot;
            (void)srmSlot;
            return 1;
        }
    }
#endif
    if (m12_try_quick_resume_candidate(state, "dm1", path, outId, outSize)) {
        return 1;
    }
    if (m12_try_quick_resume_candidate(state, "csb", path, outId, outSize)) {
        return 1;
    }
    if (m12_try_quick_resume_candidate(state, "dm2", path, outId, outSize)) {
        return 1;
    }
    return m12_try_quick_resume_candidate(state, "nexus", path, outId, outSize);
}

static int m12_discover_dm2_download_save(
    const M12_StartupMenuState* state, char* out_path, size_t out_size) {
    const char* configured = getenv("FIRESTAFF_DM2_SAVE_ROOT");
    const char* home = getenv("HOME");
    const char* roots[2];
    char legacyRoot[512];
    int length;
    size_t rootIndex;
    DM2_SKSaveCorpusReceipt corpus;

    if (!state || !out_path || out_size == 0u) return 0;
    out_path[0] = '\0';
    /* Bind automatic discovery to admitted DM2 media, including direct ZIP
     * and canonical data roots; a directory name is not media evidence. */
    if (!M12_AssetStatus_GameAvailable(&state->assetStatus, "dm2")) return 0;
    roots[0] = configured;
    roots[1] = NULL;
    if (home && home[0]) {
        length = snprintf(legacyRoot, sizeof(legacyRoot), "%s/<downloads>/dm2", home);
        if (length > 0 && (size_t)length < sizeof(legacyRoot)) roots[1] = legacyRoot;
    }
    /* Match the explicit root supported by dm2_v1_boot_discover_dosbox_save_root.
     * Each candidate still passes the original SKSave corpus and slot checks. */
    for (rootIndex = 0u; rootIndex < 2u; ++rootIndex) {
        if (!roots[rootIndex] || !roots[rootIndex][0] ||
            !dm2_v1_sksave_corpus_scan(roots[rootIndex], &corpus)) continue;
        /* Preserve the source path for backup-only slots as well. The
         * native loader validates and opens the selected save stream. */
        for (uint8_t i = 0u; i < corpus.candidate_receipt_count; ++i) {
            const char* candidate = corpus.candidate_receipts[i].path;
            size_t candidateLength;
            if (!candidate || !candidate[0]) continue;
            candidateLength = strlen(candidate);
            if (candidateLength < 4u || candidateLength >= out_size ||
                (!m12_ascii_equal_ci(candidate + candidateLength - 4u, ".dat") && !m12_ascii_equal_ci(candidate + candidateLength - 4u, ".bak")) ||
                !m12_is_valid_dm2_quick_resume_path(candidate)) continue;
            memcpy(out_path, candidate, candidateLength + 1u);
            return 1;
        }
    }
    return 0;
}

static void m12_probe_quick_resume(M12_StartupMenuState* state) {
    M12_Config config;
    char discovered_dm2_path[512];
    if (!state) {
        return;
    }
    state->quickResumeAvailable = 0;
    state->quickResumeLaunchRequested = 0;
    state->quickResumeGameId[0] = '\0';
    state->quickResumeSavePath[0] = '\0';
    state->csbImportDm1LaunchRequested = 0;
    state->csbImportDm1SavePath[0] = '\0';
    state->csbImportDm1ConfirmActive = 0;
    state->csbNewAdventureConfirmActive = 0;
    state->csbImportDm1ConfirmPath[0] = '\0';
    state->csbImportDm1ConfirmFilename[0] = '\0';

    M12_Config_SetDefaults(&config);
    M12_Config_Load(&config, NULL);

    /* Remembering a save and offering Continue are separate preferences.
     * Keep the durable path even while disabled or temporarily unavailable;
     * saving an unrelated setting must not erase it. The live setting also
     * covers an OFF-to-ON toggle before m12_cycle_setting persists it. */
    snprintf(state->quickResumeSavePath, sizeof(state->quickResumeSavePath),
             "%s", config.lastSavePath);
    if (!state->settings.quickResumeEnabled) {
        return;
    }

    if (!m12_infer_quick_resume_game_id(state, config.lastSavePath,
                                       state->quickResumeGameId,
                                       (int)sizeof(state->quickResumeGameId))) {
        if (!m12_discover_dm2_download_save(
                state,
                discovered_dm2_path, sizeof(discovered_dm2_path)) ||
            !m12_infer_quick_resume_game_id(state,
                discovered_dm2_path, state->quickResumeGameId,
                (int)sizeof(state->quickResumeGameId))) {
            return;
        }
        snprintf(config.lastSavePath, sizeof(config.lastSavePath), "%s",
                 discovered_dm2_path);
    }

    state->quickResumeAvailable = 1;
    snprintf(state->quickResumeSavePath, sizeof(state->quickResumeSavePath),
             "%s", config.lastSavePath);
}

static void m12_save_config(M12_StartupMenuState* state);

void M12_StartupMenu_SaveConfig(M12_StartupMenuState* state) {
    m12_save_config(state);
}

static void m12_save_config(M12_StartupMenuState* state) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    M12_Config config;
    const char* activeDataDir;
    int gi;
    if (!state) {
        return;
    }
    /* Start from the persisted configuration so a transient scanner/display
     * token cannot discard the last accepted game-data directory while an
     * unrelated launcher option is saved.  The fields owned by the current
     * menu state are overwritten below. */
    (void)M12_Config_Load(&config, NULL);
    config.languageIndex = state->settings.languageIndex;
    config.languageExplicit = state->languageExplicit ? 1 : 0;
    config.graphicsIndex = state->settings.graphicsIndex;
    config.rendererBackendIndex = state->settings.rendererBackendIndex;
    config.windowModeIndex = state->settings.windowModeIndex;
    config.scaleModeIndex = state->settings.scaleModeIndex;
    config.displayAspectMode = state->settings.displayAspectMode;
    config.integerScaling = state->settings.integerScaling;
    config.scalingFilterIndex = state->settings.scalingFilterIndex;
    config.vsyncIndex = state->settings.vsyncIndex;
    config.showFpsOverlay = state->settings.showFpsOverlay ? 1 : 0;
    config.wasdMovementEnabled = state->settings.wasdMovementEnabled;
    config.inputModeIndex = state->settings.inputModeIndex;
    config.touchControlsIndex = state->settings.touchControlsIndex;
    config.movementModeIndex = state->settings.movementModeIndex;
    config.dm1V2SmoothTurnPanEnabled = state->settings.dm1V2SmoothTurnPanEnabled ? 1 : 0;
    config.viewportStyleIndex = state->settings.viewportStyleIndex;
    config.debugOverlayIndex = state->settings.debugOverlayIndex;
    config.developerGatesIndex = state->settings.developerGatesIndex;
    config.audioMasterVolume = state->settings.audioMasterVolume;
    config.audioMusicVolume = state->settings.audioMusicVolume;
    config.audioSfxVolume = state->settings.audioSfxVolume;
    config.audioMuted = state->settings.audioMuted;
    config.displayBrightness = state->settings.displayBrightness;
    snprintf(config.audioDeviceName, sizeof(config.audioDeviceName), "%s",
             state->settings.audioDeviceName);
    config.fontScale = state->settings.fontScale;
    snprintf(config.unicodeFontPath, sizeof(config.unicodeFontPath), "%s", state->settings.unicodeFontPath);
    config.highContrast = state->settings.highContrast;
    config.colorblindMode = state->settings.colorblindMode;
    config.autoPause = state->settings.autoPause;
    config.themeIndex = state->settings.themeIndex;
    config.bgAnimationPreset = state->settings.bgAnimationPreset;
    config.quickResumeEnabled = state->settings.quickResumeEnabled;
    snprintf(config.artpackPath, sizeof(config.artpackPath), "%s", state->settings.artpackPath);
    config.retroAchievementsEnabled =
        state->settings.retroAchievementsEnabled ? 1 : 0;
    config.retroAchievementsHardcore =
        state->settings.retroAchievementsHardcore ? 1 : 0;
    snprintf(config.retroAchievementsUsername,
             sizeof(config.retroAchievementsUsername),
             "%s",
             state->settings.retroAchievementsUsername);
    snprintf(config.retroAchievementsToken,
             sizeof(config.retroAchievementsToken),
             "%s",
             state->settings.retroAchievementsToken);
    snprintf(config.retroAchievementsEndpoint,
             sizeof(config.retroAchievementsEndpoint),
             "%s",
             state->settings.retroAchievementsEndpoint);
    config.sessionTimerIndex = state->settings.sessionTimerIndex;
    config.minimapEnabled = state->settings.minimapEnabled;
    config.minimapSize = state->settings.minimapSize;
    config.minimapCorner = state->settings.minimapCorner;
    config.autoMapEnabled = state->settings.autoMapEnabled;
    config.combatLogEnabled = state->settings.combatLogEnabled;
    config.combatLogMaxLines = state->settings.combatLogMaxLines;
    config.soundtrackMode = state->settings.soundtrackMode;
    config.ambientEnabled = state->settings.ambientEnabled;
    config.ambientVolume = state->settings.ambientVolume;
    config.uiScale = state->settings.uiScale;
    snprintf(config.unicodeFontPath, sizeof(config.unicodeFontPath), "%s",
             state->settings.unicodeFontPath);
    config.streamerMode = state->settings.streamerMode;
    config.gameSpeedMultiplier = state->settings.gameSpeedMultiplier;
    config.controlSchemeIndex = state->settings.controlSchemeIndex;
    config.dm1V2ScalePercent = state->settings.dm1V2ScalePercent;
    config.dm1V2SmoothingEnabled = state->settings.dm1V2SmoothingEnabled;
    config.dm1V2DynamicLightingEnabled = state->settings.dm1V2DynamicLightingEnabled;
    config.dm1V2AccessibilityTouchEnabled = state->settings.dm1V2AccessibilityTouchEnabled;
    config.dm1V2AspectMode = state->settings.dm1V2AspectMode;
    config.dm1V2CrtScanlinesEnabled = state->settings.dm1V2CrtScanlinesEnabled;
    config.dm1V2CrtScanlineStrength = state->settings.dm1V2CrtScanlineStrength;
    config.dm1V2PaletteCorrectionEnabled = state->settings.dm1V2PaletteCorrectionEnabled;
    config.dm1V2PaletteGamma = state->settings.dm1V2PaletteGamma;
    config.dm1V2PaletteBrightness = state->settings.dm1V2PaletteBrightness;
    config.dm1V2PaletteContrast = state->settings.dm1V2PaletteContrast;
    config.dm1V2DitherCleanupEnabled = state->settings.dm1V2DitherCleanupEnabled;
    config.dm1V2SharpeningEnabled = state->settings.dm1V2SharpeningEnabled;
    config.dm1V2SharpeningStrength = state->settings.dm1V2SharpeningStrength;
    config.dm1V2PhosphorPersistenceEnabled = state->settings.dm1V2PhosphorPersistenceEnabled;
    config.dm1V2PhosphorDecay = state->settings.dm1V2PhosphorDecay;
    config.dm1V2ColorPreset = state->settings.dm1V2ColorPreset;
    config.dm1V2PixelGridEnabled = state->settings.dm1V2PixelGridEnabled;
    config.dm1V2PixelGridIntensity = state->settings.dm1V2PixelGridIntensity;
    config.dm1V2MotionBlurEnabled = state->settings.dm1V2MotionBlurEnabled;
    config.dm1V2MotionBlurStrength = state->settings.dm1V2MotionBlurStrength;
    /* CSB V2.1/V2.2 settings */
    config.csbV2ScalePercent = state->settings.csbV2ScalePercent;
    config.csbV2BilinearEnabled = state->settings.csbV2BilinearEnabled ? 1 : 0;
    config.csbV2CrtScanlinesEnabled = state->settings.csbV2CrtScanlinesEnabled ? 1 : 0;
    config.csbV2CrtScanlineStrength = state->settings.csbV2CrtScanlineStrength;
    config.csbV2PaletteCorrectionEnabled = state->settings.csbV2PaletteCorrectionEnabled ? 1 : 0;
    config.csbV2DitherCleanupEnabled = state->settings.csbV2DitherCleanupEnabled ? 1 : 0;
    /* Theron V2.1/V2.2 settings */
    config.theronV2ScalePercent = state->settings.theronV2ScalePercent;
    config.theronV2BilinearEnabled = state->settings.theronV2BilinearEnabled ? 1 : 0;
    config.theronV2CrtScanlinesEnabled = state->settings.theronV2CrtScanlinesEnabled ? 1 : 0;
    config.theronV2CrtScanlineStrength = state->settings.theronV2CrtScanlineStrength;
    config.theronV2PaletteCorrectionEnabled = state->settings.theronV2PaletteCorrectionEnabled ? 1 : 0;
    config.theronV2DitherCleanupEnabled = state->settings.theronV2DitherCleanupEnabled ? 1 : 0;
    snprintf(config.customMusicPath, sizeof(config.customMusicPath), "%s", state->settings.customMusicPath);
    snprintf(config.customDungeonPath, sizeof(config.customDungeonPath), "%s", state->settings.customDungeonPath);
    snprintf(config.screenshotPath, sizeof(config.screenshotPath), "%s", state->settings.screenshotPath);
    snprintf(config.artpackPath, sizeof(config.artpackPath), "%s", state->settings.artpackPath);
    config.windowWidth = state->settings.windowWidth;
    config.windowHeight = state->settings.windowHeight;
    for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
        M12_GameOptions opts = state->gameOptions[gi];
        m12_clamp_game_options(&opts);
        config.gameArchitectureIndex[gi] = opts.architectureIndex;
        config.gameVersionIndex[gi] = opts.versionIndex;
        config.gameVersionId[gi][0] = '\0';
        if (opts.architectureIndex != M12_ARCH_AUTO && opts.versionIndex >= 0) {
            const M12_AssetVersionStatus* version = M12_AssetStatus_GetVersion(
                &state->assetStatus, gameIds[gi], (size_t)opts.versionIndex);
            if (version && version->versionId &&
                M12_AssetStatus_GetVersionArchitecture(
                    gameIds[gi], (size_t)opts.versionIndex) ==
                    opts.architectureIndex) {
                snprintf(config.gameVersionId[gi],
                         sizeof(config.gameVersionId[gi]), "%s",
                         version->versionId);
            }
        }
        config.gameUsePatch[gi] = opts.usePatch;
        config.gameLanguageIndex[gi] = opts.languageIndex;
        config.gameCheatsEnabled[gi] = opts.cheatsEnabled;
        config.gameSpeed[gi] = opts.gameSpeed;
        config.gameAspectRatio[gi] = opts.aspectRatio;
        config.gameResolution[gi] = opts.resolution;
    }
    /* Do not let a platform dialog's relative display token leak back into
     * the launcher config through an asset-status fallback. */
    activeDataDir = state->selectedDataDir;
    if (activeDataDir[0] &&
        !m12_data_directory_dialog_token_is_placeholder(activeDataDir)) {
        snprintf(config.dataDir, sizeof(config.dataDir), "%s", activeDataDir);
        FSP_NormalizeSeparators(config.dataDir);
    } else if (config.dataDir[0] &&
               !m12_data_directory_dialog_token_is_placeholder(config.dataDir)) {
        /* An offline selected volume remains a durable preference. */
        FSP_NormalizeSeparators(config.dataDir);
    } else {
        activeDataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
        if (activeDataDir && activeDataDir[0] &&
            !m12_data_directory_dialog_token_is_placeholder(activeDataDir)) {
            snprintf(config.dataDir, sizeof(config.dataDir), "%s", activeDataDir);
            FSP_NormalizeSeparators(config.dataDir);
        } else {
            (void)FSP_GetDefaultOriginalsDir(config.dataDir, sizeof(config.dataDir));
        }
    }
    /* A game saved in this session is newer than the path the menu read at
     * start. Writing the old one back made Continue forget the save. */
    snprintf(config.lastSavePath, sizeof(config.lastSavePath), "%s",
             M12_Config_GetSessionSavePath()[0]
                 ? M12_Config_GetSessionSavePath() : state->quickResumeSavePath);
    M12_Config_Save(&config);
    /* A display-token repair must never replace authenticated fallback
     * ownership with a remembered volume that has since reconnected. */
    if (m12_data_directory_dialog_token_is_placeholder(
            M12_AssetStatus_GetDataDir(&state->assetStatus))) {
        const char* ownedRoot = m12_published_runtime_root(state);
        if (ownedRoot) {
            snprintf(state->assetStatus.dataDir, sizeof(state->assetStatus.dataDir),
                     "%s", ownedRoot);
        } else if (m12_asset_ready_game_count(&state->assetStatus) == 0 &&
                   config.dataDir[0] && FSP_DirExists(config.dataDir) &&
                   !m12_data_directory_dialog_token_is_placeholder(config.dataDir)) {
            snprintf(state->assetStatus.dataDir, sizeof(state->assetStatus.dataDir),
                     "%s", config.dataDir);
        }
    }

}

static const char* m12_startup_data_dir_leaf(const char* dataDir,
                                              size_t* leafLength) {
    const char* end;
    const char* leaf;
    if (leafLength) *leafLength = 0U;
    if (!dataDir || dataDir[0] == '\0') return NULL;
    end = dataDir + strlen(dataDir);
    while (end > dataDir && (end[-1] == '/' || end[-1] == '\\')) {
        --end;
    }
    leaf = end;
    while (leaf > dataDir && leaf[-1] != '/' && leaf[-1] != '\\') {
        --leaf;
    }
    if (leafLength) *leafLength = (size_t)(end - leaf);
    return leaf;
}

static int m12_startup_data_dir_leaf_matches(const char* dataDir,
                                               const char* expected) {
    size_t leafLength;
    size_t expectedLength;
    size_t i;
    const char* leaf = m12_startup_data_dir_leaf(dataDir, &leafLength);
    if (!leaf || !expected) return 0;
    expectedLength = strlen(expected);
    if (leafLength != expectedLength) return 0;
    for (i = 0U; i < leafLength; ++i) {
        if (m12_ascii_lower((unsigned char)leaf[i]) !=
            m12_ascii_lower((unsigned char)expected[i])) {
            return 0;
        }
    }
    return 1;
}

static const char* m12_startup_game_id_for_data_dir(const char* dataDir) {
    if (m12_startup_data_dir_leaf_matches(dataDir, "dm1") ||
        m12_startup_data_dir_leaf_matches(dataDir, "dm1-multilingual")) {
        return "dm1";
    }
    if (m12_startup_data_dir_leaf_matches(dataDir, "csb")) {
        return "csb";
    }
    if (m12_startup_data_dir_leaf_matches(dataDir, "dm2")) {
        return "dm2";
    }
    if (m12_startup_data_dir_leaf_matches(dataDir, "nexus")) {
        return "nexus";
    }
    if (m12_startup_data_dir_leaf_matches(dataDir, "theron")) {
        return "theron";
    }
    return NULL;
}

static int m12_startup_data_dir_is_game_leaf(const char* dataDir) {
    return m12_startup_game_id_for_data_dir(dataDir) != NULL;
}

static void m12_scan_startup_asset_status(M12_StartupMenuState* state,
                                          M12_Config* config,
                                          int hasExplicitDataDirOverride,
                                          const char* gameId,
                                          int scanAllGames,
                                          int looseFilesOnlyAssetScan,
                                          M12_AssetStatusScanProgressFn progressFn,
                                          void* progressUserData) {
    M12_AssetStatusScanOptions gameScanOptions;
    const M12_AssetStatusScanOptions* gameScan;
    if (!state || !config) {
        return;
    }
    memset(&gameScanOptions, 0, sizeof(gameScanOptions));
    gameScanOptions.looseFilesOnly = looseFilesOnlyAssetScan ? 1 : 0;
    gameScanOptions.dm1DungeonLanguage = m12_dm1_dungeon_language(state);
    gameScanOptions.progressFn = progressFn;
    gameScanOptions.progressUserData = progressUserData;
    gameScan = &gameScanOptions;
    /* The interactive launcher needs availability for every game. A saved
     * data/<game> leaf still points at the shared collection, so promote only
     * the scan root while keeping the user's selected leaf in the config. */
    if (scanAllGames && m12_startup_data_dir_is_game_leaf(config->dataDir)) {
        char allGamesRoot[M12_ASSET_DATA_DIR_CAPACITY];
        M12_AssetStatusScanOptions scanOptions;
        m12_parent_game_data_root(config->dataDir, allGamesRoot,
                                  sizeof(allGamesRoot));
        if (!allGamesRoot[0]) {
            snprintf(allGamesRoot, sizeof(allGamesRoot), "%s", config->dataDir);
        }
        memset(&scanOptions, 0, sizeof(scanOptions));
        scanOptions.honorRequestedDataDir = 1;
        scanOptions.scanAllGames = 1;
        scanOptions.dm1DungeonLanguage = m12_dm1_dungeon_language(state);
        scanOptions.progressFn = progressFn;
        scanOptions.progressUserData = progressUserData;
        (void)M12_AssetStatus_ScanWithOptions(&state->assetStatus,
                                              allGamesRoot,
                                              &scanOptions);
        if (hasExplicitDataDirOverride ||
            state->assetStatus.scanProgress.cancelled ||
            m12_asset_ready_game_count(&state->assetStatus) > 0) return;
        goto startup_scan_complete;
    }
    /* A remembered single-media selection is a useful launch source, but a
     * no-game menu scan must include its neighboring game folders.  Keep an
     * explicit --data-dir file request scoped to that file; only promote the
     * persisted selection used by the ordinary all-games launcher. */
    if (scanAllGames && !hasExplicitDataDirOverride && config->dataDir[0] &&
        FSP_FileExists(config->dataDir) && !FSP_DirExists(config->dataDir)) {
        char selectedFileRoot[M12_ASSET_DATA_DIR_CAPACITY];
        char allGamesRoot[M12_ASSET_DATA_DIR_CAPACITY];
        M12_AssetStatusScanOptions scanOptions;
        if (FSP_ParentDir(selectedFileRoot, sizeof(selectedFileRoot),
                          config->dataDir)) {
            m12_parent_game_data_root(selectedFileRoot, allGamesRoot,
                                      sizeof(allGamesRoot));
            if (strcmp(allGamesRoot, selectedFileRoot) == 0) {
                m12_common_game_data_root(selectedFileRoot, allGamesRoot,
                                          sizeof(allGamesRoot));
            }
            if (!allGamesRoot[0]) {
                snprintf(allGamesRoot, sizeof(allGamesRoot), "%s",
                         selectedFileRoot);
            }
            memset(&scanOptions, 0, sizeof(scanOptions));
            scanOptions.honorRequestedDataDir = 1;
            scanOptions.scanAllGames = 1;
            scanOptions.dm1DungeonLanguage = m12_dm1_dungeon_language(state);
            scanOptions.progressFn = progressFn;
            scanOptions.progressUserData = progressUserData;
            (void)M12_AssetStatus_ScanWithOptions(&state->assetStatus,
                                                  allGamesRoot,
                                                  &scanOptions);
            if (state->assetStatus.scanProgress.cancelled ||
                m12_asset_ready_game_count(&state->assetStatus) > 0) return;
            goto startup_scan_complete;
        }
    }
    if (hasExplicitDataDirOverride) {
        if (gameId && gameId[0] != '\0' && !scanAllGames) {
            M12_AssetStatus_ScanGameWithOptions(&state->assetStatus,
                                                config->dataDir,
                                                gameId,
                                                gameScan);
            return;
        }
        if ((!gameId || gameId[0] == '\0' || scanAllGames) &&
            m12_startup_data_dir_is_game_leaf(config->dataDir)) {
            const char* leafGameId =
                m12_startup_game_id_for_data_dir(config->dataDir);
            if (leafGameId) {
                if (scanAllGames) {
                    char allGamesRoot[M12_ASSET_DATA_DIR_CAPACITY];
                    M12_AssetStatusScanOptions scanOptions;
                    m12_parent_game_data_root(config->dataDir,
                                              allGamesRoot,
                                              sizeof(allGamesRoot));
                    memset(&scanOptions, 0, sizeof(scanOptions));
                    scanOptions.honorRequestedDataDir = 1;
                    scanOptions.scanAllGames = 1;
                    scanOptions.dm1DungeonLanguage = m12_dm1_dungeon_language(state);
                    scanOptions.progressFn = progressFn;
                    scanOptions.progressUserData = progressUserData;
                    (void)M12_AssetStatus_ScanWithOptions(
                        &state->assetStatus, allGamesRoot, &scanOptions);
                } else {
                    /* A direct game launch remains scoped to the selected
                     * edition so unrelated archives beside its game folder
                     * do not delay opening its dungeon. */
                    M12_AssetStatus_ScanGameWithOptions(&state->assetStatus,
                                                        config->dataDir,
                                                        leafGameId,
                                                        gameScan);
                }
            }
        } else {
            M12_AssetStatusScanOptions scanOptions;
            memset(&scanOptions, 0, sizeof(scanOptions));
            scanOptions.honorRequestedDataDir = 1;
            scanOptions.scanAllGames = scanAllGames ? 1 : 0;
            scanOptions.dm1DungeonLanguage = m12_dm1_dungeon_language(state);
            scanOptions.progressFn = progressFn;
            scanOptions.progressUserData = progressUserData;
            (void)M12_AssetStatus_ScanWithOptions(&state->assetStatus,
                                                  config->dataDir,
                                                  &scanOptions);
        }
        return;
    }
    if (gameId && gameId[0] != '\0' && !scanAllGames) {
        M12_AssetStatus_ScanGameWithOptions(&state->assetStatus,
                                            config->dataDir,
                                            gameId,
                                            gameScan);
    } else {
        M12_AssetStatusScanOptions scanOptions;
        memset(&scanOptions, 0, sizeof(scanOptions));
        /* The configured directory remains the selected menu root.  The
         * generic scanner otherwise promotes a saved game leaf to its
         * parent before the fallback policy can inspect the result. */
        scanOptions.honorRequestedDataDir = 1;
        scanOptions.scanAllGames = scanAllGames ? 1 : 0;
        scanOptions.dm1DungeonLanguage = m12_dm1_dungeon_language(state);
        scanOptions.progressFn = progressFn;
        scanOptions.progressUserData = progressUserData;
        (void)M12_AssetStatus_ScanWithOptions(&state->assetStatus,
                                              config->dataDir,
                                              &scanOptions);
    }
startup_scan_complete:
    /* A cancelled progress-aware scan is final. Falling through to the
     * default-root recovery below would launch another full scan without the
     * caller's progress/cancel callback, so closing the intro could still
     * block until every installed archive had been examined. */
    if (state->assetStatus.scanProgress.cancelled) {
        return;
    }
    /* A valid configured root is already an authenticated media choice.  In
     * particular, opening the multi-game menu must not replace a DM1/CSB/DM2
     * collection merely because the default root contains more games. */
    if (m12_asset_ready_game_count(&state->assetStatus) > 0 &&
        (!gameId || gameId[0] == '\0' || scanAllGames ||
         M12_AssetStatus_GameAvailable(&state->assetStatus, gameId))) {
        return;
    }
    {
        M12_AssetStatus defaultStatus;
        int currentReadyCount = m12_asset_ready_game_count(&state->assetStatus);
        int defaultReadyCount;
        memset(&defaultStatus, 0, sizeof(defaultStatus));
        if (gameId && gameId[0] != '\0' && !scanAllGames) {
            M12_AssetStatus_ScanGameWithOptions(&defaultStatus,
                                                NULL,
                                                gameId,
                                                gameScan);
        } else {
            (void)M12_AssetStatus_ScanWithOptions(&defaultStatus, NULL, gameScan);
        }
        defaultReadyCount = m12_asset_ready_game_count(&defaultStatus);
        /* Recover only when the configured root had no usable media. */
        if (M12_MenuDataRoot_ShouldUseCandidate(
                0, currentReadyCount, defaultReadyCount,
                gameId && gameId[0] != '\0' && !scanAllGames,
                gameId ? M12_AssetStatus_GameAvailable(&state->assetStatus, gameId) : 0,
                gameId ? M12_AssetStatus_GameAvailable(&defaultStatus, gameId) : 0)) {
            /* Recovery changes availability, never the durable selection. */
            state->assetStatus = defaultStatus;
            return;
        }
    }
    {
        char resolvedDataDir[M12_ASSET_DATA_DIR_CAPACITY];
        if (FSP_ResolveDataDir(resolvedDataDir, sizeof(resolvedDataDir), NULL) &&
            resolvedDataDir[0] != '\0' &&
            strcmp(resolvedDataDir, config->dataDir) != 0) {
            M12_AssetStatus fallbackStatus;
            int currentReadyCount = m12_asset_ready_game_count(&state->assetStatus);
            int fallbackReadyCount;
            memset(&fallbackStatus, 0, sizeof(fallbackStatus));
            if (gameId && gameId[0] != '\0' && !scanAllGames) {
                M12_AssetStatus_ScanGameWithOptions(&fallbackStatus,
                                                    resolvedDataDir,
                                                    gameId,
                                                    gameScan);
            } else {
                (void)M12_AssetStatus_ScanWithOptions(&fallbackStatus, resolvedDataDir, gameScan);
            }
            fallbackReadyCount = m12_asset_ready_game_count(&fallbackStatus);
            if (M12_MenuDataRoot_ShouldUseCandidate(
                    0, currentReadyCount, fallbackReadyCount,
                    gameId && gameId[0] != '\0' && !scanAllGames,
                    gameId ? M12_AssetStatus_GameAvailable(&state->assetStatus, gameId) : 0,
                    gameId ? M12_AssetStatus_GameAvailable(&fallbackStatus, gameId) : 0)) {
                state->assetStatus = fallbackStatus;
            }
        }
    }
}

static unsigned int m12_deferred_completed_game_mask(
    const M12_AssetScanProgress* progress) {
    if (!progress || strcmp(progress->currentTask, "matching game versions") != 0)
        return 0U;
    if (strcmp(progress->currentGameId, "csb") == 0)
        return M12_DEFERRED_SCAN_DM1;
    if (strcmp(progress->currentGameId, "dm2") == 0)
        return M12_DEFERRED_SCAN_DM1 | M12_DEFERRED_SCAN_CSB;
    if (strcmp(progress->currentGameId, "nexus") == 0)
        return M12_DEFERRED_SCAN_DM1 | M12_DEFERRED_SCAN_CSB |
               M12_DEFERRED_SCAN_DM2;
    if (strcmp(progress->currentGameId, "theron") == 0)
        return M12_DEFERRED_SCAN_DM1 | M12_DEFERRED_SCAN_CSB |
               M12_DEFERRED_SCAN_DM2 | M12_DEFERRED_SCAN_NEXUS;
    /* Theron's CUE ownership and loader receipt are finalized after the loop. */
    return 0U;
}

static int m12_deferred_startup_scan_progress(
    const M12_AssetScanProgress* progress,
    void* userData) {
    M12_DeferredStartupScanJob* job =
        (M12_DeferredStartupScanJob*)userData;
    unsigned int completedMask;
    if (!job || !progress) return 1;
    completedMask = job->scanAllGames
        ? m12_deferred_completed_game_mask(progress) : 0U;
    if (job->mutex) SDL_LockMutex(job->mutex);
    job->progress = *progress; M12_StartupMenu_DebugScanTraceRecord(job, progress);
    if (completedMask > job->publishedGameMask &&
        !progress->cancelled && !progress->cancelRequested &&
        SDL_GetAtomicInt(&job->cancelRequested) == 0) {
        job->publishedStatus = job->scanState.assetStatus;
        if (!(completedMask & M12_DEFERRED_SCAN_DM1))
            job->publishedStatus.dm1Available = 0;
        if (!(completedMask & M12_DEFERRED_SCAN_CSB))
            job->publishedStatus.csbAvailable = 0;
        if (!(completedMask & M12_DEFERRED_SCAN_DM2))
            job->publishedStatus.dm2Available = 0;
        if (!(completedMask & M12_DEFERRED_SCAN_NEXUS))
            job->publishedStatus.nexusAvailable = 0;
        if (!(completedMask & M12_DEFERRED_SCAN_THERON))
            job->publishedStatus.theronAvailable = 0;
        job->publishedGameMask = completedMask;
    }
    if (job->mutex) SDL_UnlockMutex(job->mutex);
    return SDL_GetAtomicInt(&job->cancelRequested) == 0;
}

static int SDLCALL m12_deferred_startup_scan_thread(void* userData) {
    M12_DeferredStartupScanJob* job =
        (M12_DeferredStartupScanJob*)userData;
    if (!job) return 1;
    m12_scan_startup_asset_status(
        &job->scanState,
        &job->config,
        job->hasExplicitDataDir,
        job->gameId[0] ? job->gameId : NULL,
        job->scanAllGames,
        job->looseFilesOnly,
        m12_deferred_startup_scan_progress,
        job);
    if (job->mutex) SDL_LockMutex(job->mutex);
    job->progress = job->scanState.assetStatus.scanProgress; M12_StartupMenu_DebugScanTraceRecord(job, &job->progress);
    if (job->mutex) SDL_UnlockMutex(job->mutex);
    job->result = 1;
    SDL_SetAtomicInt(&job->done, 1);
    return 0;
}

static void m12_free_deferred_startup_scan_job(
    M12_DeferredStartupScanJob* job) {
    if (!job) return;
    if (job->mutex) SDL_DestroyMutex(job->mutex);
    M12_StartupMenu_DebugScanTraceDestroy(job); free(job);
}

static void m12_cancel_deferred_startup_scan_and_join(
    M12_StartupMenuState* state) {
    M12_DeferredStartupScanJob* job;
    int threadStatus = 0;
    if (!state) return;
    state->deferredScanPending = 0;
    job = (M12_DeferredStartupScanJob*)state->deferredScanJob;
    if (!job) {
        state->deferredScanActive = 0;
        return;
    }
    SDL_SetAtomicInt(&job->cancelRequested, 1);
    if (job->thread) SDL_WaitThread(job->thread, &threadStatus);
    (void)threadStatus;
    state->deferredScanJob = NULL;
    state->deferredScanActive = 0;
    m12_free_deferred_startup_scan_job(job);
}

int M12_StartupMenu_BeginDeferredScan(M12_StartupMenuState* state) {
    M12_DeferredStartupScanJob* job;
    int gameIndex;
    if (!state || !state->deferredScanPending || state->deferredScanJob) {
        return 0;
    }
    job = (M12_DeferredStartupScanJob*)calloc(1U, sizeof(*job));
    if (!job) return 0;
    job->startedMs = SDL_GetTicks();
    job->mutex = SDL_CreateMutex();
    if (!job->mutex) {
        m12_free_deferred_startup_scan_job(job);
        return 0;
    }
    M12_Config_Load(&job->config,
                    state->deferredDataDir[0]
                        ? state->deferredDataDir : NULL);
    snprintf(job->config.dataDir, sizeof(job->config.dataDir), "%s",
             state->deferredDataDir);
    job->config.languageExplicit = state->languageExplicit;
    job->config.languageIndex = state->settings.languageIndex; M12_StartupMenu_DebugScanTraceBegin(job, state->debugStartup, state->settings.languageIndex, job->startedMs);
    for (gameIndex = 0; gameIndex < M12_CONFIG_GAME_COUNT; ++gameIndex) {
        job->config.gameLanguageIndex[gameIndex] =
            state->gameOptions[gameIndex].languageIndex;
    }
    job->hasExplicitDataDir = state->deferredHasExplicitDataDir;
    job->scanAllGames = state->deferredScanAllGames;
    job->looseFilesOnly = state->deferredLooseFilesOnly;
    if (state->deferredGameId[0]) {
        snprintf(job->gameId, sizeof(job->gameId), "%s",
                 state->deferredGameId);
    }
    job->scanState.settings.languageIndex = state->settings.languageIndex;
    job->scanState.gameOptions[0].languageIndex =
        state->gameOptions[0].languageIndex;
    SDL_SetAtomicInt(&job->cancelRequested, 0);
    SDL_SetAtomicInt(&job->done, 0);
    state->deferredScanCompletedGameMask = 0U;
    state->deferredScanProgress = job->progress;
    state->deferredScanJob = job;
    state->deferredScanActive = 1;
    state->deferredScanPending = 0;
    job->thread = SDL_CreateThread(m12_deferred_startup_scan_thread,
                                   "m12-startup-scan", job);
    if (!job->thread) {
        state->deferredScanJob = NULL;
        state->deferredScanActive = 0;
        state->deferredScanPending = 1;
        m12_free_deferred_startup_scan_job(job);
        return 0;
    }
    return 1;
}

void M12_StartupMenu_CancelDeferredScan(M12_StartupMenuState* state) {
    M12_DeferredStartupScanJob* job;
    if (!state || !state->deferredScanJob) return;
    job = (M12_DeferredStartupScanJob*)state->deferredScanJob;
    SDL_SetAtomicInt(&job->cancelRequested, 1);
}

int M12_StartupMenu_GetDeferredScanProgress(
    const M12_StartupMenuState* state,
    M12_AssetScanProgress* outProgress) {
    const M12_DeferredStartupScanJob* job;
    if (!state || !outProgress || !state->deferredScanJob) return 0;
    job = (const M12_DeferredStartupScanJob*)state->deferredScanJob;
    if (job->mutex) SDL_LockMutex(job->mutex);
    *outProgress = job->progress;
    if (job->mutex) SDL_UnlockMutex(job->mutex);
    return 1;
}

static void m12_apply_loaded_config(M12_StartupMenuState* state,
                                    const char* dataDirOverride,
                                    const char* gameId,
                                    const M12_StartupMenuInitOptions* options) {
    M12_Config config;
    int gi;
    int hasExplicitDataDirOverride;
    if (!state) {
        return;
    }
    hasExplicitDataDirOverride =
        (dataDirOverride && dataDirOverride[0] != '\0') ? 1 : 0;
    M12_Config_Load(&config, dataDirOverride);
    if (options && options->hasLanguageOverride) {
        int language=m12_clamp_index(options->languageOverride,M12_UI_LANGUAGE_COUNT);
        config.languageExplicit=language!=M12_UI_LANGUAGE_AUTO_INDEX;
        config.languageIndex=language;
        for (gi=0; gi<M12_CONFIG_GAME_COUNT; ++gi) config.gameLanguageIndex[gi]=language;
    }
    if (!config.languageExplicit) {
        int systemLanguageIndex =
            m12_menu_index_from_fs_language(fs_l10n_detect_system_language());
        config.languageIndex = systemLanguageIndex;
        for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
            config.gameLanguageIndex[gi] = systemLanguageIndex;
        }
    }
    state->languageExplicit = config.languageExplicit ? 1 : 0;
    state->settings.languageIndex = m12_clamp_index(config.languageIndex,
                                                    M12_UI_LANGUAGE_COUNT);
    /* Install the policy before synchronising the catalog.  Otherwise an
     * explicitly saved language is treated as AUTO while state is still
     * zero-initialised. */
    m12_sync_l10n_language(state);
    state->settings.graphicsIndex = m12_clamp_index(config.graphicsIndex,
                                                    (int)(sizeof(g_presentationModes) /
                                                          sizeof(g_presentationModes[0])));
    state->settings.rendererBackendIndex = m12_clamp_index(config.rendererBackendIndex,
                                                           M12_RENDERER_BACKEND_COUNT);
    state->settings.windowModeIndex = m12_clamp_index(config.windowModeIndex,
                                                       (int)(sizeof(g_windowModes) / sizeof(g_windowModes[0])));
    state->settings.scaleModeIndex = m12_clamp_index(config.scaleModeIndex,
                                                     (int)(sizeof(g_scaleModes) / sizeof(g_scaleModes[0])));
    state->settings.displayAspectMode = m12_clamp_index(config.displayAspectMode,
                                                        (int)(sizeof(g_displayAspectModes) / sizeof(g_displayAspectModes[0])));
    state->settings.integerScaling = config.integerScaling ? 1 : 0;
    state->settings.scalingFilterIndex = m12_clamp_index(config.scalingFilterIndex,
                                                         (int)(sizeof(g_scalingFilters) / sizeof(g_scalingFilters[0])));
    state->settings.vsyncIndex = m12_clamp_index(config.vsyncIndex,
                                                 (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
    state->settings.showFpsOverlay = config.showFpsOverlay ? 1 : 0;
    state->settings.wasdMovementEnabled = config.wasdMovementEnabled ? 1 : 0;
    state->settings.inputModeIndex = m12_clamp_index(config.inputModeIndex,
                                                     (int)(sizeof(g_inputModeLabels) / sizeof(g_inputModeLabels[0])));
    state->settings.touchControlsIndex = m12_clamp_index(config.touchControlsIndex,
                                                         (int)(sizeof(g_touchControlsLabels) / sizeof(g_touchControlsLabels[0])));
    state->settings.movementModeIndex = m12_clamp_index(config.movementModeIndex,
                                                        (int)(sizeof(g_movementModeLabels) / sizeof(g_movementModeLabels[0])));
    state->settings.dm1V2SmoothTurnPanEnabled = config.dm1V2SmoothTurnPanEnabled ? 1 : 0;
    state->settings.viewportStyleIndex = m12_clamp_index(config.viewportStyleIndex,
                                                         (int)(sizeof(g_viewportStyleLabels) / sizeof(g_viewportStyleLabels[0])));
    state->settings.debugOverlayIndex = m12_clamp_index(config.debugOverlayIndex,
                                                        (int)(sizeof(g_debugOverlayLabels) / sizeof(g_debugOverlayLabels[0])));
    state->settings.developerGatesIndex = m12_clamp_index(config.developerGatesIndex,
                                                          (int)(sizeof(g_developerGatesLabels) / sizeof(g_developerGatesLabels[0])));
    state->settings.audioMasterVolume = m12_clamp_index(config.audioMasterVolume, 129);
    state->settings.audioMusicVolume = m12_clamp_index(config.audioMusicVolume, 129);
    state->settings.audioSfxVolume = m12_clamp_index(config.audioSfxVolume, 129);
    state->settings.audioMuted = config.audioMuted ? 1 : 0;
    state->settings.displayBrightness = config.displayBrightness < 50 ? 50 :
        (config.displayBrightness > 150 ? 150 : config.displayBrightness);
    snprintf(state->settings.audioDeviceName, sizeof(state->settings.audioDeviceName),
             "%s", config.audioDeviceName);
    state->settings.fontScale = config.fontScale < 1 ? 1 : (config.fontScale > 3 ? 3 : config.fontScale);
    snprintf(state->settings.unicodeFontPath,
             sizeof(state->settings.unicodeFontPath),
             "%s",
             config.unicodeFontPath);
    state->settings.highContrast = config.highContrast ? 1 : 0;
    state->settings.colorblindMode = m12_clamp_index(config.colorblindMode,
                                                     (int)(sizeof(g_colorblindModes) / sizeof(g_colorblindModes[0])));
    state->settings.autoPause = config.autoPause ? 1 : 0;
    state->settings.themeIndex = m12_clamp_index(config.themeIndex,
                                                 (int)(sizeof(g_themeLabels) / sizeof(g_themeLabels[0])));
    state->settings.bgAnimationPreset = m12_clamp_index(config.bgAnimationPreset,
                                                        (int)(sizeof(g_bgPresetLabels) / sizeof(g_bgPresetLabels[0])));
    state->settings.quickResumeEnabled = config.quickResumeEnabled ? 1 : 0;
    snprintf(state->settings.artpackPath,
             sizeof(state->settings.artpackPath),
             "%s",
             config.artpackPath);
    state->settings.retroAchievementsEnabled =
        config.retroAchievementsEnabled ? 1 : 0;
    state->settings.retroAchievementsHardcore =
        config.retroAchievementsHardcore ? 1 : 0;
    snprintf(state->settings.retroAchievementsUsername,
             sizeof(state->settings.retroAchievementsUsername),
             "%s",
             config.retroAchievementsUsername);
    snprintf(state->settings.retroAchievementsToken,
             sizeof(state->settings.retroAchievementsToken),
             "%s",
             config.retroAchievementsToken);
    snprintf(state->settings.retroAchievementsEndpoint,
             sizeof(state->settings.retroAchievementsEndpoint),
             "%s",
             config.retroAchievementsEndpoint);
    state->settings.sessionTimerIndex = m12_clamp_index(config.sessionTimerIndex, 5);
    state->settings.minimapEnabled = config.minimapEnabled ? 1 : 0;
    state->settings.minimapSize = config.minimapSize;
    if (state->settings.minimapSize < 64) state->settings.minimapSize = 64;
    if (state->settings.minimapSize > 256) state->settings.minimapSize = 256;
    state->settings.minimapCorner = config.minimapCorner;
    if (state->settings.minimapCorner < 0 || state->settings.minimapCorner > 3) state->settings.minimapCorner = 0;
    state->settings.autoMapEnabled = config.autoMapEnabled ? 1 : 0;
    state->settings.combatLogEnabled = config.combatLogEnabled ? 1 : 0;
    state->settings.combatLogMaxLines = config.combatLogMaxLines;
    if (state->settings.combatLogMaxLines < 50) state->settings.combatLogMaxLines = 50;
    if (state->settings.combatLogMaxLines > 500) state->settings.combatLogMaxLines = 500;
    state->settings.soundtrackMode = m12_clamp_index(config.soundtrackMode,
                                                     (int)(sizeof(g_soundtrackLabels) / sizeof(g_soundtrackLabels[0])));
    state->settings.ambientEnabled = config.ambientEnabled ? 1 : 0;
    state->settings.ambientVolume = m12_clamp_index(config.ambientVolume, 101);
    state->settings.gameSpeedMultiplier = config.gameSpeedMultiplier;
    if (state->settings.gameSpeedMultiplier != 50 &&
        state->settings.gameSpeedMultiplier != 100 &&
        state->settings.gameSpeedMultiplier != 150 &&
        state->settings.gameSpeedMultiplier != 200) {
        state->settings.gameSpeedMultiplier = 100;
    }
    if (config.uiScale <= 100) state->settings.uiScale = 100;
    else if (config.uiScale <= 150) state->settings.uiScale = 150;
    else state->settings.uiScale = 200;
    snprintf(state->settings.unicodeFontPath, sizeof(state->settings.unicodeFontPath),
             "%s", config.unicodeFontPath);
    if (state->settings.unicodeFontPath[0] == '\0') {
        if (M12_Config_FindDefaultUnicodeFontPath(
            state->settings.unicodeFontPath,
            sizeof(state->settings.unicodeFontPath))) {
            snprintf(config.unicodeFontPath,
                     sizeof(config.unicodeFontPath),
                     "%s",
                     state->settings.unicodeFontPath);
            M12_Config_Save(&config);
        }
    }
    state->settings.streamerMode = config.streamerMode ? 1 : 0;
    state->settings.controlSchemeIndex = config.controlSchemeIndex;
    if (state->settings.controlSchemeIndex < 0 || state->settings.controlSchemeIndex > 1) {
        state->settings.controlSchemeIndex = 0;
    }
    /* DM1 V2.0 filter chain — also mirror into state->settings so the
     * launcher UI can display and edit them. */
    state->settings.dm1V2ScalePercent = config.dm1V2ScalePercent;
    if (state->settings.dm1V2ScalePercent < 100) state->settings.dm1V2ScalePercent = 100;
    if (state->settings.dm1V2ScalePercent > 400) state->settings.dm1V2ScalePercent = 400;
    state->settings.dm1V2SmoothingEnabled = config.dm1V2SmoothingEnabled ? 1 : 0;
    state->settings.dm1V2DynamicLightingEnabled = config.dm1V2DynamicLightingEnabled ? 1 : 0;
    state->settings.dm1V2AccessibilityTouchEnabled = config.dm1V2AccessibilityTouchEnabled ? 1 : 0;
    state->settings.dm1V2AspectMode = config.dm1V2AspectMode ? 1 : 0;
    state->settings.dm1V2CrtScanlinesEnabled = config.dm1V2CrtScanlinesEnabled ? 1 : 0;
    state->settings.dm1V2CrtScanlineStrength = config.dm1V2CrtScanlineStrength;
    if (state->settings.dm1V2CrtScanlineStrength < 0) state->settings.dm1V2CrtScanlineStrength = 0;
    if (state->settings.dm1V2CrtScanlineStrength > 100) state->settings.dm1V2CrtScanlineStrength = 100;
    state->settings.dm1V2PaletteCorrectionEnabled = config.dm1V2PaletteCorrectionEnabled ? 1 : 0;
    state->settings.dm1V2PaletteGamma = config.dm1V2PaletteGamma;
    if (state->settings.dm1V2PaletteGamma < 80) state->settings.dm1V2PaletteGamma = 80;
    if (state->settings.dm1V2PaletteGamma > 260) state->settings.dm1V2PaletteGamma = 260;
    state->settings.dm1V2PaletteBrightness = config.dm1V2PaletteBrightness;
    if (state->settings.dm1V2PaletteBrightness < -50) state->settings.dm1V2PaletteBrightness = -50;
    if (state->settings.dm1V2PaletteBrightness > 50) state->settings.dm1V2PaletteBrightness = 50;
    state->settings.dm1V2PaletteContrast = config.dm1V2PaletteContrast;
    if (state->settings.dm1V2PaletteContrast < -50) state->settings.dm1V2PaletteContrast = -50;
    if (state->settings.dm1V2PaletteContrast > 50) state->settings.dm1V2PaletteContrast = 50;
    state->settings.dm1V2DitherCleanupEnabled = config.dm1V2DitherCleanupEnabled ? 1 : 0;
    state->settings.dm1V2SharpeningEnabled = config.dm1V2SharpeningEnabled ? 1 : 0;
    state->settings.dm1V2SharpeningStrength = config.dm1V2SharpeningStrength;
    if (state->settings.dm1V2SharpeningStrength < 0) state->settings.dm1V2SharpeningStrength = 0;
    if (state->settings.dm1V2SharpeningStrength > 100) state->settings.dm1V2SharpeningStrength = 100;
    state->settings.dm1V2PhosphorPersistenceEnabled = config.dm1V2PhosphorPersistenceEnabled ? 1 : 0;
    state->settings.dm1V2PhosphorDecay = config.dm1V2PhosphorDecay;
    if (state->settings.dm1V2PhosphorDecay < 0) state->settings.dm1V2PhosphorDecay = 0;
    if (state->settings.dm1V2PhosphorDecay > 100) state->settings.dm1V2PhosphorDecay = 100;
    state->settings.dm1V2ColorPreset = config.dm1V2ColorPreset;
    if (state->settings.dm1V2ColorPreset < 0) state->settings.dm1V2ColorPreset = 0;
    if (state->settings.dm1V2ColorPreset > 6) state->settings.dm1V2ColorPreset = 0;
    state->settings.dm1V2PixelGridEnabled = config.dm1V2PixelGridEnabled ? 1 : 0;
    state->settings.dm1V2PixelGridIntensity = config.dm1V2PixelGridIntensity;
    if (state->settings.dm1V2PixelGridIntensity < 0) state->settings.dm1V2PixelGridIntensity = 0;
    if (state->settings.dm1V2PixelGridIntensity > 100) state->settings.dm1V2PixelGridIntensity = 20;
    state->settings.dm1V2MotionBlurEnabled = config.dm1V2MotionBlurEnabled ? 1 : 0;
    state->settings.dm1V2MotionBlurStrength = config.dm1V2MotionBlurStrength;
    if (state->settings.dm1V2MotionBlurStrength < 0) state->settings.dm1V2MotionBlurStrength = 0;
    if (state->settings.dm1V2MotionBlurStrength > 100) state->settings.dm1V2MotionBlurStrength = 30;
    /* CSB V2.1/V2.2 settings */
    state->settings.csbV2ScalePercent = config.csbV2ScalePercent;
    if (state->settings.csbV2ScalePercent < 100) state->settings.csbV2ScalePercent = 100;
    if (state->settings.csbV2ScalePercent > 400) state->settings.csbV2ScalePercent = 200;
    state->settings.csbV2BilinearEnabled = config.csbV2BilinearEnabled ? 1 : 0;
    state->settings.csbV2CrtScanlinesEnabled = config.csbV2CrtScanlinesEnabled ? 1 : 0;
    state->settings.csbV2CrtScanlineStrength = config.csbV2CrtScanlineStrength;
    if (state->settings.csbV2CrtScanlineStrength < 0) state->settings.csbV2CrtScanlineStrength = 0;
    if (state->settings.csbV2CrtScanlineStrength > 100) state->settings.csbV2CrtScanlineStrength = 35;
    state->settings.csbV2PaletteCorrectionEnabled = config.csbV2PaletteCorrectionEnabled ? 1 : 0;
    state->settings.csbV2DitherCleanupEnabled = config.csbV2DitherCleanupEnabled ? 1 : 0;
    /* Theron V2.1/V2.2 settings */
    state->settings.theronV2ScalePercent = config.theronV2ScalePercent;
    if (state->settings.theronV2ScalePercent < 100) state->settings.theronV2ScalePercent = 100;
    if (state->settings.theronV2ScalePercent > 400) state->settings.theronV2ScalePercent = 200;
    state->settings.theronV2BilinearEnabled = config.theronV2BilinearEnabled ? 1 : 0;
    state->settings.theronV2CrtScanlinesEnabled = config.theronV2CrtScanlinesEnabled ? 1 : 0;
    state->settings.theronV2CrtScanlineStrength = config.theronV2CrtScanlineStrength;
    if (state->settings.theronV2CrtScanlineStrength < 0) state->settings.theronV2CrtScanlineStrength = 0;
    if (state->settings.theronV2CrtScanlineStrength > 100) state->settings.theronV2CrtScanlineStrength = 35;
    state->settings.theronV2PaletteCorrectionEnabled = config.theronV2PaletteCorrectionEnabled ? 1 : 0;
    state->settings.theronV2DitherCleanupEnabled = config.theronV2DitherCleanupEnabled ? 1 : 0;
    snprintf(state->settings.customMusicPath, sizeof(state->settings.customMusicPath), "%s", config.customMusicPath);
    snprintf(state->settings.customDungeonPath, sizeof(state->settings.customDungeonPath), "%s", config.customDungeonPath);
    snprintf(state->settings.screenshotPath, sizeof(state->settings.screenshotPath), "%s", config.screenshotPath);
    snprintf(state->settings.artpackPath, sizeof(state->settings.artpackPath), "%s", config.artpackPath);
    state->settings.windowWidth = config.windowWidth > 0 ? config.windowWidth : 960;
    state->settings.windowHeight = config.windowHeight > 0 ? config.windowHeight : 540;
    for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
        state->gameOptions[gi].presentationModeIndex = state->settings.graphicsIndex;
        state->gameOptions[gi].architectureIndex = config.gameArchitectureIndex[gi];
        state->gameOptions[gi].versionIndex = config.gameVersionIndex[gi];
        state->gameOptions[gi].usePatch = config.gameUsePatch[gi];
        state->gameOptions[gi].languageIndex = config.gameLanguageIndex[gi];
        state->gameOptions[gi].cheatsEnabled = config.gameCheatsEnabled[gi];
        state->gameOptions[gi].gameSpeed = config.gameSpeed[gi];
        state->gameOptions[gi].aspectRatio = config.gameAspectRatio[gi];
        state->gameOptions[gi].resolution = config.gameResolution[gi];
        m12_clamp_game_options(&state->gameOptions[gi]);
        state->gameOptions[gi].resolution = M12_Resolution_ForGame(
            state->gameOptions[gi].resolution, gi,
            state->gameOptions[gi].presentationModeIndex);
    }
    /* Push DM1 V2.0 filter chain to the SDL renderer (no-op when V1). */
    M11_Render_SetV2Filters(config.dm1V2CrtScanlinesEnabled,
                            config.dm1V2CrtScanlineStrength,
                            config.dm1V2PaletteCorrectionEnabled,
                            config.dm1V2PaletteGamma,
                            config.dm1V2PaletteBrightness,
                            config.dm1V2PaletteContrast,
                            0,
                            0,
                            config.dm1V2DitherCleanupEnabled,
                            config.dm1V2SharpeningEnabled,
                            config.dm1V2SharpeningStrength);
    M11_Render_SetPhosphor(config.dm1V2PhosphorPersistenceEnabled,
                           config.dm1V2PhosphorDecay);
    M11_Render_SetColorPreset(config.dm1V2ColorPreset);
    M11_Render_SetPixelGrid(config.dm1V2PixelGridEnabled,
                            config.dm1V2PixelGridIntensity);
    M11_Render_SetMotionBlur(config.dm1V2MotionBlurEnabled,
                             config.dm1V2MotionBlurStrength);
    {
        int turnPanEnabled = config.dm1V2SmoothTurnPanEnabled && config.graphicsIndex != 0;
#if defined(_WIN32)
        (void)_putenv_s("FIRESTAFF_DM1_V2_SMOOTH_TURN_PAN", turnPanEnabled ? "1" : "");
        (void)_putenv_s("FIRESTAFF_DM1_V2_PHASE5", turnPanEnabled ? "1" : "");
#else
        if (turnPanEnabled) {
            (void)setenv("FIRESTAFF_DM1_V2_SMOOTH_TURN_PAN", "1", 1);
            (void)setenv("FIRESTAFF_DM1_V2_PHASE5", "1", 1);
        } else {
            (void)unsetenv("FIRESTAFF_DM1_V2_SMOOTH_TURN_PAN");
            (void)unsetenv("FIRESTAFF_DM1_V2_PHASE5");
        }
#endif
    }
    M11_UIScale_SetPercent(config.uiScale);
    M11_Ambient_SetEnabled(config.ambientEnabled);
    M11_Ambient_SetVolume(config.ambientVolume);
    /* High-contrast in-game overlay gate. The same
     * M12_Config.highContrast that drives g_m12_active_high_contrast
     * for the launcher chrome (see m12_presented_color below) is
     * pushed into the M11 gate so the in-game chrome uses the same
     * restricted palette. Default off, so V1 launches stay
     * bit-identical. The M11 gate deliberately does NOT remap raw
     * 320x200 dungeon-viewport pixels; see the manifest string
     * returned by M11_HighContrast_GetManifest() for the full
     * coverage contract. */
    M11_HighContrast_SetActive(config.highContrast ? 1 : 0);
    /* Cloud sync opt-in boundary: push the config flag + sync dir +
     * policy into the cloud sync runtime. The runtime refuses to
     * touch the sync root when the flag is off or the root is
     * unusable; see cloud_sync_m12.h for the full contract. */
    M12_CloudSync_ApplyConfig(&config);
    if (options && options->skipAssetScan) {
        state->deferredScanPending = 1;
        snprintf(state->deferredDataDir, sizeof(state->deferredDataDir),
                 "%s", config.dataDir);
        if (gameId) {
            snprintf(state->deferredGameId, sizeof(state->deferredGameId),
                     "%s", gameId);
        } else {
            state->deferredGameId[0] = '\0';
        }
        state->deferredLooseFilesOnly =
            (options && options->looseFilesOnlyAssetScan) ? 1 : 0;
        state->deferredScanAllGames =
            (options && options->scanAllGames) ? 1 : 0;
        state->deferredHasExplicitDataDir = hasExplicitDataDirOverride;
    } else {
        m12_scan_startup_asset_status(state,
                                      &config,
                                      hasExplicitDataDirOverride,
                                      gameId,
                                      options && options->scanAllGames,
                                      options && options->looseFilesOnlyAssetScan,
                                      options ? options->scanProgressFn : NULL,
                                      options ? options->scanProgressUserData : NULL);
    }
    {
        char canonicalDataDir[M12_ASSET_DATA_DIR_CAPACITY];
        const char* scannedDataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
        if (config.dataDir[0] &&
            !m12_data_directory_dialog_token_is_placeholder(config.dataDir)) {
            snprintf(state->selectedDataDir, sizeof(state->selectedDataDir),
                     "%s", config.dataDir);
        } else if (m12_canonicalize_data_directory(scannedDataDir,
                                                   canonicalDataDir,
                                                   sizeof(canonicalDataDir))) {
            snprintf(state->selectedDataDir, sizeof(state->selectedDataDir),
                     "%s", canonicalDataDir);
        }
    }
    if (!(options && options->skipAssetScan)) {
        config.v22_modern_assets_installed = M12_AssetStatus_V22ModernAssetsInstalled(&state->assetStatus);
    }
    for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
        m12_normalize_game_version_index(state, gi,
            !state->deferredScanPending && !state->assetStatus.scanProgress.cancelled);
    }
    if (!state->deferredScanPending) {
        m12_apply_persisted_version_ids(state, &config);
        for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi)
            m12_normalize_game_version_index(state, gi, 1);
    }
}


static void m12_finalize_scan_messages(M12_StartupMenuState* state) {
    /* A denied folder matters even when another authentic game is ready.
     * Optional extractor/no-data messages must not hide a playable card. */
    if (!m12_show_access_denied_popup(state) &&
        m12_asset_ready_game_count(&state->assetStatus) == 0 &&
        !m12_show_missing_archive_tool_popup(state)) {
        m12_show_no_game_data_popup(state);
    }
}

void M12_StartupMenu_FinalizeDeferredScanMessages(M12_StartupMenuState* state) {
    if (!state || state->deferredScanPending ||
        state->assetStatus.scanProgress.active ||
        !state->assetStatus.scanProgress.complete ||
        state->assetStatus.scanProgress.cancelRequested ||
        state->assetStatus.scanProgress.cancelled) return;
    m12_finalize_scan_messages(state);
}

void M12_StartupMenu_RunDeferredScan(M12_StartupMenuState* state,
                                     M12_AssetStatusScanProgressFn progressFn,
                                     void* progressUserData) {
    M12_Config config;
    if (!state || !state->deferredScanPending) {
        return;
    }
    state->deferredScanPending = 0;
    M12_Config_Load(&config, state->deferredDataDir[0] ? state->deferredDataDir : NULL);
    snprintf(config.dataDir, sizeof(config.dataDir), "%s", state->deferredDataDir);
    config.languageExplicit=state->languageExplicit;
    config.languageIndex=state->settings.languageIndex;
    for (int gi=0; gi<M12_CONFIG_GAME_COUNT; ++gi)
        config.gameLanguageIndex[gi]=state->gameOptions[gi].languageIndex;
    m12_scan_startup_asset_status(state,
                                  &config,
                                  state->deferredHasExplicitDataDir,
                                  state->deferredGameId[0] ? state->deferredGameId : NULL,
                                  state->deferredScanAllGames,
                                  state->deferredLooseFilesOnly,
                                  progressFn,
                                  progressUserData);
    {
        char canonicalDataDir[M12_ASSET_DATA_DIR_CAPACITY];
        const char* scannedDataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
        /* In the all-games launcher a persisted archive is only a discovery
         * hint. Once its neighboring collection is found, make that actual
         * collection the durable selection so the menu does not keep showing
         * a single-game archive as its data directory. Explicit --data-dir
         * requests keep their caller-selected path. */
        if (state->deferredScanAllGames &&
            !state->deferredHasExplicitDataDir &&
            config.dataDir[0] && FSP_FileExists(config.dataDir) &&
            m12_asset_ready_game_count(&state->assetStatus) > 0 &&
            m12_canonicalize_data_directory(scannedDataDir,
                                             canonicalDataDir,
                                             sizeof(canonicalDataDir))) {
            snprintf(state->selectedDataDir, sizeof(state->selectedDataDir),
                     "%s", canonicalDataDir);
            snprintf(config.dataDir, sizeof(config.dataDir), "%s",
                     canonicalDataDir);
        } else if (config.dataDir[0] &&
            !m12_data_directory_dialog_token_is_placeholder(config.dataDir)) {
            snprintf(state->selectedDataDir, sizeof(state->selectedDataDir),
                     "%s", config.dataDir);
        } else if (m12_canonicalize_data_directory(scannedDataDir,
                                                   canonicalDataDir,
                                                   sizeof(canonicalDataDir))) {
            snprintf(state->selectedDataDir, sizeof(state->selectedDataDir),
                     "%s", canonicalDataDir);
        }
    }
    config.v22_modern_assets_installed = M12_AssetStatus_V22ModernAssetsInstalled(&state->assetStatus);
    M12_Config_Save(&config);
    m12_sync_entries_from_assets(state);
    m12_apply_auto_platform_versions(state);
    m12_apply_persisted_version_ids(state, &config);
    {
        int gameIndex;
        for (gameIndex = 0; gameIndex < M12_CONFIG_GAME_COUNT; ++gameIndex) {
            m12_normalize_game_version_index(state, gameIndex,
                !state->assetStatus.scanProgress.cancelled);
        }
    }
    m12_publish_game_availability(state);
    m12_sync_card_art(state);
    M12_CreatureArt_Init(&state->creatureArt,
                         M12_AssetStatus_GetDataDir(&state->assetStatus),
                         (unsigned int)time(NULL));
    m12_probe_quick_resume(state);
    m12_save_config(state);
}

static void m12_parent_game_data_root(const char* dataDir,
                                      char* outPath,
                                      size_t outPathSize) {
    const char* slash;
    const char* backslash;
    char* separator;

    if (!outPath || outPathSize == 0U) return;
    outPath[0] = '\0';
    if (!dataDir || !dataDir[0]) return;
    snprintf(outPath, outPathSize, "%s", dataDir);
    while (outPath[1] != '\0' &&
           (outPath[strlen(outPath) - 1U] == '/' ||
            outPath[strlen(outPath) - 1U] == '\\')) {
        outPath[strlen(outPath) - 1U] = '\0';
    }
    if (!m12_startup_data_dir_is_game_leaf(outPath)) return;
    slash = strrchr(outPath, '/');
    backslash = strrchr(outPath, '\\');
    separator = (char*)(slash && backslash
        ? (slash > backslash ? slash : backslash)
        : (slash ? slash : backslash));
    if (!separator) {
        snprintf(outPath, outPathSize, ".");
    } else if (separator == outPath ||
               (separator == outPath + 2 && outPath[1] == ':')) {
        separator[1] = '\0';
    } else {
        *separator = '\0';
    }
    if (!FSP_DirExists(outPath)) {
        snprintf(outPath, outPathSize, "%s", dataDir);
    }
}

static void m12_common_game_data_root(const char* dataDir,
                                      char* outPath,
                                      size_t outPathSize) {
    const char* slash;
    const char* backslash;
    const char* separator;
    size_t prefixLength;
    static const char* const gameIds[] = {
        "dm1", "dm1-multilingual", "csb", "dm2", "nexus", "theron"
    };
    size_t gameIndex;

    if (!outPath || outPathSize == 0U) return;
    outPath[0] = '\0';
    if (!dataDir || !dataDir[0]) return;
    snprintf(outPath, outPathSize, "%s", dataDir);
    while (outPath[1] != '\0' &&
           (outPath[strlen(outPath) - 1U] == '/' ||
            outPath[strlen(outPath) - 1U] == '\\')) {
        outPath[strlen(outPath) - 1U] = '\0';
    }
    slash = strrchr(outPath, '/');
    backslash = strrchr(outPath, '\\');
    separator = slash && backslash
        ? (slash > backslash ? slash : backslash)
        : (slash ? slash : backslash);
    if (!separator) return;
    prefixLength = (size_t)(separator - outPath) + 1U;
    for (gameIndex = 0U;
         gameIndex < sizeof(gameIds) / sizeof(gameIds[0]);
         ++gameIndex) {
        size_t gameIdLength = strlen(gameIds[gameIndex]);
        if (strncmp(separator + 1, gameIds[gameIndex], gameIdLength) == 0 &&
            (separator[1U + gameIdLength] == '\0' ||
             separator[1U + gameIdLength] == '/' ||
             separator[1U + gameIdLength] == '\\')) {
            /* Keep media roots such as ~/.firestaff/data/<game> together so
             * returning to the launcher refreshes every installed title. */
            if (prefixLength < outPathSize) {
                outPath[prefixLength - 1U] = '\0';
            }
            return;
        }
    }
}

void M12_StartupMenu_RescanAllGames(
    M12_StartupMenuState* state,
    M12_AssetStatusScanProgressFn progressFn,
    void* progressUserData) {
    M12_Config savedConfig;
    char selectedDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char scanDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char scanBaseDir[M12_ASSET_DATA_DIR_CAPACITY];
    char deferredDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char deferredGameId[sizeof(state->deferredGameId)];
    int deferredLooseFilesOnly;
    int deferredHasExplicitDataDir;
    int deferredScanAllGames;
    const char* currentDataDir;
    int preserveSelectedDataDir = 0;

    if (!state) return;
    selectedDataDir[0] = '\0';
    scanDataDir[0] = '\0';
    snprintf(deferredDataDir, sizeof(deferredDataDir), "%s",
             state->deferredDataDir);
    snprintf(deferredGameId, sizeof(deferredGameId), "%s",
             state->deferredGameId);
    deferredLooseFilesOnly = state->deferredLooseFilesOnly;
    deferredHasExplicitDataDir = state->deferredHasExplicitDataDir;
    deferredScanAllGames = state->deferredScanAllGames;
    /* A game may have started while the startup worker was still scanning
     * later titles. Stop and join that isolated worker before the synchronous
     * return-menu scan reuses the live asset snapshot. */
    m12_cancel_deferred_startup_scan_and_join(state);
    state->deferredScanCompletedGameMask = 0U;
    M12_Config_Load(&savedConfig, NULL);
    currentDataDir = M12_StartupMenu_AssetDataDir(state);
    /* Prefer the intended collection again once its directory or selected
     * archive becomes available; while offline keep the actual fallback. */
    if (state->selectedDataDir[0] &&
        !m12_data_directory_dialog_token_is_placeholder(state->selectedDataDir)) {
        char* member;
        /* A virtual locator reconnects when its outer container returns. */
        snprintf(scanBaseDir, sizeof(scanBaseDir), "%s", state->selectedDataDir);
        member = strstr(scanBaseDir, "::");
        if (member) *member = '\0';
        if (FSP_DirExists(scanBaseDir) || FSP_FileExists(scanBaseDir))
            currentDataDir = state->selectedDataDir;
    }
    if (currentDataDir && currentDataDir[0]) {
        char* virtualMember;
        int selectedArchive;
        snprintf(selectedDataDir, sizeof(selectedDataDir), "%s",
                 state->selectedDataDir[0] &&
                 !m12_data_directory_dialog_token_is_placeholder(state->selectedDataDir)
                     ? state->selectedDataDir : currentDataDir);
        snprintf(scanBaseDir, sizeof(scanBaseDir), "%s", currentDataDir);
        virtualMember = strstr(scanBaseDir, "::");
        if (virtualMember) *virtualMember = '\0';
        selectedArchive = virtualMember != NULL || FSP_FileExists(scanBaseDir);
        if (!selectedArchive && !FSP_DirExists(scanBaseDir)) {
            static const char* const games[] = {"dm1", "csb", "dm2"};
            const size_t sourceLength = strlen(currentDataDir);
            size_t game;
            /* The file may have been removed while its RAM-backed game was
             * running. Its admitted member provenance still identifies the
             * lexical archive location without guessing from an extension. */
            for (game = 0u; game < sizeof(games) / sizeof(games[0]) &&
                            !selectedArchive; ++game) {
                size_t versionIndex;
                for (versionIndex = 0u;
                     versionIndex < M12_AssetStatus_GetVersionCount(games[game]);
                     ++versionIndex) {
                    const M12_AssetVersionStatus* version =
                        M12_AssetStatus_GetVersion(&state->assetStatus,
                                                     games[game], versionIndex);
                    if (version && version->matched &&
                        strncmp(version->matchedPath, currentDataDir,
                                sourceLength) == 0 &&
                        strncmp(version->matchedPath + sourceLength, "::", 2u) == 0) {
                        selectedArchive = 1;
                        break;
                    }
                }
            }
        }
        /* Returning to M12 refreshes the collection beside the selected file,
         * rather than admitting that one archive again. Keep the lexical alias
         * location; resolving a symlink would change the user's collection. */
        if (selectedArchive) {
            char parentDir[M12_ASSET_DATA_DIR_CAPACITY];
            if (FSP_ParentDir(parentDir, sizeof(parentDir), scanBaseDir))
                snprintf(scanBaseDir, sizeof(scanBaseDir), "%s", parentDir);
        }
        m12_parent_game_data_root(scanBaseDir, scanDataDir,
                                  sizeof(scanDataDir));
        if (strcmp(scanDataDir, scanBaseDir) == 0) {
            m12_common_game_data_root(scanBaseDir, scanDataDir,
                                      sizeof(scanDataDir));
        }
        if (selectedDataDir[0])
            preserveSelectedDataDir = 1;
    }
    if (!scanDataDir[0]) {
        snprintf(scanDataDir, sizeof(scanDataDir), "%s", savedConfig.dataDir);
    }
    if (selectedDataDir[0] &&
        !m12_data_directory_dialog_token_is_placeholder(selectedDataDir)) {
        snprintf(savedConfig.dataDir, sizeof(savedConfig.dataDir), "%s",
                 selectedDataDir);
    }
    snprintf(state->deferredDataDir, sizeof(state->deferredDataDir), "%s",
             scanDataDir);
    state->deferredGameId[0] = '\0';
    state->deferredLooseFilesOnly = 0;
    state->deferredHasExplicitDataDir = 1;
    state->deferredScanAllGames = 1;
    state->deferredScanPending = 1;
    M12_StartupMenu_RunDeferredScan(state, progressFn, progressUserData);
    if (state->assetStatus.scanProgress.complete &&
        !state->assetStatus.scanProgress.cancelled &&
        !state->assetStatus.scanProgress.cancelRequested) {
        state->deferredScanCompletedGameMask = M12_DEFERRED_SCAN_ALL;
    }
    savedConfig.v22_modern_assets_installed =
        M12_AssetStatus_V22ModernAssetsInstalled(&state->assetStatus);
    (void)M12_Config_Save(&savedConfig);
    snprintf(state->deferredDataDir, sizeof(state->deferredDataDir), "%s",
             deferredDataDir);
    snprintf(state->deferredGameId, sizeof(state->deferredGameId), "%s",
             deferredGameId);
    state->deferredLooseFilesOnly = deferredLooseFilesOnly;
    state->deferredHasExplicitDataDir = deferredHasExplicitDataDir;
    state->deferredScanAllGames = deferredScanAllGames;
    if (preserveSelectedDataDir && selectedDataDir[0]) {
        snprintf(state->selectedDataDir, sizeof(state->selectedDataDir), "%s",
                 selectedDataDir);
    }
}

int M12_StartupMenu_TakeRescanAllGamesRequest(
    M12_StartupMenuState* state) {
    int requested;
    if (!state) return 0;
    requested = state->rescanAllGamesRequested;
    state->rescanAllGamesRequested = 0;
    return requested ? 1 : 0;
}

void M12_StartupMenu_Init(M12_StartupMenuState* state) {
    M12_StartupMenu_InitWithDataDir(state, NULL, NULL);
}

void M12_StartupMenu_InitWithDataDir(M12_StartupMenuState* state,
                                     const char* dataDir,
                                     const char* gameId) {
    M12_StartupMenu_InitWithOptions(state, dataDir, gameId, NULL);
}

void M12_StartupMenu_InitWithOptions(M12_StartupMenuState* state,
                                     const char* dataDir,
                                     const char* gameId,
                                     const M12_StartupMenuInitOptions* options) {
    if (!state) {
        return;
    }
    memset(state, 0, sizeof(*state));
    g_nav_level = M12_NAV_MAIN;
    {
        int gi;
        for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
            m12_init_game_options(&state->gameOptions[gi]);
        }
    }
    m12_apply_loaded_config(state, dataDir, gameId, options);
    m12_apply_explicit_media_architecture(state, dataDir, gameId);
    m12_sync_entries_from_assets(state);
    m12_apply_auto_platform_versions(state);
    {
        FS_GameAvailability avail;
        avail.dm1_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "dm1");
        avail.csb_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "csb");
        avail.dm2_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "dm2");
        avail.nexus_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "nexus");
        avail.theron_available = M12_AssetStatus_GameAvailable(&state->assetStatus, "theron");
        avail.data_dir = M12_AssetStatus_GetDataDir(&state->assetStatus);
        m12_update_game_availability(&avail);
    }
    m12_sync_card_art(state);
    M12_CreatureArt_Init(&state->creatureArt,
                         M12_AssetStatus_GetDataDir(&state->assetStatus),
                         (unsigned int)time(NULL));
    m12_probe_quick_resume(state);
    state->selectedIndex = 0;
    /* --game CLI override: pre-select specific game */
    if (gameId) {
        int entryIndex = m12_entry_index_for_game_id(state, gameId);
        if (entryIndex >= 0) {
            state->selectedIndex = entryIndex;
        }
    }
    state->settingsSelectedIndex = 0;
    state->languagePopupOpen = 0;
    state->languagePopupSelectedIndex = m12_language_popup_index(state);
    state->textEditActive = 0;
    state->textEditRow = -1;
    state->textEditBuffer[0] = '\0';
    state->gameOptSelectedRow = 0;
    state->museumSelectedIndex = 0;
    state->museumPageIndex = 0;
    M12_Changelog_Init(&state->changelog);
    M12_Bestiary_Init(&state->bestiary);
    state->itemEncyclopediaSelectedIndex = 0;
    state->itemEncyclopediaScrollOffset = 0;
    state->itemEncyclopediaCategory = 0;
    /* Scan verification-screens/ for the gallery on first launch. */
    state->screenshotGallery.entryCount = 0;
    state->screenshotGallery.selectedIndex = 0;
    state->screenshotGallery.scrollOffset = 0;
    state->screenshotGallery.confirmDelete = 0;
    state->screenshotGallery.mode = M12_SCREENSHOT_MODE_GRID;
    if (!options || !options->skipScreenshotGalleryScan) {
        const char* gdir;
        gdir = getenv("FIRESTAFF_SCREENSHOTS_DIR");
        if (!gdir || !gdir[0]) {
            gdir = "verification-screens";
        }
        M12_ScreenshotGallery_Scan(&state->screenshotGallery, gdir);
    }
    state->launchRequested = 0;
    state->quickResumeLaunchRequested = 0;
    state->csbImportDm1LaunchRequested = 0;
    state->csbImportDm1SavePath[0] = '\0';
    state->csbImportDm1ConfirmActive = 0;
    state->csbNewAdventureConfirmActive = 0;
    state->csbImportDm1ConfirmPath[0] = '\0';
    state->csbImportDm1ConfirmFilename[0] = '\0';
    state->activatedIndex = -1;
    state->view = M12_MENU_VIEW_MAIN;
    state->messageLine1 = "";
    state->messageLine2 = "";
    state->messageLine3 = "";
    state->messageReturnView = M12_MENU_VIEW_MAIN;
    state->saveBrowserReturnView = M12_MENU_VIEW_SETTINGS;
    state->messageReturnNavLevel = (int)M12_NAV_MAIN;
    state->dataDirScanActive = 0;
    state->dataDirScanCancelRequested = 0;
    state->dataDirScanCancelled = 0;
    memset(&state->dataDirScanProgress, 0, sizeof(state->dataDirScanProgress));
    state->dataDirScanJob = NULL;
    /* With deferred startup scanning the initial asset status is deliberately
     * empty. Do not show a false "NO GAME DATA FOUND" message while the real
     * scan is still pending; the completion path above reports it only after
     * an actual empty scan. */
    if (!(options && options->skipAssetScan)) {
        m12_finalize_scan_messages(state);
    }
    state->frameTick = 0;
    state->hoverX = -1;
    state->hoverY = -1;
}

static int m12_ra_text_row_capacity(int row) {
    switch (row) {
        case M12_SETTINGS_ROW_RA_USERNAME:
            return 63;
        case M12_SETTINGS_ROW_RA_TOKEN:
        case M12_SETTINGS_ROW_RA_ENDPOINT:
            return 127;
        default:
            return 0;
    }
}

static void m12_begin_ra_text_edit(M12_StartupMenuState* state, int row) {
    const char* current;
    if (!state || m12_ra_text_row_capacity(row) <= 0) {
        return;
    }
    if (row == M12_SETTINGS_ROW_RA_USERNAME) {
        current = state->settings.retroAchievementsUsername;
    } else if (row == M12_SETTINGS_ROW_RA_TOKEN) {
        current = state->settings.retroAchievementsToken;
    } else if (strcmp(state->settings.retroAchievementsEndpoint,
                      "https://retroachievements.org") == 0) {
        current = "";
    } else {
        current = state->settings.retroAchievementsEndpoint;
    }
    state->languagePopupOpen = 0;
    state->textEditActive = 1;
    state->textEditRow = row;
    snprintf(state->textEditBuffer, sizeof(state->textEditBuffer), "%s", current);
}

int M12_StartupMenu_TextEditActive(const M12_StartupMenuState* state) {
    return state && state->textEditActive;
}

int M12_StartupMenu_TextInputHostReceipt(const M12_StartupMenuState* state,
                                         int hostTextInputActive,
                                         M12_StartupTextInputHostReceipt* out) {
    int active = 0;
    int validRow = 0;
    if (!out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    active = M12_StartupMenu_TextEditActive(state);
    validRow = active && state && m12_ra_text_row_capacity(state->textEditRow) > 0;
    out->handled = 1;
    out->textEditActive = active ? 1 : 0;
    out->startTextInput = (validRow && !hostTextInputActive) ? 1 : 0;
    out->stopTextInput = (!active && hostTextInputActive) ? 1 : 0;
    out->physicalKeyboardValid = validRow ? 1 : 0;
    out->onscreenKeyboardValid = validRow ? 1 : 0;
    return 1;
}

int M12_StartupMenu_ConsumeTextInput(M12_StartupMenuState* state,
                                     const char* text) {
    size_t len;
    int cap;
    if (!state || !state->textEditActive || !text) {
        return 0;
    }
    cap = m12_ra_text_row_capacity(state->textEditRow);
    if (cap <= 0) {
        return 0;
    }
    len = strlen(state->textEditBuffer);
    while (*text && len < (size_t)cap) {
        unsigned char ch = (unsigned char)*text++;
        if (ch >= 32U && ch <= 126U) {
            state->textEditBuffer[len++] = (char)ch;
        }
    }
    state->textEditBuffer[len] = '\0';
    return 1;
}

int M12_StartupMenu_TextEditBackspace(M12_StartupMenuState* state) {
    size_t len;
    if (!state || !state->textEditActive) {
        return 0;
    }
    len = strlen(state->textEditBuffer);
    if (len > 0U) {
        state->textEditBuffer[len - 1U] = '\0';
    }
    return 1;
}

int M12_StartupMenu_TextEditCommit(M12_StartupMenuState* state) {
    if (!state || !state->textEditActive) {
        return 0;
    }
    if (state->textEditRow == M12_SETTINGS_ROW_RA_USERNAME) {
        snprintf(state->settings.retroAchievementsUsername,
                 sizeof(state->settings.retroAchievementsUsername),
                 "%s",
                 state->textEditBuffer);
    } else if (state->textEditRow == M12_SETTINGS_ROW_RA_TOKEN) {
        snprintf(state->settings.retroAchievementsToken,
                 sizeof(state->settings.retroAchievementsToken),
                 "%s",
                 state->textEditBuffer);
    } else if (state->textEditRow == M12_SETTINGS_ROW_RA_ENDPOINT) {
        snprintf(state->settings.retroAchievementsEndpoint,
                 sizeof(state->settings.retroAchievementsEndpoint),
                 "%s",
                 state->textEditBuffer);
    } else {
        return 0;
    }
    state->textEditActive = 0;
    state->textEditRow = -1;
    state->textEditBuffer[0] = '\0';
    m12_save_config(state);
    return 1;
}

int M12_StartupMenu_TextEditCancel(M12_StartupMenuState* state) {
    if (!state || !state->textEditActive) {
        return 0;
    }
    state->textEditActive = 0;
    state->textEditRow = -1;
    state->textEditBuffer[0] = '\0';
    return 1;
}

static const char* m12_settings_value_language(const M12_StartupMenuState* state) {
    if (!state) {
        return "AUTO";
    }
    /* languageIndex is the currently resolved system locale when AUTO is
     * active.  Keep that implementation detail out of the settings row so
     * the default is visibly and persistently AUTO. */
    if (!state->languageExplicit) {
        return m12_tr(state, "AUTO");
    }
    return g_languages[m12_clamp_index(state->settings.languageIndex,
                                       M12_UI_LANGUAGE_COUNT)];
}

static const char* m12_game_value_language_name(const M12_StartupMenuState* state,
                                                const M12_GameOptions* opts) {
    int index = opts ? m12_clamp_index(opts->languageIndex,
                                       M12_UI_LANGUAGE_COUNT)
                     : 0;
    return m12_tr(state, g_languageNames[index]);
}

static const char* m12_settings_value_graphics(const M12_StartupMenuState* state) {
    return m12_tr(state, g_presentationModes[state->settings.graphicsIndex]);
}

static const char* m12_settings_value_renderer_backend(const M12_StartupMenuState* state) {
    int backend = M12_StartupMenu_GetRendererBackend(state);
    return m12_tr(state, g_rendererBackendLabels[backend]);
}

static const char* m12_settings_value_window_mode(const M12_StartupMenuState* state) {
    return m12_tr(state, g_windowModes[state->settings.windowModeIndex]);
}

static const char* m12_settings_value_scale_mode(const M12_StartupMenuState* state) {
    return m12_tr(state, g_scaleModes[state->settings.scaleModeIndex]);
}

static const char* m12_settings_value_display_aspect(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.displayAspectMode,
                                        (int)(sizeof(g_displayAspectModes) / sizeof(g_displayAspectModes[0])))
                      : 1;
    return m12_tr(state, g_displayAspectModes[index]);
}

static const char* m12_settings_value_integer_scaling(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state->settings.integerScaling ? 1 : 0]);
}

static const char* m12_settings_value_scaling_filter(const M12_StartupMenuState* state) {
    return m12_tr(state, g_scalingFilters[state->settings.scalingFilterIndex]);
}

static const char* m12_settings_value_vsync(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state->settings.vsyncIndex]);
}

static const char* m12_settings_value_viewport_style(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.viewportStyleIndex,
                                        (int)(sizeof(g_viewportStyleLabels) / sizeof(g_viewportStyleLabels[0])))
                      : 0;
    return m12_tr(state, g_viewportStyleLabels[index]);
}

static const char* m12_settings_value_input_mode(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.inputModeIndex,
                                        (int)(sizeof(g_inputModeLabels) / sizeof(g_inputModeLabels[0])))
                      : 0;
    return m12_tr(state, g_inputModeLabels[index]);
}

static const char* m12_settings_value_touch_controls(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.touchControlsIndex,
                                        (int)(sizeof(g_touchControlsLabels) / sizeof(g_touchControlsLabels[0])))
                      : 0;
    return m12_tr(state, g_touchControlsLabels[index]);
}

static const char* m12_settings_value_movement_mode(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.movementModeIndex,
                                        (int)(sizeof(g_movementModeLabels) / sizeof(g_movementModeLabels[0])))
                      : 0;
    return m12_tr(state, g_movementModeLabels[index]);
}

static const char* m12_settings_value_data_status(const M12_StartupMenuState* state) {
    return m12_scan_feedback_value(state);
}

static const char* m12_settings_value_data_dir(const M12_StartupMenuState* state) {
    static char text[96];
    const char* dir = (state && state->settings.streamerMode)
                          ? "(hidden)"
                          : (state ? M12_AssetStatus_GetDataDir(&state->assetStatus) : "");
    size_t len;
    if (!dir || dir[0] == '\0') {
        return "DEFAULT";
    }
    len = strlen(dir);
    if (len < sizeof(text)) {
        snprintf(text, sizeof(text), "%s", dir);
    } else {
        snprintf(text, sizeof(text), "...%s", dir + len - (sizeof(text) - 4U));
    }
    return text;
}

static const char* m12_settings_value_debug_overlay(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.debugOverlayIndex,
                                        (int)(sizeof(g_debugOverlayLabels) / sizeof(g_debugOverlayLabels[0])))
                      : 0;
    return m12_tr(state, g_debugOverlayLabels[index]);
}

static const char* m12_settings_value_developer_gates(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.developerGatesIndex,
                                        (int)(sizeof(g_developerGatesLabels) / sizeof(g_developerGatesLabels[0])))
                      : 0;
    return m12_tr(state, g_developerGatesLabels[index]);
}

static const char* m12_settings_value_percent(int value) {
    static char text[8];
    value = m12_clamp_index(value, 129);
    snprintf(text, sizeof(text), "%d%%", (value * 100) / 128);
    return text;
}

static const char* m12_settings_value_audio_master(const M12_StartupMenuState* state) {
    return m12_settings_value_percent(state ? state->settings.audioMasterVolume : 128);
}

static const char* m12_settings_value_audio_music(const M12_StartupMenuState* state) {
    const int volume = state ? state->settings.audioMusicVolume : 128;
    /* Zero is a first-class music-off preference, not an ambiguous 0% label.
     * It preserves effects and UI audio and is persisted by the existing
     * launcher configuration path. */
    if (volume <= 0) return m12_tr(state, "OFF");
    return m12_settings_value_percent(volume);
}

static const char* m12_settings_value_audio_sfx(const M12_StartupMenuState* state) {
    return m12_settings_value_percent(state ? state->settings.audioSfxVolume : 128);
}

static const char* m12_settings_value_audio_muted(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.audioMuted ? 1 : 0]);
}

static const char* m12_settings_value_audio_device(const M12_StartupMenuState* state) {
    return (state && state->settings.audioDeviceName[0]) ?
        state->settings.audioDeviceName : m12_tr(state, "AUTO");
}

static const char* m12_settings_value_display_brightness(const M12_StartupMenuState* state) {
    static char text[8];
    int value = state ? state->settings.displayBrightness : 100;
    if (value < 50) value = 50;
    if (value > 150) value = 150;
    snprintf(text, sizeof(text), "%d%%", value);
    return text;
}

static const char* m12_settings_value_font_scale(const M12_StartupMenuState* state) {
    static char text[8];
    int value = state ? state->settings.fontScale : 1;
    if (value < 1) {
        value = 1;
    }
    if (value > 3) {
        value = 3;
    }
    snprintf(text, sizeof(text), "%dX", value);
    return text;
}

static const char* m12_settings_value_high_contrast(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.highContrast ? 1 : 0]);
}

static const char* m12_settings_value_colorblind(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.colorblindMode,
                                        (int)(sizeof(g_colorblindModes) / sizeof(g_colorblindModes[0])))
                      : 0;
    return m12_tr(state, g_colorblindModes[index]);
}

static const char* m12_settings_value_auto_pause(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.autoPause ? 1 : 0]);
}

static const char* m12_settings_value_theme(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.themeIndex,
                                        (int)(sizeof(g_themeLabels) / sizeof(g_themeLabels[0])))
                      : 0;
    return m12_tr(state, g_themeLabels[index]);
}

static const char* m12_settings_value_background(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.bgAnimationPreset,
                                        (int)(sizeof(g_bgPresetLabels) / sizeof(g_bgPresetLabels[0])))
                      : 0;
    return m12_tr(state, g_bgPresetLabels[index]);
}

static const char* m12_settings_value_quick_resume(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.quickResumeEnabled ? 1 : 0]);
}

static const char* m12_settings_value_ra_status(const M12_StartupMenuState* state) {
    Firestaff_RA_Config config;
    Firestaff_RA_Runtime runtime;

    firestaff_ra_config_init(&config);
    if (state) {
        config.enabled = state->settings.retroAchievementsEnabled ? 1 : 0;
        config.hardcore = state->settings.retroAchievementsHardcore ? 1 : 0;
        snprintf(config.username,
                 sizeof(config.username),
                 "%s",
                 state->settings.retroAchievementsUsername);
        snprintf(config.api_token,
                 sizeof(config.api_token),
                 "%s",
                 state->settings.retroAchievementsToken);
        snprintf(config.endpoint,
                 sizeof(config.endpoint),
                 "%s",
                 state->settings.retroAchievementsEndpoint);
    }

    firestaff_ra_runtime_init(&runtime);
    firestaff_ra_runtime_apply_config(&runtime, &config);
    switch (firestaff_ra_status(&runtime)) {
        case FIRESTAFF_RA_STATUS_NEEDS_CREDENTIALS:
            return m12_tr(state, "NEEDS LOGIN");
        case FIRESTAFF_RA_STATUS_READY:
            return m12_tr(state, "READY");
        case FIRESTAFF_RA_STATUS_BACKEND_UNAVAILABLE:
            return m12_tr(state, "BACKEND PENDING");
        case FIRESTAFF_RA_STATUS_DISABLED:
        default:
            return m12_tr(state, "OFF");
    }
}

static const char* m12_settings_value_ra_token(const M12_StartupMenuState* state) {
    static char redacted[32];

    if (state && state->textEditActive &&
        state->textEditRow == M12_SETTINGS_ROW_RA_TOKEN) {
        /* Do not expose an API token in the launcher, but acknowledge every
         * keyboard, paste, or virtual-keyboard character as it arrives. */
        snprintf(redacted, sizeof(redacted), "EDITING (%u)",
                 (unsigned int)strlen(state->textEditBuffer));
        return redacted;
    }
    if (!state || state->settings.retroAchievementsToken[0] == '\0') {
        return m12_tr(state, "NOT SET");
    }

    firestaff_ra_redact_token(state->settings.retroAchievementsToken,
                              redacted,
                              sizeof(redacted));
    return redacted[0] ? redacted : m12_tr(state, "SET");
}

const char* M12_StartupMenu_GetRetroAchievementsStatusValue(
    const M12_StartupMenuState* state) {
    return m12_settings_value_ra_status(state);
}

const char* M12_StartupMenu_GetRetroAchievementsTokenValue(
    const M12_StartupMenuState* state) {
    return m12_settings_value_ra_token(state);
}

const char* M12_StartupMenu_GetRetroAchievementsEndpointValue(
    const M12_StartupMenuState* state) {
    if (state && state->textEditActive &&
        state->textEditRow == M12_SETTINGS_ROW_RA_ENDPOINT) {
        return state->textEditBuffer[0] ? state->textEditBuffer : m12_tr(state, "EDITING");
    }
    if (!state || state->settings.retroAchievementsEndpoint[0] == '\0') {
        return "https://retroachievements.org";
    }
    return state->settings.retroAchievementsEndpoint;
}

static const char* m12_settings_value_session_timer(const M12_StartupMenuState* state) {
    return m12_tr(state, m12_session_timer_label_for_index(state ? state->settings.sessionTimerIndex : 0));
}

static const char* m12_settings_value_minimap(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.minimapEnabled ? 1 : 0]);
}

static const char* m12_settings_value_automap(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.autoMapEnabled ? 1 : 0]);
}

static const char* m12_settings_value_combat_log(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.combatLogEnabled ? 1 : 0]);
}

static const char* m12_settings_value_soundtrack(const M12_StartupMenuState* state) {
    int index = state ? m12_clamp_index(state->settings.soundtrackMode,
                                        (int)(sizeof(g_soundtrackLabels) / sizeof(g_soundtrackLabels[0])))
                      : 0;
    return m12_tr(state, g_soundtrackLabels[index]);
}

static const char* m12_settings_value_ambient(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.ambientEnabled ? 1 : 0]);
}

static const char* m12_settings_value_ambient_volume(const M12_StartupMenuState* state) {
    static char text[8];
    int value = state ? state->settings.ambientVolume : 40;
    if (value < 0) value = 0;
    if (value > 100) value = 100;
    snprintf(text, sizeof(text), "%d%%", value);
    return text;
}

static const char* m12_settings_value_ui_scale(const M12_StartupMenuState* state) {
    static char text[8];
    int value = state ? state->settings.uiScale : 100;
    if (value <= 100) value = 100;
    else if (value <= 150) value = 150;
    else value = 200;
    snprintf(text, sizeof(text), "%d%%", value);
    return text;
}

static const char* m12_settings_value_path_status(const M12_StartupMenuState* state, const char* path) {
    (void)state;
    return (path && path[0] != '\0') ? "SET" : "DEFAULT";
}

static const char* m12_settings_value_streamer_mode(const M12_StartupMenuState* state) {
    return m12_tr(state, g_toggleModes[state && state->settings.streamerMode ? 1 : 0]);
}

const char* M12_StartupMenu_GetVisibleDataDir(const M12_StartupMenuState* state) {
    const char* activeDataDir;
    static char persistedDataDir[M12_CONFIG_DATA_DIR_CAPACITY];
    if (state && state->settings.streamerMode) {
        return "(hidden)";
    }
    if (!state) {
        return "";
    }
    if (state->selectedDataDir[0] &&
        !m12_data_directory_dialog_token_is_placeholder(state->selectedDataDir)) {
        return state->selectedDataDir;
    }
    activeDataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
    if (!m12_data_directory_dialog_token_is_placeholder(activeDataDir)) {
        return activeDataDir;
    }
    /* Keep a transient native-dialog result out of the visible launcher UI.
     * The persisted config is the authoritative last accepted selection. */
    {
        M12_Config config;
        if (M12_Config_Load(&config, NULL) && config.dataDir[0] &&
            !m12_data_directory_dialog_token_is_placeholder(config.dataDir)) {
            snprintf(persistedDataDir, sizeof(persistedDataDir), "%s", config.dataDir);
            FSP_NormalizeSeparators(persistedDataDir);
            return persistedDataDir;
        }
    }
    if (FSP_GetDefaultOriginalsDir(persistedDataDir,
                                   sizeof(persistedDataDir))) {
        return persistedDataDir;
    }
    return "";
}

const char* M12_StartupMenu_GetSettingsLabel(const M12_StartupMenuState* state,
                                             int row) {
    switch (row) {
        case M12_SETTINGS_ROW_LANGUAGE: return m12_text(state, M12_TEXT_LANGUAGE);
        case M12_SETTINGS_ROW_GRAPHICS: return m12_text(state, M12_TEXT_PRESENTATION_MODE);
        case M12_SETTINGS_ROW_RENDERER_BACKEND: return m12_text(state, M12_TEXT_RENDERER_BACKEND);
        case M12_SETTINGS_ROW_WINDOW_MODE: return m12_text(state, M12_TEXT_WINDOW_MODE);
        case M12_SETTINGS_ROW_SCALE_MODE: return m12_tr(state, "SCALE");
        case M12_SETTINGS_ROW_DISPLAY_ASPECT: return m12_tr(state, "ASPECT RATIO");
        case M12_SETTINGS_ROW_INTEGER_SCALING: return m12_tr(state, "PIXEL SNAP");
        case M12_SETTINGS_ROW_SCALING_FILTER: return m12_tr(state, "FILTER");
        case M12_SETTINGS_ROW_VSYNC: return m12_tr(state, "VSYNC");
        case M12_SETTINGS_ROW_FPS_OVERLAY: return m12_tr(state, "FPS OVERLAY");
        case M12_SETTINGS_ROW_VIEWPORT_STYLE: return m12_tr(state, "VIEWPORT STYLE");
        case M12_SETTINGS_ROW_INPUT_MODE: return m12_tr(state, "INPUT MODE");
        case M12_SETTINGS_ROW_RESERVED_WAS: return m12_text(state, M12_TEXT_EYEBROW);
        case M12_SETTINGS_ROW_TOUCH_CONTROLS: return m12_tr(state, "TOUCH CONTROLS");
        case M12_SETTINGS_ROW_MOVEMENT_MODE: return m12_tr(state, "MOVEMENT MODE");
        case M12_SETTINGS_ROW_SMOOTH_TURN_PAN: return m12_tr(state, "SMOOTH TURN PAN");
        case M12_SETTINGS_ROW_DATA_DIR: return m12_tr(state, "DATA DIRECTORY");
        case M12_SETTINGS_ROW_DATA_STATUS: return m12_tr(state, "ORIGINAL DATA");
        case M12_SETTINGS_ROW_DEBUG_OVERLAY: return m12_tr(state, "DEBUG OVERLAY");
        case M12_SETTINGS_ROW_DEVELOPER_GATES: return m12_tr(state, "DEVELOPER GATES");
        case M12_SETTINGS_ROW_AUDIO_MASTER: return m12_tr(state, "MASTER VOLUME");
        case M12_SETTINGS_ROW_AUDIO_MUSIC: return m12_tr(state, "MUSIC VOLUME");
        case M12_SETTINGS_ROW_AUDIO_SFX: return m12_tr(state, "SFX VOLUME");
        case M12_SETTINGS_ROW_AUDIO_MUTED: return m12_tr(state, "MUTE AUDIO");
        case M12_SETTINGS_ROW_AUDIO_DEVICE: return m12_tr(state, "AUDIO DEVICE");
        case M12_SETTINGS_ROW_DISPLAY_BRIGHTNESS: return m12_tr(state, "BRIGHTNESS");
        case M12_SETTINGS_ROW_FONT_SCALE: return m12_tr(state, "FONT SCALE");
        case M12_SETTINGS_ROW_UNICODE_FONT_PATH: return m12_tr(state, "UNICODE FONT");
        case M12_SETTINGS_ROW_HIGH_CONTRAST: return m12_tr(state, "HIGH CONTRAST");
        case M12_SETTINGS_ROW_COLORBLIND_MODE: return m12_tr(state, "COLORBLIND");
        case M12_SETTINGS_ROW_AUTO_PAUSE: return m12_tr(state, "AUTO PAUSE");
        case M12_SETTINGS_ROW_THEME: return m12_tr(state, "THEME");
        case M12_SETTINGS_ROW_BACKGROUND: return m12_tr(state, "BACKGROUND");
        case M12_SETTINGS_ROW_QUICK_RESUME: return m12_tr(state, "QUICK RESUME");
        case M12_SETTINGS_ROW_ARTPACK_PATH: return m12_tr(state, "V2.2 ARTPACK");
        case M12_SETTINGS_ROW_RETROACHIEVEMENTS: return m12_tr(state, "RETROACHIEVEMENTS");
        case M12_SETTINGS_ROW_RA_HARDCORE: return m12_tr(state, "RETROACHIEVEMENTS HARDCORE");
        case M12_SETTINGS_ROW_RA_USERNAME: return m12_tr(state, "RETROACHIEVEMENTS USER");
        case M12_SETTINGS_ROW_RA_TOKEN: return m12_tr(state, "RETROACHIEVEMENTS API TOKEN");
        case M12_SETTINGS_ROW_RA_ENDPOINT: return m12_tr(state, "RETROACHIEVEMENTS SERVER");
        case M12_SETTINGS_ROW_SAVE_BROWSER: return m12_tr(state, "SAVE BROWSER");
        case M12_SETTINGS_ROW_SESSION_TIMER: return m12_tr(state, "SESSION TIMER");
        case M12_SETTINGS_ROW_MINIMAP: return m12_tr(state, "MINIMAP");
        case M12_SETTINGS_ROW_AUTOMAP: return m12_tr(state, "AUTOMAP");
        case M12_SETTINGS_ROW_COMBAT_LOG: return m12_tr(state, "COMBAT LOG");
        case M12_SETTINGS_ROW_SOUNDTRACK: return m12_tr(state, "SOUNDTRACK");
        case M12_SETTINGS_ROW_AMBIENT: return m12_tr(state, "AMBIENT SOUND");
        case M12_SETTINGS_ROW_AMBIENT_VOLUME: return m12_tr(state, "AMBIENT VOLUME");
        case M12_SETTINGS_ROW_UI_SCALE: return m12_tr(state, "UI SCALE");
        case M12_SETTINGS_ROW_UNICODE_FONT: return m12_tr(state, "UI FONT");
        case M12_SETTINGS_ROW_CUSTOM_MUSIC_PATH: return m12_tr(state, "CUSTOM MUSIC");
        case M12_SETTINGS_ROW_CUSTOM_DUNGEON_PATH: return m12_tr(state, "CUSTOM DUNGEONS");
        case M12_SETTINGS_ROW_SCREENSHOT_PATH: return m12_tr(state, "SCREENSHOTS");
        case M12_SETTINGS_ROW_ARTPACK: return m12_tr(state, "ARTPACK");
        case M12_SETTINGS_ROW_STREAMER_MODE: return m12_tr(state, "STREAMER MODE");
        case M12_SETTINGS_ROW_EXPORT:
            return (state && state->quickResumeAvailable &&
                    strcmp(state->quickResumeGameId, "dm1") == 0)
                       ? m12_tr(state, "EXPORT DM1 PC34 SAVE")
                       : m12_tr(state, "EXPORT SAVE MANIFEST");
        case M12_SETTINGS_ROW_IMPORT: return m12_tr(state, "IMPORT SAVE MANIFEST");
        default: return "";
    }
}

const char* M12_StartupMenu_GetSettingsValue(const M12_StartupMenuState* state,
                                             int row) {
    switch (row) {
        case M12_SETTINGS_ROW_LANGUAGE: return m12_settings_value_language(state);
        case M12_SETTINGS_ROW_GRAPHICS: return m12_settings_value_graphics(state);
        case M12_SETTINGS_ROW_RENDERER_BACKEND: return m12_settings_value_renderer_backend(state);
        case M12_SETTINGS_ROW_WINDOW_MODE: return m12_settings_value_window_mode(state);
        case M12_SETTINGS_ROW_SCALE_MODE: return m12_settings_value_scale_mode(state);
        case M12_SETTINGS_ROW_DISPLAY_ASPECT: return m12_settings_value_display_aspect(state);
        case M12_SETTINGS_ROW_INTEGER_SCALING: return m12_settings_value_integer_scaling(state);
        case M12_SETTINGS_ROW_SCALING_FILTER: return m12_settings_value_scaling_filter(state);
        case M12_SETTINGS_ROW_VSYNC: return m12_settings_value_vsync(state);
        case M12_SETTINGS_ROW_FPS_OVERLAY:
            return m12_tr(state, g_toggleModes[state && state->settings.showFpsOverlay ? 1 : 0]);
        case M12_SETTINGS_ROW_VIEWPORT_STYLE: return m12_settings_value_viewport_style(state);
        case M12_SETTINGS_ROW_INPUT_MODE: return m12_settings_value_input_mode(state);
        case M12_SETTINGS_ROW_RESERVED_WAS: return m12_text(state, M12_TEXT_EYEBROW);
        case M12_SETTINGS_ROW_TOUCH_CONTROLS: return m12_settings_value_touch_controls(state);
        case M12_SETTINGS_ROW_MOVEMENT_MODE: return m12_settings_value_movement_mode(state);
        case M12_SETTINGS_ROW_SMOOTH_TURN_PAN:
            return m12_tr(state, g_toggleModes[state && state->settings.dm1V2SmoothTurnPanEnabled ? 1 : 0]);
        case M12_SETTINGS_ROW_DATA_DIR: return m12_settings_value_data_dir(state);
        case M12_SETTINGS_ROW_DATA_STATUS: return m12_settings_value_data_status(state);
        case M12_SETTINGS_ROW_DEBUG_OVERLAY: return m12_settings_value_debug_overlay(state);
        case M12_SETTINGS_ROW_DEVELOPER_GATES: return m12_settings_value_developer_gates(state);
        case M12_SETTINGS_ROW_AUDIO_MASTER: return m12_settings_value_audio_master(state);
        case M12_SETTINGS_ROW_AUDIO_MUSIC: return m12_settings_value_audio_music(state);
        case M12_SETTINGS_ROW_AUDIO_SFX: return m12_settings_value_audio_sfx(state);
        case M12_SETTINGS_ROW_AUDIO_MUTED: return m12_settings_value_audio_muted(state);
        case M12_SETTINGS_ROW_AUDIO_DEVICE: return m12_settings_value_audio_device(state);
        case M12_SETTINGS_ROW_DISPLAY_BRIGHTNESS: return m12_settings_value_display_brightness(state);
        case M12_SETTINGS_ROW_FONT_SCALE: return m12_settings_value_font_scale(state);
        case M12_SETTINGS_ROW_UNICODE_FONT_PATH: return m12_settings_value_path_status(state, state ? state->settings.unicodeFontPath : NULL);
        case M12_SETTINGS_ROW_HIGH_CONTRAST: return m12_settings_value_high_contrast(state);
        case M12_SETTINGS_ROW_COLORBLIND_MODE: return m12_settings_value_colorblind(state);
        case M12_SETTINGS_ROW_AUTO_PAUSE: return m12_settings_value_auto_pause(state);
        case M12_SETTINGS_ROW_THEME: return m12_settings_value_theme(state);
        case M12_SETTINGS_ROW_BACKGROUND: return m12_settings_value_background(state);
        case M12_SETTINGS_ROW_QUICK_RESUME: return m12_settings_value_quick_resume(state);
        case M12_SETTINGS_ROW_ARTPACK_PATH: return m12_settings_value_path_status(state, state ? state->settings.artpackPath : NULL);
        case M12_SETTINGS_ROW_RETROACHIEVEMENTS:
            return m12_settings_value_ra_status(state);
        case M12_SETTINGS_ROW_RA_HARDCORE:
            return m12_tr(state, g_toggleModes[state && state->settings.retroAchievementsHardcore ? 1 : 0]);
        case M12_SETTINGS_ROW_RA_USERNAME:
            if (state && state->textEditActive &&
                state->textEditRow == M12_SETTINGS_ROW_RA_USERNAME) {
                return state->textEditBuffer[0] ? state->textEditBuffer : m12_tr(state, "EDITING");
            }
            return (state && state->settings.retroAchievementsUsername[0])
                       ? state->settings.retroAchievementsUsername
                       : m12_tr(state, "NOT SET");
        case M12_SETTINGS_ROW_RA_TOKEN:
            return m12_settings_value_ra_token(state);
        case M12_SETTINGS_ROW_RA_ENDPOINT:
            return M12_StartupMenu_GetRetroAchievementsEndpointValue(state);
        case M12_SETTINGS_ROW_SAVE_BROWSER: return m12_tr(state, "OPEN...");
        case M12_SETTINGS_ROW_SESSION_TIMER: return m12_settings_value_session_timer(state);
        case M12_SETTINGS_ROW_MINIMAP: return m12_settings_value_minimap(state);
        case M12_SETTINGS_ROW_AUTOMAP: return m12_settings_value_automap(state);
        case M12_SETTINGS_ROW_COMBAT_LOG: return m12_settings_value_combat_log(state);
        case M12_SETTINGS_ROW_SOUNDTRACK: return m12_settings_value_soundtrack(state);
        case M12_SETTINGS_ROW_AMBIENT: return m12_settings_value_ambient(state);
        case M12_SETTINGS_ROW_AMBIENT_VOLUME: return m12_settings_value_ambient_volume(state);
        case M12_SETTINGS_ROW_UI_SCALE: return m12_settings_value_ui_scale(state);
        case M12_SETTINGS_ROW_UNICODE_FONT: return m12_settings_value_path_status(state, state ? state->settings.unicodeFontPath : NULL);
        case M12_SETTINGS_ROW_CUSTOM_MUSIC_PATH: return m12_settings_value_path_status(state, state ? state->settings.customMusicPath : NULL);
        case M12_SETTINGS_ROW_CUSTOM_DUNGEON_PATH: return m12_settings_value_path_status(state, state ? state->settings.customDungeonPath : NULL);
        case M12_SETTINGS_ROW_SCREENSHOT_PATH: return m12_settings_value_path_status(state, state ? state->settings.screenshotPath : NULL);
        case M12_SETTINGS_ROW_ARTPACK: return m12_settings_value_path_status(state, state ? state->settings.artpackPath : NULL);
        case M12_SETTINGS_ROW_STREAMER_MODE: return m12_settings_value_streamer_mode(state);
        case M12_SETTINGS_ROW_EXPORT:
            return (state && state->quickResumeAvailable &&
                    strcmp(state->quickResumeGameId, "dm1") == 0)
                       ? m12_tr(state, "WRITE PC34...")
                       : m12_tr(state, "WRITE...");
        case M12_SETTINGS_ROW_IMPORT: return m12_tr(state, "READ...");
        default: return "";
    }
}

const char* M12_StartupMenu_Translate(const M12_StartupMenuState* state,
                                      const char* msgid) {
    return m12_tr(state, msgid);
}

const char* M12_StartupMenu_GetDataStatusValue(const M12_StartupMenuState* state) {
    return m12_settings_value_data_status(state);
}

static const char* m12_settings_group_label(const M12_StartupMenuState* state, int row) {
    if (row <= M12_SETTINGS_ROW_LANGUAGE) {
        return m12_tr(state, "GENERAL");
    }
    if (row <= M12_SETTINGS_ROW_GRAPHICS) {
        return m12_tr(state, "GRAPHICS");
    }
    if (row <= M12_SETTINGS_ROW_VIEWPORT_STYLE) {
        return m12_tr(state, "RENDERER");
    }
    if (row <= M12_SETTINGS_ROW_SMOOTH_TURN_PAN) {
        return m12_tr(state, "INPUT");
    }
    if (row <= M12_SETTINGS_ROW_DATA_STATUS) {
        return m12_tr(state, "DATA");
    }
    if (row <= M12_SETTINGS_ROW_DEVELOPER_GATES) {
        return m12_tr(state, "DEBUG");
    }
    if (row <= M12_SETTINGS_ROW_DISPLAY_BRIGHTNESS) {
        return m12_tr(state, "AUDIO");
    }
    if (row <= M12_SETTINGS_ROW_AUTO_PAUSE) {
        return m12_tr(state, "ACCESSIBILITY");
    }
    if (row <= M12_SETTINGS_ROW_RA_ENDPOINT) {
        return m12_tr(state, "ONLINE");
    }
    return m12_tr(state, "APPEARANCE");
}

static int m12_settings_group_starts(int row) {
    return row == M12_SETTINGS_ROW_LANGUAGE ||
           row == M12_SETTINGS_ROW_GRAPHICS ||
           row == M12_SETTINGS_ROW_RENDERER_BACKEND ||
           row == M12_SETTINGS_ROW_INPUT_MODE ||
           row == M12_SETTINGS_ROW_DATA_DIR ||
           row == M12_SETTINGS_ROW_DEBUG_OVERLAY ||
           row == M12_SETTINGS_ROW_AUDIO_MASTER ||
           row == M12_SETTINGS_ROW_FONT_SCALE ||
           row == M12_SETTINGS_ROW_THEME ||
           row == M12_SETTINGS_ROW_RETROACHIEVEMENTS;
}

static int m12_game_slot_from_id(const char* gameId) {
    if (!gameId) {
        return -1;
    }
    if (strcmp(gameId, "dm1") == 0) {
        return 0;
    }
    if (strcmp(gameId, "csb") == 0) {
        return 1;
    }
    if (strcmp(gameId, "dm2") == 0) {
        return 2;
    }
    if (strcmp(gameId, "nexus") == 0) {
        return 3;
    }
    if (strcmp(gameId, "theron") == 0) {
        return 4;
    }
    return -1;
}

int M12_StartupMenu_GetGameOptionsSlot(const char* gameId) {
    return m12_game_slot_from_id(gameId);
}

static int m12_game_supported(const char* gameId) {
    /* All five catalogued games now have runtime launch boundaries. */
    if (!gameId) return 0;
    return (strcmp(gameId, "dm1") == 0 ||
            strcmp(gameId, "csb") == 0 ||
            strcmp(gameId, "dm2") == 0 ||
            strcmp(gameId, "nexus") == 0 ||
            strcmp(gameId, "theron") == 0);
}

static int m12_game_version_count(const M12_StartupMenuState* state, int gameIndex) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {"dm1", "csb", "dm2", "nexus", "theron"};
    if (!state || gameIndex < 0 || gameIndex >= M12_CONFIG_GAME_COUNT) {
        return 1;
    }
    {
        size_t count = M12_AssetStatus_GetVersionCount(gameIds[gameIndex]);
        return count > 0U ? (int)count : 1;
    }
}

static int m12_version_architecture_launchable(const char* gameId,
                                               size_t versionIndex) {
    int architecture = M12_AssetStatus_GetVersionArchitecture(gameId,
                                                               versionIndex);
    return architecture > M12_ARCH_AUTO && architecture < M12_ARCH_COUNT &&
           architecture != M12_ARCH_PC98 &&
           architecture != M12_ARCH_X68000 &&
           !(gameId && strcmp(gameId, "csb") == 0 &&
             architecture == M12_ARCH_PC);
}

static int m12_architecture_is_selectable(const char* gameId,
                                          int architecture) {
    size_t i;
    if (architecture == M12_ARCH_AUTO) return 1;
    if (architecture <= M12_ARCH_AUTO || architecture >= M12_ARCH_COUNT ||
        architecture == M12_ARCH_X68000 ||
        (gameId && strcmp(gameId, "csb") == 0 && architecture == M12_ARCH_PC)) {
        return 0;
    }
    for (i = 0U; i < M12_AssetStatus_GetVersionCount(gameId); ++i) {
        if (m12_version_architecture_launchable(gameId, i) &&
            M12_AssetStatus_GetVersionArchitecture(gameId, i) == architecture) {
            return 1;
        }
    }
    return 0;
}

static void m12_cycle_game_architecture(M12_StartupMenuState* state,
                                        int gameIndex, int current, int delta) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    int previous;
    int i;
    if (!state || gameIndex < 0 || gameIndex >= M12_CONFIG_GAME_COUNT) {
        return;
    }
    current = m12_clamp_index(current, M12_ARCH_COUNT);
    previous = current;
    for (i = 0; i < M12_ARCH_COUNT; ++i) {
        current = m12_cycle_index(current, delta, M12_ARCH_COUNT);
        if (m12_architecture_is_selectable(gameIds[gameIndex], current)) {
            break;
        }
    }
    if (i >= M12_ARCH_COUNT || current == previous) return;

    state->gameOptions[gameIndex].architectureIndex = current;
    {
        int versionIndex = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            &state->assetStatus, gameIds[gameIndex], current);
        size_t versionCount = M12_AssetStatus_GetVersionCount(gameIds[gameIndex]);
        size_t version;
        if (gameIndex == 0) {
            int preferred = m12_dm1_language_preferred_version_index(state,
                                                                      current);
            if (preferred >= 0) versionIndex = preferred;
        }
        if (versionIndex >= 0 &&
            m12_version_architecture_launchable(gameIds[gameIndex],
                                                 (size_t)versionIndex)) {
            state->gameOptions[gameIndex].versionIndex = versionIndex;
            if (gameIndex == 2) m12_probe_quick_resume(state);
            return;
        }
        for (version = 0U; version < versionCount; ++version) {
            int candidateArchitecture = M12_AssetStatus_GetVersionArchitecture(
                gameIds[gameIndex], version);
            if (m12_version_architecture_launchable(gameIds[gameIndex], version) &&
                (current == M12_ARCH_AUTO || candidateArchitecture == current)) {
                state->gameOptions[gameIndex].versionIndex = (int)version;
                break;
            }
        }
    }
    if (gameIndex == 2) m12_probe_quick_resume(state);
}

static int m12_cycle_game_version_index(const M12_StartupMenuState* state,
                                        int gameIndex, int current, int delta) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    int count = m12_game_version_count(state, gameIndex);
    int i;
    if (gameIndex < 0 || gameIndex >= M12_CONFIG_GAME_COUNT || count <= 0) {
        return 0;
    }
    current = m12_clamp_index(current, count);
    for (i = 0; i < count; ++i) {
        current = m12_cycle_index(current, delta, count);
        if (m12_version_architecture_launchable(gameIds[gameIndex],
                                                (size_t)current)) {
            return current;
        }
    }
    return m12_clamp_index(state->gameOptions[gameIndex].versionIndex, count);
}

/* Choosing a concrete release is also a concrete source-platform choice.
 * Keep AUTO for scans/defaults only: the later M12 launch handoff uses it to
 * recover from stale persisted rows.  Without this binding, selecting A35
 * from CSB's version row left AUTO active and re-opened the first A31 cache.
 * ReDMCSB COMPILE.H:199-298 gives the A31/A35 program packages distinct
 * APPB/KAOS handoffs. */
static void m12_select_game_version(M12_StartupMenuState* state,
                                    int gameIndex, int versionIndex) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    const M12_AssetVersionStatus* version;
    if (!state || gameIndex < 0 || gameIndex >= M12_CONFIG_GAME_COUNT) {
        return;
    }
    versionIndex = m12_clamp_index(versionIndex,
                                   m12_game_version_count(state, gameIndex));
    if (!m12_version_architecture_launchable(gameIds[gameIndex],
                                             (size_t)versionIndex)) {
        return;
    }
    state->gameOptions[gameIndex].versionIndex = versionIndex;
    version = M12_AssetStatus_GetVersion(&state->assetStatus,
                                         gameIds[gameIndex],
                                         (size_t)versionIndex);
    if (version) {
        state->gameOptions[gameIndex].architectureIndex =
            M12_AssetStatus_GetVersionArchitecture(gameIds[gameIndex],
                                                    (size_t)versionIndex);
    }
    if (gameIndex == 2) m12_probe_quick_resume(state);
}

static void m12_normalize_game_version_index(M12_StartupMenuState* state, int gameIndex, int recoverMissingEdition) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    int count;
    int architecture;
    int versionIndex;
    if (!state || gameIndex < 0 || gameIndex >= M12_CONFIG_GAME_COUNT) {
        return;
    }
    count = m12_game_version_count(state, gameIndex);
    versionIndex = m12_clamp_index(state->gameOptions[gameIndex].versionIndex,
                                   count);
    architecture = state->gameOptions[gameIndex].architectureIndex;
    if (!m12_architecture_is_selectable(gameIds[gameIndex], architecture)) {
        int i;
        for (i = 0; i < count; ++i) {
            if (m12_version_architecture_launchable(gameIds[gameIndex],
                                                    (size_t)i)) {
                versionIndex = i;
                architecture = M12_AssetStatus_GetVersionArchitecture(
                    gameIds[gameIndex], (size_t)i);
                state->gameOptions[gameIndex].architectureIndex = architecture;
                break;
            }
        }
    }

    if (architecture == M12_ARCH_AUTO) {
        int autoVersion = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            &state->assetStatus, gameIds[gameIndex], M12_ARCH_AUTO);
        if (autoVersion >= 0) {
            int architecture = M12_AssetStatus_GetVersionArchitecture(
                gameIds[gameIndex], (size_t)autoVersion);
            int preferred = gameIndex == 0
                ? m12_dm1_language_preferred_version_index(state, architecture)
                : -1;
            versionIndex = preferred >= 0 ? preferred : autoVersion;
        } else if (!m12_version_architecture_launchable(gameIds[gameIndex],
                                                        (size_t)versionIndex)) {
            int i;
            for (i = 0; i < count; ++i) {
                if (m12_version_architecture_launchable(gameIds[gameIndex],
                                                        (size_t)i)) {
                    versionIndex = i;
                    break;
                }
            }
        }
    } else {
        int selectedArchitecture = M12_AssetStatus_GetVersionArchitecture(
            gameIds[gameIndex], (size_t)versionIndex);
        const M12_AssetVersionStatus* selectedVersion =
            M12_AssetStatus_GetVersion(&state->assetStatus, gameIds[gameIndex],
                                       (size_t)versionIndex);
        if (!m12_version_architecture_launchable(gameIds[gameIndex],
                                                 (size_t)versionIndex) ||
            selectedArchitecture != architecture ||
            (recoverMissingEdition && gameIndex < 3 && selectedVersion &&
             !selectedVersion->matched)) {
            int matchedVersion =
                M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                    &state->assetStatus, gameIds[gameIndex], architecture);
            int i;
            if (matchedVersion >= 0) {
                versionIndex = matchedVersion;
            } else {
                for (i = 0; i < count; ++i) {
                    if (m12_version_architecture_launchable(gameIds[gameIndex],
                                                            (size_t)i) &&
                        M12_AssetStatus_GetVersionArchitecture(
                            gameIds[gameIndex], (size_t)i) == architecture) {
                        versionIndex = i;
                        break;
                    }
                }
            }
        }
    }
    state->gameOptions[gameIndex].versionIndex = versionIndex;
}

static const M12_AssetVersionStatus* m12_selected_version_status(const M12_StartupMenuState* state,
                                                                 int gameIndex) {
    static const char* const gameIds[M12_CONFIG_GAME_COUNT] = {"dm1", "csb", "dm2", "nexus", "theron"};
    if (!state || gameIndex < 0 || gameIndex >= M12_CONFIG_GAME_COUNT) {
        return NULL;
    }
    /* m12_apply_auto_platform_versions establishes the AUTO default after
     * every scan.  Once a version row has been selected, however, preserve
     * that exact matched release: forcing AUTO again here made an explicit
     * A35M choice launch the first A31E cache instead. */
    {
        int versionIndex = state->gameOptions[gameIndex].versionIndex;
        const M12_AssetVersionStatus* version;
        if (versionIndex < 0) {
            return NULL;
        }
        version = M12_AssetStatus_GetVersion(&state->assetStatus,
                                             gameIds[gameIndex],
                                             (size_t)versionIndex);
        if (version && !m12_version_architecture_launchable(
                           gameIds[gameIndex], (size_t)versionIndex)) {
            return NULL;
        }
        if (version && version->matched) {
            int architecture =
                state->gameOptions[gameIndex].architectureIndex;
            if (architecture == M12_ARCH_AUTO) {
                int autoVersion =
                    M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                        &state->assetStatus, gameIds[gameIndex],
                        M12_ARCH_AUTO);
                if (autoVersion != versionIndex) {
                    return NULL;
                }
            } else if (M12_AssetStatus_GetVersionArchitecture(
                           gameIds[gameIndex], (size_t)versionIndex) !=
                       architecture) {
                return NULL;
            }
        }
        return version;
    }
}

/* Run only when a launch is requested. GetLaunchGate is also used while
 * drawing, so it must not hash original files every frame. FILENAME.C F0745
 * and LOADSAVE.C F0435 bind the chosen language to the selected owner. */
static const char* m12_missing_dm1_language_file(
    const M12_StartupMenuState* state, const M12_AssetVersionStatus* version) {
    const M12_MenuEntry* entry;
    const char *language, *name, *md5, *leaf, *cursor, *slash, *backslash;
    char path[ASSET_PATH_MAX], parent[FSP_PATH_MAX];
    size_t prefix;
    int found, amiga36;
    if (!state || state->activatedIndex < 0) return NULL;
    entry=M12_StartupMenu_GetEntry(state,state->activatedIndex);
    if (!entry || !entry->gameId || strcmp(entry->gameId,"dm1")!=0 ||
        entry->sourceKind!=M12_MENU_SOURCE_BUILTIN_CATALOG) return NULL;
    if (!version && state->gameOptions[0].architectureIndex==M12_ARCH_AUTO) {
        int selected=M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            &state->assetStatus,"dm1",M12_ARCH_AUTO);
        if (selected>=0) version=M12_AssetStatus_GetVersion(&state->assetStatus,"dm1",(size_t)selected);
    } else if (!version) version=m12_selected_version_status(state,0);
    if (!version || !version->matched) return NULL;
    amiga36=strcmp(version->matchedMd5,"7f9458e4a3972d06e649a6fa85a7f34b")==0;
    if (!amiga36 && strcmp(version->matchedMd5,"f934d97e43e1ba6e5159839acbcd0611")!=0) return NULL;
    language=M12_StartupMenu_GetLanguageCode(
        m12_resolved_locale_index(state->gameOptions[0].languageIndex));
    name=dm1_v1_multilang_dungeon_name(language);
    if (strcmp(name,"DUNGEON.DAT")==0) return NULL;
    md5=amiga36 ? dm1_v1_amiga36_multilang_dungeon_md5(language) :
        dm1_v1_pc34_multilang_dungeon_md5(language);
    leaf=NULL;
    for (cursor=version->matchedPath; (cursor=strstr(cursor,"::"))!=NULL; cursor+=2)
        leaf=cursor+2;
    if (leaf) {
        slash=strrchr(leaf,'/'); backslash=strrchr(leaf,'\\');
        if (!slash || (backslash && backslash>slash)) slash=backslash;
        prefix=(size_t)((slash ? slash+1 : leaf)-version->matchedPath);
        if (prefix+strlen(name)>=sizeof(path)) return name;
        memcpy(path,version->matchedPath,prefix); strcpy(path+prefix,name);
    } else {
        if (!FSP_ParentDir(parent,sizeof(parent),version->matchedPath)) return name;
        found=FSP_FindUniqueFileIgnoreCase(parent,name,path,sizeof(path));
        if (found==0) {
            char renamed[1][ASSET_PATH_MAX];
            if (asset_collect_files_by_md5(parent,md5,renamed,1U,0)!=1) return name;
            snprintf(path,sizeof(path),"%s",renamed[0]);
        } else if (found!=1) return name;
    }
    return asset_file_matches_md5(path,md5) ? NULL : name;
}

static const char* m12_selected_version_label(const M12_StartupMenuState* state,
                                              int gameIndex,
                                              int shortLabel) {
    const M12_AssetVersionStatus* version = m12_selected_version_status(state, gameIndex);
    if (!version) {
        return "UNKNOWN";
    }
    return shortLabel ? version->shortLabel : version->label;
}

static void m12_sanitize_runtime_state(M12_StartupMenuState* state) {
    int entryCount;
    if (!state) {
        return;
    }
    entryCount = m12_entry_count();
    if (entryCount > 0) {
        if (state->quickResumeAvailable && state->selectedIndex == -1) {
            /* -1 is valid: it means the CONTINUE entry is selected */
        } else {
            state->selectedIndex = m12_clamp_index(state->selectedIndex, entryCount);
        }
    } else {
        state->selectedIndex = 0;
    /* --game CLI override: pre-select specific game */
    }
    state->settingsSelectedIndex = m12_clamp_index(state->settingsSelectedIndex,
                                                   M12_SETTINGS_ROW_COUNT);
    state->settings.languageIndex = m12_clamp_index(state->settings.languageIndex,
                                                    M12_UI_LANGUAGE_COUNT);
    m12_sync_l10n_language(state);
    state->settings.graphicsIndex = m12_clamp_index(state->settings.graphicsIndex,
                                                    M12_PRESENTATION_MODE_COUNT);
    state->settings.rendererBackendIndex = m12_clamp_index(state->settings.rendererBackendIndex,
                                                           M12_RENDERER_BACKEND_COUNT);
    state->settings.windowModeIndex = m12_clamp_index(state->settings.windowModeIndex,
                                                       (int)(sizeof(g_windowModes) / sizeof(g_windowModes[0])));
    state->settings.scaleModeIndex = m12_clamp_index(state->settings.scaleModeIndex,
                                                     (int)(sizeof(g_scaleModes) / sizeof(g_scaleModes[0])));
    state->settings.displayAspectMode = m12_clamp_index(state->settings.displayAspectMode,
                                                        (int)(sizeof(g_displayAspectModes) / sizeof(g_displayAspectModes[0])));
    state->settings.integerScaling = state->settings.integerScaling ? 1 : 0;
    state->settings.scalingFilterIndex = m12_clamp_index(state->settings.scalingFilterIndex,
                                                         (int)(sizeof(g_scalingFilters) / sizeof(g_scalingFilters[0])));
    state->settings.vsyncIndex = m12_clamp_index(state->settings.vsyncIndex,
                                                 (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
    state->settings.wasdMovementEnabled = state->settings.wasdMovementEnabled ? 1 : 0;
    state->settings.inputModeIndex = m12_clamp_index(state->settings.inputModeIndex,
                                                     (int)(sizeof(g_inputModeLabels) / sizeof(g_inputModeLabels[0])));
    state->settings.touchControlsIndex = m12_clamp_index(state->settings.touchControlsIndex,
                                                         (int)(sizeof(g_touchControlsLabels) / sizeof(g_touchControlsLabels[0])));
    state->settings.movementModeIndex = m12_clamp_index(state->settings.movementModeIndex,
                                                        (int)(sizeof(g_movementModeLabels) / sizeof(g_movementModeLabels[0])));
    state->settings.viewportStyleIndex = m12_clamp_index(state->settings.viewportStyleIndex,
                                                         (int)(sizeof(g_viewportStyleLabels) / sizeof(g_viewportStyleLabels[0])));
    state->settings.debugOverlayIndex = m12_clamp_index(state->settings.debugOverlayIndex,
                                                        (int)(sizeof(g_debugOverlayLabels) / sizeof(g_debugOverlayLabels[0])));
    state->settings.developerGatesIndex = m12_clamp_index(state->settings.developerGatesIndex,
                                                          (int)(sizeof(g_developerGatesLabels) / sizeof(g_developerGatesLabels[0])));
    state->settings.audioMasterVolume = m12_clamp_index(state->settings.audioMasterVolume, 129);
    state->settings.audioMusicVolume = m12_clamp_index(state->settings.audioMusicVolume, 129);
    state->settings.audioSfxVolume = m12_clamp_index(state->settings.audioSfxVolume, 129);
    state->settings.audioMuted = state->settings.audioMuted ? 1 : 0;
    state->settings.fontScale = state->settings.fontScale < 1 ? 1 : (state->settings.fontScale > 3 ? 3 : state->settings.fontScale);
    state->settings.highContrast = state->settings.highContrast ? 1 : 0;
    state->settings.colorblindMode = m12_clamp_index(state->settings.colorblindMode,
                                                     (int)(sizeof(g_colorblindModes) / sizeof(g_colorblindModes[0])));
    state->settings.autoPause = state->settings.autoPause ? 1 : 0;
    state->settings.themeIndex = m12_clamp_index(state->settings.themeIndex,
                                                 (int)(sizeof(g_themeLabels) / sizeof(g_themeLabels[0])));
    state->settings.bgAnimationPreset = m12_clamp_index(state->settings.bgAnimationPreset,
                                                        (int)(sizeof(g_bgPresetLabels) / sizeof(g_bgPresetLabels[0])));
    state->settings.quickResumeEnabled = state->settings.quickResumeEnabled ? 1 : 0;
    state->settings.retroAchievementsEnabled =
        state->settings.retroAchievementsEnabled ? 1 : 0;
    state->settings.retroAchievementsHardcore =
        state->settings.retroAchievementsHardcore ? 1 : 0;
    state->settings.retroAchievementsUsername[sizeof(state->settings.retroAchievementsUsername) - 1] = '\0';
    state->settings.retroAchievementsToken[sizeof(state->settings.retroAchievementsToken) - 1] = '\0';
    state->settings.retroAchievementsEndpoint[sizeof(state->settings.retroAchievementsEndpoint) - 1] = '\0';
    if (state->settings.retroAchievementsEndpoint[0] == '\0') {
        snprintf(state->settings.retroAchievementsEndpoint,
                 sizeof(state->settings.retroAchievementsEndpoint),
                 "%s",
                 "https://retroachievements.org");
    }
    state->settings.sessionTimerIndex = m12_clamp_index(state->settings.sessionTimerIndex, 5);
    state->settings.minimapEnabled = state->settings.minimapEnabled ? 1 : 0;
    state->settings.autoMapEnabled = state->settings.autoMapEnabled ? 1 : 0;
    state->settings.combatLogEnabled = state->settings.combatLogEnabled ? 1 : 0;
    state->settings.soundtrackMode = m12_clamp_index(state->settings.soundtrackMode,
                                                     (int)(sizeof(g_soundtrackLabels) / sizeof(g_soundtrackLabels[0])));
    state->settings.ambientEnabled = state->settings.ambientEnabled ? 1 : 0;
    state->settings.ambientVolume = m12_clamp_index(state->settings.ambientVolume, 101);
    if (state->settings.uiScale <= 100) state->settings.uiScale = 100;
    else if (state->settings.uiScale <= 150) state->settings.uiScale = 150;
    else state->settings.uiScale = 200;
    state->settings.streamerMode = state->settings.streamerMode ? 1 : 0;
    state->gameOptSelectedRow = m12_clamp_index(state->gameOptSelectedRow,
                                                M12_GAME_OPT_ROW_COUNT + 1);
    state->museumSelectedIndex = m12_clamp_index(state->museumSelectedIndex,
                                                 M12_MUSEUM_CATEGORY_COUNT);
    state->museumPageIndex = m12_clamp_index(state->museumPageIndex,
                                             g_museumCategories[state->museumSelectedIndex].pageCount);
    if (state->activatedIndex < -1 || state->activatedIndex >= entryCount) {
        state->activatedIndex = -1;
    }
    if (state->view != M12_MENU_VIEW_MAIN &&
        state->view != M12_MENU_VIEW_SETTINGS &&
        state->view != M12_MENU_VIEW_MESSAGE &&
        state->view != M12_MENU_VIEW_GAME_OPTIONS &&
        state->view != M12_MENU_VIEW_MUSEUM &&
        state->view != M12_MENU_VIEW_MANUAL_DOCS &&
        state->view != M12_MENU_VIEW_CHANGELOG &&
        state->view != M12_MENU_VIEW_SAVE_BROWSER &&
        state->view != M12_MENU_VIEW_BESTIARY &&
        state->view != M12_MENU_VIEW_ITEM_ENCYCLOPEDIA &&
        state->view != M12_MENU_VIEW_SCREENSHOT_GALLERY) {
        state->view = M12_MENU_VIEW_MAIN;
    }
    if (state->view == M12_MENU_VIEW_GAME_OPTIONS && state->activatedIndex < 0) {
        state->view = M12_MENU_VIEW_MAIN;
    }
    if (!m12_message_return_view_valid(state->messageReturnView)) {
        state->messageReturnView = M12_MENU_VIEW_MAIN;
    }
    if (!m12_nav_level_valid(state->messageReturnNavLevel)) {
        state->messageReturnNavLevel = (int)M12_NAV_MAIN;
    }
}

static void m12_activate_selected(M12_StartupMenuState* state) {
    const M12_MenuEntry* entry;
    if (!state) {
        return;
    }
    entry = M12_StartupMenu_GetEntry(state, state->selectedIndex);
    if (!entry) {
        return;
    }
    if (state->deferredTheronSelectionPending &&
        !(entry->kind == M12_MENU_ENTRY_GAME && entry->gameId &&
          strcmp(entry->gameId, "theron") == 0)) {
        state->deferredTheronSelectionPending = 0;
    }
    if (m12_retry_dm1_language_scan(state,state->selectedIndex,1)) return;
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        state->view = M12_MENU_VIEW_SETTINGS;
        return;
    }
    if (entry->kind == M12_MENU_ENTRY_MUSEUM) {
        state->view = M12_MENU_VIEW_MUSEUM;
        state->museumSelectedIndex = m12_clamp_index(state->museumSelectedIndex,
                                                     M12_MUSEUM_CATEGORY_COUNT);
        state->museumPageIndex = m12_clamp_index(state->museumPageIndex,
                                                 g_museumCategories[state->museumSelectedIndex].pageCount);
        return;
    }
    if (entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
        if (entry->available) {
            state->activatedIndex = state->selectedIndex;
            state->launchRequested = 0;
            state->csbHintOracleLaunchRequested = 1;
            return;
        }
        m12_enter_message_view(state);
        state->messageLine1 = m12_tr(state, "DATA FILES NOT FOUND");
        state->messageLine2 = "CSB UTILITY DISK (ATARI R1) REQUIRED";
        state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
        return;
    }
    if (entry->kind == M12_MENU_ENTRY_CSB_FMTOWNS_UTILITY) {
        state->activatedIndex = state->selectedIndex;
        state->launchRequested = 0;
        state->csbFmtownsUtilityLaunchRequested = 1;
        return;
    }
    state->activatedIndex = state->selectedIndex;
    if (entry->kind == M12_MENU_ENTRY_GAME) {
        int gi = m12_game_slot_from_id(entry->gameId);
        int platforms[M12_ARCH_COUNT];
        if (gi < 0) {
            state->activatedIndex = -1;
            return;
        }
        if (entry->gameId && strcmp(entry->gameId, "theron") == 0) {
            if ((state->deferredScanPending || state->deferredScanActive) &&
                !(state->deferredScanCompletedGameMask &
                  M12_DEFERRED_SCAN_THERON)) {
                /* Keep an early selection on the game list. The UI update
                 * resumes it after the scanner publishes the complete
                 * Theron result. */
                state->deferredTheronSelectionPending = 1;
                return;
            }
            state->deferredTheronSelectionPending = 0;
            /* Theron has one native platform. Selecting it starts the
             * authenticated launch path directly instead of showing the
             * platform, presentation, and Run cards used by multi-platform
             * titles. Keep the saved per-game settings and reuse the normal
             * launch gate, including its Track 02 media admission. */
            state->gameCardFlowStage = 2;
            state->gameOptSelectedRow = M12_GAME_OPT_ROW_COUNT;
            state->view = M12_MENU_VIEW_GAME_OPTIONS;
            state->launchRequested = 0;
            state->quickResumeLaunchRequested = 0;
            M12_StartupMenu_HandleInput(state, M12_MENU_INPUT_ACCEPT);
            /* Launch errors can be reported after this selection returns to
             * M11. Every such message must return to the game list. */
            state->messageReturnView = M12_MENU_VIEW_MAIN;
            state->messageReturnNavLevel = (int)M12_NAV_MAIN;
            return;
        }
        int count = M12_StartupMenu_GetPlatformCardArchitectures(
            entry->gameId, platforms);
        int requestedArchitecture = state->gameOptions[gi].architectureIndex;
        int autoArchitecture = M12_ARCH_AUTO;
        int i;
        /* Always show the supported-platform cards.  A platform without a
         * scanner-verified corpus is visibly unavailable and cannot proceed
         * to a launch mode.  Retain an explicit CLI/saved platform choice so
         * it is visible to the player; AUTO prefers the first verified card. */
        state->launchRequested = 0;
        state->quickResumeLaunchRequested =
            state->quickResumeLaunchRequested &&
            state->quickResumeGameId[0] != '\0' && entry->gameId &&
            strcmp(state->quickResumeGameId, entry->gameId) == 0;
        state->gameCardFlowStage = 0;
        state->gameCardSelected = 0;
        if (requestedArchitecture == M12_ARCH_AUTO) {
            int autoVersion =
                M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                    &state->assetStatus, entry->gameId, M12_ARCH_AUTO);
            if (autoVersion >= 0) {
                autoArchitecture = M12_AssetStatus_GetVersionArchitecture(
                    entry->gameId, (size_t)autoVersion);
            }
        }
        for (i = 0; i < count; ++i) {
            if (platforms[i] == requestedArchitecture ||
                (requestedArchitecture == M12_ARCH_AUTO &&
                 platforms[i] == autoArchitecture)) {
                state->gameCardSelected = i;
                break;
            }
        }
        state->view = M12_MENU_VIEW_GAME_OPTIONS;
        state->gameOptSelectedRow = 0;
        return;
    }
    m12_enter_message_view(state);
    state->launchRequested = 0;
    if (!m12_game_supported(entry->gameId)) {
        state->messageLine1 = entry->available ? m12_tr(state, "ENTER FOR GAME MENU") : m12_tr(state, "DATA FILES NOT FOUND");
        state->messageLine2 = m12_tr(state, "THIS GAME IS NOT SUPPORTED YET");
        state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
    } else if (!M12_AssetStatus_GameHasCompleteHashSet(entry->gameId)) {
        state->messageLine1 = m12_text(state, M12_TEXT_VALIDATOR_SCAFFOLD_ONLY);
        state->messageLine2 = m12_text(state, M12_TEXT_ADD_VERIFIED_RETAIL_HASHES);
        state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
    } else {
        m12_show_missing_game_data_popup(state, entry->gameId);
    }
}

static int m12_resume_deferred_theron_selection(
    M12_StartupMenuState* state) {
    if (!state || !state->deferredTheronSelectionPending) {
        return 0;
    }
    if (!(state->deferredScanCompletedGameMask &
          M12_DEFERRED_SCAN_THERON)) {
        if (state->deferredScanPending || state->deferredScanActive) {
            return 0;
        }
        state->deferredTheronSelectionPending = 0;
        return 0;
    }
    if (state->view != M12_MENU_VIEW_MAIN ||
        state->selectedIndex != state->activatedIndex) {
        state->deferredTheronSelectionPending = 0;
        return 0;
    }
    state->deferredTheronSelectionPending = 0;
    m12_activate_selected(state);
    return 1;
}

/* DM2's original GAME_LOAD/RESUME path owns a bitmap dialogue surface
 * (SKProject skguidrw.cpp:80-94 and sksvgame.cpp:1415+).  The shared M12
 * launcher cannot substitute English status lines for that surface.  Keep
 * the launch intent and structured gate intact, but leave the visible lines
 * empty until M11 binds the real DM2 dialogue producer. */
static void m12_clear_dm2_source_status(M12_StartupMenuState* state,
                                        const char* gameId) {
    if (!state || !gameId || strcmp(gameId, "dm2") != 0) {
        return;
    }
    state->messageLine1 = "";
    state->messageLine2 = "";
    state->messageLine3 = "";
    /* SKProject SHOW_MENU_SCREEN/GAME_LOAD owns the next visible surface.
     * Leaving M12 in MESSAGE would display a host-owned empty panel for one
     * frame before M11 reaches that source producer. Keep the launch intent,
     * but return the launcher to its ordinary frame until M11 takes over. */
    state->view = M12_MENU_VIEW_MAIN;
    state->messageReturnView = M12_MENU_VIEW_MAIN;
}

static void m12_main_resume_or_activate_selected(M12_StartupMenuState* state) {
    if (!state) {
        return;
    }
    if (state->quickResumeAvailable && state->selectedIndex == -1) {
        int gameSlot = m12_game_slot_from_id(state->quickResumeGameId);
        int entryIndex = m12_entry_index_for_game_id(
            state, state->quickResumeGameId);
        if (m12_retry_dm1_language_scan(state, entryIndex, 0)) return;
        if (gameSlot >= 0 && gameSlot < M12_CONFIG_GAME_COUNT &&
            entryIndex >= 0 && state->entries[entryIndex].available) {
            /* Quick Resume belongs to this game's options. V2.2 is allowed
             * only when the ordinary per-game launch gate admits it. */
            int pmode = m12_clamp_index(
                state->gameOptions[gameSlot].presentationModeIndex,
                M12_PRESENTATION_MODE_COUNT);
            state->activatedIndex = entryIndex;
            m12_normalize_game_version_index(state, gameSlot, 0);
            m12_enforce_mode_constraints(&state->gameOptions[gameSlot], pmode);
            if (pmode == M12_PRESENTATION_V22_MODERN) {
                M12_StartupLaunchGate gate;
                memset(&gate, 0, sizeof(gate));
                gate.blockedLabel = "OFFLINE";
                gate.blockedDetail = "OFFLINE";
                if (!M12_StartupMenu_GetLaunchGate(state, entryIndex, &gate) ||
                    !gate.canLaunch) {
                    state->launchRequested = 0;
                    state->quickResumeLaunchRequested = 0;
                    m12_enter_message_view(state);
                    state->messageLine1 = gate.blockedLabel;
                    state->messageLine2 = gate.blockedDetail;
                    state->messageLine3 = m12_text(
                        state, M12_TEXT_ESC_RETURNS_TO_MENU);
                    return;
                }
            }
            {
                state->launchRequested = 1;
                state->quickResumeLaunchRequested = 1;
                m12_enter_message_view(state);
                state->messageLine1 = "RESUMING SAVE";
                state->messageLine2 = state->entries[entryIndex].title;
                state->messageLine3 = m12_text(
                    state, M12_TEXT_ESC_RETURNS_TO_MENU);
                m12_clear_dm2_source_status(state, state->quickResumeGameId);
            }
        } else {
            m12_show_missing_game_data_popup(state, state->quickResumeGameId);
        }
        return;
    }
    state->quickResumeLaunchRequested = 0;
    m12_activate_selected(state);
}

static int m12_main_action_csb_utility_import(M12_StartupMenuState* state) {
    const M12_MenuEntry* entry;
    if (!state || state->selectedIndex < 0) {
        return 0;
    }
    entry = M12_StartupMenu_GetEntry(state, state->selectedIndex);
    if (!entry || !entry->gameId || strcmp(entry->gameId, "csb") != 0) {
        return 0;
    }
    if (!entry->available) {
        m12_show_missing_game_data_popup(state, "csb");
        return 1;
    }
    if (M12_StartupMenu_OpenSaveBrowser(state) != 0) {
        return 1;
    }
    (void)m12_save_browser_select_csb_prison_party(state);
    return 1;
}

static void m12_cycle_setting(M12_StartupMenuState* state, int delta) {
    if (!state) {
        return;
    }
    switch (state->settingsSelectedIndex) {
        case M12_SETTINGS_ROW_LANGUAGE:
            state->languagePopupSelectedIndex = m12_cycle_index(
                m12_language_popup_index(state), delta,
                M12_UI_LANGUAGE_COUNT);
            state->settings.languageIndex = m12_resolved_locale_index(
                state->languagePopupSelectedIndex);
            state->languageExplicit = state->languagePopupSelectedIndex ==
                                      M12_UI_LANGUAGE_AUTO_INDEX ? 0 : 1;
            /* Set the policy before resolving the catalog.  AUTO and an
             * explicit locale have different meanings even though AUTO
             * stores the currently detected concrete index. */
            m12_sync_l10n_language(state);
            {
                int gi;
                for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
                    state->gameOptions[gi].languageIndex = state->settings.languageIndex;
                }
            }
            m12_request_dm1_language_scan(state);
            break;
        case M12_SETTINGS_ROW_GRAPHICS:
                state->settings.graphicsIndex = m12_cycle_presentation_mode(
                    state->settings.graphicsIndex, delta);
            break;
        case M12_SETTINGS_ROW_RENDERER_BACKEND:
            state->settings.rendererBackendIndex = m12_cycle_index(
                state->settings.rendererBackendIndex,
                delta,
                M12_RENDERER_BACKEND_COUNT);
            break;
        case M12_SETTINGS_ROW_WINDOW_MODE:
            state->settings.windowModeIndex = m12_cycle_index(
                state->settings.windowModeIndex,
                delta,
                (int)(sizeof(g_windowModes) / sizeof(g_windowModes[0])));
            break;
        case M12_SETTINGS_ROW_SCALE_MODE:
            state->settings.scaleModeIndex = m12_cycle_index(
                state->settings.scaleModeIndex,
                delta,
                (int)(sizeof(g_scaleModes) / sizeof(g_scaleModes[0])));
            break;
        case M12_SETTINGS_ROW_DISPLAY_ASPECT:
            state->settings.displayAspectMode = m12_cycle_index(
                state->settings.displayAspectMode,
                delta,
                (int)(sizeof(g_displayAspectModes) / sizeof(g_displayAspectModes[0])));
            break;
        case M12_SETTINGS_ROW_INTEGER_SCALING:
            state->settings.integerScaling = m12_cycle_index(
                state->settings.integerScaling,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_SCALING_FILTER:
            state->settings.scalingFilterIndex = m12_cycle_index(
                state->settings.scalingFilterIndex,
                delta,
                (int)(sizeof(g_scalingFilters) / sizeof(g_scalingFilters[0])));
            break;
        case M12_SETTINGS_ROW_VSYNC:
            state->settings.vsyncIndex = m12_cycle_index(
                state->settings.vsyncIndex,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_FPS_OVERLAY:
            state->settings.showFpsOverlay = m12_cycle_index(
                state->settings.showFpsOverlay ? 1 : 0,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_VIEWPORT_STYLE:
            state->settings.viewportStyleIndex = m12_cycle_index(
                state->settings.viewportStyleIndex,
                delta,
                (int)(sizeof(g_viewportStyleLabels) / sizeof(g_viewportStyleLabels[0])));
            break;
        case M12_SETTINGS_ROW_INPUT_MODE:
            state->settings.inputModeIndex = m12_cycle_index(
                state->settings.inputModeIndex,
                delta,
                (int)(sizeof(g_inputModeLabels) / sizeof(g_inputModeLabels[0])));
            break;
        case M12_SETTINGS_ROW_RESERVED_WAS:
            /* v2.9.x: legacy slot kept for enum stability. WASD is
             * unconditional now (see main_loop_m11.c), so the
             * slot neither renders nor mutates any state. */
            break;
        case M12_SETTINGS_ROW_TOUCH_CONTROLS:
            state->settings.touchControlsIndex = m12_cycle_index(
                state->settings.touchControlsIndex,
                delta,
                (int)(sizeof(g_touchControlsLabels) / sizeof(g_touchControlsLabels[0])));
            break;
        case M12_SETTINGS_ROW_MOVEMENT_MODE:
            state->settings.movementModeIndex = m12_cycle_index(
                state->settings.movementModeIndex,
                delta,
                (int)(sizeof(g_movementModeLabels) / sizeof(g_movementModeLabels[0])));
            break;
        case M12_SETTINGS_ROW_SMOOTH_TURN_PAN:
            state->settings.dm1V2SmoothTurnPanEnabled = m12_cycle_index(
                state->settings.dm1V2SmoothTurnPanEnabled ? 1 : 0,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_DATA_DIR: {
            char defaultOriginals[M12_ASSET_DATA_DIR_CAPACITY];
            if (delta < 0) {
                if (FSP_GetDefaultOriginalsDir(defaultOriginals, sizeof(defaultOriginals))) {
                    if (!FSP_DirExists(defaultOriginals)) {
                        (void)FSP_CreateDirectoryRecursive(defaultOriginals);
                    }
                    (void)m12_begin_async_data_dir_scan(state, defaultOriginals, 0);
                }
            } else {
                m12_begin_data_dir_browse(state);
            }
            break;
        }
        case M12_SETTINGS_ROW_DATA_STATUS:
            break;
        case M12_SETTINGS_ROW_DEBUG_OVERLAY:
            state->settings.debugOverlayIndex = m12_cycle_index(
                state->settings.debugOverlayIndex,
                delta,
                (int)(sizeof(g_debugOverlayLabels) / sizeof(g_debugOverlayLabels[0])));
            break;
        case M12_SETTINGS_ROW_DEVELOPER_GATES:
            state->settings.developerGatesIndex = m12_cycle_index(
                state->settings.developerGatesIndex,
                delta,
                (int)(sizeof(g_developerGatesLabels) / sizeof(g_developerGatesLabels[0])));
            break;
        case M12_SETTINGS_ROW_AUDIO_MASTER:
            state->settings.audioMasterVolume = m12_cycle_index(
                state->settings.audioMasterVolume,
                delta * 16,
                129);
            break;
        case M12_SETTINGS_ROW_AUDIO_MUSIC:
            state->settings.audioMusicVolume = m12_cycle_index(
                state->settings.audioMusicVolume,
                delta * 16,
                129);
            break;
        case M12_SETTINGS_ROW_AUDIO_SFX:
            state->settings.audioSfxVolume = m12_cycle_index(
                state->settings.audioSfxVolume,
                delta * 16,
                129);
            break;
        case M12_SETTINGS_ROW_AUDIO_MUTED:
            state->settings.audioMuted = m12_cycle_index(
                state->settings.audioMuted,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_DISPLAY_BRIGHTNESS:
            state->settings.displayBrightness += delta * 10;
            if (state->settings.displayBrightness < 50) state->settings.displayBrightness = 150;
            if (state->settings.displayBrightness > 150) state->settings.displayBrightness = 50;
            break;
        case M12_SETTINGS_ROW_AUDIO_DEVICE:
            {
                SDL_AudioDeviceID* devices;
                int count = 0;
                int index = -1;
                int i;
                if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) {
                    break;
                }
                devices = SDL_GetAudioPlaybackDevices(&count);
                if (!devices || count <= 0) {
                    if (devices) SDL_free(devices);
                    state->settings.audioDeviceName[0] = '\0';
                    break;
                }
                for (i = 0; i < count; ++i) {
                    const char* name = SDL_GetAudioDeviceName(devices[i]);
                    if (name && strcmp(name, state->settings.audioDeviceName) == 0) {
                        index = i;
                        break;
                    }
                }
                index = m12_cycle_index(index + 1, delta, count + 1) - 1;
                if (index < 0) state->settings.audioDeviceName[0] = '\0';
                else {
                    const char* name = SDL_GetAudioDeviceName(devices[index]);
                    snprintf(state->settings.audioDeviceName,
                             sizeof(state->settings.audioDeviceName), "%s", name ? name : "");
                }
                SDL_free(devices);
            }
            break;
        case M12_SETTINGS_ROW_FONT_SCALE:
            state->settings.fontScale = 1 + m12_cycle_index(
                state->settings.fontScale - 1,
                delta,
                3);
            break;
        case M12_SETTINGS_ROW_UNICODE_FONT_PATH:
            m12_begin_unicode_font_browse(state);
            break;
        case M12_SETTINGS_ROW_HIGH_CONTRAST:
            state->settings.highContrast = m12_cycle_index(
                state->settings.highContrast,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_COLORBLIND_MODE:
            state->settings.colorblindMode = m12_cycle_index(
                state->settings.colorblindMode,
                delta,
                (int)(sizeof(g_colorblindModes) / sizeof(g_colorblindModes[0])));
            break;
        case M12_SETTINGS_ROW_AUTO_PAUSE:
            state->settings.autoPause = m12_cycle_index(
                state->settings.autoPause,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_THEME:
            state->settings.themeIndex = m12_cycle_index(
                state->settings.themeIndex,
                delta,
                (int)(sizeof(g_themeLabels) / sizeof(g_themeLabels[0])));
            break;
        case M12_SETTINGS_ROW_BACKGROUND:
            state->settings.bgAnimationPreset = m12_cycle_index(
                state->settings.bgAnimationPreset,
                delta,
                (int)(sizeof(g_bgPresetLabels) / sizeof(g_bgPresetLabels[0])));
            break;
        case M12_SETTINGS_ROW_QUICK_RESUME:
            state->settings.quickResumeEnabled = m12_cycle_index(
                state->settings.quickResumeEnabled,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            if (!state->settings.quickResumeEnabled) {
                state->quickResumeAvailable = 0;
                state->quickResumeLaunchRequested = 0;
            } else {
                m12_probe_quick_resume(state);
            }
            break;
        case M12_SETTINGS_ROW_ARTPACK_PATH:
            m12_begin_artpack_browse(state);
            break;
        case M12_SETTINGS_ROW_RETROACHIEVEMENTS:
            state->settings.retroAchievementsEnabled = m12_cycle_index(
                state->settings.retroAchievementsEnabled,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_RA_HARDCORE:
            state->settings.retroAchievementsHardcore = m12_cycle_index(
                state->settings.retroAchievementsHardcore,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_RA_USERNAME:
        case M12_SETTINGS_ROW_RA_TOKEN:
        case M12_SETTINGS_ROW_RA_ENDPOINT:
            m12_begin_ra_text_edit(state, state->settingsSelectedIndex);
            break;
        case M12_SETTINGS_ROW_SAVE_BROWSER:
            (void)M12_StartupMenu_OpenSaveBrowser(state);
            break;
        case M12_SETTINGS_ROW_SESSION_TIMER:
            state->settings.sessionTimerIndex = m12_cycle_index(
                state->settings.sessionTimerIndex,
                delta,
                5);
            break;
        case M12_SETTINGS_ROW_MINIMAP:
            state->settings.minimapEnabled = m12_cycle_index(
                state->settings.minimapEnabled,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_AUTOMAP:
            state->settings.autoMapEnabled = m12_cycle_index(
                state->settings.autoMapEnabled,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_COMBAT_LOG:
            state->settings.combatLogEnabled = m12_cycle_index(
                state->settings.combatLogEnabled,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_SOUNDTRACK:
            state->settings.soundtrackMode = m12_cycle_index(
                state->settings.soundtrackMode,
                delta,
                (int)(sizeof(g_soundtrackLabels) / sizeof(g_soundtrackLabels[0])));
            break;
        case M12_SETTINGS_ROW_AMBIENT:
            state->settings.ambientEnabled = m12_cycle_index(
                state->settings.ambientEnabled,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            M11_Ambient_SetEnabled(state->settings.ambientEnabled);
            break;
        case M12_SETTINGS_ROW_AMBIENT_VOLUME:
            state->settings.ambientVolume += delta * 10;
            if (state->settings.ambientVolume < 0) state->settings.ambientVolume = 100;
            if (state->settings.ambientVolume > 100) state->settings.ambientVolume = 0;
            M11_Ambient_SetVolume(state->settings.ambientVolume);
            break;
        case M12_SETTINGS_ROW_UI_SCALE:
            if (delta < 0) {
                state->settings.uiScale = state->settings.uiScale <= 100 ? 200 :
                                          state->settings.uiScale <= 150 ? 100 : 150;
            } else {
                state->settings.uiScale = state->settings.uiScale < 150 ? 150 :
                                          state->settings.uiScale < 200 ? 200 : 100;
            }
            break;
        case M12_SETTINGS_ROW_UNICODE_FONT:
            m12_begin_unicode_font_browse(state);
            break;
        case M12_SETTINGS_ROW_ARTPACK:
            m12_begin_artpack_browse(state);
            break;
        case M12_SETTINGS_ROW_CUSTOM_MUSIC_PATH:
            m12_begin_custom_music_dir_browse(state);
            break;
        case M12_SETTINGS_ROW_CUSTOM_DUNGEON_PATH:
        case M12_SETTINGS_ROW_SCREENSHOT_PATH:
            break;
        case M12_SETTINGS_ROW_STREAMER_MODE:
            state->settings.streamerMode = m12_cycle_index(
                state->settings.streamerMode,
                delta,
                (int)(sizeof(g_toggleModes) / sizeof(g_toggleModes[0])));
            break;
        case M12_SETTINGS_ROW_EXPORT:
            m12_export_save_settings_action(state);
            break;
        case M12_SETTINGS_ROW_IMPORT:
            m12_import_save_manifest_json(state);
            break;
        default:
            break;
    }
    m12_save_config(state);
}

static void m12_return_to_main_view(M12_StartupMenuState* state) {
    if (!state) {
        return;
    }
    state->view = M12_MENU_VIEW_MAIN;
    g_nav_level = M12_NAV_MAIN;
}

static void m12_return_from_message_view(M12_StartupMenuState* state) {
    M12_MenuView returnView;
    int returnNav;
    if (!state) {
        return;
    }
    if (state->messageRescanAllGamesOnDismiss) {
        state->rescanAllGamesRequested = 1;
    }
    returnView = state->messageReturnView;
    returnNav = state->messageReturnNavLevel;
    if (!m12_message_return_view_valid(returnView) ||
        (returnView == M12_MENU_VIEW_GAME_OPTIONS && state->activatedIndex < 0)) {
        returnView = M12_MENU_VIEW_MAIN;
        returnNav = (int)M12_NAV_MAIN;
    }
    if (!m12_nav_level_valid(returnNav)) {
        returnNav = (int)M12_NAV_MAIN;
    }
    state->view = returnView;
    g_nav_level = (M12_NavLevel)returnNav;
    m12_clear_message_view(state);
}

/* An Atari ST save needs the Atari ST game and an Amiga save the Amiga one:
 * the two containers differ. Switch editions when that game is installed. */
static void m12_select_csb_edition_for_save(M12_StartupMenuState* state,
                                            int gameSlot, const char* path) {
    int platform = csb_v1_new_adventure_save_platform_pc34(path);
    int architecture = platform == 1 ? M12_ARCH_ATARI_ST
                     : platform == 3 ? M12_ARCH_AMIGA : M12_ARCH_AUTO;
    int version;
    if (architecture == M12_ARCH_AUTO ||
        state->gameOptions[gameSlot].architectureIndex == architecture) {
        return;
    }
    version = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
        &state->assetStatus, "csb", architecture);
    if (version < 0) return;
    state->gameOptions[gameSlot].architectureIndex = architecture;
    state->gameOptions[gameSlot].versionIndex = version;
}

/* Firestaff keeps DM2 games in one folder for each edition
 * (m11_game_view.c m11_dm2_user_save_root()), because the dungeons differ.
 * Choose the edition that the game was saved in. Returns 0 when that edition
 * is not installed; a file from any other folder keeps the chosen edition. */
static int m12_select_dm2_edition_for_save(M12_StartupMenuState* state,
                                           int gameSlot, const char* path) {
    static const struct {
        const char* folder;
        const char* versionId;
    } editions[] = {
        {"pc-en", "pc-en"},         {"pc-fr", "pc-fr"},
        {"pc-jewel", "pc-jewel"},   {"mac-en", "mac-en-retail"},
        {"mac-fr", "mac-en-retail"}, {"amiga-en", "amiga-en"},
        {"fmtowns-ja", "fmtowns-ja"}
    };
    const char* end = path ? path + strlen(path) : NULL;
    const char* start;
    size_t i;
    while (end && end > path && end[-1] != '/' && end[-1] != '\\') --end;
    if (!end || end == path) return 1;
    --end;
    start = end;
    while (start > path && start[-1] != '/' && start[-1] != '\\') --start;
    for (i = 0u; i < sizeof(editions) / sizeof(editions[0]); ++i) {
        const M12_AssetVersionStatus* version;
        int index;
        if (strlen(editions[i].folder) != (size_t)(end - start) ||
            strncmp(editions[i].folder, start, (size_t)(end - start)) != 0) {
            continue;
        }
        index = M12_AssetStatus_FindVersionIndex("dm2", editions[i].versionId);
        version = index < 0 ? NULL : M12_AssetStatus_GetVersion(
            &state->assetStatus, "dm2", (size_t)index);
        if (!version || !version->matched) return 0;
        state->gameOptions[gameSlot].architectureIndex =
            M12_AssetStatus_GetVersionArchitecture("dm2", (size_t)index);
        state->gameOptions[gameSlot].versionIndex = index;
        return 1;
    }
    return 1;
}

static void m12_save_browser_request_launch(M12_StartupMenuState* state) {
    const M12_SaveBrowserEntry* entry;
    int gameSlot;
    int entryIndex;
    int pmode;

    if (!state) {
        return;
    }
    entry = M12_SaveBrowser_GetSelected(&state->saveBrowser);
    if (!entry || !entry->valid) {
        return;
    }
    gameSlot = m12_game_slot_from_id(entry->gameId);
    entryIndex = m12_entry_index_for_game_id(state, entry->gameId);
    if (gameSlot < 0 || gameSlot >= M12_CONFIG_GAME_COUNT || entryIndex < 0) {
        return;
    }
    if (m12_retry_dm1_language_scan(state, entryIndex, 0)) return;
    if (!state->entries[entryIndex].available) {
        m12_show_missing_game_data_popup(state, entry->gameId);
        return;
    }
    pmode = m12_clamp_index(state->gameOptions[gameSlot].presentationModeIndex,
                            M12_PRESENTATION_MODE_COUNT);
    state->activatedIndex = entryIndex;
    if (strcmp(entry->gameId, "csb") == 0)
        m12_select_csb_edition_for_save(state, gameSlot, entry->fullPath);
    if (strcmp(entry->gameId, "dm2") == 0 &&
        !m12_select_dm2_edition_for_save(state, gameSlot, entry->fullPath)) {
        m12_show_missing_game_data_popup(state, entry->gameId);
        return;
    }
    m12_normalize_game_version_index(state, gameSlot, 0);
    m12_enforce_mode_constraints(&state->gameOptions[gameSlot], pmode);
    snprintf(state->quickResumeGameId, sizeof(state->quickResumeGameId),
             "%s", entry->gameId);
    snprintf(state->quickResumeSavePath, sizeof(state->quickResumeSavePath),
             "%s", entry->fullPath);
    state->quickResumeAvailable = 1;
    state->quickResumeLaunchRequested = 1;
    state->launchRequested = 1;
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_tr(state, "LOADING SAVE"),
                             entry->filename,
                             m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
}

/* CSB Utility Disk "Make New Adventure" (CEDTINCI.C F7090): write the prison
 * party into the main dungeon from the user's own MINI.DAT and resume it. */
static void m12_save_browser_commit_csb_new_adventure(
    M12_StartupMenuState* state) {
    char source[sizeof(state->csbImportDm1ConfirmPath)];
    char destination[1024];
    const char* problem;
    int gameSlot = m12_game_slot_from_id("csb");
    int entryIndex = m12_entry_index_for_game_id(state, "csb");
    const char* language;
    CSB_V1_NewAdventureResult result;

    snprintf(source, sizeof(source), "%s", state->csbImportDm1ConfirmPath);
    state->csbImportDm1ConfirmActive = 0;
    state->csbNewAdventureConfirmActive = 0;
    state->csbImportDm1ConfirmPath[0] = '\0';
    state->csbImportDm1ConfirmFilename[0] = '\0';
    if (gameSlot < 0 || gameSlot >= M12_CONFIG_GAME_COUNT || entryIndex < 0 ||
        !state->entries[entryIndex].available) {
        m12_show_missing_game_data_popup(state, "csb");
        return;
    }
    language = g_languages[m12_clamp_index(
        state->gameOptions[gameSlot].languageIndex, M12_UI_LANGUAGE_COUNT)];
    result = csb_v1_new_adventure_destination_pc34(
                 source, destination, sizeof(destination)) &&
             strlen(destination) < sizeof(state->quickResumeSavePath)
        ? csb_v1_new_adventure_create_file_pc34(
              M12_AssetStatus_GetDataDir(&state->assetStatus), source,
              destination, strcmp(language, "FR") == 0 ? 1
                         : strcmp(language, "DE") == 0 ? 2 : 0,
              (uint32_t)time(NULL))
        : CSB_V1_NEW_ADVENTURE_ERR_WRITE;
    if (result != CSB_V1_NEW_ADVENTURE_OK) {
        problem = result == CSB_V1_NEW_ADVENTURE_ERR_NO_MINI
            ? m12_tr(state, "MINI.DAT FROM THE UTILITY DISK REQUIRED")
            : m12_tr(state, "THE SAVE COULD NOT BE CONVERTED");
        m12_enter_message_view(state);
        m12_set_buffered_message(state,
                                 m12_tr(state, "MAIN ADVENTURE NOT STARTED"),
                                 problem,
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        return;
    }
    state->activatedIndex = entryIndex;
    m12_select_csb_edition_for_save(state, gameSlot, destination);
    m12_normalize_game_version_index(state, gameSlot, 0);
    m12_enforce_mode_constraints(
        &state->gameOptions[gameSlot],
        m12_clamp_index(state->gameOptions[gameSlot].presentationModeIndex,
                        M12_PRESENTATION_MODE_COUNT));
    snprintf(state->quickResumeGameId, sizeof(state->quickResumeGameId),
             "%s", "csb");
    snprintf(state->quickResumeSavePath, sizeof(state->quickResumeSavePath),
             "%s", destination);
    state->quickResumeAvailable = 1;
    state->quickResumeLaunchRequested = 1;
    state->launchRequested = 1;
    m12_enter_message_view(state);
    m12_set_buffered_message(state, m12_tr(state, "LOADING SAVE"),
                             "firestaff-csb-adventure.sav",
                             m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
}

static void m12_save_browser_commit_csb_import(M12_StartupMenuState* state) {
    int csbGameSlot;
    int csbEntryIndex;
    int pmode;

    if (!state) {
        return;
    }
    if (!state->csbImportDm1ConfirmActive ||
        state->csbImportDm1ConfirmPath[0] == '\0') {
        return;
    }
    if (state->csbNewAdventureConfirmActive) {
        m12_save_browser_commit_csb_new_adventure(state);
        return;
    }
    csbGameSlot = m12_game_slot_from_id("csb");
    csbEntryIndex = m12_entry_index_for_game_id(state, "csb");
    if (csbGameSlot < 0 || csbGameSlot >= M12_CONFIG_GAME_COUNT ||
        csbEntryIndex < 0 || !state->entries[csbEntryIndex].available) {
        m12_show_missing_game_data_popup(state, "csb");
        return;
    }

    pmode = m12_clamp_index(state->gameOptions[csbGameSlot].presentationModeIndex,
                            M12_PRESENTATION_MODE_COUNT);
    state->activatedIndex = csbEntryIndex;
    m12_normalize_game_version_index(state, csbGameSlot, 0);
    m12_enforce_mode_constraints(&state->gameOptions[csbGameSlot], pmode);
    snprintf(state->csbImportDm1SavePath,
             sizeof(state->csbImportDm1SavePath),
             "%s",
             state->csbImportDm1ConfirmPath);
    state->csbImportDm1LaunchRequested = 1;
    state->csbImportDm1ConfirmActive = 0;
    state->csbNewAdventureConfirmActive = 0;
    state->csbImportDm1ConfirmPath[0] = '\0';
    state->csbImportDm1ConfirmFilename[0] = '\0';
    state->quickResumeLaunchRequested = 0;
    state->launchRequested = 1;
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             m12_tr(state, "IMPORTING PARTY"),
                             state->csbImportDm1SavePath,
                             m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
}

static void m12_save_browser_request_csb_import(M12_StartupMenuState* state) {
    const M12_SaveBrowserEntry* entry;
    int csbEntryIndex;

    if (!state) {
        return;
    }
    entry = M12_SaveBrowser_GetSelected(&state->saveBrowser);
    /* A Dungeon Master save is not offered yet: the importer behind
     * csbImportDm1SavePath cannot read a real one (TODO-csb.md). */
    if (!entry || !entry->valid || !entry->csbNewAdventureReady) {
        (void)M12_SaveBrowser_HandleInput(&state->saveBrowser, 7);
        return;
    }
    csbEntryIndex = m12_entry_index_for_game_id(state, "csb");
    if (csbEntryIndex < 0 || !state->entries[csbEntryIndex].available) {
        m12_show_missing_game_data_popup(state, "csb");
        return;
    }

    snprintf(state->csbImportDm1ConfirmPath,
             sizeof(state->csbImportDm1ConfirmPath),
             "%s",
             entry->fullPath);
    snprintf(state->csbImportDm1ConfirmFilename,
             sizeof(state->csbImportDm1ConfirmFilename),
             "%s",
             entry->filename);
    state->csbImportDm1ConfirmActive = 1;
    state->csbNewAdventureConfirmActive = entry->csbNewAdventureReady;
    state->csbImportDm1LaunchRequested = 0;
    state->csbImportDm1SavePath[0] = '\0';
    state->quickResumeLaunchRequested = 0;
    state->launchRequested = 0;
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             entry->csbNewAdventureReady
                                 ? m12_tr(state, "START THE MAIN ADVENTURE WITH THIS PARTY?")
                                 : m12_tr(state, "IMPORT DM1 PARTY TO CSB?"),
                             entry->filename,
                             entry->csbNewAdventureReady
                                 ? m12_tr(state, "ENTER STARTS / ESC CANCELS")
                                 /* The utility disk sends them there too. */
                                 : m12_tr(state, "ENTER STARTS IN THE PRISON / ESC CANCELS"));
}

const char* M12_StartupMenu_SaveBrowserFooterText(
    const M12_StartupMenuState* state) {
    const M12_SaveBrowserEntry* entry;

    if (!state) {
        return "ESC SETTINGS";
    }
    entry = M12_SaveBrowser_GetSelected(&state->saveBrowser);
    if (!entry || !entry->valid) {
        return m12_tr(state, "ESC SETTINGS");
    }
    if (strcmp(entry->gameId, "dm1") == 0) {
        return m12_tr(state,
                      "ENTER LOAD   SAVE EXPORTS PC34   ESC SETTINGS");
    }
    if (entry->csbNewAdventureReady) {
        return m12_tr(state,
                      "ENTER LOAD   ACTION STARTS MAIN ADVENTURE   ESC SETTINGS");
    }
    return m12_tr(state, "ENTER LOAD   ESC SETTINGS");
}

static void m12_startup_menu_handle_input(M12_StartupMenuState* state,
                                 M12_MenuInput input) {
    int count;
    if (!state) {
        return;
    }
    m12_sanitize_runtime_state(state);
    count = m12_entry_count();
    if (count <= 0) {
        state->shouldExit = 1;
        return;
    }

    if (state->view == M12_MENU_VIEW_MESSAGE) {
        if (state->dataDirPickerActive) {
            if (input == M12_MENU_INPUT_BACK) {
                state->messageReturnView = M12_MENU_VIEW_MAIN;
                state->messageReturnNavLevel = (int)M12_NAV_MAIN;
            }
            return;
        }
        if (state->dataDirScanActive) {
            if (input == M12_MENU_INPUT_BACK ||
                input == M12_MENU_INPUT_ACCEPT ||
                input == M12_MENU_INPUT_ACTION) {
                m12_cancel_data_dir_scan(state);
            }
            return;
        }
        if (state->csbImportDm1ConfirmActive) {
            if (input == M12_MENU_INPUT_ACCEPT ||
                input == M12_MENU_INPUT_ACTION) {
                m12_save_browser_commit_csb_import(state);
            } else if (input == M12_MENU_INPUT_BACK) {
                state->csbImportDm1ConfirmActive = 0;
                state->csbNewAdventureConfirmActive = 0;
                state->csbImportDm1ConfirmPath[0] = '\0';
                state->csbImportDm1ConfirmFilename[0] = '\0';
                state->csbImportDm1LaunchRequested = 0;
                state->csbImportDm1SavePath[0] = '\0';
                m12_return_from_message_view(state);
            }
            return;
        }
        if (input == M12_MENU_INPUT_BACK ||
            input == M12_MENU_INPUT_ACCEPT ||
            input == M12_MENU_INPUT_ACTION) {
            state->launchRequested = 0;
            state->quickResumeLaunchRequested = 0;
            state->csbImportDm1LaunchRequested = 0;
            m12_return_from_message_view(state);
        }
        return;
    }

    if (state->view == M12_MENU_VIEW_GAME_OPTIONS) {
        const M12_MenuEntry* cardEntry = M12_StartupMenu_GetEntry(state,
                                                                    state->activatedIndex);
        int gi = cardEntry && cardEntry->kind == M12_MENU_ENTRY_GAME
            ? m12_game_slot_from_id(cardEntry->gameId)
            : -1;
        if (gi < 0) {
            m12_return_to_main_view(state);
            return;
        }
        /* First two screens are card selectors.  They deliberately precede
         * the detailed options view so a user cannot accidentally launch a
         * game through AUTO or a platform whose real media is absent. */
        if (state->gameCardFlowStage == 0 || state->gameCardFlowStage == 1) {
            if (input == M12_MENU_INPUT_BACK) {
                if (state->gameCardFlowStage == 1) {
                    state->gameCardFlowStage = 0;
                    {
                        int platforms[M12_ARCH_COUNT];
                        int count = M12_StartupMenu_GetPlatformCardArchitectures(
                            cardEntry->gameId, platforms);
                        int architecture =
                            state->gameOptions[gi].architectureIndex;
                        int i;
                        state->gameCardSelected = 0;
                        for (i = 0; i < count; ++i) {
                            if (platforms[i] == architecture) {
                                state->gameCardSelected = i;
                                break;
                            }
                        }
                    }
                } else {
                    m12_return_to_main_view(state);
                }
                return;
            }
            if (input == M12_MENU_INPUT_UP || input == M12_MENU_INPUT_LEFT ||
                input == M12_MENU_INPUT_TURN_LEFT) {
                int count = state->gameCardFlowStage == 0
                    ? M12_StartupMenu_GetPlatformCardArchitectures(
                          cardEntry->gameId, NULL)
                    : 3;
                if (count > 0) state->gameCardSelected =
                    m12_cycle_index(state->gameCardSelected, -1, count);
                return;
            }
            if (input == M12_MENU_INPUT_DOWN || input == M12_MENU_INPUT_RIGHT ||
                input == M12_MENU_INPUT_TURN_RIGHT) {
                int count = state->gameCardFlowStage == 0
                    ? M12_StartupMenu_GetPlatformCardArchitectures(
                          cardEntry->gameId, NULL)
                    : 3;
                if (count > 0) state->gameCardSelected =
                    m12_cycle_index(state->gameCardSelected, 1, count);
                return;
            }
            if (input == M12_MENU_INPUT_ACCEPT || input == M12_MENU_INPUT_ACTION) {
                if (m12_retry_dm1_language_scan(state,state->activatedIndex,1)) return;
                if (state->gameCardFlowStage == 0) {
                    int platforms[M12_ARCH_COUNT];
                    int count = M12_StartupMenu_GetPlatformCardArchitectures(
                        cardEntry->gameId, platforms);
                    int index = state->gameCardSelected;
                    int version;
                    const M12_AssetVersionStatus* selectedVersion;
                    if (count <= 0) {
                        m12_show_missing_game_data_popup(state, cardEntry->gameId);
                        return;
                    }
                    /* A platform card may be listed because the catalog
                     * supports it even when its scanner row has only a
                     * subset of the required original files.  Do not let a
                     * partial hash match advance to the presentation cards:
                     * the selected game must have a complete, launchable
                     * original-media set first. */
                    if (!M12_AssetStatus_GameAvailable(&state->assetStatus,
                                                        cardEntry->gameId)) {
                        m12_show_missing_game_data_popup(state, cardEntry->gameId);
                        return;
                    }
                    index = m12_clamp_index(index, count);
                    /* A platform card selects an architecture, not an
                     * arbitrary edition within that architecture.  Preserve
                     * an already authenticated release when it belongs to
                     * the clicked card.  This matters for CSB FM Towns:
                     * F31E and F31J share one platform card, while an
                     * explicit --csb-fmtowns-ja request must retain F31J
                     * through game -> platform -> presentation navigation.
                     * Falling back to the first match is correct only when
                     * no valid current edition is bound to that platform. */
                    selectedVersion = M12_AssetStatus_GetVersion(
                        &state->assetStatus, cardEntry->gameId,
                        (size_t)state->gameOptions[gi].versionIndex);
                    if (selectedVersion && selectedVersion->matched &&
                        m12_version_architecture_launchable(
                            cardEntry->gameId,
                            (size_t)state->gameOptions[gi].versionIndex) &&
                        M12_AssetStatus_GetVersionArchitecture(
                            cardEntry->gameId,
                            (size_t)state->gameOptions[gi].versionIndex) ==
                            platforms[index]) {
                        version = state->gameOptions[gi].versionIndex;
                    } else {
                        version = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                            &state->assetStatus, cardEntry->gameId,
                            platforms[index]);
                    }
                    if (version < 0) {
                        m12_show_missing_game_data_popup(state, cardEntry->gameId);
                        return;
                    }
                    state->gameOptions[gi].architectureIndex = platforms[index];
                    state->gameOptions[gi].versionIndex = version;
                    if (gi == 2) m12_probe_quick_resume(state);
                    /* Selecting a data card is not consent to launch. Keep
                     * an explicit CLI --save only for its requested game;
                     * ordinary discovered saves never set this request. */
                    state->launchRequested = 0;
                    state->quickResumeLaunchRequested =
                        state->quickResumeLaunchRequested &&
                        state->quickResumeGameId[0] != '\0' &&
                        cardEntry->gameId &&
                        strcmp(state->quickResumeGameId,
                               cardEntry->gameId) == 0;
                    state->gameCardFlowStage = 1;
                    state->gameCardSelected = 0;
                    return;
                }
                if (state->gameCardSelected == 2) {
                    state->gameCardFlowStage = 2;
                    state->gameOptSelectedRow = M12_GAME_OPT_ROW_ARCHITECTURE;
                    return;
                }
                state->gameOptions[gi].presentationModeIndex =
                    state->gameCardSelected == 0 ? M12_PRESENTATION_V1_ORIGINAL
                                                 : M12_PRESENTATION_V21_UPSCALED;
                state->settings.graphicsIndex = state->gameOptions[gi].presentationModeIndex;
                m12_apply_presentation_card_preset(
                    state, state->gameOptions[gi].presentationModeIndex);
                m12_save_config(state);
                /* Reuse the one canonical launch/gate implementation below. */
                state->gameCardFlowStage = 2;
                state->gameOptSelectedRow = M12_GAME_OPT_ROW_COUNT;
                M12_StartupMenu_HandleInput(state, M12_MENU_INPUT_ACCEPT);
                return;
            }
            return;
        }
        int pmode = state->gameOptions[gi].presentationModeIndex;
        if (pmode < 0) pmode = 0;
        if (pmode >= M12_PRESENTATION_MODE_COUNT) pmode = M12_PRESENTATION_MODE_COUNT - 1;
        /* Helper: determine navigable row count. In V1 mode, ASPECT and
         * RESOLUTION rows are hidden, so skip them during navigation. */
        int totalRows = M12_GAME_OPT_ROW_COUNT + 1; /* +1 for launch */
        switch (input) {
            case M12_MENU_INPUT_UP: {
                int next = m12_cycle_index(
                    state->gameOptSelectedRow, -1, totalRows);
                /* Skip hidden rows in V1 mode */
                if (pmode == M12_PRESENTATION_V1_ORIGINAL) {
                    while (next < M12_GAME_OPT_ROW_COUNT &&
                           M12_GameOptions_RowLockedByMode(next, pmode)) {
                        next = m12_cycle_index(next, -1, totalRows);
                    }
                }
                state->gameOptSelectedRow = next;
                break;
            }
            case M12_MENU_INPUT_DOWN: {
                int next = m12_cycle_index(
                    state->gameOptSelectedRow, 1, totalRows);
                /* Skip hidden rows in V1 mode */
                if (pmode == M12_PRESENTATION_V1_ORIGINAL) {
                    while (next < M12_GAME_OPT_ROW_COUNT &&
                           M12_GameOptions_RowLockedByMode(next, pmode)) {
                        next = m12_cycle_index(next, 1, totalRows);
                    }
                }
                state->gameOptSelectedRow = next;
                break;
            }
            case M12_MENU_INPUT_LEFT:
                if (state->gameOptSelectedRow < M12_GAME_OPT_ROW_COUNT) {
                    if (state->gameOptSelectedRow == M12_GAME_OPT_ROW_VERSION) {
                        m12_select_game_version(state, gi,
                                                m12_cycle_game_version_index(
                                                    state, gi,
                                                    state->gameOptions[gi].versionIndex,
                                                    -1));
                    } else if (state->gameOptSelectedRow == M12_GAME_OPT_ROW_ARCHITECTURE) {
                        m12_cycle_game_architecture(
                            state, gi,
                            state->gameOptions[gi].architectureIndex, -1);
                    } else {
                        m12_cycle_game_opt_with_mode(&state->gameOptions[gi],
                                           state->gameOptSelectedRow, -1, pmode, gi);
                        if (gi==0 && state->gameOptSelectedRow==M12_GAME_OPT_ROW_LANGUAGE)
                            m12_request_dm1_language_scan(state);
                    }
                    /* Re-read pmode after potential presentation change */
                    pmode = state->gameOptions[gi].presentationModeIndex;
                    if (pmode < 0) pmode = 0;
                    if (pmode >= M12_PRESENTATION_MODE_COUNT) pmode = M12_PRESENTATION_MODE_COUNT - 1;
                    state->settings.graphicsIndex = pmode;
                    m12_enforce_mode_constraints(&state->gameOptions[gi], pmode);
                    m12_save_config(state);
                }
                break;
            case M12_MENU_INPUT_RIGHT:
                if (state->gameOptSelectedRow < M12_GAME_OPT_ROW_COUNT) {
                    if (state->gameOptSelectedRow == M12_GAME_OPT_ROW_VERSION) {
                        m12_select_game_version(state, gi,
                                                m12_cycle_game_version_index(
                                                    state, gi,
                                                    state->gameOptions[gi].versionIndex,
                                                    1));
                    } else if (state->gameOptSelectedRow == M12_GAME_OPT_ROW_ARCHITECTURE) {
                        m12_cycle_game_architecture(
                            state, gi,
                            state->gameOptions[gi].architectureIndex, 1);
                    } else {
                        m12_cycle_game_opt_with_mode(&state->gameOptions[gi],
                                           state->gameOptSelectedRow, 1, pmode, gi);
                        if (gi==0 && state->gameOptSelectedRow==M12_GAME_OPT_ROW_LANGUAGE)
                            m12_request_dm1_language_scan(state);
                    }
                    /* Re-read pmode after potential presentation change */
                    pmode = state->gameOptions[gi].presentationModeIndex;
                    if (pmode < 0) pmode = 0;
                    if (pmode >= M12_PRESENTATION_MODE_COUNT) pmode = M12_PRESENTATION_MODE_COUNT - 1;
                    state->settings.graphicsIndex = pmode;
                    m12_enforce_mode_constraints(&state->gameOptions[gi], pmode);
                    m12_save_config(state);
                }
                break;
            case M12_MENU_INPUT_ACCEPT:
            case M12_MENU_INPUT_ACTION:
                if (state->gameOptSelectedRow >= M12_GAME_OPT_ROW_COUNT) {
                    if (m12_retry_dm1_language_scan(state,state->activatedIndex,1)) return;
                    const M12_MenuEntry* launchEntry = M12_StartupMenu_GetEntry(state, state->activatedIndex);
                    M12_StartupLaunchGate launchGate;
                    const M12_AssetVersionStatus* theronVersion = NULL;
                    int hasLaunchGate = M12_StartupMenu_GetLaunchGate(
                        state,
                        state->activatedIndex,
                        &launchGate);
                    /* Theron's launch contract needs a second, direct-media
                     * admission step after the ordinary hash scan.  Keep it
                     * on the explicit Launch action: this preserves the
                     * normal multi-game menu inventory while binding only the
                     * selected CUE/BIN/ISO to its verified Track 02 hash. */
                    if (launchEntry && launchEntry->gameId &&
                        strcmp(launchEntry->gameId, "theron") == 0) {
                        int theronVersionIndex =
                            state->gameOptions[gi].versionIndex;
                        const char* mediaPath = NULL;
                        theronVersion = m12_selected_version_status(state, gi);
                        if (!theronVersion || !theronVersion->matched) {
                            int matchedVersion =
                                M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                                    &state->assetStatus,
                                    launchEntry->gameId,
                                    state->gameOptions[gi].architectureIndex);
                            if (matchedVersion < 0 && hasLaunchGate) {
                                matchedVersion = launchGate.autoSelectedVersionIndex;
                            }
                            if (matchedVersion >= 0) {
                                const M12_AssetVersionStatus* candidate =
                                    M12_AssetStatus_GetVersion(
                                        &state->assetStatus,
                                        launchEntry->gameId,
                                        (size_t)matchedVersion);
                                if (candidate && candidate->matched) {
                                    state->gameOptions[gi].versionIndex = matchedVersion;
                                    theronVersionIndex = matchedVersion;
                                    theronVersion = candidate;
                                }
                            }
                        }
                        if (theronVersion && theronVersion->matched &&
                            theronVersionIndex >= 0) {
                            mediaPath =
                                M12_AssetStatus_GetTheronLaunchMediaPathForVersion(
                                    &state->assetStatus,
                                    (size_t)theronVersionIndex);
                        }
                        /* A verified Track 02 inside an archive is already
                         * an in-memory launch source.  Its companion .ccd
                         * descriptor names the disc layout, not the Track 02
                         * bytes.  Re-scanning that descriptor here replaced
                         * the selected IMG slice with the .ccd path while
                         * retaining the IMG hash, causing the native loader
                         * to reject its own valid ZIP selection.  Direct
                         * CUE/BIN/ISO media still needs the campaign scan. */
                        if (theronVersion && theronVersion->matched &&
                            mediaPath && mediaPath[0] &&
                            strstr(theronVersion->matchedPath, "::") == NULL) {
                            (void)M12_StartupMenu_ScanTheronCampaignMedia(
                                state,
                                mediaPath,
                                theronVersion->matchedMd5,
                                NULL);
                            hasLaunchGate = M12_StartupMenu_GetLaunchGate(
                                state,
                                state->activatedIndex,
                                &launchGate);
                        }
                    }
                    /* GetLaunchGate may have admitted a matched edition for
                     * the explicitly selected architecture while the saved
                     * version row still names a different architecture. Keep
                     * the visible option and the launch intent on that same
                     * verified edition at the final menu boundary. */
                    if (hasLaunchGate &&
                        launchGate.autoSelectedVersionIndex >= 0 &&
                        state->gameOptions[gi].versionIndex !=
                            launchGate.autoSelectedVersionIndex) {
                        state->gameOptions[gi].versionIndex =
                            launchGate.autoSelectedVersionIndex;
                        m12_save_config(state);
                    }
                    /* Launch row. GetLaunchGate resolves unavailable V2.2
                     * requests to the supported V2.1 renderer so optional
                     * modern artwork cannot block otherwise valid game data. */
                    /* Missing source data is the first-order failure. Report
                     * the actionable Nexus ISO/BIN/CUE recovery path before
                     * renderer or Saturn-capture readiness; otherwise a
                     * missing disc is misreported as a presentation defect. */
                    if (hasLaunchGate && !launchGate.dataReady &&
                               launchEntry && launchEntry->gameId) {
                        m12_show_missing_game_data_popup(state, launchEntry->gameId);
                    } else if (hasLaunchGate && !launchGate.presentationReady) {
                        state->launchRequested = 0;
                        state->quickResumeLaunchRequested = 0;
                        m12_enter_message_view(state);
                        state->messageLine1 = launchGate.blockedLabel;
                        state->messageLine2 = launchGate.blockedDetail;
                        state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
                    } else if (hasLaunchGate && !launchGate.rendererReady) {
                        state->launchRequested = 0;
                        state->quickResumeLaunchRequested = 0;
                        m12_enter_message_view(state);
                        state->messageLine1 = launchGate.blockedLabel;
                        state->messageLine2 = launchGate.blockedDetail;
                        state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
                    } else if (hasLaunchGate && !launchGate.boot.versionReady) {
                        if (launchGate.autoSelectedVersionIndex < 0) {
                            state->launchRequested = 0;
                            state->quickResumeLaunchRequested = 0;
                            m12_enter_message_view(state);
                            state->messageLine1 = launchGate.blockedLabel;
                            state->messageLine2 = launchGate.blockedDetail;
                            state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
                        } else {
                            state->gameOptions[gi].versionIndex =
                                launchGate.autoSelectedVersionIndex;
                            if (launchGate.canLaunch) {
                                state->launchRequested = 1;
                                state->quickResumeLaunchRequested =
                                    state->quickResumeLaunchRequested &&
                                    launchEntry && launchEntry->gameId &&
                                    state->quickResumeGameId[0] != '\0' &&
                                    strcmp(state->quickResumeGameId,
                                           launchEntry->gameId) == 0;
                            } else {
                                state->launchRequested = 0;
                                state->quickResumeLaunchRequested = 0;
                                m12_enter_message_view(state);
                                state->messageLine1 = launchGate.blockedLabel;
                                state->messageLine2 = launchGate.blockedDetail;
                                state->messageLine3 =
                                    m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
                            }
                        }
                    } else if (hasLaunchGate && !launchGate.canLaunch) {
                        state->launchRequested = 0;
                        state->quickResumeLaunchRequested = 0;
                        m12_enter_message_view(state);
                        state->messageLine1 = launchGate.blockedLabel;
                        state->messageLine2 = launchGate.blockedDetail;
                        state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
                    } else {
                        state->launchRequested = 1;
                        state->quickResumeLaunchRequested =
                            state->quickResumeLaunchRequested &&
                            launchEntry && launchEntry->gameId &&
                            state->quickResumeGameId[0] != '\0' &&
                            strcmp(state->quickResumeGameId,
                                   launchEntry->gameId) == 0;
                        m12_enter_message_view(state);
                        state->messageLine1 = m12_text(state, M12_TEXT_READY_TO_LAUNCH);
                        state->messageLine2 = (state->activatedIndex >= 0 &&
                                               state->activatedIndex < m12_entry_count())
                                                  ? state->entries[state->activatedIndex].title
                                                  : "";
                        state->messageLine3 = m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU);
                        if (launchEntry && launchEntry->gameId) {
                            m12_clear_dm2_source_status(state,
                                                        launchEntry->gameId);
                        }
                    }
                } else {
                    if (state->gameOptSelectedRow == M12_GAME_OPT_ROW_VERSION) {
                        m12_select_game_version(state, gi,
                                                m12_cycle_game_version_index(
                                                    state, gi,
                                                    state->gameOptions[gi].versionIndex,
                                                    1));
                    } else if (state->gameOptSelectedRow == M12_GAME_OPT_ROW_ARCHITECTURE) {
                        m12_cycle_game_architecture(
                            state, gi,
                            state->gameOptions[gi].architectureIndex, 1);
                    } else {
                        m12_cycle_game_opt_with_mode(&state->gameOptions[gi],
                                           state->gameOptSelectedRow, 1, pmode, gi);
                        if (gi==0 && state->gameOptSelectedRow==M12_GAME_OPT_ROW_LANGUAGE)
                            m12_request_dm1_language_scan(state);
                    }
                    /* Re-read pmode after potential presentation change */
                    pmode = state->gameOptions[gi].presentationModeIndex;
                    if (pmode < 0) pmode = 0;
                    if (pmode >= M12_PRESENTATION_MODE_COUNT) pmode = M12_PRESENTATION_MODE_COUNT - 1;
                    state->settings.graphicsIndex = pmode;
                    m12_enforce_mode_constraints(&state->gameOptions[gi], pmode);
                    m12_save_config(state);
                }
                break;
            case M12_MENU_INPUT_BACK:
                state->launchRequested = 0;
                state->quickResumeLaunchRequested = 0;
                m12_return_to_main_view(state);
                break;
            case M12_MENU_INPUT_NONE:
            default:
                break;
        }
        return;
    }

    if (state->view == M12_MENU_VIEW_CHANGELOG) {
        switch (input) {
            case M12_MENU_INPUT_UP:
                M12_Changelog_Scroll(&state->changelog, -1);
                break;
            case M12_MENU_INPUT_DOWN:
                M12_Changelog_Scroll(&state->changelog, 1);
                break;
            case M12_MENU_INPUT_LEFT:
                M12_Changelog_Scroll(&state->changelog, -M12_CHANGELOG_VISIBLE_LINES);
                break;
            case M12_MENU_INPUT_RIGHT:
                M12_Changelog_Scroll(&state->changelog, M12_CHANGELOG_VISIBLE_LINES);
                break;
            case M12_MENU_INPUT_BACK:
                m12_return_to_main_view(state);
                break;
            case M12_MENU_INPUT_NONE:
            default:
                break;
        }
        return;
    }

    if (state->view == M12_MENU_VIEW_MUSEUM) {
        const M12_MuseumCategory* category;
        switch (input) {
            case M12_MENU_INPUT_UP:
                state->museumSelectedIndex = m12_cycle_index(state->museumSelectedIndex,
                                                             -1,
                                                             M12_MUSEUM_CATEGORY_COUNT);
                state->museumPageIndex = 0;
    M12_Changelog_Init(&state->changelog);
                break;
            case M12_MENU_INPUT_DOWN:
                state->museumSelectedIndex = m12_cycle_index(state->museumSelectedIndex,
                                                             1,
                                                             M12_MUSEUM_CATEGORY_COUNT);
                state->museumPageIndex = 0;
    M12_Changelog_Init(&state->changelog);
                break;
            case M12_MENU_INPUT_LEFT:
                category = &g_museumCategories[m12_clamp_index(state->museumSelectedIndex,
                                                               M12_MUSEUM_CATEGORY_COUNT)];
                state->museumPageIndex = m12_cycle_index(state->museumPageIndex,
                                                         -1,
                                                         category->pageCount);
                break;
            case M12_MENU_INPUT_RIGHT:
            case M12_MENU_INPUT_ACCEPT:
            case M12_MENU_INPUT_ACTION:
                category = &g_museumCategories[m12_clamp_index(state->museumSelectedIndex,
                                                               M12_MUSEUM_CATEGORY_COUNT)];
                state->museumPageIndex = m12_cycle_index(state->museumPageIndex,
                                                         1,
                                                         category->pageCount);
                break;
            case M12_MENU_INPUT_BACK:
                m12_return_to_main_view(state);
                break;
            case M12_MENU_INPUT_NONE:
            default:
                break;
        }
        return;
    }

    if (state->view == M12_MENU_VIEW_MANUAL_DOCS) {
        if (input == M12_MENU_INPUT_BACK ||
            input == M12_MENU_INPUT_ACCEPT ||
            input == M12_MENU_INPUT_ACTION) {
            m12_return_to_main_view(state);
        }
        return;
    }

    /* ── Bestiary view (was a stub before v2.7.14) ───────────────── */
    if (state->view == M12_MENU_VIEW_BESTIARY) {
        switch (input) {
            case M12_MENU_INPUT_UP:
                M12_Bestiary_Scroll(&state->bestiary, -1);
                break;
            case M12_MENU_INPUT_DOWN:
                M12_Bestiary_Scroll(&state->bestiary, 1);
                break;
            case M12_MENU_INPUT_LEFT:
                M12_Bestiary_CycleCategory(&state->bestiary, -1);
                break;
            case M12_MENU_INPUT_RIGHT:
                M12_Bestiary_CycleCategory(&state->bestiary, 1);
                break;
            case M12_MENU_INPUT_BACK:
                m12_return_to_main_view(state);
                break;
            case M12_MENU_INPUT_NONE:
            default:
                break;
        }
        return;
    }

    /* ── Item Encyclopedia view (was a stub before v2.7.14) ─────── */
    if (state->view == M12_MENU_VIEW_ITEM_ENCYCLOPEDIA) {
        int total;
        switch (input) {
            case M12_MENU_INPUT_UP: {
                int max;
                total = fs_item_encyclopedia_count();
                max = total > 0 ? total - 1 : 0;
                if (state->itemEncyclopediaSelectedIndex > 0) {
                    state->itemEncyclopediaSelectedIndex--;
                    if (state->itemEncyclopediaSelectedIndex <
                        state->itemEncyclopediaScrollOffset) {
                        state->itemEncyclopediaScrollOffset =
                            state->itemEncyclopediaSelectedIndex;
                    }
                }
                (void)max;
                break;
            }
            case M12_MENU_INPUT_DOWN: {
                int max;
                total = fs_item_encyclopedia_count();
                max = total > 0 ? total - 1 : 0;
                if (state->itemEncyclopediaSelectedIndex < max) {
                    state->itemEncyclopediaSelectedIndex++;
                    /* keep cursor in a 12-line viewport */
                    if (state->itemEncyclopediaSelectedIndex >=
                        state->itemEncyclopediaScrollOffset + 12) {
                        state->itemEncyclopediaScrollOffset =
                            state->itemEncyclopediaSelectedIndex - 11;
                    }
                }
                (void)max;
                break;
            }
            case M12_MENU_INPUT_LEFT:
                if (state->itemEncyclopediaCategory > 0) {
                    state->itemEncyclopediaCategory--;
                    state->itemEncyclopediaSelectedIndex = 0;
                    state->itemEncyclopediaScrollOffset = 0;
                } else {
                    state->itemEncyclopediaCategory = FS_ITEM_CAT_COUNT - 1;
                    state->itemEncyclopediaSelectedIndex = 0;
                    state->itemEncyclopediaScrollOffset = 0;
                }
                break;
            case M12_MENU_INPUT_RIGHT:
                if (state->itemEncyclopediaCategory < FS_ITEM_CAT_COUNT - 1) {
                    state->itemEncyclopediaCategory++;
                    state->itemEncyclopediaSelectedIndex = 0;
                    state->itemEncyclopediaScrollOffset = 0;
                } else {
                    state->itemEncyclopediaCategory = 0;
                    state->itemEncyclopediaSelectedIndex = 0;
                    state->itemEncyclopediaScrollOffset = 0;
                }
                break;
            case M12_MENU_INPUT_BACK:
                m12_return_to_main_view(state);
                break;
            case M12_MENU_INPUT_NONE:
            default:
                break;
        }
        return;
    }

    /* ── Screenshot Gallery view (was a stub before v2.7.14) ────── */
    if (state->view == M12_MENU_VIEW_SCREENSHOT_GALLERY) {
        if (M12_ScreenshotGallery_HandleInput(&state->screenshotGallery, input)) {
            /* The gallery asked us to back out (BACK from grid). */
            m12_return_to_main_view(state);
        }
        return;
    }

    if (state->view == M12_MENU_VIEW_SAVE_BROWSER) {
        switch (input) {
            case M12_MENU_INPUT_UP:
                (void)M12_SaveBrowser_HandleInput(&state->saveBrowser, 1);
                break;
            case M12_MENU_INPUT_DOWN:
                (void)M12_SaveBrowser_HandleInput(&state->saveBrowser, 2);
                break;
            case M12_MENU_INPUT_ACCEPT:
                if (M12_SaveBrowser_HandleInput(&state->saveBrowser, 5)) {
                    m12_save_browser_request_launch(state);
                }
                break;
            case M12_MENU_INPUT_ACTION:
                m12_save_browser_request_csb_import(state);
                break;
            case M12_MENU_INPUT_VALUE_RIGHT:
            case M12_MENU_INPUT_SAVE_GAME:
                m12_export_save_browser_settings_action(state);
                break;
            case M12_MENU_INPUT_BACK:
                if (state->saveBrowserReturnView == M12_MENU_VIEW_MAIN ||
                    state->saveBrowserReturnView == M12_MENU_VIEW_SETTINGS) {
                    state->view = state->saveBrowserReturnView;
                } else {
                    state->view = M12_MENU_VIEW_SETTINGS;
                }
                break;
            case M12_MENU_INPUT_NONE:
            default:
                break;
        }
        return;
    }

    if (state->view == M12_MENU_VIEW_SETTINGS) {
        if (state->textEditActive) {
            switch (input) {
                case M12_MENU_INPUT_ACCEPT:
                    (void)M12_StartupMenu_TextEditCommit(state);
                    return;
                case M12_MENU_INPUT_BACK:
                    (void)M12_StartupMenu_TextEditCancel(state);
                    return;
                case M12_MENU_INPUT_NONE:
                default:
                    return;
            }
        }
        if (state->languagePopupOpen) {
            int count = M12_UI_LANGUAGE_COUNT;
            switch (input) {
                case M12_MENU_INPUT_UP:
                    state->languagePopupSelectedIndex = m12_cycle_index(
                        state->languagePopupSelectedIndex, -2, count);
                    return;
                case M12_MENU_INPUT_DOWN:
                    state->languagePopupSelectedIndex = m12_cycle_index(
                        state->languagePopupSelectedIndex, 2, count);
                    return;
                case M12_MENU_INPUT_LEFT:
                case M12_MENU_INPUT_VALUE_LEFT:
                    state->languagePopupSelectedIndex = m12_cycle_index(
                        state->languagePopupSelectedIndex, -1, count);
                    return;
                case M12_MENU_INPUT_RIGHT:
                case M12_MENU_INPUT_VALUE_RIGHT:
                    state->languagePopupSelectedIndex = m12_cycle_index(
                        state->languagePopupSelectedIndex, 1, count);
                    return;
                case M12_MENU_INPUT_ACCEPT:
                    state->settingsSelectedIndex = M12_SETTINGS_ROW_LANGUAGE;
                    /* Apply the selected language once. Repeatedly cycling
                     * the live setting here reloads a runtime PO catalog
                     * while the input/render state still points at strings
                     * from the previous locale, which made a real EN -> SV
                     * selection crash the macOS frontend. */
                    state->languagePopupSelectedIndex = m12_clamp_index(
                        state->languagePopupSelectedIndex, M12_UI_LANGUAGE_COUNT);
                    state->settings.languageIndex = m12_resolved_locale_index(
                        state->languagePopupSelectedIndex);
                    state->languageExplicit = state->languagePopupSelectedIndex ==
                                              M12_UI_LANGUAGE_AUTO_INDEX ? 0 : 1;
                    /* The flag must be installed before syncing l10n;
                     * otherwise selecting SV from AUTO is immediately
                     * resolved back to the system locale. */
                    m12_sync_l10n_language(state);
                    {
                        int gi;
                        for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
                            state->gameOptions[gi].languageIndex =
                                state->settings.languageIndex;
                        }
                    }
                    state->languagePopupOpen = 0;
                    m12_request_dm1_language_scan(state);
                    return;
                case M12_MENU_INPUT_BACK:
                    state->languagePopupOpen = 0;
                    return;
                case M12_MENU_INPUT_NONE:
                default:
                    break;
            }
        }
        switch (input) {
            case M12_MENU_INPUT_UP:
                state->languagePopupOpen = 0;
                state->settingsSelectedIndex = m12_cycle_visible_settings_row(
                    state,
                    state->settingsSelectedIndex,
                    -1);
                break;
            case M12_MENU_INPUT_DOWN:
                state->languagePopupOpen = 0;
                state->settingsSelectedIndex = m12_cycle_visible_settings_row(
                    state,
                    state->settingsSelectedIndex,
                    1);
                break;
            case M12_MENU_INPUT_LEFT:
                state->languagePopupOpen = 0;
                /* v2.7.15: LEFT cycles the settings tab strip
                 * (CONTROLS/AUDIO/ACCESSIBILITY).  Per-row value
                 * cycling routes through the dedicated
                 * M12_MENU_INPUT_VALUE_LEFT/RIGHT inputs that
                 * the cycle-button hit-test emits. */
                state->settingsTabIndex = m12_cycle_index(
                    state->settingsTabIndex,
                    -1,
                    M12_SETTINGS_TAB_COUNT);
                state->settingsSelectedIndex =
                    m12_first_visible_settings_row_for_tab(state->settingsTabIndex);
                break;
            case M12_MENU_INPUT_RIGHT:
                state->languagePopupOpen = 0;
                state->settingsTabIndex = m12_cycle_index(
                    state->settingsTabIndex,
                    1,
                    M12_SETTINGS_TAB_COUNT);
                state->settingsSelectedIndex =
                    m12_first_visible_settings_row_for_tab(state->settingsTabIndex);
                break;
            case M12_MENU_INPUT_VALUE_LEFT:
                if (state->settingsSelectedIndex == M12_SETTINGS_ROW_LANGUAGE) {
                    state->languagePopupOpen = 1;
                    state->languagePopupSelectedIndex =
                        m12_language_popup_index(state);
                    break;
                }
                m12_cycle_setting(state, -1);
                break;
            case M12_MENU_INPUT_VALUE_RIGHT:
                if (state->settingsSelectedIndex == M12_SETTINGS_ROW_LANGUAGE) {
                    state->languagePopupOpen = 1;
                    state->languagePopupSelectedIndex =
                        m12_language_popup_index(state);
                    break;
                }
                m12_cycle_setting(state, 1);
                break;
            case M12_MENU_INPUT_ACCEPT:
                if (state->settingsSelectedIndex == M12_SETTINGS_ROW_LANGUAGE) {
                    state->languagePopupOpen = 1;
                    state->languagePopupSelectedIndex =
                        m12_language_popup_index(state);
                    break;
                }
                /* Enter on other selected rows cycles their value. */
                m12_cycle_setting(state, 1);
                break;
            case M12_MENU_INPUT_BACK:
                state->languagePopupOpen = 0;
                m12_return_to_main_view(state);
                break;
            case M12_MENU_INPUT_NONE:
            default:
                break;
        }
        return;
    }

    switch (input) {
        case M12_MENU_INPUT_UP:
            state->deferredTheronSelectionPending = 0;
            if (state->quickResumeAvailable) {
                if (state->selectedIndex <= 0) {
                    state->selectedIndex = state->selectedIndex == -1 ? count - 1 : -1;
                } else {
                    state->selectedIndex -= 1;
                }
            } else {
                state->selectedIndex = m12_cycle_index(state->selectedIndex, -1, count);
            }
            break;
        case M12_MENU_INPUT_DOWN:
            state->deferredTheronSelectionPending = 0;
            if (state->quickResumeAvailable) {
                if (state->selectedIndex == -1) {
                    state->selectedIndex = 0;
    /* --game CLI override: pre-select specific game */
                } else if (state->selectedIndex >= count - 1) {
                    state->selectedIndex = -1;
                } else {
                    state->selectedIndex += 1;
                }
            } else {
                state->selectedIndex = m12_cycle_index(state->selectedIndex, 1, count);
            }
            break;
        case M12_MENU_INPUT_ACTION:
            if (!m12_main_action_csb_utility_import(state)) {
                m12_main_resume_or_activate_selected(state);
            }
            break;
        case M12_MENU_INPUT_ACCEPT:
        case M12_MENU_INPUT_RIGHT:
            m12_main_resume_or_activate_selected(state);
            break;
        case M12_MENU_INPUT_MAP_TOGGLE:
            M12_Changelog_Init(&state->changelog);
            state->view = M12_MENU_VIEW_CHANGELOG;
            break;
        case M12_MENU_INPUT_BACK:
            state->deferredTheronSelectionPending = 0;
            state->shouldExit = 1;
            break;
        case M12_MENU_INPUT_LEFT:
            /* ReDMCSB entrance keyboard routing maps Enter/Quit only (COMMAND.C:551-576);
             * left-arrow is not an exit command. Keep top-level LEFT a no-op so the
             * launcher cannot disappear/crash from an unsupported arrow key. */
            break;
        case M12_MENU_INPUT_NONE:
        default:
            break;
    }
}

static const char* m12_menu_input_debug_name(M12_MenuInput input) {
    switch (input) {
        case M12_MENU_INPUT_UP: return "up";
        case M12_MENU_INPUT_DOWN: return "down";
        case M12_MENU_INPUT_LEFT: return "left";
        case M12_MENU_INPUT_RIGHT: return "right";
        case M12_MENU_INPUT_ACCEPT: return "accept";
        case M12_MENU_INPUT_BACK: return "back";
        case M12_MENU_INPUT_ACTION: return "action";
        case M12_MENU_INPUT_VALUE_LEFT: return "value-left";
        case M12_MENU_INPUT_VALUE_RIGHT: return "value-right";
        default: return "other";
    }
}

void M12_StartupMenu_HandleInput(M12_StartupMenuState* state,
                                  M12_MenuInput input) {
    const char* missing;
    int previousView = state ? (int)state->view : -1;
    int previousFlowStage = state ? state->gameCardFlowStage : -1;
    int previousCard = state ? state->gameCardSelected : -1;
    int previousEntry = state ? state->activatedIndex : -1;
    m12_startup_menu_handle_input(state,input);
    if (state && state->debugStartup) {
        const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(
            state, state->activatedIndex);
        fprintf(stderr,
                "firestaff: menu-action input=%s(%d) view=%d->%d flow=%d->%d card=%d->%d entry=%d->%d game=%s available=%d launch=%d\n",
                m12_menu_input_debug_name(input), (int)input,
                previousView, (int)state->view,
                previousFlowStage, state->gameCardFlowStage,
                previousCard, state->gameCardSelected,
                previousEntry, state->activatedIndex,
                entry && entry->gameId ? entry->gameId : "none",
                entry && entry->gameId ? M12_AssetStatus_GameAvailable(
                    &state->assetStatus, entry->gameId) : 0,
                state->launchRequested);
    }
    if (state && state->launchRequested &&
        (missing=m12_missing_dm1_language_file(state,NULL))!=NULL)
        m12_show_missing_game_data_file_popup(state,"dm1",missing);
}

static void m12_put_pixel(unsigned char* framebuffer,
                          int framebufferWidth,
                          int framebufferHeight,
                          int x,
                          int y,
                          unsigned char color) {
    if (!framebuffer) {
        return;
    }
    if (x < 0 || y < 0 || x >= framebufferWidth || y >= framebufferHeight) {
        return;
    }

    framebuffer[(y * framebufferWidth) + x] = m12_presented_color(color);
}

static void m12_fill_rect(unsigned char* framebuffer,
                          int framebufferWidth,
                          int framebufferHeight,
                          int x,
                          int y,
                          int w,
                          int h,
                          unsigned char color) {
    int yy;
    int xx;

    for (yy = 0; yy < h; ++yy) {
        for (xx = 0; xx < w; ++xx) {
            m12_put_pixel(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          x + xx,
                          y + yy,
                          color);
        }
    }
}

static void m12_draw_frame(unsigned char* framebuffer,
                           int framebufferWidth,
                           int framebufferHeight,
                           int x,
                           int y,
                           int w,
                           int h,
                           unsigned char borderColor,
                           unsigned char fillColor) {
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y, w, h, fillColor);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y, w, 1, borderColor);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y + h - 1, w, 1, borderColor);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y, 1, h, borderColor);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + w - 1, y, 1, h, borderColor);
}

static void m12_draw_language_flag(unsigned char* framebuffer,
                                   int framebufferWidth,
                                   int framebufferHeight,
                                   int x,
                                   int y,
                                   int languageIndex) {
    int idx = m12_clamp_index(languageIndex,
                              M12_UI_LANGUAGE_COUNT);
    m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight,
                   x, y, 18, 12, M12_COLOR_WHITE, M12_COLOR_BLACK);
    switch (idx) {
        case 1: /* Sweden */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 10, M12_COLOR_LIGHT_BLUE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 6, y + 1, 2, 10, M12_COLOR_YELLOW);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 4, 16, 2, M12_COLOR_YELLOW);
            break;
        case 2: /* France */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 5, 10, M12_COLOR_LIGHT_BLUE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 6, y + 1, 6, 10, M12_COLOR_WHITE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 12, y + 1, 5, 10, M12_COLOR_LIGHT_RED);
            break;
        case 3: /* Germany */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 3, M12_COLOR_BLACK);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 4, 16, 3, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 7, 16, 4, M12_COLOR_YELLOW);
            break;
        case 4: /* Japan */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 6, y + 3, 6, 6, M12_COLOR_LIGHT_RED);
            break;
        case 5: /* China */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 10, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 3, y + 3, 3, 3, M12_COLOR_YELLOW);
            break;
        case 6: /* Czechia */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 6, 16, 5, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 5, 10, M12_COLOR_LIGHT_BLUE);
            break;
        case 7: /* Denmark */
        case 14: /* Norway */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 10, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 6, y + 1, 2, 10, M12_COLOR_WHITE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 5, 16, 2, M12_COLOR_WHITE);
            if (idx == 14) {
                m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                              x + 7, y + 1, 1, 10, M12_COLOR_LIGHT_BLUE);
                m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                              x + 1, y + 6, 16, 1, M12_COLOR_LIGHT_BLUE);
            }
            break;
        case 8: /* Spain */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 10, M12_COLOR_YELLOW);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 2, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 9, 16, 2, M12_COLOR_LIGHT_RED);
            break;
        case 9: /* Finland */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 6, y + 1, 2, 10, M12_COLOR_LIGHT_BLUE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 5, 16, 2, M12_COLOR_LIGHT_BLUE);
            break;
        case 10: /* Hungary */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 3, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 8, 16, 3, M12_COLOR_GREEN);
            break;
        case 11: /* Italy */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 5, 10, M12_COLOR_GREEN);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 12, y + 1, 5, 10, M12_COLOR_LIGHT_RED);
            break;
        case 12: /* Korea */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 6, y + 3, 6, 3, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 6, y + 6, 6, 3, M12_COLOR_LIGHT_BLUE);
            break;
        case 13: /* Netherlands */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 3, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 8, 16, 3, M12_COLOR_LIGHT_BLUE);
            break;
        case 15: /* Poland */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 6, 16, 5, M12_COLOR_LIGHT_RED);
            break;
        case 16: /* Portugal */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 10, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 6, 10, M12_COLOR_GREEN);
            break;
        case 17: /* Russia */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 4, 16, 3, M12_COLOR_LIGHT_BLUE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 7, 16, 4, M12_COLOR_LIGHT_RED);
            break;
        case 18: /* Turkey */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 10, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 7, y + 4, 4, 4, M12_COLOR_WHITE);
            break;
        case 19: /* Indonesia */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 5, M12_COLOR_LIGHT_RED);
            break;
        case 0:
        default: /* UK-ish English marker, bounded and recognisable */
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 1, 16, 10, M12_COLOR_LIGHT_BLUE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 5, 16, 2, M12_COLOR_WHITE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 8, y + 1, 2, 10, M12_COLOR_WHITE);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 1, y + 5, 16, 1, M12_COLOR_LIGHT_RED);
            m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                          x + 8, y + 1, 1, 10, M12_COLOR_LIGHT_RED);
            break;
    }
}

static const unsigned char* m12_find_glyph(char ch) {
    size_t i;
    if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - 'a' + 'A');
    }
    for (i = 0; i < sizeof(g_font) / sizeof(g_font[0]); ++i) {
        if (g_font[i].ch == ch) {
            return g_font[i].rows;
        }
    }
    return g_font[0].rows;
}

static int m12_glyph_visible_width(const unsigned char* glyph) {
    int right = -1;
    int row;
    int col;
    if (!glyph) {
        return 0;
    }
    for (row = 0; row < 7; ++row) {
        for (col = 4; col >= 0; --col) {
            if (((glyph[row] >> (4 - col)) & 1U) != 0U) {
                if (col > right) {
                    right = col;
                }
                break;
            }
        }
    }
    return right + 1;
}

static unsigned int m12_utf8_next_codepoint(const char** p) {
    const unsigned char* s;
    unsigned int cp;
    if (!p || !*p || **p == '\0') {
        return 0U;
    }
    s = (const unsigned char*)*p;
    if (s[0] < 0x80U) {
        *p += 1;
        return (unsigned int)s[0];
    }
    if ((s[0] & 0xE0U) == 0xC0U && (s[1] & 0xC0U) == 0x80U) {
        cp = ((unsigned int)(s[0] & 0x1FU) << 6) | (unsigned int)(s[1] & 0x3FU);
        *p += 2;
        return cp;
    }
    if ((s[0] & 0xF0U) == 0xE0U &&
        (s[1] & 0xC0U) == 0x80U &&
        (s[2] & 0xC0U) == 0x80U) {
        cp = ((unsigned int)(s[0] & 0x0FU) << 12) |
             ((unsigned int)(s[1] & 0x3FU) << 6) |
             (unsigned int)(s[2] & 0x3FU);
        *p += 3;
        return cp;
    }
    if ((s[0] & 0xF8U) == 0xF0U &&
        (s[1] & 0xC0U) == 0x80U &&
        (s[2] & 0xC0U) == 0x80U &&
        (s[3] & 0xC0U) == 0x80U) {
        cp = ((unsigned int)(s[0] & 0x07U) << 18) |
             ((unsigned int)(s[1] & 0x3FU) << 12) |
             ((unsigned int)(s[2] & 0x3FU) << 6) |
             (unsigned int)(s[3] & 0x3FU);
        *p += 4;
        return cp;
    }
    *p += 1;
    return '?';
}

static int m12_unicode_advance(unsigned int cp, int scale) {
    const M12_UnicodeGlyph* glyph = M12_FindUnicodeGlyph(cp);
    int width = glyph ? (int)glyph->width : 8;
    return (width + 1) * scale;
}

static int m12_measure_text(const char* text,
                            int scale,
                            int tracking) {
    int width = 0;
    const char* p;
    if (!text || scale <= 0) {
        return 0;
    }
    p = text;
    while (*p != '\0') {
        unsigned int cp = m12_utf8_next_codepoint(&p);
        int advance;
        if (cp < 0x80U) {
            const unsigned char* glyph = m12_find_glyph((char)cp);
            int glyphWidth = m12_glyph_visible_width(glyph);
            advance = (glyphWidth > 0 ? glyphWidth + 1 : 3) * scale;
        } else {
            advance = m12_unicode_advance(cp, scale);
        }
        width += advance + tracking;
    }
    if (width > 0) {
        width -= tracking;
    }
    return width;
}

static void m12_draw_unicode_fallback(unsigned char* framebuffer,
                                      int framebufferWidth,
                                      int framebufferHeight,
                                      int x,
                                      int y,
                                      int scale,
                                      unsigned char color) {
    int w = 8 * scale;
    int h = 10 * scale;
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y, w, scale, color);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y + h - scale, w, scale, color);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y, scale, h, color);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + w - scale, y, scale, h, color);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 2 * scale, y + 4 * scale,
                  w - 4 * scale, scale, color);
}

static void m12_draw_unicode_glyph(unsigned char* framebuffer,
                                   int framebufferWidth,
                                   int framebufferHeight,
                                   int x,
                                   int y,
                                   unsigned int cp,
                                   int scale,
                                   unsigned char color) {
    const M12_UnicodeGlyph* glyph = M12_FindUnicodeGlyph(cp);
    if (!glyph) {
        m12_draw_unicode_fallback(framebuffer, framebufferWidth, framebufferHeight,
                                  x, y, scale, color);
        return;
    }
    for (int row = 0; row < glyph->height; ++row) {
        uint16_t bits = glyph->rows[row];
        for (int col = 0; col < glyph->width; ++col) {
            if ((bits >> (15 - col)) & 1U) {
                m12_fill_rect(framebuffer,
                              framebufferWidth,
                              framebufferHeight,
                              x + (col * scale),
                              y + (row * scale),
                              scale,
                              scale,
                              color);
            }
        }
    }
}

static void m12_draw_text_raw(unsigned char* framebuffer,
                              int framebufferWidth,
                              int framebufferHeight,
                              int x,
                              int y,
                              const char* text,
                              int scale,
                              int tracking,
                              unsigned char color) {
    int cursorX = x;
    const char* p;
    if (!text || scale <= 0) {
        return;
    }

    p = text;
    while (*p != '\0') {
        int row;
        unsigned int cp = m12_utf8_next_codepoint(&p);
        int advance;
        if (cp < 0x80U) {
            const unsigned char* glyph = m12_find_glyph((char)cp);
            int glyphWidth = m12_glyph_visible_width(glyph);
            advance = (glyphWidth > 0 ? glyphWidth + 1 : 3) * scale;
            for (row = 0; row < 7; ++row) {
                int col;
                for (col = 0; col < 5; ++col) {
                    if ((glyph[row] >> (4 - col)) & 1U) {
                        m12_fill_rect(framebuffer,
                                      framebufferWidth,
                                      framebufferHeight,
                                      cursorX + (col * scale),
                                      y + (row * scale),
                                      scale,
                                      scale,
                                      color);
                    }
                }
            }
        } else {
            m12_draw_unicode_glyph(framebuffer, framebufferWidth, framebufferHeight,
                                   cursorX, y, cp, scale, color);
            advance = m12_unicode_advance(cp, scale);
        }
        cursorX += advance + tracking;
    }
}

static void m12_draw_text(unsigned char* framebuffer,
                          int framebufferWidth,
                          int framebufferHeight,
                          int x,
                          int y,
                          const char* text,
                          const M12_TextStyle* style) {
    const M12_TextStyle* resolved = style ? style : &g_textSmall;
    int scale;
    if (!text) {
        return;
    }
    scale = m12_effective_text_scale(resolved->scale);
    if (resolved->shadowDx != 0 || resolved->shadowDy != 0) {
        m12_draw_text_raw(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          x + resolved->shadowDx,
                          y + resolved->shadowDy,
                          text,
                          scale,
                          resolved->tracking,
                          resolved->shadowColor);
    }
    m12_draw_text_raw(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      x,
                      y,
                      text,
                      scale,
                      resolved->tracking,
                      resolved->color);
}

static void m12_draw_centered_text(unsigned char* framebuffer,
                                   int framebufferWidth,
                                   int framebufferHeight,
                                   int y,
                                   const char* text,
                                   const M12_TextStyle* style) {
    const M12_TextStyle* resolved = style ? style : &g_textSmall;
    int width;
    int x;
    if (!text) {
        return;
    }
    width = m12_measure_text(text,
                             m12_effective_text_scale(resolved->scale),
                             resolved->tracking);
    x = (framebufferWidth - width) / 2;
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x,
                  y,
                  text,
                  resolved);
}

static void m12_draw_horizontal_rule(unsigned char* framebuffer,
                                     int framebufferWidth,
                                     int framebufferHeight,
                                     int x,
                                     int y,
                                     int w,
                                     unsigned char color) {
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y, w, 1, color);
}

static void m12_draw_vertical_rule(unsigned char* framebuffer,
                                   int framebufferWidth,
                                   int framebufferHeight,
                                   int x,
                                   int y,
                                   int h,
                                   unsigned char color) {
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x, y, 1, h, color);
}

static void m12_draw_background(const M12_StartupMenuState* state,
                                unsigned char* framebuffer,
                                int framebufferWidth,
                                int framebufferHeight) {
    int stripeY;
    const M12_GraphicsTheme* theme = m12_theme(state);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  0,
                  0,
                  framebufferWidth,
                  framebufferHeight,
                  M12_COLOR_BLACK);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  0,
                  0,
                  framebufferWidth,
                  10,
                  theme->stripeColor);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  0,
                  10,
                  framebufferWidth,
                  16,
                  theme->bandColor);
    for (stripeY = 34; stripeY < framebufferHeight; stripeY += 18) {
        m12_fill_rect(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      0,
                      stripeY,
                      framebufferWidth,
                      1,
                      theme->stripeColor);
    }
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  8,
                  30,
                  framebufferWidth - 16,
                  framebufferHeight - 42,
                  M12_COLOR_BLACK);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   8,
                   30,
                   framebufferWidth - 16,
                   framebufferHeight - 42,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
}

static const char* m12_entry_status_text(const M12_MenuEntry* entry) {
    if (!entry) {
        return "OFFLINE";
    }
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        return "OPEN";
    }
    if (entry->available) {
        return "READY";
    }
    if (M12_AssetStatus_GameHasCompleteHashSet(entry->gameId)) {
        return "MISSING";
    }
    return "SCHEMA";
}

static unsigned char m12_entry_status_fill(const M12_MenuEntry* entry,
                                           int selected) {
    if (!entry) {
        return M12_COLOR_DARK_GRAY;
    }
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        return selected ? M12_COLOR_CYAN : M12_COLOR_DARK_GRAY;
    }
    if (entry->available) {
        return selected ? M12_COLOR_YELLOW : M12_COLOR_GREEN;
    }
    if (M12_AssetStatus_GameHasCompleteHashSet(entry->gameId)) {
        return selected ? M12_COLOR_LIGHT_RED : M12_COLOR_MAROON;
    }
    return selected ? M12_COLOR_LIGHT_CYAN : M12_COLOR_NAVY;
}

static unsigned char m12_entry_status_text_color(const M12_MenuEntry* entry,
                                                 int selected) {
    if (!entry) {
        return M12_COLOR_WHITE;
    }
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        return M12_COLOR_WHITE;
    }
    if (entry->available) {
        return M12_COLOR_BLACK;
    }
    return selected ? M12_COLOR_BLACK : M12_COLOR_WHITE;
}

static void m12_draw_status_chip(unsigned char* framebuffer,
                                 int framebufferWidth,
                                 int framebufferHeight,
                                 int x,
                                 int y,
                                 const char* text,
                                 unsigned char fill,
                                 unsigned char textColor);

static void m12_draw_title(unsigned char* framebuffer,
                           int framebufferWidth,
                           int framebufferHeight,
                           const M12_StartupMenuState* state,
                           const char* eyebrow,
                           const char* subtitle) {
    const M12_GraphicsTheme* theme = m12_theme(state);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   16,
                   12,
                   framebufferWidth - 32,
                   48,
                   theme->titleBorder,
                   theme->bandColor);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   20,
                   16,
                   framebufferWidth - 40,
                   40,
                   theme->glowColor,
                   theme->bandColor);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  24,
                  20,
                  framebufferWidth - 48,
                  4,
                  theme->glowColor);
    m12_draw_horizontal_rule(framebuffer,
                             framebufferWidth,
                             framebufferHeight,
                             24,
                             50,
                             framebufferWidth - 48,
                             M12_COLOR_DARK_GRAY);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           23,
                           "FIRESTAFF",
                           &g_textTitleShadow);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           17,
                           eyebrow,
                           &g_textSmallShadow);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           51,
                           subtitle,
                           &g_textSmallMuted);
}

static void m12_draw_footer(unsigned char* framebuffer,
                            int framebufferWidth,
                            int framebufferHeight,
                            const char* text) {
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   12,
                   framebufferHeight - 20,
                   framebufferWidth - 24,
                   12,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           framebufferHeight - 17,
                           text,
                           &g_textSmallMuted);
}

static unsigned char m12_game_card_fill(const char* gameId) {
    if (gameId && strcmp(gameId, "dm1") == 0) {
        return M12_COLOR_MAROON;
    }
    if (gameId && strcmp(gameId, "csb") == 0) {
        return M12_COLOR_NAVY;
    }
    if (gameId && strcmp(gameId, "dm2") == 0) {
        return M12_COLOR_GREEN;
    }
    if (gameId && strcmp(gameId, "nexus") == 0) {
        return M12_COLOR_MAGENTA;
    }
    if (gameId && strcmp(gameId, "theron") == 0) {
        return M12_COLOR_DARK_GRAY;
    }
    return M12_COLOR_DARK_GRAY;
}

static const char* m12_game_card_line1(const M12_MenuEntry* entry) {
    if (!entry) {
        return "CONFIG";
    }
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        return "CONFIG";
    }
    if (entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
        return "CSB UTILITY";
    }
    if (entry->gameId && strcmp(entry->gameId, "dm1") == 0) {
        return "DM1";
    }
    if (entry->gameId && strcmp(entry->gameId, "csb") == 0) {
        return "CSB";
    }
    if (entry->gameId && strcmp(entry->gameId, "dm2") == 0) {
        return "DM2";
    }
    if (entry->gameId && strcmp(entry->gameId, "nexus") == 0) {
        return "NEXUS";
    }
    if (entry->gameId && strcmp(entry->gameId, "theron") == 0) {
        return "PC Engine · 1992";
    }
    return "GAME";
}

static const char* m12_game_card_line2(const M12_StartupMenuState* state,
                                       const M12_MenuEntry* entry,
                                       int gameIndex) {
    if (!entry || !state) {
        return "PERSISTED";
    }
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        return "PERSISTED";
    }
    if (entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
        return "ATARI R1 HINT ORACLE";
    }
    return m12_selected_version_label(state, gameIndex, 1);
}

static const char* m12_game_card_line3(const M12_StartupMenuState* state,
                                       const M12_MenuEntry* entry,
                                       int* launchableOut) {
    M12_StartupLaunchGate gate;
    int entryIndex;
    if (launchableOut) {
        *launchableOut = 0;
    }
    if (!entry || !state) {
        return "SETTINGS";
    }
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        return _("SETTINGS");
    }
    if (entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
        return _("SELECT TO VERIFY ORIGINAL DATA");
    }
    entryIndex = m12_entry_index_for_game_id(state, entry->gameId);
    if (entryIndex >= 0 &&
        M12_StartupMenu_GetLaunchGate(state, entryIndex, &gate) &&
        gate.handled) {
        if (launchableOut) {
            *launchableOut = gate.canLaunch;
        }
        return gate.blockedLabel ? gate.blockedLabel : "OFFLINE";
    }
    return _("MISSING OR MISMATCHED");
}

static void m12_draw_status_icon(unsigned char* framebuffer,
                                 int framebufferWidth,
                                 int framebufferHeight,
                                 int x,
                                 int y,
                                 int matched) {
    unsigned char color = matched ? M12_COLOR_LIGHT_GREEN : M12_COLOR_LIGHT_RED;
    if (matched) {
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 1, y + 4, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 4, y + 7, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 7, y + 2, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 10, y - 1, 3, 3, color);
    } else {
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 1, y + 1, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 4, y + 4, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 7, y + 7, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 7, y + 1, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 4, y + 4, 3, 3, color);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 1, y + 7, 3, 3, color);
    }
}

static void m12_format_hash_summary(const M12_MenuEntry* entry,
                                    char* out,
                                    size_t outSize) {
    unsigned long hashCount;
    unsigned long verifiedFiles;
    unsigned long requiredFiles;
    if (!out || outSize == 0U) {
        return;
    }
    out[0] = '\0';
    if (!entry || entry->kind == M12_MENU_ENTRY_SETTINGS) {
        snprintf(out, outSize, "PROFILE AND DATA PATH");
        return;
    }
    if (entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
        snprintf(out, outSize, "HCSB.HTC + HCSB.DAT + MINI.DAT");
        return;
    }
    hashCount = (unsigned long)M12_AssetStatus_GameKnownHashCount(entry->gameId);
    verifiedFiles = (unsigned long)M12_AssetStatus_GameVerifiedFileCount(entry->gameId);
    requiredFiles = (unsigned long)M12_AssetStatus_GameRequiredFileCount(entry->gameId);
    if (!M12_AssetStatus_GameHasCompleteHashSet(entry->gameId)) {
        snprintf(out,
                 outSize,
                 "%lu OF %lu FILES HASHED",
                 verifiedFiles,
                 requiredFiles);
        return;
    }
    snprintf(out,
             outSize,
             "%lu VERSION%s / %lu FILE%s",
             hashCount,
             hashCount == 1UL ? "" : "S",
             requiredFiles,
             requiredFiles == 1UL ? "" : "S");
}

static void m12_draw_box_motif(unsigned char* framebuffer,
                               int framebufferWidth,
                               int framebufferHeight,
                               int x,
                               int y,
                               int w,
                               int h,
                               const M12_MenuEntry* entry,
                               unsigned char accent) {
    if (!entry || entry->kind == M12_MENU_ENTRY_SETTINGS ||
        entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
        m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight, x + 10, y + 6, w - 20, h - 12, M12_COLOR_LIGHT_CYAN, M12_COLOR_BLACK);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 16, y + 12, w - 32, 4, accent);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 16, y + 22, w - 24, 4, M12_COLOR_DARK_GRAY);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 16, y + 32, w - 36, 4, M12_COLOR_DARK_GRAY);
        return;
    }
    if (entry->gameId && strcmp(entry->gameId, "dm1") == 0) {
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 14, y + 10, w - 28, h - 14, M12_COLOR_BROWN);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 20, y + 16, w - 40, h - 20, M12_COLOR_BLACK);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 24, y + 16, 5, h - 20, accent);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + w - 29, y + 16, 5, h - 20, accent);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 32, y + 24, w - 64, 5, accent);
        return;
    }
    if (entry->gameId && strcmp(entry->gameId, "csb") == 0) {
        m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight, x + 12, y + 8, w - 24, h - 16, M12_COLOR_LIGHT_CYAN, M12_COLOR_BLACK);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 22, y + 18, w - 44, 4, accent);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 22, y + 32, w - 44, 4, accent);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 30, y + 22, w - 60, 10, M12_COLOR_BLACK);
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + (w / 2) - 4, y + 22, 8, 10, M12_COLOR_LIGHT_CYAN);
        return;
    }
    m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight, x + 12, y + 8, w - 24, h - 16, M12_COLOR_WHITE, M12_COLOR_BLACK);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 18, y + 14, w - 36, 6, accent);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + 18, y + 26, w - 36, 6, M12_COLOR_DARK_GRAY);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + (w / 2) - 8, y + 34, 16, 8, M12_COLOR_WHITE);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight, x + (w / 2) - 3, y + 42, 6, 4, M12_COLOR_WHITE);
}

static void m12_draw_card_preview(unsigned char* framebuffer,
                                  int framebufferWidth,
                                  int framebufferHeight,
                                  const M12_MenuEntry* entry,
                                  const M12_GameCardArt* art,
                                  int x,
                                  int y,
                                  int w,
                                  int h,
                                  unsigned char fill,
                                  unsigned char accent) {
    if (entry && entry->kind != M12_MENU_ENTRY_SETTINGS &&
        entry->kind != M12_MENU_ENTRY_CSB_HINT_ORACLE &&
        art && M12_CardArt_HasImage(art)) {
        M12_CardArt_DrawPreview(art,
                                framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                x,
                                y,
                                w,
                                h,
                                fill,
                                M12_COLOR_BLACK,
                                accent,
                                M12_COLOR_YELLOW);
        return;
    }
    m12_draw_box_motif(framebuffer,
                       framebufferWidth,
                       framebufferHeight,
                       x,
                       y,
                       w,
                       h,
                       entry,
                       accent);
}

static void m12_draw_box_art(const M12_StartupMenuState* state,
                             unsigned char* framebuffer,
                             int framebufferWidth,
                             int framebufferHeight,
                             const M12_MenuEntry* entry,
                             const M12_GameCardArt* art) {
    unsigned char fill = entry && entry->kind == M12_MENU_ENTRY_SETTINGS
                             ? M12_COLOR_DARK_GRAY
                             : m12_game_card_fill(entry ? entry->gameId : NULL);
    unsigned char accent = entry && entry->available ? M12_COLOR_YELLOW : M12_COLOR_LIGHT_RED;
    unsigned char statusFill = m12_entry_status_fill(entry, 0);
    unsigned char statusText = m12_entry_status_text_color(entry, 0);
    int gameIndex = m12_game_slot_from_id(entry ? entry->gameId : NULL);
    int launchable = 0;
    const char* launchStatus = m12_game_card_line3(state, entry, &launchable);
    char hashSummary[64];

    m12_format_hash_summary(entry, hashSummary, sizeof(hashSummary));

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   18,
                   66,
                   94,
                   108,
                   M12_COLOR_YELLOW,
                   fill);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   22,
                   70,
                   86,
                   100,
                   M12_COLOR_BLACK,
                   fill);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  24,
                  72,
                  80,
                  6,
                  accent);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  24,
                  80,
                  80,
                  48,
                  M12_COLOR_BLACK);
    m12_draw_card_preview(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          entry,
                          art,
                          24,
                          80,
                          80,
                          48,
                          fill,
                          accent);
    m12_draw_horizontal_rule(framebuffer, framebufferWidth, framebufferHeight, 24, 130, 80, M12_COLOR_BLACK);
    m12_draw_horizontal_rule(framebuffer, framebufferWidth, framebufferHeight, 24, 150, 80, M12_COLOR_BLACK);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           152,
                           hashSummary,
                           &g_textSmallMuted);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           142,
                           (art && M12_CardArt_HasImage(art))
                               ? m12_text(state, M12_TEXT_CARD_ART_ACTIVE)
                               : m12_text(state, M12_TEXT_CARD_ART_SLOT),
                           &g_textSmallMuted);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           134,
                           m12_game_card_line1(entry),
                           &g_textMediumShadow);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           151,
                           m12_game_card_line2(state, entry, gameIndex),
                           &g_textSmallShadow);
    m12_draw_status_chip(framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         33,
                         82,
                         m12_entry_status_text(entry),
                         statusFill,
                         statusText);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           164,
                           launchStatus,
                           launchable
                               ? &g_textSmallAccent
                               : &g_textSmallMuted);
    if (gameIndex >= 0) {
        const M12_AssetVersionStatus* version = m12_selected_version_status(state, gameIndex);
        if (version) {
            m12_draw_status_icon(framebuffer,
                                 framebufferWidth,
                                 framebufferHeight,
                                 88,
                                 146,
                                 version->matched);
        }
    }
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  28,
                  104,
                  (art && M12_CardArt_HasExternalFile(art))
                      ? m12_text(state, M12_TEXT_ART_SLOT_READY)
                      : m12_text(state, M12_TEXT_CARD_ART_ACTIVE),
                  &g_textSmallMuted);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  28,
                  114,
                  (art && M12_CardArt_HasExternalFile(art))
                      ? M12_CardArt_GetFileName(art)
                      : M12_CardArt_GetSlotLabel(art),
                  &g_textSmallShadow);
}

static void m12_draw_status_chip(unsigned char* framebuffer,
                                 int framebufferWidth,
                                 int framebufferHeight,
                                 int x,
                                 int y,
                                 const char* text,
                                 unsigned char fill,
                                 unsigned char textColor) {
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   58,
                   13,
                   M12_COLOR_BLACK,
                   fill);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 8,
                  y + 2,
                  text,
                  &(M12_TextStyle){1, 1, textColor, 0, 0, M12_COLOR_BLACK});
}

static void m12_draw_main_row(unsigned char* framebuffer,
                              int framebufferWidth,
                              int framebufferHeight,
                              int y,
                              const M12_MenuEntry* entry,
                              int selected) {
    unsigned char fill = selected ? M12_COLOR_NAVY : M12_COLOR_BLACK;
    unsigned char border = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char titleColor = entry->available ? M12_COLOR_WHITE : M12_COLOR_LIGHT_GRAY;

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   122,
                   y,
                   180,
                   18,
                   border,
                   fill);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   124,
                   y + 2,
                   176,
                   14,
                   selected ? M12_COLOR_BROWN : M12_COLOR_BLACK,
                   fill);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  126,
                  y + 4,
                  6,
                  14,
                  selected ? M12_COLOR_YELLOW : (entry->available ? M12_COLOR_GREEN : M12_COLOR_LIGHT_RED));
    m12_draw_vertical_rule(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           138,
                           y + 4,
                           14,
                           M12_COLOR_DARK_GRAY);
    if (selected) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      144,
                      y + 7,
                      ">",
                      &g_textSmallAccent);
    }
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  158,
                  y + 7,
                  entry->title,
                  &(M12_TextStyle){1, 1, titleColor, 1, 1, M12_COLOR_BLACK});

    m12_draw_status_chip(framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         236,
                         y + 5,
                         m12_entry_status_text(entry),
                         m12_entry_status_fill(entry, selected),
                         m12_entry_status_text_color(entry, selected));
}

static void m12_draw_main_view(const M12_StartupMenuState* state,
                               unsigned char* framebuffer,
                               int framebufferWidth,
                               int framebufferHeight) {
    int i;
    int rowY = 76;
    const M12_MenuEntry* selectedEntry;
    int boxArtIndex;
    if (state->quickResumeAvailable && state->selectedIndex == -1) {
        boxArtIndex = m12_entry_index_for_game_id(
            state, state->quickResumeGameId);
        selectedEntry = (boxArtIndex >= 0)
            ? M12_StartupMenu_GetEntry(state, boxArtIndex)
            : NULL;
    } else {
        boxArtIndex = state->selectedIndex;
        selectedEntry = M12_StartupMenu_GetEntry(state, state->selectedIndex);
    }

    m12_draw_title(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   state,
                   m12_text(state, M12_TEXT_EYEBROW),
                   m12_text(state, M12_TEXT_SELECT_DESTINATION));
    m12_draw_box_art(state,
                     framebuffer,
                     framebufferWidth,
                     framebufferHeight,
                     selectedEntry,
                     (boxArtIndex >= 0 && boxArtIndex < m12_entry_count())
                         ? &state->cardArt[boxArtIndex]
                         : NULL);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   118,
                   48,
                   188,
                   138,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  126,
                  72,
                  m12_text(state, M12_TEXT_LAUNCHER_DESTINATIONS),
                  &g_textSmallAccent);
    if (state->quickResumeAvailable) {
        static const M12_MenuEntry continueEntry = {
            .title = "\xbb CONTINUE",
            .gameId = NULL,
            .kind = M12_MENU_ENTRY_GAME,
            .sourceKind = M12_MENU_SOURCE_SYSTEM,
            .available = 1
        };
        m12_draw_main_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          rowY,
                          &continueEntry,
                          state->selectedIndex == -1);
        rowY += 24;
    }
    for (i = 0; i < m12_entry_count(); ++i) {
        m12_draw_main_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          rowY,
                          &state->entries[i],
                          i == state->selectedIndex);
        rowY += 24;
    }

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   18,
                   170,
                   framebufferWidth - 36,
                   18,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  24,
                  175,
                  m12_text(state, M12_TEXT_DATA_DIR),
                  &g_textSmallMuted);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  84,
                  175,
                  M12_StartupMenu_GetVisibleDataDir(state),
                  &g_textSmallShadow);
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    m12_text(state, M12_TEXT_MAIN_FOOTER));
}

static void m12_draw_settings_row(unsigned char* framebuffer,
                                  int framebufferWidth,
                                  int framebufferHeight,
                                  int y,
                                  const char* label,
                                  const char* value,
                                  int selected,
                                  int languageIndex,
                                  int showFlag) {
    unsigned char fill = selected ? M12_COLOR_NAVY : M12_COLOR_BLACK;
    unsigned char border = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char valueFill = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char valueText = selected ? M12_COLOR_BLACK : M12_COLOR_WHITE;

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   122,
                   y,
                   180,
                   24,
                   border,
                   fill);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   124,
                   y + 2,
                   176,
                   20,
                   selected ? M12_COLOR_BROWN : M12_COLOR_BLACK,
                   fill);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  130,
                  y + 5,
                  label,
                  &g_textSmallShadow);
    m12_draw_status_chip(framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         236,
                         y + 3,
                         value,
                         valueFill,
                         valueText);
    if (showFlag) {
        m12_draw_language_flag(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               212,
                               y + 3,
                               languageIndex);
    }
}


/* ══════════════════════════════════════════════════════════════════════
 * Tabbed settings view — Display / Video / Audio / Misc
 * Grayed-out items have implemented=0
 * ══════════════════════════════════════════════════════════════════════ */

/* ══════════════════════════════════════════════════════════════════════
 * pass604 — Redesigned Main Menu
 *
 * Hierarchy:
 *   Main → Play → Game Select → Game Mode
 *   Main → Settings (tabbed)
 *   Main → Extras (sub-items)
 *   Main → Quit
 *
 * Design principles:
 *   - Maximum 4 items visible at any level
 *   - Clear back navigation (← or Escape)
 *   - Unavailable items shown grayed with "[Soon]"
 *   - Active selection highlighted with accent color
 * ══════════════════════════════════════════════════════════════════════ */

static const char *g_main_menu_descriptions[M12_MAIN_MENU_COUNT] = {
    _("Start or continue a game"),
    _("Display, video, audio and controls"),
    _("Museum, bestiary, spell reference and more"),
    _("Exit Firestaff")
};

static const char *g_game_select_labels[M12_GAME_SELECT_COUNT] = {
    _("Dungeon Master"), _("Chaos Strikes Back"),
    _("Dungeon Master II"), _("DM Nexus"), _("Theron's Quest")
};

/* g_game_select_tags_ready: per-game display tags for game-select menu.
 * DM1: V1/V2.0/V2.1/V2.2 all available.
 * CSB/DM2: V1 + V2 available.
 * Nexus: V1 gameplay/source state; Saturn presentation remains capture-gated.
 * ReDMCSB: COMMAND.C F0359 "LoadGameSettings". */
static const char *g_game_select_tags_ready[] = {
    _("V1 / V2.0 / V2.1 / V2.2"),
    _("V1 / V2"),
    _("V1 / V2"),
    _("V1 / SATURN CAPTURE GATED"),
    _("V1 Only (Phase 1)")      /* theron — Track 02 provenance gate passed */
};
static const char *g_game_select_tags_missing[] = {
    _("No data files"),
    _("No data files"),
    _("No data files"),
    _("No data files"),
    _("No data files")
};


static int g_game_select_available[M12_GAME_SELECT_COUNT] = {
    0, 0, 0, 0, 0  /* set at runtime by fs_startup_check_games */
};

void m12_update_game_availability(const FS_GameAvailability *avail) {
    if (!avail) return;
    g_game_select_available[0] = avail->dm1_available;
    g_game_select_available[1] = avail->csb_available;
    g_game_select_available[2] = avail->dm2_available;
    g_game_select_available[3] = avail->nexus_available;
    g_game_select_available[4] = avail->theron_available;
}

static int m12_game_select_available_for_state(const M12_StartupMenuState* state,
                                               int index) {
    const char* gameId;
    if (index < 0 || index >= M12_GAME_SELECT_COUNT) {
        return 0;
    }
    gameId = m12_game_select_game_id(index);
    if (state && gameId) {
        return M12_AssetStatus_GameAvailable(&state->assetStatus, gameId) ? 1 : 0;
    }
    return g_game_select_available[index] ? 1 : 0;
}

static const char *m12_game_tag(const M12_StartupMenuState* state, int index) {
    if (index < 0 || index >= M12_GAME_SELECT_COUNT) return "";
    return m12_game_select_available_for_state(state, index)
               ? g_game_select_tags_ready[index]
               : g_game_select_tags_missing[index];
}

static const char* m12_game_select_game_id(int index) {
    static const char* const gameIds[M12_GAME_SELECT_COUNT] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    if (index < 0 || index >= M12_GAME_SELECT_COUNT) {
        return NULL;
    }
    return gameIds[index];
}

typedef struct {
    const char* gameId;
    const char* readyStatusLabel;
    const char* readyDetailLabel;
    const char* pathLabel;
    const char* contractLabel;
    const char* captureLabel;
    int stageCount;
} M12_FullStartManifest;

static const M12_FullStartManifest kM12FullStartManifests[] = {
    {"dm1",
     "FULL START READY",
     "SWSH, TITLE, ENTRANCE, HOC",
     "DM1 FULL START",
     "DM1 MEDIA + ENTRANCE + HOC RECEIPTS",
     "DM1 HOC RENDER CAPTURE PROOF",
     4},
    {"csb",
     "BOOT READY",
     "SWSH, TITLE, ENTRANCE, UTILITY",
     "CSB BOOT PATH",
     "CSB STARTUP CAPTURE RECEIPT",
     "CSB TITLE + HUD CAPTURE PROOF",
     4},
    {"dm2",
     "START MENU READY",
     "TITLE, SAVE MENU, FIRST HUD",
     "DM2 START MENU",
     "DM2 STARTUP HOST VIEW RECEIPT",
     "DM2 TITLE TIMING CAPTURE PROOF",
     3},
    {"nexus",
     "TITLE MENU READY",
     "TITLE, WARNING, SAVE, CHAMPIONS",
     "NEXUS TITLE MENU",
     "NEXUS HOST-CALLER/FULL-START PACKAGE RECEIPTS",
     "NEXUS TIMING CAPTURE PROOF",
     4},
    {"theron",
     "TRACK 02 READY",
     "TRACK 02, TITLE, STAGE, SOUL ROOM",
     "THERON TRACK 02",
     "THERON FULL START HOST VIEW RECEIPT",
     "THERON TRACK 02 REAL GRAPHICS PROOF",
     4},
};

static const M12_FullStartManifest* m12_full_start_manifest(const char* gameId) {
    size_t i;
    if (!gameId) {
        return NULL;
    }
    for (i = 0; i < sizeof(kM12FullStartManifests) /
                    sizeof(kM12FullStartManifests[0]); ++i) {
        if (strcmp(gameId, kM12FullStartManifests[i].gameId) == 0) {
            return &kM12FullStartManifests[i];
        }
    }
    return NULL;
}

static const char* m12_full_start_ready_status_label(const char* gameId) {
    const M12_FullStartManifest* manifest = m12_full_start_manifest(gameId);
    return manifest ? manifest->readyStatusLabel : "READY";
}

static const char* m12_full_start_ready_detail_label(const char* gameId) {
    const M12_FullStartManifest* manifest = m12_full_start_manifest(gameId);
    return manifest ? manifest->readyDetailLabel : "VERIFIED DATA READY";
}

static int m12_full_start_stage_count(const char* gameId) {
    const M12_FullStartManifest* manifest = m12_full_start_manifest(gameId);
    return manifest ? manifest->stageCount : 1;
}

static const char* m12_full_start_path_label(const char* gameId) {
    const M12_FullStartManifest* manifest = m12_full_start_manifest(gameId);
    return manifest ? manifest->pathLabel : "BOOT PATH";
}

static const char* m12_full_start_contract_label(const char* gameId) {
    const M12_FullStartManifest* manifest = m12_full_start_manifest(gameId);
    return manifest ? manifest->contractLabel : "BOOT RECEIPT";
}

static const char* m12_full_start_capture_label(const char* gameId) {
    const M12_FullStartManifest* manifest = m12_full_start_manifest(gameId);
    return manifest ? manifest->captureLabel : "PACKAGED CAPTURE PROOF";
}

#if defined(__GNUC__) || defined(__clang__)
#define M12_UNUSED_FUNCTION __attribute__((unused))
#else
#define M12_UNUSED_FUNCTION
#endif
static int M12_UNUSED_FUNCTION m12_apply_nexus_startup_package(
    M12_StartupBootReadiness* receipt) {
    Nexus_V1_M12StartupPackageReceipt package;
    if (!receipt || !receipt->gameId ||
        strcmp(receipt->gameId, "nexus") != 0 ||
        !nexus_v1_launcher_m12_startup_package_from_data_gate(
            receipt->supported,
            receipt->dataReady,
            receipt->versionReady,
            &package)) {
        return 0;
    }
    receipt->startupMenuReady = package.startup_menu_ready;
    receipt->fullStartGraphicsExpected = package.packaged_capture_expected;
    receipt->fullStartGraphicsReady = package.full_start_graphics_ready;
    receipt->startupContractExpected = package.packaged_capture_expected;
    receipt->startupContractReady = package.startup_contract_ready;
    receipt->packagedCaptureExpected = package.packaged_capture_expected;
    receipt->packagedCaptureReady = package.packaged_capture_ready;
    receipt->startupStepCount = package.startup_step_count;
    receipt->startupStepReadyCount = package.startup_step_ready_count;
    receipt->startupPathLabel = package.path_label;
    receipt->startupContractLabel = package.contract_label;
    receipt->packagedCaptureLabel = package.capture_label;
    receipt->nextStepLabel = package.next_step_label;
    receipt->activeProofLabel = package.packaged_capture_ready
                                    ? package.capture_label
                                    : package.next_step_label;
    receipt->statusLabel = package.status_label;
    receipt->detailLabel = package.detail_label;
    receipt->packagedCaptureRoute = (int)package.capture_route;
    receipt->packagedCaptureCommandCount = package.capture_command_count;
    receipt->packagedCaptureFirstDrawKind =
        (int)package.first_capture_draw_kind;
    receipt->packagedCaptureWarningFrames = package.boot_warning_frames;
    receipt->packagedCaptureTitleReadyFrame =
        package.boot_start_ready_frames;
    receipt->packagedCaptureTitleFrameMax = package.title_frame_max;
    receipt->packagedCaptureTitlePromptVisible =
        package.title_prompt_visible;
    receipt->expectedStepMask = M12_STARTUP_BOOT_STEP_DATA |
                                M12_STARTUP_BOOT_STEP_VERSION;
    if (receipt->fullStartGraphicsExpected) {
        receipt->expectedStepMask |= M12_STARTUP_BOOT_STEP_STARTUP_MENU |
                                     M12_STARTUP_BOOT_STEP_FULL_GRAPHICS;
    }
    if (receipt->startupContractExpected) {
        receipt->expectedStepMask |= M12_STARTUP_BOOT_STEP_CONTRACT;
    }
    if (receipt->packagedCaptureExpected) {
        receipt->expectedStepMask |= M12_STARTUP_BOOT_STEP_CAPTURE;
    }
    receipt->readyStepMask = 0u;
    if (receipt->dataReady) {
        receipt->readyStepMask |= M12_STARTUP_BOOT_STEP_DATA;
    }
    if (receipt->versionReady) {
        receipt->readyStepMask |= M12_STARTUP_BOOT_STEP_VERSION;
    }
    if (receipt->startupMenuReady) {
        receipt->readyStepMask |= M12_STARTUP_BOOT_STEP_STARTUP_MENU;
    }
    if (receipt->fullStartGraphicsReady) {
        receipt->readyStepMask |= M12_STARTUP_BOOT_STEP_FULL_GRAPHICS;
    }
    if (receipt->startupContractReady) {
        receipt->readyStepMask |= M12_STARTUP_BOOT_STEP_CONTRACT;
    }
    if (receipt->packagedCaptureReady) {
        receipt->readyStepMask |= M12_STARTUP_BOOT_STEP_CAPTURE;
    }
    receipt->blockedStepMask =
        receipt->expectedStepMask & ~receipt->readyStepMask;
    return 1;
}
#undef M12_UNUSED_FUNCTION

static int m12_dm1_required_asset_match_ready(
    const M12_StartupMenuState* state,
    unsigned int index) {
    const M12_AssetRequiredFileStatus* required;
    if (!state) {
        return 0;
    }
    required = M12_AssetStatus_GetRequiredFile(&state->assetStatus,
                                               "dm1",
                                               index);
    return required && required->matched &&
           required->matchedPath[0] != '\0' &&
           required->matchedHash[0] != '\0';
}

static int m12_apply_dm1_hoc_startup_capture_package(
    const M12_StartupMenuState* state,
    M12_StartupBootReadiness* receipt) {
    DM1_V1_StartupHoCFullGraphicsHostProbeFacts_PC34 facts;
    DM1_V1_StartupHoCM12CaptureFields_PC34 capture;
    const M12_DM1HoCPresentedCaptureReceipt* presented;
    int realAssetReady;
    int graphicsAssetReady;
    int dungeonAssetReady;

    if (!state || !receipt || !receipt->gameId ||
        strcmp(receipt->gameId, "dm1") != 0) {
        return 0;
    }

    graphicsAssetReady = m12_dm1_required_asset_match_ready(state, 0U);
    dungeonAssetReady = m12_dm1_required_asset_match_ready(state, 1U);
    realAssetReady = graphicsAssetReady && dungeonAssetReady;
    presented = &state->dm1HoCPresentedCaptureReceipt;
    memset(&facts, 0, sizeof(facts));
    memset(&capture, 0, sizeof(capture));
    facts.source_id = "dm1";
    facts.dungeon_loaded = receipt->dataReady && receipt->versionReady;
    facts.map_count = facts.dungeon_loaded ? 1 : 0;
    facts.entrance_command = ENTRANCE_COMPAT_COMMAND_PATH_ENTER;
    facts.title_played = receipt->startupContractReady;
    facts.consumed_launch_path_receipt = receipt->startupContractReady;
    facts.launch_path_started_from_launcher = 1;
    facts.launch_path_intro_not_bypassed = 1;
    facts.captured_after_first_frame_render = receipt->startupContractReady;
    facts.captured_from_real_assets = realAssetReady;
    facts.observed_required_graphics_hash_match = graphicsAssetReady;
    facts.observed_required_dungeon_hash_match = dungeonAssetReady;
    facts.captured_from_mac_window =
        presented->handled && presented->capturedFromMacWindow;
    facts.captured_from_release_app =
        receipt->startupContractReady &&
        presented->handled &&
        presented->capturedFromReleaseApp;
    facts.observed_c026_portrait_asset = realAssetReady;
    facts.observed_c346_mirror_backing_asset = realAssetReady;
    facts.observed_host_window_present =
        presented->handled && presented->hostWindowPresent;
    facts.observed_presented_rgba_capture =
        receipt->startupContractReady &&
        presented->handled &&
        presented->presentedCaptureReady;
    facts.presented_capture_width = presented->width;
    facts.presented_capture_height = presented->height;
    facts.presented_capture_byte_count = presented->byteCount;
    facts.presented_capture_hash = presented->framebufferHash;
    facts.presented_capture_consumer_mask = presented->consumerMask;
    facts.presented_capture_chain_hash = presented->chainHash;
    facts.consumed_hoc_host_render_receipt =
        presented->handled &&
        (presented->consumerMask &
         DM1_V1_HOC_CAPTURE_CONSUMER_HOST_RENDER_PC34)
            ? 1
            : 0;
    facts.consumed_m11_boot_probe_consumer =
        presented->handled &&
        (presented->consumerMask &
         DM1_V1_HOC_CAPTURE_CONSUMER_M11_BOOT_PROBE_PC34)
            ? 1
            : 0;
    facts.consumed_m12_startup_capture_consumer =
        presented->handled &&
        (presented->consumerMask &
         DM1_V1_HOC_CAPTURE_CONSUMER_M12_STARTUP_PC34)
            ? 1
            : 0;

    (void)dm1_v1_startup_hoc_m12_capture_fields_pc34(&facts, &capture);

    receipt->dm1HoCRealAssetCaptureReady =
        capture.real_asset_capture_ready;
    receipt->dm1HoCMacWindowCaptureReady =
        capture.mac_window_capture_ready;
    receipt->dm1HoCReleaseAppCaptureReady =
        capture.release_app_capture_ready;
    receipt->dm1HoCHostCaptureRouteReady =
        capture.host_capture_route_ready;
    receipt->dm1HoCReleaseCaptureOwnershipReady =
        capture.release_capture_ownership_ready;
    receipt->dm1HoCHostRenderConsumerReady =
        capture.host_render_consumer_ready;
    receipt->dm1HoCM12CaptureConsumerReady =
        capture.m12_capture_consumer_ready;
    receipt->dm1HoCLaunchPathReady = capture.launch_path_ready;
    receipt->dm1HoCRequiredAssetCaptureReady =
        capture.required_asset_capture_ready;
    receipt->dm1HoCReceiptOnlyConsumerReady =
        capture.receipt_only_consumer_ready;
    receipt->dm1HoCNoHostFallbackVisualsReady =
        capture.no_host_fallback_visuals_ready;
    receipt->dm1HoCLowerLevelHelpersReady =
        capture.lower_level_helpers_ready;
    receipt->dm1HoCHostDrawUsesOwnedReceiptReady =
        capture.host_draw_uses_owned_receipt_ready;
    receipt->dm1HoCHostDrawConsumesBackingAssetReady =
        capture.host_draw_consumes_backing_asset_ready;
    receipt->dm1HoCHostDrawRejectsBackingFallbackReady =
        capture.host_draw_rejects_backing_fallback_ready;
    receipt->dm1HoCHoCAssetCaptureReady =
        capture.hoc_asset_capture_ready;
    receipt->dm1HoCHostWindowCaptureReady =
        capture.host_window_capture_ready;
    receipt->dm1HoCPresentedCaptureReady =
        capture.presented_capture_ready;
    receipt->dm1HoCPresentedCaptureWidth =
        capture.presented_capture_width;
    receipt->dm1HoCPresentedCaptureHeight =
        capture.presented_capture_height;
    receipt->dm1HoCPresentedCaptureGeometryReady =
        capture.presented_capture_geometry_ready;
    receipt->dm1HoCPresentedCapturePixelsReady =
        capture.presented_capture_pixels_ready;
    receipt->dm1HoCPresentedCaptureBytes =
        capture.presented_capture_bytes;
    receipt->dm1HoCPresentedCaptureHash =
        capture.presented_capture_hash;
    receipt->dm1HoCPresentedCaptureChainReady =
        capture.presented_capture_chain_ready;
    receipt->dm1HoCPresentedCaptureConsumerMask =
        capture.presented_capture_consumer_mask;
    receipt->dm1HoCPresentedCaptureChainHash =
        capture.presented_capture_chain_hash;
    receipt->dm1HoCHostCaptureRoutePackagedReady =
        capture.host_capture_route_packaged_ready;
    receipt->dm1HoCHostCaptureRouteMask =
        capture.host_capture_route_mask;
    receipt->dm1HoCHostCaptureRouteHash =
        capture.host_capture_route_hash;
    receipt->dm1HoCPresentedCaptureRoutePackagedReady =
        capture.presented_capture_route_packaged_ready;
    receipt->dm1HoCOpenedEntranceFrameReady =
        capture.opened_entrance_frame_ready;
    receipt->dm1HoCHallMirrorOverlayReady =
        capture.hall_mirror_overlay_ready;
    receipt->dm1HoCBlockedEnterUntilChampionReady =
        capture.blocked_enter_until_champion_ready;
    receipt->dm1HoCRenderCommandCount = capture.render_command_count;
    receipt->packagedCaptureReady =
        receipt->packagedCaptureExpected && capture.ready;
    if (receipt->packagedCaptureReady) {
        receipt->readyStepMask |= M12_STARTUP_BOOT_STEP_CAPTURE;
        receipt->startupStepReadyCount = receipt->startupStepCount;
        receipt->nextStepLabel = "READY";
        receipt->activeProofLabel = receipt->packagedCaptureLabel;
        receipt->statusLabel = m12_full_start_ready_status_label(receipt->gameId);
        receipt->detailLabel = m12_full_start_ready_detail_label(receipt->gameId);
    } else {
        receipt->readyStepMask &= ~M12_STARTUP_BOOT_STEP_CAPTURE;
        receipt->blockedStepMask |= M12_STARTUP_BOOT_STEP_CAPTURE;
        receipt->nextStepLabel = "DM1 HOC RELEASE APP CAPTURE";
        receipt->activeProofLabel = receipt->nextStepLabel;
    }
    receipt->blockedStepMask = receipt->expectedStepMask & ~receipt->readyStepMask;
    return 1;
}

static void m12_boot_readiness_use_m11_title_handoff(
    const M12_StartupMenuState* state,
    M12_StartupBootReadiness* boot);

int M12_StartupMenu_SetDM1HoCPresentedCaptureReceipt(
    M12_StartupMenuState* state,
    const M12_DM1HoCPresentedCaptureReceipt* receipt) {
    DM1_V1_StartupHoCPresentedCaptureM12ImportFacts_PC34 facts;
    DM1_V1_StartupHoCPresentedCaptureM12ImportReceipt_PC34 imported;

    if (!state) {
        return 0;
    }
    state->dm1HoCPresentedCaptureLaunchSerial = 0U;
    memset(&state->dm1HoCPresentedCaptureReceipt,
           0,
           sizeof(state->dm1HoCPresentedCaptureReceipt));
    if (!receipt || !receipt->handled) {
        return 1;
    }
    /* ReDMCSB DRAWVIEW.C F0097 publishes the presented 320x200 view after
     * ENTRANCE.C F0797/F0441 has moved into the Hall.  M12 only consumes an
     * explicit DM1 import receipt here; it no longer rebuilds HoC Mac-capture
     * readiness or consumer-chain validation from loose M12 fields. */
    memset(&facts, 0, sizeof(facts));
    memset(&imported, 0, sizeof(imported));
    facts.source_id = "dm1";
    facts.presented_capture_ready = receipt->presentedCaptureReady;
    facts.host_window_present = receipt->hostWindowPresent;
    facts.captured_from_mac_window = receipt->capturedFromMacWindow;
    facts.captured_from_release_app = receipt->capturedFromReleaseApp;
    facts.width = receipt->width;
    facts.height = receipt->height;
    facts.byte_count = receipt->byteCount;
    facts.framebuffer_hash = receipt->framebufferHash;
    facts.consumer_mask = receipt->consumerMask;
    facts.chain_hash = receipt->chainHash;
    if (!dm1_v1_startup_hoc_presented_capture_m12_import_receipt_pc34(
            &facts,
            &imported) ||
        !imported.ready) {
        return 0;
    }
    state->dm1HoCPresentedCaptureReceipt = *receipt;
    return 1;
}

int M12_StartupMenu_GetBootReadiness(
    const M12_StartupMenuState* state,
    int entryIndex,
    M12_StartupBootReadiness* outReadiness) {
    M12_StartupBootReadiness receipt;
    const M12_MenuEntry* entry;
    const M12_AssetVersionStatus* version;
    int gameIndex;

    if (!outReadiness) {
        return 0;
    }
    memset(&receipt, 0, sizeof(receipt));
    receipt.statusLabel = "OFFLINE";
    receipt.detailLabel = "OFFLINE";
    receipt.nextStepLabel = "OFFLINE";
    receipt.activeProofLabel = "OFFLINE";
    receipt.startupPathLabel = "BOOT PATH";
    receipt.startupContractLabel = "BOOT RECEIPT";
    receipt.packagedCaptureLabel = "PACKAGED CAPTURE PROOF";

    entry = M12_StartupMenu_GetEntry(state, entryIndex);
    if (!state || !entry || entry->kind != M12_MENU_ENTRY_GAME) {
        *outReadiness = receipt;
        return 1;
    }

    gameIndex = m12_game_slot_from_id(entry->gameId);
    if (gameIndex < 0) {
        *outReadiness = receipt;
        return 1;
    }
    version = m12_selected_version_status(state, gameIndex);

    receipt.handled = 1;
    receipt.gameId = entry->gameId;
    receipt.supported = m12_game_supported(entry->gameId) ? 1 : 0;
    receipt.dataReady =
        M12_AssetStatus_GameAvailable(&state->assetStatus, entry->gameId) ? 1 : 0;
    receipt.versionReady = (gameIndex >= 0 && version && version->matched &&
                            m12_version_architecture_launchable(
                                entry->gameId,
                                (size_t)state->gameOptions[gameIndex].versionIndex))
                               ? 1 : 0;
    receipt.fullStartGraphicsExpected = receipt.supported;
    receipt.expectedStepMask = M12_STARTUP_BOOT_STEP_DATA |
                               M12_STARTUP_BOOT_STEP_VERSION;
    receipt.startupStepCount = 3 + m12_full_start_stage_count(entry->gameId);
    receipt.startupStepReadyCount = 0;
    receipt.startupPathLabel = m12_full_start_path_label(entry->gameId);
    receipt.startupContractExpected = receipt.fullStartGraphicsExpected;
    receipt.startupContractLabel = m12_full_start_contract_label(entry->gameId);
    receipt.packagedCaptureExpected = receipt.fullStartGraphicsExpected;
    receipt.packagedCaptureLabel = m12_full_start_capture_label(entry->gameId);
    if (receipt.fullStartGraphicsExpected) {
        receipt.expectedStepMask |= M12_STARTUP_BOOT_STEP_STARTUP_MENU |
                                    M12_STARTUP_BOOT_STEP_FULL_GRAPHICS;
    }
    if (receipt.startupContractExpected) {
        receipt.expectedStepMask |= M12_STARTUP_BOOT_STEP_CONTRACT;
    }
    if (receipt.packagedCaptureExpected) {
        receipt.expectedStepMask |= M12_STARTUP_BOOT_STEP_CAPTURE;
    }
    if (receipt.dataReady) {
        receipt.startupStepReadyCount++;
        receipt.readyStepMask |= M12_STARTUP_BOOT_STEP_DATA;
    }
    if (receipt.versionReady) {
        receipt.startupStepReadyCount++;
        receipt.readyStepMask |= M12_STARTUP_BOOT_STEP_VERSION;
    }
    receipt.startupMenuReady = receipt.dataReady && receipt.versionReady;
    if (receipt.startupMenuReady) {
        if ((receipt.readyStepMask & M12_STARTUP_BOOT_STEP_STARTUP_MENU) == 0u) {
            receipt.startupStepReadyCount++;
        }
        receipt.readyStepMask |= M12_STARTUP_BOOT_STEP_STARTUP_MENU;
    }
    receipt.fullStartGraphicsReady =
        receipt.fullStartGraphicsExpected && receipt.startupMenuReady;
    if (receipt.fullStartGraphicsReady) {
        receipt.readyStepMask |= M12_STARTUP_BOOT_STEP_FULL_GRAPHICS;
    }
    receipt.startupContractReady =
        receipt.startupContractExpected && receipt.fullStartGraphicsReady;
    if (receipt.startupContractReady) {
        receipt.readyStepMask |= M12_STARTUP_BOOT_STEP_CONTRACT;
    }
    receipt.packagedCaptureReady =
        receipt.packagedCaptureExpected && receipt.startupContractReady;
    if (receipt.packagedCaptureReady) {
        receipt.readyStepMask |= M12_STARTUP_BOOT_STEP_CAPTURE;
    }
    receipt.blockedStepMask = receipt.expectedStepMask & ~receipt.readyStepMask;
    if (receipt.packagedCaptureReady) {
        receipt.startupStepReadyCount = receipt.startupStepCount;
    }

    (void)m12_apply_dm1_hoc_startup_capture_package(state, &receipt);

    if (!receipt.supported) {
        receipt.statusLabel = "UNSUPPORTED";
        receipt.detailLabel = "RUNTIME NOT WIRED";
        receipt.nextStepLabel = "SUPPORTED RUNTIME";
        receipt.activeProofLabel = receipt.nextStepLabel;
        receipt.startupStepReadyCount = 0;
        receipt.readyStepMask = 0u;
        receipt.blockedStepMask = receipt.expectedStepMask;
    } else if (!receipt.dataReady) {
        receipt.statusLabel = "DATA MISSING";
        receipt.detailLabel = M12_AssetStatus_GameHasCompleteHashSet(entry->gameId)
                                  ? "HASHED, BUT FILES ARE MISSING"
                                  : "KNOWN SLOT, HASH COVERAGE STILL GROWING";
        receipt.nextStepLabel = "REQUIRED GAME DATA";
        receipt.activeProofLabel = receipt.nextStepLabel;
    } else if (!receipt.versionReady) {
        receipt.statusLabel = "VERSION MISSING";
        receipt.detailLabel = "SELECTED VERSION IS NOT VERIFIED";
        receipt.nextStepLabel = "SELECTED VERSION";
        receipt.activeProofLabel = receipt.nextStepLabel;
    } else {
        receipt.statusLabel = m12_full_start_ready_status_label(entry->gameId);
        receipt.detailLabel = m12_full_start_ready_detail_label(entry->gameId);
        receipt.nextStepLabel = "READY";
        receipt.activeProofLabel = receipt.packagedCaptureReady
                                       ? receipt.packagedCaptureLabel
                                       : receipt.startupContractLabel;
    }
    m12_boot_readiness_use_m11_title_handoff(state, &receipt);

    *outReadiness = receipt;
    return 1;
}

const char* M12_StartupMenu_GetEntryBootStatusLabel(
    const M12_StartupMenuState* state,
    int entryIndex) {
    M12_StartupBootReadiness receipt;
    if (!M12_StartupMenu_GetBootReadiness(state, entryIndex, &receipt) ||
        !receipt.statusLabel) {
        return "OFFLINE";
    }
    return receipt.statusLabel;
}

const char* M12_StartupMenu_GetEntryBootDetailLabel(
    const M12_StartupMenuState* state,
    int entryIndex) {
    M12_StartupBootReadiness receipt;
    if (!M12_StartupMenu_GetBootReadiness(state, entryIndex, &receipt) ||
        !receipt.detailLabel) {
        return "OFFLINE";
    }
    return receipt.detailLabel;
}

const char* M12_StartupMenu_GetEntryCaptureProofLabel(
    const M12_StartupMenuState* state,
    int entryIndex) {
    M12_StartupBootReadiness receipt;
    if (!M12_StartupMenu_GetBootReadiness(state, entryIndex, &receipt) ||
        !receipt.packagedCaptureLabel) {
        return "PACKAGED CAPTURE PROOF";
    }
    return receipt.packagedCaptureLabel;
}

static int m12_first_matched_version_index_for_game(
    const M12_StartupMenuState* state,
    const char* gameId) {
    int gameIndex;
    int architecture;
    int versionIndex;
    if (!state || !gameId || gameId[0] == '\0') {
        return -1;
    }
    gameIndex = m12_game_slot_from_id(gameId);
    architecture = gameIndex >= 0
        ? state->gameOptions[gameIndex].architectureIndex
        : M12_ARCH_AUTO;
    /* Preserve an explicit edition even when a sibling edition is installed.
     * Scan-time normalization handles stale saved rows before interaction. */
    if (gameIndex >= 0 && gameIndex < 3 && architecture != M12_ARCH_AUTO) {
        int selected = state->gameOptions[gameIndex].versionIndex;
        if (selected >= 0 &&
            M12_AssetStatus_GetVersion(&state->assetStatus, gameId, (size_t)selected) &&
            m12_version_architecture_launchable(gameId, (size_t)selected) &&
            M12_AssetStatus_GetVersionArchitecture(gameId, (size_t)selected) == architecture)
            return -1;
    }
    /* A stale version row may be recovered only within the selected source
     * architecture. AUTO keeps its normal media-priority policy; an explicit
     * platform must never silently launch a different platform's package. */
    versionIndex = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
        &state->assetStatus, gameId, architecture);
    if (versionIndex >= 0 &&
        !m12_version_architecture_launchable(gameId,
                                             (size_t)versionIndex)) {
        return -1;
    }
    return versionIndex;
}

static void m12_boot_readiness_mark_version_ready(M12_StartupBootReadiness* boot) {
    if (!boot || !boot->handled || boot->versionReady) {
        return;
    }
    boot->versionReady = 1;
    boot->readyStepMask |= M12_STARTUP_BOOT_STEP_VERSION;
    if (boot->startupStepReadyCount < boot->startupStepCount) {
        boot->startupStepReadyCount++;
    }
    boot->startupMenuReady = boot->dataReady && boot->versionReady;
    if (boot->startupMenuReady) {
        if ((boot->readyStepMask & M12_STARTUP_BOOT_STEP_STARTUP_MENU) == 0u) {
            boot->startupStepReadyCount++;
        }
        boot->readyStepMask |= M12_STARTUP_BOOT_STEP_STARTUP_MENU;
    }
    boot->fullStartGraphicsReady =
        boot->fullStartGraphicsExpected && boot->startupMenuReady;
    if (boot->fullStartGraphicsReady) {
        boot->readyStepMask |= M12_STARTUP_BOOT_STEP_FULL_GRAPHICS;
    }
    boot->startupContractReady =
        boot->startupContractExpected && boot->fullStartGraphicsReady;
    if (boot->startupContractReady) {
        boot->readyStepMask |= M12_STARTUP_BOOT_STEP_CONTRACT;
    }
    boot->packagedCaptureReady =
        boot->packagedCaptureExpected && boot->startupContractReady;
    if (boot->packagedCaptureReady) {
        boot->readyStepMask |= M12_STARTUP_BOOT_STEP_CAPTURE;
    }
    boot->blockedStepMask = boot->expectedStepMask & ~boot->readyStepMask;
    /* DM1 cannot use the generic package shortcut: HoC capture readiness must
     * come from the DM1 HoC release/app capture receipt.  The caller rebuilds
     * the full boot receipt after auto-selecting a version, so leave this
     * helper conservative for DM1. */
    if (boot->gameId && strcmp(boot->gameId, "dm1") == 0) {
        boot->packagedCaptureReady = 0;
        boot->readyStepMask &= ~M12_STARTUP_BOOT_STEP_CAPTURE;
        boot->blockedStepMask = boot->expectedStepMask & ~boot->readyStepMask;
        return;
    }
    boot->blockedStepMask = boot->expectedStepMask & ~boot->readyStepMask;
    if (boot->packagedCaptureReady) {
        boot->startupStepReadyCount = boot->startupStepCount;
        boot->statusLabel = m12_full_start_ready_status_label(boot->gameId);
        boot->detailLabel = m12_full_start_ready_detail_label(boot->gameId);
        boot->nextStepLabel = "READY";
        boot->activeProofLabel = boot->packagedCaptureLabel;
    }
}

static void m12_boot_readiness_use_m11_title_handoff(
    const M12_StartupMenuState* state,
    M12_StartupBootReadiness* boot) {
    if (!boot || !boot->handled || !boot->supported || !boot->gameId ||
        strcmp(boot->gameId, "dm1") == 0) {
        return;
    }

    /* M12 has no prelaunch presentation receipt for these runtimes. A matched
     * game package admits the authentic M11 title path; only M11 can prove
     * the live graphics, startup contract, and presented capture. */
    boot->fullStartGraphicsReady = 0;
    boot->startupContractReady = 0;
    boot->packagedCaptureReady = 0;
    boot->readyStepMask &= ~(M12_STARTUP_BOOT_STEP_FULL_GRAPHICS |
                             M12_STARTUP_BOOT_STEP_CONTRACT |
                             M12_STARTUP_BOOT_STEP_CAPTURE);
    boot->startupMenuReady = boot->dataReady && boot->versionReady;
    if (boot->startupMenuReady) {
        boot->readyStepMask |= M12_STARTUP_BOOT_STEP_STARTUP_MENU;
    } else {
        boot->readyStepMask &= ~M12_STARTUP_BOOT_STEP_STARTUP_MENU;
    }
    boot->startupStepReadyCount = (boot->dataReady ? 1 : 0) +
                                  (boot->versionReady ? 1 : 0) +
                                  (boot->startupMenuReady ? 1 : 0);
    boot->blockedStepMask = boot->expectedStepMask & ~boot->readyStepMask;

    if (boot->dataReady && boot->versionReady) {
        boot->statusLabel = m12_tr(state, "TITLE START AVAILABLE");
        boot->detailLabel = m12_tr(state, "MENU AND CAPTURE PROOFS NOT READY");
        boot->nextStepLabel = m12_tr(state, "TITLE START");
        boot->activeProofLabel = m12_tr(state, "VERIFIED SOURCE DATA");
    }
}

static int m12_dm1_modern_admitted(const M12_StartupMenuState *state, int gameIndex);
static int s_m12Dm2ModernAvailable;

void M12_StartupMenu_SetDm2ModernAvailable(int available)
{
    s_m12Dm2ModernAvailable = available != 0;
}

int M12_StartupMenu_GetLaunchGate(
    const M12_StartupMenuState* state,
    int entryIndex,
    M12_StartupLaunchGate* outGate) {
    M12_StartupLaunchGate gate;
    const M12_MenuEntry* entry;
    int gameIndex;
    int pmode;
    int m11OwnsStartupProof;

    if (!outGate) {
        return 0;
    }
    memset(&gate, 0, sizeof(gate));
    gate.entryIndex = entryIndex;
    gate.autoSelectedVersionIndex = -1;
    gate.blockedLabel = "OFFLINE";
    gate.blockedDetail = "OFFLINE";

    entry = M12_StartupMenu_GetEntry(state, entryIndex);
    if (!state || !entry || entry->kind != M12_MENU_ENTRY_GAME) {
        *outGate = gate;
        return 1;
    }

    gameIndex = m12_game_slot_from_id(entry->gameId);
    if (gameIndex < 0) {
        *outGate = gate;
        return 1;
    }
    gate.handled = 1;
    m11OwnsStartupProof = entry->gameId && strcmp(entry->gameId, "dm1") != 0;
    (void)M12_StartupMenu_GetBootReadiness(state, entryIndex, &gate.boot);
    gate.rendererReady = M12_StartupMenu_RendererBackendAvailable(
        state->settings.rendererBackendIndex);
    pmode = m12_clamp_index(state->gameOptions[gameIndex].presentationModeIndex,
                            M12_PRESENTATION_MODE_COUNT);
    gate.requestedPresentationMode = pmode;
    gate.resolvedPresentationMode = pmode;
    gate.presentationReady = 1;
    if (pmode == M12_PRESENTATION_V22_MODERN) {
        int modernArtAdmitted = 0;
        if (entry->gameId && strcmp(entry->gameId, "dm1") == 0) {
            modernArtAdmitted = m12_dm1_modern_admitted(state, gameIndex);
        } else if (entry->gameId && strcmp(entry->gameId, "csb") == 0) {
#ifdef FIRESTAFF_CSB_V22_GL
            modernArtAdmitted = csb_f31_3d_launch_available(
                &state->assetStatus, state->gameOptions[gameIndex].versionIndex,
                state->gameOptions[gameIndex].architectureIndex);
#else
            modernArtAdmitted = 0;
#endif
        } else if (entry->gameId && strcmp(entry->gameId, "theron") == 0) {
            /* The native frontend presents the authenticated VDC raster
             * through the host resolution and scale-filter pipeline. */
            modernArtAdmitted = 1;
        } else if (entry->gameId && strcmp(entry->gameId, "dm2") == 0) {
            /* The 3D view is drawn from the game's own map and pictures, so
             * it only needs a host renderer. */
            modernArtAdmitted = s_m12Dm2ModernAvailable;
        } else {
            /* Nexus's current V2.2 path has no admitted game-owned
             * finished-real art pack. */
            modernArtAdmitted = 0;
        }
        if (!modernArtAdmitted) {
            /* V2.2 is a presentation preference, not a reason to block an
             * otherwise valid game start. Match the direct CLI and runtime
             * fallback chain until this game's reviewed art pack is admitted. */
            gate.resolvedPresentationMode = M12_PRESENTATION_V21_UPSCALED;
            gate.presentationFallback = 1;
        }
        gate.presentationReady = modernArtAdmitted || gate.presentationFallback;
    }
    gate.dataReady = gate.boot.dataReady;
    if ((state->deferredScanPending || state->deferredScanActive) &&
        (!entry->gameId ||
         !(state->deferredScanCompletedGameMask &
           m12_deferred_game_bit(entry->gameId)))) {
        gate.dataReady = gate.boot.dataReady = 0;
        gate.boot.statusLabel = m12_tr(state, "SCANNING GAME DATA");
        gate.boot.detailLabel = m12_tr(state,
                                       "CHECKING ORIGINAL FILE CANDIDATES");
    }
    if (entry->sourceKind==M12_MENU_SOURCE_BUILTIN_CATALOG &&
        entry->gameId && strcmp(entry->gameId,"dm1")==0 &&
        (state->assetStatus.dm1DungeonLanguage!=m12_dm1_dungeon_language(state) ||
         state->dm1LanguageRescanPending)) {
        gate.dataReady=gate.boot.dataReady=0;
        gate.boot.statusLabel=m12_tr(state,
            state->dataDirScanJob || state->dm1LanguageRescanPending ? "SCANNING GAME DATA" :
            state->dataDirScanCancelled ? "DATA SCAN CANCELLED" : "DATA SCAN FAILED");
        gate.boot.detailLabel=m12_tr(state,"GAME AVAILABILITY WAS NOT UPDATED");
    }
    gate.versionReady = gate.boot.versionReady;
    gate.fullStartGraphicsReady = gate.boot.fullStartGraphicsReady;
    gate.startupContractReady = gate.boot.startupContractReady;
    gate.packagedCaptureReady = gate.boot.packagedCaptureReady;
    if (!gate.versionReady && gate.dataReady && entry->gameId) {
        gate.autoSelectedVersionIndex =
            m12_first_matched_version_index_for_game(state, entry->gameId);
        if (gate.autoSelectedVersionIndex >= 0) {
            gate.versionReady = 1;
            m12_boot_readiness_mark_version_ready(&gate.boot);
            (void)m12_apply_dm1_hoc_startup_capture_package(state,
                                                            &gate.boot);
            m12_boot_readiness_use_m11_title_handoff(state, &gate.boot);
            gate.fullStartGraphicsReady = gate.boot.fullStartGraphicsReady;
            gate.startupContractReady = gate.boot.startupContractReady;
            gate.packagedCaptureReady = gate.boot.packagedCaptureReady;
        }
    }
    if (m11OwnsStartupProof && gate.dataReady && gate.versionReady) {
        m12_boot_readiness_use_m11_title_handoff(state, &gate.boot);
        gate.fullStartGraphicsReady = 0;
        gate.startupContractReady = 0;
        gate.packagedCaptureReady = 0;
    }

    if (!gate.dataReady) {
        /* Missing source data must win over presentation-mode diagnostics.
         * The user needs the actual Nexus ISO/BIN/CUE recovery path, not a
         * misleading V2.2 or renderer message. */
        gate.blockedLabel = gate.boot.statusLabel;
        gate.blockedDetail = gate.boot.detailLabel;
    } else if (!gate.boot.supported) {
        gate.blockedLabel = "RUNTIME NOT READY";
        gate.blockedDetail = gate.boot.statusLabel;
    } else if (!gate.presentationReady) {
        gate.blockedLabel = "PRESENTATION NOT READY";
        gate.blockedDetail = "V2.2 MODERN IS NOT LAUNCHABLE FOR THIS GAME";
    } else if (!gate.rendererReady) {
        gate.blockedLabel = m12_text(state, M12_TEXT_RENDERER_BACKEND_UNAVAILABLE);
        gate.blockedDetail = M12_StartupMenu_GetRendererBackendLabel(state);
    } else if (!gate.versionReady) {
        gate.blockedLabel = "SELECTED VERSION NOT FOUND";
        gate.blockedDetail = m12_selected_version_label(state, gameIndex, 0);
    /* M11 owns authentic startup presentation for every game except DM1's
     * separately imported HoC proof. Data/version verification admits the
     * title handoff; M11's runtime receipts gate later menu/game transitions. */
    } else if (!m11OwnsStartupProof &&
               gate.boot.startupContractExpected &&
               !gate.startupContractReady) {
        gate.blockedLabel = "STARTUP PROOF MISSING";
        gate.blockedDetail = gate.boot.startupContractLabel;
    } else {
        gate.canLaunch = 1;
        gate.blockedLabel = (m11OwnsStartupProof &&
                             !gate.packagedCaptureReady)
                                ? m12_tr(state, "TITLE START AVAILABLE")
                                : "READY TO LAUNCH";
        gate.blockedDetail = (m11OwnsStartupProof &&
                              !gate.packagedCaptureReady)
            ? m12_tr(state, "VERIFIED TITLE START; MENU AND CAPTURE STILL GATED")
            :
            (entry->gameId && strcmp(entry->gameId, "dm1") == 0 &&
             gate.boot.packagedCaptureExpected &&
             !gate.packagedCaptureReady)
                ? "DM1 HOC CAPTURE WILL BE PROVEN AFTER FIRST PRESENT"
                : (gate.boot.activeProofLabel
                       ? gate.boot.activeProofLabel
                       : gate.boot.startupPathLabel);
    }

    *outGate = gate;
    return 1;
}

static int m12_dm1_modern_admitted(const M12_StartupMenuState *state, int gameIndex)
{
    const int selected = state->gameOptions[gameIndex].versionIndex;
    const M12_AssetVersionStatus *version = selected >= 0
        ? M12_AssetStatus_GetVersion(&state->assetStatus, "dm1", (size_t)selected)
        : M12_AssetStatus_GetFirstMatchedVersion(&state->assetStatus, "dm1");
    DM1_V22_RealArtRuntimeGate_PC34 gate;
    const char *data_dir;
    if (!version || !version->matched)
        version = M12_AssetStatus_GetFirstMatchedVersion(&state->assetStatus, "dm1");
    if (version && version->matched && dm1_modern_source_admitted_pc34(version->matchedMd5))
        return 1;
    data_dir = M12_AssetStatus_GetRuntimeDataDir(&state->assetStatus, "dm1");
    return data_dir && dm1_v22_real_art_runtime_gate_refresh_pc34(data_dir, &gate);
}

const char* M12_StartupMenu_GetEntryLaunchStatusLabel(
    const M12_StartupMenuState* state,
    int entryIndex) {
    M12_StartupLaunchGate gate;
    if (!M12_StartupMenu_GetLaunchGate(state, entryIndex, &gate) ||
        !gate.blockedLabel) {
        return "OFFLINE";
    }
    return gate.blockedLabel;
}

const char* M12_StartupMenu_GetEntryLaunchDetailLabel(
    const M12_StartupMenuState* state,
    int entryIndex) {
    M12_StartupLaunchGate gate;
    if (!M12_StartupMenu_GetLaunchGate(state, entryIndex, &gate) ||
        !gate.blockedDetail) {
        return "OFFLINE";
    }
    return gate.blockedDetail;
}

static const char *g_game_mode_labels[M12_GAME_MODE_COUNT] = {
    _("New Game (Original)"),
    _("New Game (Original + Filters)"),
    _("New Game (Original 10x Upscale)"),
    _("Continue Saved Game"),
    _("New Game (Modern Graphics)")
};

static const int g_game_mode_available[M12_GAME_MODE_COUNT] = {
    1, 0, 0, 1, 0  /* V2.0/V2.1/V2.2 grayed out until built */
};

static const char *g_extras_labels[M12_EXTRAS_COUNT] = {
    /* 0 M12_EXTRAS_MUSEUM    */ _("Museum of Lore"),
    /* 1 M12_EXTRAS_MANUAL    */ _("Manual / Docs"),
    /* 2 M12_EXTRAS_BESTIARY  */ _("Bestiary"),
    /* 3 M12_EXTRAS_SPELLS    */ _("Spell Reference"),
    /* 4 M12_EXTRAS_MAP_VIEWER*/ _("Map Viewer"),
    /* 5 M12_EXTRAS_ITEMS     */ _("Item Encyclopedia"),
    /* 6 M12_EXTRAS_CHANGELOG */ _("Changelog"),
    /* 7 M12_EXTRAS_SCREENSHOTS*/ _("Screenshot Gallery"),
};

static const int g_extras_available[M12_EXTRAS_COUNT] = {
    1, /* museum */
    1, /* manual — opens docs URL */
    1, /* bestiary — wired in v2.7.14 (was stub) */
    0, /* spells — no data source yet */
    0, /* map viewer — no data source yet */
    1, /* items — wired in v2.7.14 (was stub) */
    1, /* changelog */
    1  /* screenshots — wired in v2.7.14 (was stub) */
};

static void m12_show_unavailable_extra_popup(M12_StartupMenuState* state,
                                             int extrasIndex) {
    char line1[128];
    const char* label;
    if (!state) {
        return;
    }
    extrasIndex = m12_clamp_index(extrasIndex, M12_EXTRAS_COUNT);
    label = g_extras_labels[extrasIndex] ? g_extras_labels[extrasIndex] : "EXTRA";
    snprintf(line1, sizeof(line1), "%s", m12_tr(state, label));
    state->launchRequested = 0;
    state->quickResumeLaunchRequested = 0;
    m12_enter_message_view(state);
    m12_set_buffered_message(state,
                             line1,
                             m12_tr(state, "NO DATA SOURCE YET"),
                             m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
}

static void m12_draw_menu_item(unsigned char *fb, int fw, int fh,
    int x, int y, const char *label, const char *tag,
    int selected, int available, int index)
{
    (void)index;  /* caller index not needed for label/tag rendering */
    M12_TextStyle labelStyle = g_textSmall;
    M12_TextStyle tagStyle = g_textSmall;
    char prefix[4];

    /* Selection indicator */
    if (selected && available) {
        m12_fill_rect(fb, fw, fh, x - 4, y - 2, fw / 2, 22, M12_COLOR_NAVY);
        prefix[0] = '>';
        prefix[1] = ' ';
        prefix[2] = 0;
        labelStyle.color = M12_COLOR_WHITE;
    } else {
        prefix[0] = ' ';
        prefix[1] = ' ';
        prefix[2] = 0;
        labelStyle.color = available ? M12_COLOR_LIGHT_GRAY : M12_COLOR_DARK_GRAY;
    }
    tagStyle.color = available ? M12_COLOR_LIGHT_CYAN : M12_COLOR_DARK_GRAY;

    /* Draw prefix + label */
    m12_draw_text(fb, fw, fh, x, y, prefix, &labelStyle);
    m12_draw_text(fb, fw, fh, x + 16, y, label, &labelStyle);

    /* Draw tag on right side */
    if (tag) {
        m12_draw_text(fb, fw, fh, x + fw / 3, y, tag, &tagStyle);
    }
}

static void __attribute__((unused)) m12_draw_redesigned_main_menu (const M12_StartupMenuState *state,
    unsigned char *fb, int fw, int fh)
{
    int margin = fw / 20;
    int centerY = fh / 3;
    int itemH = 28;
    int i;

    /* Title */
    m12_draw_text(fb, fw, fh, margin, margin + 10,
        "FIRESTAFF", &g_textTitleShadow);
    m12_draw_text(fb, fw, fh, margin, margin + 48,
        "Dungeon Master Collection", &g_textSmallAccent);

    /* Separator line */
    m12_fill_rect(fb, fw, fh, margin, centerY - 10, fw - margin * 2, 1, M12_COLOR_DARK_GRAY);

    /* Menu items */
    for (i = 0; i < M12_MAIN_MENU_COUNT; i++) {
        int y = centerY + i * itemH;
        m12_draw_menu_item(fb, fw, fh, margin + 20, y,
            m12_localized_main_label(i), NULL,
            (int)state->mainMenuSelected == i, 1, i);

        /* Description under selected item */
        if ((int)state->mainMenuSelected == i) {
            M12_TextStyle descStyle = g_textSmall;
            descStyle.color = M12_COLOR_LIGHT_GRAY;
            m12_draw_text(fb, fw, fh, margin + 36, y + 14,
                m12_tr(state, g_main_menu_descriptions[i]), &descStyle);
        }
    }

    /* Footer */
    m12_draw_text(fb, fw, fh, margin, fh - 24,
        m12_tr(state, "Up/Down Navigate  |  Enter Select"), &g_textSmallMuted);
}

static void __attribute__((unused)) m12_draw_game_select (const M12_StartupMenuState *state,
    unsigned char *fb, int fw, int fh)
{
    int margin = fw / 20;
    int startY = fh / 4;
    int itemH = 32;
    int i;

    m12_draw_text(fb, fw, fh, margin, margin + 10,
        fs_l10n_get(FS_STR_SELECT_GAME), &g_textMediumShadow);

    for (i = 0; i < M12_GAME_SELECT_COUNT; i++) {
        int y = startY + i * itemH;
        int available = m12_game_select_available_for_state(state, i);
        m12_draw_menu_item(fb, fw, fh, margin + 20, y,
            m12_tr(state, g_game_select_labels[i]), m12_tr(state, m12_game_tag(state, i)),
            (int)state->gameSelectSelected == i,
            available, i);
    }

    m12_draw_text(fb, fw, fh, margin, fh - 24,
        m12_tr(state, "Escape Back  |  Up/Down Navigate  |  Enter Select"), &g_textSmallMuted);
}

static void __attribute__((unused)) m12_draw_game_mode (const M12_StartupMenuState *state,
    unsigned char *fb, int fw, int fh)
{
    int margin = fw / 20;
    int startY = fh / 4;
    int itemH = 32;
    int i;
    const char *game_name = _("DUNGEON MASTER");

    if (state->selectedGameId == M12_GAME_SELECT_CSB) game_name = _("CHAOS STRIKES BACK");

    m12_draw_text(fb, fw, fh, margin, margin + 10,
        m12_tr(state, game_name), &g_textMediumShadow);

    for (i = 0; i < M12_GAME_MODE_COUNT; i++) {
        int y = startY + i * itemH;
        int avail = g_game_mode_available[i];
        /* Continue only available if save exists */
        if (i == M12_GAME_MODE_CONTINUE && !state->quickResumeAvailable) avail = 0;
        m12_draw_menu_item(fb, fw, fh, margin + 20, y,
            m12_tr(state, g_game_mode_labels[i]),
            avail ? NULL : fs_l10n_get(FS_STR_COMING_SOON),
            (int)state->gameModeSelected == i, avail, i);
    }

    m12_draw_text(fb, fw, fh, margin, fh - 24,
        m12_tr(state, "Escape Back  |  Up/Down Navigate  |  Enter Start"), &g_textSmallMuted);
}

static void __attribute__((unused)) m12_draw_extras_menu (const M12_StartupMenuState *state,
    unsigned char *fb, int fw, int fh)
{
    int margin = fw / 20;
    int startY = fh / 5;
    int itemH = 26;
    int i;

    m12_draw_text(fb, fw, fh, margin, margin + 10,
        fs_l10n_get(FS_STR_EXTRAS), &g_textMediumShadow);

    for (i = 0; i < M12_EXTRAS_COUNT; i++) {
        int y = startY + i * itemH;
        m12_draw_menu_item(fb, fw, fh, margin + 20, y,
            m12_localized_extras_label(i),
            g_extras_available[i] ? NULL : fs_l10n_get(FS_STR_COMING_SOON),
            (int)state->extrasSelected == i,
            g_extras_available[i], i);
    }

    m12_draw_text(fb, fw, fh, margin, fh - 24,
        m12_tr(state, "Escape Back  |  Up/Down Navigate  |  Enter Open"), &g_textSmallMuted);
}

static const char* m12_ext_settings_value_for_row(
    const M12_StartupMenuState *state,
    const M12_ExtSettingsRow *row)
{
    if (!row || !row->label) {
        return "";
    }
    if (strcmp(row->label, "RetroAchievements") == 0) {
        return M12_StartupMenu_GetSettingsValue(state, M12_SETTINGS_ROW_RETROACHIEVEMENTS);
    }
    if (strcmp(row->label, "RetroAchievements Hardcore") == 0 ||
        strcmp(row->label, "RA Hardcore") == 0) {
        return M12_StartupMenu_GetSettingsValue(state, M12_SETTINGS_ROW_RA_HARDCORE);
    }
    if (strcmp(row->label, "RetroAchievements Username") == 0 ||
        strcmp(row->label, "RA Username") == 0) {
        return M12_StartupMenu_GetSettingsValue(state, M12_SETTINGS_ROW_RA_USERNAME);
    }
    if (strcmp(row->label, "RetroAchievements API Token") == 0 ||
        strcmp(row->label, "RA API Token") == 0) {
        return M12_StartupMenu_GetSettingsValue(state, M12_SETTINGS_ROW_RA_TOKEN);
    }
    if (strcmp(row->label, "RetroAchievements Endpoint") == 0) {
        return M12_StartupMenu_GetSettingsValue(state, M12_SETTINGS_ROW_RA_ENDPOINT);
    }
    return m12_tr(state, row->value);
}

static void __attribute__((unused)) m12_draw_tabbed_settings_view (const M12_StartupMenuState *state,
    unsigned char *framebuffer, int fw, int fh)
{
    int tab = state->settingsTabIndex;
    int sel = state->settingsTabRowIndex;
    int margin = fw / 30;
    int tabY, contentY, tabW, tabX, rowY, rowH, visRows, firstRow, row, i;
    int tabCount = m12_ext_settings_count_for_tab(tab);

    if (margin < 12) margin = 12;
    tabY = 52;
    contentY = tabY + 28;
    tabW = (fw - margin * 2) / M12_SETTINGS_TAB_COUNT;
    rowH = 24;
    visRows = (fh - contentY - 40) / rowH;
    if (visRows < 4) visRows = 4;
    if (visRows > tabCount) visRows = tabCount;

    /* Draw title */
    m12_draw_text(framebuffer, fw, fh, margin + 8, margin + 8,
        fs_l10n_get(FS_STR_SETTINGS), &g_textTitleShadow);

    /* Draw tab bar */
    for (i = 0; i < M12_SETTINGS_TAB_COUNT; i++) {
        tabX = margin + i * tabW;
        m12_draw_frame(framebuffer, fw, fh, tabX, tabY, tabW - 2, 22,
            (i == tab) ? M12_COLOR_LIGHT_BLUE : M12_COLOR_DARK_GRAY,
            (i == tab) ? M12_COLOR_NAVY : M12_COLOR_BLACK);
        m12_draw_text(framebuffer, fw, fh, tabX + 8, tabY + 4,
            m12_tr(state, m12_settings_tab_labels[i]),
            (i == tab) ? &g_textSmallShadow : &g_textSmall);
    }

    /* Draw content panel */
    m12_draw_frame(framebuffer, fw, fh,
        margin, contentY, fw - margin * 2, fh - contentY - 20,
        M12_COLOR_DARK_GRAY, M12_COLOR_BLACK);

    /* Scroll calculation */
    firstRow = sel - visRows / 2;
    if (firstRow < 0) firstRow = 0;
    if (firstRow > tabCount - visRows) firstRow = tabCount - visRows;
    if (firstRow < 0) firstRow = 0;

    /* Draw rows for current tab */
    rowY = contentY + 12;
    for (row = firstRow; row < tabCount && row < firstRow + visRows; row++) {
        const M12_ExtSettingsRow *r = m12_ext_settings_get_in_tab(tab, row);
        int isSelected = (row == sel);
        int labelColor, valueColor;

        if (!r) continue;

        if (!r->implemented) {
            /* Grayed out — not yet implemented */
            labelColor = M12_COLOR_DARK_GRAY;
            valueColor = M12_COLOR_DARK_GRAY;
        } else if (isSelected) {
            labelColor = M12_COLOR_WHITE;
            valueColor = M12_COLOR_YELLOW;
        } else {
            labelColor = M12_COLOR_LIGHT_GRAY;
            valueColor = M12_COLOR_LIGHT_CYAN;
        }

        /* Selection highlight */
        if (isSelected) {
            m12_fill_rect(framebuffer, fw, fh,
                margin + 4, rowY - 2, fw - margin * 2 - 8, rowH,
                M12_COLOR_NAVY);
        }

        /* Label */
        {
            M12_TextStyle style = g_textSmall;
            style.color = labelColor;
            m12_draw_text(framebuffer, fw, fh,
                margin + 16, rowY + 2, m12_tr(state, r->label), &style);
        }

        /* Value (right-aligned) */
        {
            M12_TextStyle style = g_textSmall;
            style.color = valueColor;
            m12_draw_text(framebuffer, fw, fh,
                fw - margin - 120, rowY + 2,
                m12_ext_settings_value_for_row(state, r), &style);
        }

        /* Gray out indicator */
        if (!r->implemented) {
            M12_TextStyle style = g_textSmall;
            style.color = M12_COLOR_DARK_GRAY;
            m12_draw_text(framebuffer, fw, fh,
                fw - margin - 40, rowY + 2, "(v2.2)", &style);
        }

        rowY += rowH;
    }

    /* Scroll indicator */
    if (tabCount > visRows) {
        char scrollTxt[32];
        M12_TextStyle style = g_textSmall;
        style.color = M12_COLOR_DARK_GRAY;
        snprintf(scrollTxt, sizeof(scrollTxt), "%d/%d", sel + 1, tabCount);
        m12_draw_text(framebuffer, fw, fh,
            fw - margin - 60, fh - 32, scrollTxt, &style);
    }

    /* Tab navigation hint */
        m12_draw_text(framebuffer, fw, fh,
            margin + 8, fh - 32,
        m12_tr(state, "< > Switch tab   Up/Down Navigate   Enter Change"),
        &g_textSmall);
}

static void m12_draw_settings_view(const M12_StartupMenuState* state,
                                   unsigned char* framebuffer,
                                   int framebufferWidth,
                                   int framebufferHeight) {
    M12_MenuEntry settingsCard = {
        .title = _("SETTINGS"),
        .gameId = NULL,
        .kind = M12_MENU_ENTRY_SETTINGS,
        .sourceKind = M12_MENU_SOURCE_SYSTEM,
        .available = 1
    };
    m12_draw_title(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   state,
                   m12_text(state, M12_TEXT_EYEBROW),
                   m12_text(state, M12_TEXT_SETTINGS_TITLE));
    m12_draw_box_art(state,
                     framebuffer,
                     framebufferWidth,
                     framebufferHeight,
                     &settingsCard,
                     NULL);
    {
        int panelTop = 54;
        int rowY = 70;
        int rowHeight = m12_menu_row_settings_classic_pitch(state->settings.fontScale);
        int visibleRows = m12_menu_row_settings_classic_visible_rows(state->settings.fontScale);
        int firstRow = state->settingsSelectedIndex - (visibleRows / 2);
        int row;
        int lastGroup = -1;
        if (firstRow < 0) {
            firstRow = 0;
        }
        if (firstRow > M12_SETTINGS_ROW_COUNT - visibleRows) {
            firstRow = M12_SETTINGS_ROW_COUNT - visibleRows;
        }
        if (firstRow < 0) {
            firstRow = 0;
        }
        m12_draw_frame(framebuffer,
                       framebufferWidth,
                       framebufferHeight,
                       118,
                       56,
                       188,
                       120,
                       M12_COLOR_DARK_GRAY,
                       M12_COLOR_BLACK);
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      126,
                      panelTop,
                      m12_text(state, M12_TEXT_PERSISTED_OPTIONS),
                      &g_textSmallAccent);
        for (row = firstRow; row < M12_SETTINGS_ROW_COUNT && row < firstRow + visibleRows; ++row) {
            if (row == M12_SETTINGS_ROW_RESERVED_WAS) continue;
            int groupStart = m12_settings_group_starts(row);
            if (groupStart || row == firstRow) {
                const char* group = m12_settings_group_label(state, row);
                int groupId = row;
                if (row > M12_SETTINGS_ROW_LANGUAGE && row <= M12_SETTINGS_ROW_GRAPHICS) groupId = M12_SETTINGS_ROW_GRAPHICS;
                else if (row > M12_SETTINGS_ROW_GRAPHICS && row <= M12_SETTINGS_ROW_VIEWPORT_STYLE) groupId = M12_SETTINGS_ROW_RENDERER_BACKEND;
                else if (row > M12_SETTINGS_ROW_VIEWPORT_STYLE && row <= M12_SETTINGS_ROW_SMOOTH_TURN_PAN) groupId = M12_SETTINGS_ROW_INPUT_MODE;
                else if (row > M12_SETTINGS_ROW_SMOOTH_TURN_PAN && row <= M12_SETTINGS_ROW_DATA_STATUS) groupId = M12_SETTINGS_ROW_DATA_DIR;
                else if (row > M12_SETTINGS_ROW_DATA_STATUS && row <= M12_SETTINGS_ROW_DEVELOPER_GATES) groupId = M12_SETTINGS_ROW_DEBUG_OVERLAY;
                else if (row > M12_SETTINGS_ROW_DEVELOPER_GATES && row <= M12_SETTINGS_ROW_AUDIO_MUTED) groupId = M12_SETTINGS_ROW_AUDIO_MASTER;
                else if (row > M12_SETTINGS_ROW_AUDIO_MUTED && row <= M12_SETTINGS_ROW_AUTO_PAUSE) groupId = M12_SETTINGS_ROW_FONT_SCALE;
                else if (row > M12_SETTINGS_ROW_AUTO_PAUSE && row <= M12_SETTINGS_ROW_RA_ENDPOINT) groupId = M12_SETTINGS_ROW_RETROACHIEVEMENTS;
                else if (row > M12_SETTINGS_ROW_RA_ENDPOINT) groupId = M12_SETTINGS_ROW_THEME;
                if (groupId != lastGroup) {
                    m12_draw_text(framebuffer,
                                  framebufferWidth,
                                  framebufferHeight,
                                  126,
                                  rowY - 8,
                                  group,
                                  &g_textSmallAccent);
                    lastGroup = groupId;
                }
            }
            m12_draw_settings_row(framebuffer,
                                  framebufferWidth,
                                  framebufferHeight,
                                  rowY,
                                  M12_StartupMenu_GetSettingsLabel(state, row),
                                  M12_StartupMenu_GetSettingsValue(state, row),
                                  state->settingsSelectedIndex == row,
                                  state->settings.languageIndex,
                                  row == M12_SETTINGS_ROW_LANGUAGE);
            rowY += rowHeight;
        }
    }
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   18,
                   190,
                   framebufferWidth - 36,
                   10,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  24,
                  193,
                  m12_text(state, M12_TEXT_SETTINGS_SAVED),
                  &g_textSmallMuted);
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    m12_text(state, M12_TEXT_SETTINGS_FOOTER));
}

static void m12_draw_message_view(const M12_StartupMenuState* state,
                                  unsigned char* framebuffer,
                                  int framebufferWidth,
                                  int framebufferHeight) {
    unsigned char messageColor = M12_COLOR_GREEN;
    const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(state, state->activatedIndex);

    if (entry && !entry->available) {
        messageColor = M12_COLOR_LIGHT_RED;
    }

    m12_draw_title(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   state,
                   m12_text(state, M12_TEXT_EYEBROW),
                   m12_text(state, M12_TEXT_STATUS));
    m12_draw_box_art(state,
                     framebuffer,
                     framebufferWidth,
                     framebufferHeight,
                     entry,
                     (state->activatedIndex >= 0 && state->activatedIndex < m12_entry_count())
                         ? &state->cardArt[state->activatedIndex]
                         : NULL);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   118,
                   74,
                   188,
                   88,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           90,
                           state->messageLine1,
                           &(M12_TextStyle){1, 1, messageColor, 1, 1, M12_COLOR_BLACK});
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           112,
                           state->messageLine2,
                           &g_textSmallShadow);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           134,
                           state->messageLine3,
                           &g_textSmallMuted);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   180,
                   146,
                   64,
                   16,
                   M12_COLOR_YELLOW,
                   M12_COLOR_BLACK);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           150,
                           state->dataDirScanActive ? "CANCEL" : "OK",
                           &g_textSmallAccent);
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    m12_text(state, M12_TEXT_MESSAGE_FOOTER));
}

static int m12_is_original_sparse_path(const M12_StartupMenuState* state) {
    return M12_StartupMenu_GetPresentationMode(state) == M12_PRESENTATION_V1_ORIGINAL;
}

static void m12_draw_sparse_menu_row(unsigned char* framebuffer,
                                     int framebufferWidth,
                                     int framebufferHeight,
                                     int x,
                                     int y,
                                     const char* label,
                                     int selected) {
    if (selected) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      x - 10,
                      y,
                      ">",
                      &g_textSmallShadow);
    }
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x,
                  y,
                  label,
                  selected ? &g_textSmallShadow : &g_textSmallMuted);
}

static void m12_draw_sparse_main_view(const M12_StartupMenuState* state,
                                      unsigned char* framebuffer,
                                      int framebufferWidth,
                                      int framebufferHeight) {
    int centerX = framebufferWidth / 2;
    int phase = (int)(state->frameTick / 16U);
    int titleY = 88;
    int menuX = centerX - 44;
    int menuY = 108;
    const char* languageCode = m12_settings_value_language(state);

    m12_put_pixel(framebuffer, framebufferWidth, framebufferHeight, 0, 0, M12_COLOR_DARK_GRAY);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  centerX - 62,
                  titleY - 10,
                  124,
                  10,
                  M12_COLOR_DARK_GRAY);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  centerX - 54,
                  titleY + 18,
                  108,
                  34,
                  M12_COLOR_DARK_GRAY);

    if (phase >= 0) {
        m12_draw_centered_text(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               titleY,
                               _("DUNGEON MASTER"),
                               &g_textMediumShadow);
    }
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           titleY + 22,
                           languageCode,
                           &g_textSmallMuted);
    if (phase >= 1) {
        m12_draw_centered_text(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               titleY + 10,
                               _("CHAOS STRIKES BACK"),
                               &g_textSmallMuted);
    }
    if (phase >= 2) {
        int entryCount = m12_entry_count();
        int totalRows = entryCount + (state->quickResumeAvailable ? 1 : 0);
        int maxRows = phase >= 3 ? totalRows : 2;
        int i;
        {
            int selectedRow = state->selectedIndex +
                (state->quickResumeAvailable ? 1 : 0);
            if (phase >= 2 && selectedRow >= maxRows && selectedRow < totalRows) {
                maxRows = selectedRow + 1;
            }
        }
        if (maxRows > totalRows) {
            maxRows = totalRows;
        }
        for (i = 0; i < maxRows; ++i) {
            if (state->quickResumeAvailable && i == 0) {
                m12_draw_sparse_menu_row(framebuffer,
                                         framebufferWidth,
                                         framebufferHeight,
                                         menuX,
                                         menuY + i * 10,
                                         "CONTINUE",
                                         state->selectedIndex == -1);
                continue;
            }
            {
                int entryIndex = i - (state->quickResumeAvailable ? 1 : 0);
                m12_draw_sparse_menu_row(framebuffer,
                                         framebufferWidth,
                                         framebufferHeight,
                                         menuX,
                                         menuY + i * 10,
                                         state->entries[entryIndex].title,
                                         entryIndex == state->selectedIndex);
            }
        }
        m12_draw_centered_text(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               menuY + maxRows * 10 + 8,
                               languageCode,
                               &g_textSmallMuted);
    }
}

static void m12_draw_sparse_center_box(unsigned char* framebuffer,
                                       int framebufferWidth,
                                       int framebufferHeight,
                                       int boxWidth,
                                       int boxHeight,
                                       const char* line1,
                                       const char* line2,
                                       const char* line3,
                                       unsigned char line1Color) {
    int x = (framebufferWidth - boxWidth) / 2;
    int y = (framebufferHeight - boxHeight) / 2;
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   boxWidth,
                   boxHeight,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    if (line1 && line1[0] != '\0') {
        m12_draw_centered_text(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               y + 16,
                               line1,
                               &(M12_TextStyle){1, 1, line1Color, 0, 0, M12_COLOR_BLACK});
    }
    if (line2 && line2[0] != '\0') {
        m12_draw_centered_text(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               y + 28,
                               line2,
                               &g_textSmallShadow);
    }
    if (line3 && line3[0] != '\0') {
        m12_draw_centered_text(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               y + 40,
                               line3,
                               &g_textSmallMuted);
    }
}

static void m12_draw_sparse_settings_view(const M12_StartupMenuState* state,
                                          unsigned char* framebuffer,
                                          int framebufferWidth,
                                          int framebufferHeight) {
    char line2[64];
    char line3[64];
    snprintf(line2, sizeof(line2), "%s  %s", m12_tr(state, "LANGUAGE"),
             m12_settings_value_language(state));
    snprintf(line3, sizeof(line3), "%s  %s", m12_tr(state, "GRAPHICS"),
             m12_settings_value_graphics(state));
    m12_draw_sparse_center_box(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               168,
                               56,
                               "SETTINGS",
                               line2,
                               line3,
                               M12_COLOR_WHITE);
}

static void m12_draw_sparse_game_options_view(const M12_StartupMenuState* state,
                                              unsigned char* framebuffer,
                                              int framebufferWidth,
                                              int framebufferHeight) {
    const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(state, state->activatedIndex);
    char line2[64];
    if (entry && entry->kind == M12_MENU_ENTRY_GAME &&
        state->gameCardFlowStage < 2) {
        m12_draw_game_card_flow_view(state, framebuffer, framebufferWidth,
                                     framebufferHeight, entry);
        return;
    }
    snprintf(line2, sizeof(line2), "PATCH  %s", m12_tr(state, "UNAVAILABLE"));
    m12_draw_sparse_center_box(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               188,
                               56,
                               entry ? entry->title : "GAME OPTIONS",
                               line2,
                               "ENTER LAUNCH   ESC BACK",
                               M12_COLOR_WHITE);
}

static void m12_draw_sparse_changelog_view(const M12_StartupMenuState* state,
                                           unsigned char* framebuffer,
                                           int framebufferWidth,
                                           int framebufferHeight) {
    const char* versionLine = M12_Changelog_VersionString();
    int scrollOff = state ? state->changelog.scrollOffset : 0;
    int lineCount = M12_Changelog_LineCount();
    int visible = M12_CHANGELOG_VISIBLE_LINES;
    int i;
    char titleBuf[48];
    const char* line;
    (void)framebufferWidth;
    (void)framebufferHeight;
    (void)framebuffer;
    snprintf(titleBuf, sizeof(titleBuf), "FIRESTAFF V%s", versionLine);
    if (visible > lineCount) {
        visible = lineCount;
    }
    m12_draw_sparse_center_box(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               218,
                               70,
                               titleBuf,
                               (scrollOff < lineCount) ? M12_Changelog_GetLine(scrollOff) : "",
                               "UP/DOWN SCROLL   ESC BACK",
                               M12_COLOR_WHITE);
    (void)i;
    (void)line;
}

static void m12_draw_sparse_museum_view(const M12_StartupMenuState* state,
                                        unsigned char* framebuffer,
                                        int framebufferWidth,
                                        int framebufferHeight) {
    int categoryIndex = m12_clamp_index(state ? state->museumSelectedIndex : 0,
                                        M12_MUSEUM_CATEGORY_COUNT);
    const M12_MuseumCategory* category = &g_museumCategories[categoryIndex];
    int pageIndex = m12_clamp_index(state ? state->museumPageIndex : 0,
                                    category->pageCount);
    m12_draw_sparse_center_box(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               218,
                               70,
                               category->title,
                               category->pages[pageIndex][0],
                               "ARROWS NAVIGATE   ESC BACK",
                               M12_COLOR_WHITE);
}

static void m12_draw_sparse_manual_docs_view(unsigned char* framebuffer,
                                             int framebufferWidth,
                                             int framebufferHeight) {
    m12_draw_sparse_center_box(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               218,
                               70,
                               "MANUAL / DOCS",
                               "README  DATA  GAP LIST",
                               "ESC BACK",
                               M12_COLOR_WHITE);
}

static void m12_draw_sparse_message_view(const M12_StartupMenuState* state,
                                         unsigned char* framebuffer,
                                         int framebufferWidth,
                                         int framebufferHeight) {
    unsigned char messageColor = M12_COLOR_GREEN;
    const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(state, state->activatedIndex);
    if (entry && !entry->available) {
        messageColor = M12_COLOR_LIGHT_RED;
    }
    m12_draw_sparse_center_box(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               196,
                               60,
                               state->messageLine1,
                               state->messageLine2,
                               state->messageLine3,
                               messageColor);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   framebufferWidth / 2 - 28,
                   framebufferHeight / 2 + 44,
                   56,
                   14,
                   M12_COLOR_YELLOW,
                   M12_COLOR_BLACK);
    m12_draw_centered_text(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           framebufferHeight / 2 + 48,
                           "OK",
                           &g_textSmallAccent);
}

static void m12_apply_graphics_overlay(const M12_StartupMenuState* state,
                                       unsigned char* framebuffer,
                                       int framebufferWidth,
                                       int framebufferHeight) {
    const M12_GraphicsTheme* theme = m12_theme(state);
    int x;
    int y;
    if (theme->overlayMode == 1) {
        for (y = 36; y < framebufferHeight - 24; y += 6) {
            for (x = 10 + ((y / 6) & 1); x < framebufferWidth - 10; x += 8) {
                m12_put_pixel(framebuffer,
                              framebufferWidth,
                              framebufferHeight,
                              x,
                              y,
                              theme->glowColor);
            }
        }
        m12_draw_frame(framebuffer,
                       framebufferWidth,
                       framebufferHeight,
                       14,
                       34,
                       framebufferWidth - 28,
                       framebufferHeight - 50,
                       theme->glowColor,
                       M12_COLOR_BLACK);
        return;
    }
    if (theme->overlayMode == 2) {
        for (x = 12; x < framebufferWidth - 12; x += 12) {
            m12_fill_rect(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          x,
                          32,
                          2,
                          framebufferHeight - 52,
                          theme->glowColor);
        }
        for (y = 40; y < framebufferHeight - 26; y += 10) {
            m12_fill_rect(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          12,
                          y,
                          framebufferWidth - 24,
                          1,
                          theme->titleBorder);
        }
        m12_draw_frame(framebuffer,
                       framebufferWidth,
                       framebufferHeight,
                       10,
                       32,
                       framebufferWidth - 20,
                       framebufferHeight - 46,
                       theme->titleBorder,
                       M12_COLOR_BLACK);
    }
}

/* Group 7: m12_draw_extras_subtitle_overlay
 *
 * The extras views (bestiary, item encyclopedia, screenshot gallery) draw
 * a small subtitle text into the hero area of the frame.  m12_apply_
 * graphics_overlay mode 1 paints a BLACK-filled border frame at
 * y=34-680 (overwrite with BLACK), so the subtitle text must be
 * re-drawn on top of the overlay or it stays invisible.  The view
 * functions store the subtitle text into g_m12_extras_subtitle_buf
 * (and optionally a right-aligned variant in
 * g_m12_extras_subtitle_right_buf) before returning.  M12_StartupMenu_Draw
 * calls this function AFTER m12_apply_graphics_overlay so the subtitle
 * appears on top of the overlay border.  Position is the same as the
 * view function (margin + 14, margin + 14) for the left text, and
 * margin + panelW - 110, margin + 14 for the right text — both sit
 * between stripes at y=40/60/70 (overlayMode 2) or above the inner
 * panel border in mode 1.
 *
 * Style defaults to g_textSmallShadow (WHITE with 1px BLACK shadow)
 * which is readable on any background. */
static void m12_draw_extras_subtitle_overlay(const M12_StartupMenuState* state,
                                              unsigned char* framebuffer,
                                              int framebufferWidth,
                                              int framebufferHeight) {
    (void)state;
    if (!g_m12_extras_subtitle_active) {
        return;
    }
    {
        int margin = framebufferWidth / 30;
        int panelW = framebufferWidth - (margin * 2);
        int x = margin + g_m12_extras_subtitle_x_offset;
        int y = margin + g_m12_extras_subtitle_y_offset;
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      x, y, g_m12_extras_subtitle_buf, g_m12_extras_subtitle_style);
        if (g_m12_extras_subtitle_right_active) {
            int rightX = margin + panelW - 110;
            m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                          rightX, y, g_m12_extras_subtitle_right_buf, g_m12_extras_subtitle_style);
        }
    }
    g_m12_extras_subtitle_active = 0;
    g_m12_extras_subtitle_right_active = 0;
}

static int m12_use_modern_layout(int framebufferWidth,
                                 int framebufferHeight) {
    return framebufferWidth >= M12_MODERN_MIN_WIDTH &&
           framebufferHeight >= M12_MODERN_MIN_HEIGHT;
}

static void m12_draw_game_card_flow_view(const M12_StartupMenuState* state,
                                         unsigned char* framebuffer,
                                         int framebufferWidth,
                                         int framebufferHeight,
                                         const M12_MenuEntry* entry) {
    int cardCount = 0;
    int selected;
    int cards[M12_ARCH_COUNT];
    int boxW;
    int boxH;
    int boxX;
    int boxY;
    int ready = 0;
    int scanning = 0;
    int version = -1;
    char position[32];
    const char* heading;
    const char* label;

    if (!entry || !entry->gameId || !framebuffer || framebufferWidth <= 0 ||
        framebufferHeight <= 0) {
        return;
    }
    if (state->gameCardFlowStage == 0) {
        heading = "CHOOSE PLATFORM";
        cardCount = M12_StartupMenu_GetPlatformCardArchitectures(
            entry->gameId, cards);
        selected = m12_clamp_index(state->gameCardSelected, cardCount);
    } else {
        heading = "CHOOSE PRESENTATION";
        cardCount = 3;
        selected = m12_clamp_index(state->gameCardSelected, cardCount);
    }
    if (cardCount <= 0) {
        m12_draw_sparse_center_box(framebuffer, framebufferWidth,
                                   framebufferHeight, 188, 56,
                                   entry->title,
                                   m12_tr(state, "NO SUPPORTED NATIVE PLATFORM"),
                                   m12_tr(state, "ESC BACK"), M12_COLOR_WHITE);
        return;
    }
    if (state->gameCardFlowStage == 0) {
        scanning = (state->deferredScanPending ||
                    state->deferredScanActive) &&
            !(state->deferredScanCompletedGameMask &
              m12_deferred_game_bit(entry->gameId));
        ready = !scanning &&
                M12_AssetStatus_GameAvailable(&state->assetStatus,
                                              entry->gameId) &&
                M12_AssetStatus_GameHasMatchedArchitecture(
                    &state->assetStatus, entry->gameId, cards[selected]);
        if (ready) {
            version = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                &state->assetStatus, entry->gameId, cards[selected]);
        }
        label = M12_Architecture_Label(cards[selected]);
    } else if (selected == 0) {
        ready = 1;
        label = "ORIGINAL";
    } else if (selected == 1) {
        ready = 1;
        label = _("V2.1 UPSCALED");
    } else {
        ready = 1;
        label = "GAME OPTIONS";
    }
    if (framebufferHeight < 128 || framebufferWidth < 200) {
        char selectedLabel[96];
        snprintf(selectedLabel, sizeof(selectedLabel), "%s: %s",
                 m12_tr(state, heading), m12_tr(state, label));
        m12_draw_sparse_center_box(framebuffer, framebufferWidth,
                                   framebufferHeight, framebufferWidth - 16, 56,
                                   entry->title, selectedLabel,
                                   scanning ? m12_tr(state, "SCANNING GAME DATA")
                                            : ready ? m12_tr(state, "READY")
                                                    : m12_tr(state, "DATA FILES NOT FOUND"),
                                   M12_COLOR_WHITE);
        if (framebufferHeight >= 80 && framebufferWidth >= 240) {
            m12_draw_centered_text(
                framebuffer, framebufferWidth, framebufferHeight,
                framebufferHeight - 12,
                m12_tr(state,
                       "LEFT/RIGHT CYCLE   ENTER ADVANCE   ESC BACK"),
                &g_textSmallMuted);
        }
        return;
    }
    boxW = framebufferWidth - 24;
    if (boxW > 296) boxW = 296;
    boxH = framebufferHeight - 44;
    if (boxH > 140) boxH = 140;
    if (boxH < 56) boxH = framebufferHeight - 8;
    boxX = (framebufferWidth - boxW) / 2;
    boxY = (framebufferHeight - boxH) / 2;
    snprintf(position, sizeof(position), "%d / %d", selected + 1, cardCount);
    m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight,
                   boxX, boxY, boxW, boxH,
                   (ready || scanning) ? M12_COLOR_YELLOW : M12_COLOR_LIGHT_RED,
                   (ready || scanning) ? m12_game_card_fill(entry->gameId) : M12_COLOR_BLACK);
    m12_draw_centered_text(framebuffer, framebufferWidth, framebufferHeight,
                           boxY + 10, entry->title, &g_textMediumShadow);
    m12_draw_centered_text(framebuffer, framebufferWidth, framebufferHeight,
                           boxY + 26, m12_tr(state, heading), &g_textSmallAccent);
    m12_draw_centered_text(framebuffer, framebufferWidth, framebufferHeight,
                           boxY + 42, position, &g_textSmallMuted);
    m12_draw_centered_text(framebuffer, framebufferWidth, framebufferHeight,
                           boxY + 56, m12_tr(state, label), &g_textMediumShadow);
    if (state->gameCardFlowStage == 0 && version >= 0) {
        const M12_AssetVersionStatus* status = M12_AssetStatus_GetVersion(
            &state->assetStatus, entry->gameId, (size_t)version);
        if (status && status->shortLabel) {
            m12_draw_centered_text(framebuffer, framebufferWidth,
                                   framebufferHeight, boxY + 76,
                                   m12_tr(state, status->shortLabel),
                                   &g_textSmallMuted);
        }
    }
    m12_draw_centered_text(framebuffer, framebufferWidth, framebufferHeight,
                           boxY + boxH - 20,
                           scanning ? m12_tr(state, "SCANNING GAME DATA")
                                    : ready ? m12_tr(state, "READY")
                                            : m12_tr(state, "DATA FILES NOT FOUND"),
                           (ready || scanning) ? &g_textSmallAccent : &g_textSmallMuted);
    m12_draw_centered_text(framebuffer, framebufferWidth, framebufferHeight,
                           framebufferHeight - 12,
                           m12_tr(state, "LEFT/RIGHT CYCLE   ENTER ADVANCE   ESC BACK"),
                           &g_textSmallMuted);
}

static void m12_draw_branding_logo(unsigned char* framebuffer,
                                   int framebufferWidth,
                                   int framebufferHeight,
                                   int x,
                                   int y,
                                   int scale) {
    int yy;
    int xx;
    int drawScale = scale < 1 ? 1 : scale;
    for (yy = 0; yy < M12_BRANDING_LOGO_HEIGHT; ++yy) {
        for (xx = 0; xx < M12_BRANDING_LOGO_WIDTH; ++xx) {
            size_t index = (size_t)yy * (size_t)M12_BRANDING_LOGO_WIDTH + (size_t)xx;
            unsigned char color = g_m12BrandingLogoPixels[index];
            if (!g_m12BrandingLogoMask[index]) {
                continue;
            }
            m12_fill_rect(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          x + (xx * drawScale),
                          y + (yy * drawScale),
                          drawScale,
                          drawScale,
                          color);
        }
    }
}

static void m12_draw_modern_status_pill(unsigned char* framebuffer,
                                        int framebufferWidth,
                                        int framebufferHeight,
                                        int x,
                                        int y,
                                        int w,
                                        const char* text,
                                        unsigned char fill,
                                        unsigned char border,
                                        unsigned char textColor) {
    int innerW = w < 40 ? 40 : w;
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   innerW,
                   14,
                   border,
                   fill);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 6,
                  y + 3,
                  text,
                  &(M12_TextStyle){1, 1, textColor, 0, 0, M12_COLOR_BLACK});
}

static void m12_draw_modern_background(const M12_StartupMenuState* state,
                                       unsigned char* framebuffer,
                                       int framebufferWidth,
                                       int framebufferHeight) {
    const M12_GraphicsTheme* theme = m12_theme(state);
    int y;
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  0,
                  0,
                  framebufferWidth,
                  framebufferHeight,
                  M12_COLOR_BLACK);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  0,
                  0,
                  framebufferWidth,
                  framebufferHeight / 3,
                  theme->bandColor);
    for (y = 0; y < framebufferHeight; y += 12) {
        m12_fill_rect(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      0,
                      y,
                      framebufferWidth,
                      1,
                      (y / 12) & 1 ? theme->stripeColor : theme->glowColor);
    }
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  8,
                  8,
                  framebufferWidth - 16,
                  framebufferHeight - 16,
                  M12_COLOR_BLACK);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   8,
                   8,
                   framebufferWidth - 16,
                   framebufferHeight - 16,
                   theme->titleBorder,
                   M12_COLOR_BLACK);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  18,
                  18,
                  framebufferWidth - 36,
                  2,
                  theme->glowColor);
}

static void m12_draw_modern_hero(const M12_StartupMenuState* state,
                                 unsigned char* framebuffer,
                                 int framebufferWidth,
                                 int framebufferHeight,
                                 int x,
                                 int y,
                                 int w,
                                 int h,
                                 const char* subtitle) {
    const M12_GraphicsTheme* theme = m12_theme(state);
    int logoScale = framebufferWidth >= 640 ? 2 : 1;
    int logoW = M12_BRANDING_LOGO_WIDTH * logoScale;
    int logoH = M12_BRANDING_LOGO_HEIGHT * logoScale;
    int logoX = x + 16;
    int logoY = y + (h - logoH) / 2;
    int textX = logoX + logoW + 18;
    int pillY = y + h - 22;
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   w,
                   h,
                   theme->titleBorder,
                   theme->bandColor);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x + 4,
                   y + 4,
                   w - 8,
                   h - 8,
                   theme->glowColor,
                   theme->bandColor);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 8,
                  y + 8,
                  w - 16,
                  6,
                  theme->glowColor);
    m12_draw_branding_logo(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           logoX,
                           logoY,
                           logoScale);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  textX,
                  y + 18,
                  m12_text(state, M12_TEXT_EYEBROW),
                  &g_textSmallShadow);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  textX,
                  y + 36,
                  subtitle,
                  &g_textMediumShadow);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  textX,
                  y + 56,
                  m12_text(state, M12_TEXT_READY_TO_LAUNCH),
                  &g_textSmallAccent);
    m12_draw_modern_status_pill(framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                textX,
                                pillY,
                                58,
                                m12_settings_value_language(state),
                                M12_COLOR_DARK_GRAY,
                                theme->glowColor,
                                M12_COLOR_WHITE);
    m12_draw_modern_status_pill(framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                textX + 64,
                                pillY,
                                88,
                                m12_settings_value_graphics(state),
                                M12_COLOR_DARK_GRAY,
                                theme->glowColor,
                                M12_COLOR_WHITE);
    m12_draw_modern_status_pill(framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                textX + 158,
                                pillY,
                                92,
                                m12_settings_value_window_mode(state),
                                M12_COLOR_DARK_GRAY,
                                theme->glowColor,
                                M12_COLOR_WHITE);
}

static const char* m12_entry_detail_line(const M12_MenuEntry* entry) {
    if (!entry) {
        return "OFFLINE";
    }
    if (entry->kind == M12_MENU_ENTRY_SETTINGS) {
        return "PERSISTED OPTIONS AND DISPLAY MODE";
    }
    if (entry->kind == M12_MENU_ENTRY_MUSEUM) {
        return "LORE, CREDITS, AND PRESERVATION NOTES";
    }
    if (entry->kind == M12_MENU_ENTRY_CSB_HINT_ORACLE) {
        return "SELECT TO VERIFY ATARI R1 UTILITY DISK";
    }
    if (entry->available) {
        return "VERIFIED DATA READY";
    }
    if (M12_AssetStatus_GameHasCompleteHashSet(entry->gameId)) {
        return "HASHED, BUT FILES ARE MISSING";
    }
    return "KNOWN SLOT, HASH COVERAGE STILL GROWING";
}

static void m12_draw_modern_sidebar(const M12_StartupMenuState* state,
                                    unsigned char* framebuffer,
                                    int framebufferWidth,
                                    int framebufferHeight,
                                    int x,
                                    int y,
                                    int w,
                                    int h,
                                    const M12_MenuEntry* entry,
                                    const M12_GameCardArt* art,
                                    const char* title,
                                    const char* footerText) {
    unsigned char fill = entry && entry->kind == M12_MENU_ENTRY_SETTINGS
                             ? M12_COLOR_DARK_GRAY
                             : m12_game_card_fill(entry ? entry->gameId : NULL);
    unsigned char accent = entry && entry->available ? M12_COLOR_YELLOW : M12_COLOR_LIGHT_RED;
    int gameIndex = m12_game_slot_from_id(entry ? entry->gameId : NULL);
    int launchable = 0;
    const char* launchStatus = m12_game_card_line3(state, entry, &launchable);
    char hashSummary[64];
    m12_format_hash_summary(entry, hashSummary, sizeof(hashSummary));
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   w,
                   h,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + 10,
                  title,
                  &g_textSmallAccent);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + 22,
                  w - 20,
                  2,
                  accent);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + 30,
                  w - 20,
                  h / 2 - 10,
                  fill);
    m12_draw_card_preview(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          entry,
                          art,
                          x + 12,
                          y + 32,
                          w - 24,
                          h / 2 - 14,
                          fill,
                          accent);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + h / 2 + 18,
                  entry ? m12_game_card_line2(state, entry, gameIndex) : "NO PROFILE",
                  &g_textSmallShadow);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + h / 2 + 31,
                  launchStatus,
                  launchable
                      ? &g_textSmallAccent
                      : &g_textSmallMuted);
    if (gameIndex >= 0) {
        const M12_AssetVersionStatus* version = m12_selected_version_status(state, gameIndex);
        if (version) {
            m12_draw_status_icon(framebuffer,
                                 framebufferWidth,
                                 framebufferHeight,
                                 x + w - 24,
                                 y + h / 2 + 20,
                                 version->matched);
        }
    }
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + h / 2 + 47,
                  hashSummary,
                  &g_textSmallMuted);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + h - 24,
                  footerText,
                  &g_textSmallMuted);
}

static void m12_draw_modern_settings_row(unsigned char* framebuffer,
                                         int framebufferWidth,
                                         int framebufferHeight,
                                         int x,
                                         int y,
                                         int w,
                                         const char* label,
                                         const char* value,
                                         int selected,
                                         int languageIndex,
                                         int showFlag) {
    unsigned char fill = selected ? M12_COLOR_NAVY : M12_COLOR_BLACK;
    unsigned char border = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char valueFill = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char valueText = selected ? M12_COLOR_BLACK : M12_COLOR_WHITE;
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   w,
                   28,
                   border,
                   fill);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + 10,
                  label,
                  &g_textSmallShadow);
    m12_draw_modern_status_pill(framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                x + w - 92,
                                y + 7,
                                82,
                                value,
                                valueFill,
                                border,
                                valueText);
    if (showFlag) {
        m12_draw_language_flag(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               x + w - 116,
                               y + 8,
                               languageIndex);
    }
}

static void m12_draw_game_card(const M12_StartupMenuState* state,
                               unsigned char* framebuffer,
                               int framebufferWidth,
                               int framebufferHeight,
                               int x,
                               int y,
                               int w,
                               int h,
                               int entryIndex,
                               int selected) {
    const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(state, entryIndex);
    const M12_GameCardArt* art = (entryIndex >= 0 && entryIndex < m12_entry_count())
                                     ? &state->cardArt[entryIndex]
                                     : NULL;
    unsigned char border = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char fill = selected ? M12_COLOR_NAVY : M12_COLOR_BLACK;
    unsigned char accent = entry && entry->available ? M12_COLOR_GREEN : M12_COLOR_LIGHT_RED;
    unsigned char statusFill;
    unsigned char statusText;
    unsigned char gameFill = entry ? m12_game_card_fill(entry->gameId) : M12_COLOR_DARK_GRAY;
    int artH = h * 55 / 100;
    int gameSlot = entry && entry->kind == M12_MENU_ENTRY_GAME
                       ? m12_game_slot_from_id(entry->gameId)
                       : -1;
    M12_StartupLaunchGate launchGate;
    int hasLaunchGate = 0;
    if (artH < 30) {
        artH = 30;
    }
    if (entry && entry->kind == M12_MENU_ENTRY_GAME) {
        hasLaunchGate = M12_StartupMenu_GetLaunchGate(state, entryIndex, &launchGate) &&
                        launchGate.handled;
        if (hasLaunchGate) {
            accent = launchGate.canLaunch ? M12_COLOR_GREEN : M12_COLOR_LIGHT_RED;
        }
    }
    if (hasLaunchGate && entry && entry->kind == M12_MENU_ENTRY_GAME) {
        statusFill = launchGate.canLaunch
                         ? (selected ? M12_COLOR_YELLOW : M12_COLOR_GREEN)
                         : (selected ? M12_COLOR_LIGHT_RED : M12_COLOR_MAROON);
        statusText = launchGate.canLaunch ? M12_COLOR_BLACK
                                          : (selected ? M12_COLOR_BLACK : M12_COLOR_WHITE);
    } else {
        statusFill = m12_entry_status_fill(entry, selected);
        statusText = m12_entry_status_text_color(entry, selected);
    }
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   w,
                   h,
                   border,
                   fill);
    if (selected) {
        m12_fill_rect(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      x + 4,
                      y + 4,
                      w - 8,
                      3,
                      M12_COLOR_YELLOW);
    }
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 8,
                  y + 12,
                  w - 16,
                  artH,
                  gameFill);
    m12_draw_card_preview(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          entry,
                          art,
                          x + 10,
                          y + 14,
                          w - 20,
                          artH - 4,
                          gameFill,
                          accent);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 8,
                  y + artH + 18,
                  entry ? entry->title : "UNKNOWN",
                  selected ? &g_textMediumShadow : &g_textSmallShadow);
    m12_draw_modern_status_pill(framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                x + 8,
                                y + artH + 36,
                                132,
                                (entry && entry->kind == M12_MENU_ENTRY_GAME)
                                    ? M12_StartupMenu_GetEntryLaunchStatusLabel(
                                          state, entryIndex)
                                    : m12_entry_status_text(entry),
                                statusFill,
                                M12_COLOR_BLACK,
                                statusText);
    if (gameSlot >= 0) {
        m12_draw_language_flag(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               x + w - 28,
                               y + 10,
                               state->gameOptions[gameSlot].languageIndex);
    }
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 8,
                  y + h - 14,
                  (entry && entry->kind == M12_MENU_ENTRY_GAME)
                      ? M12_StartupMenu_GetEntryLaunchDetailLabel(state, entryIndex)
                      : m12_entry_detail_line(entry),
                  &g_textSmallMuted);
}

static void m12_draw_info_sidebar(const M12_StartupMenuState* state,
                                   unsigned char* framebuffer,
                                   int framebufferWidth,
                                   int framebufferHeight,
                                   int x,
                                   int y,
                                   int w,
                                   int h,
                                   int settingsSelected) {
    const M12_GraphicsTheme* theme = m12_theme(state);
    int logoScale = framebufferWidth >= 640 ? 2 : 1;
    int logoW = M12_BRANDING_LOGO_WIDTH * logoScale;
    int logoH = M12_BRANDING_LOGO_HEIGHT * logoScale;
    int logoX = x + (w - logoW) / 2;
    int logoY = y + 12;
    int textY = logoY + logoH + 8;
    int btnY;
    unsigned char settingsBorder = settingsSelected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char settingsFill = settingsSelected ? M12_COLOR_NAVY : M12_COLOR_BLACK;
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   w,
                   h,
                   theme->titleBorder,
                   M12_COLOR_BLACK);
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 4,
                  y + 4,
                  w - 8,
                  4,
                  theme->glowColor);
    m12_draw_branding_logo(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           logoX,
                           logoY,
                           logoScale);
    {
        const char* eyebrow = m12_text(state, M12_TEXT_EYEBROW);
        const char* subtitle = m12_text(state, M12_TEXT_SELECT_DESTINATION);
        int ew = m12_measure_text(eyebrow, g_textSmallAccent.scale, g_textSmallAccent.tracking);
        int sw = m12_measure_text(subtitle, g_textSmallMuted.scale, g_textSmallMuted.tracking);
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      x + (w - ew) / 2,
                      textY,
                      eyebrow,
                      &g_textSmallAccent);
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      x + (w - sw) / 2,
                      textY + 12,
                      subtitle,
                      &g_textSmallMuted);
    }
    m12_fill_rect(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  textY + 26,
                  w - 20,
                  1,
                  M12_COLOR_DARK_GRAY);
    btnY = textY + 34;
    /* Museum of Lore */
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x + 8,
                   btnY,
                   w - 16,
                   20,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    {
        int mw = m12_measure_text(_("MUSEUM OF LORE"), g_textSmallMuted.scale, g_textSmallMuted.tracking);
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      x + 8 + (w - 16 - mw) / 2, btnY + 6,
                      _("MUSEUM OF LORE"), &g_textSmallMuted);
    }
    btnY += 24;
    /* Credits */
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x + 8,
                   btnY,
                   w - 16,
                   20,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    {
        int cw2 = m12_measure_text(_("CREDITS"), g_textSmallMuted.scale, g_textSmallMuted.tracking);
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      x + 8 + (w - 16 - cw2) / 2, btnY + 6,
                      _("CREDITS"), &g_textSmallMuted);
    }
    btnY += 24;
    /* Settings */
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x + 8,
                   btnY,
                   w - 16,
                   24,
                   settingsBorder,
                   settingsFill);
    {
        const M12_TextStyle* sStyle = settingsSelected ? &g_textSmallShadow : &g_textSmallMuted;
        int sw2 = m12_measure_text(_("SETTINGS"), sStyle->scale, sStyle->tracking);
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      x + 8 + (w - 16 - sw2) / 2, btnY + 8,
                      _("SETTINGS"), sStyle);
    }
    /* Creature art showcase above data dir */
    if (M12_CreatureArt_HasSelection(&state->creatureArt)) {
        int creatureY = btnY + 30;
        int creatureH = y + h - 48 - creatureY;
        if (creatureH > 20) {
            M12_CreatureArt_Draw(&state->creatureArt,
                                framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                x + 8,
                                creatureY,
                                w - 16,
                                creatureH);
            m12_draw_text(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          x + 8,
                          creatureY + creatureH + 2,
                          M12_CreatureArt_GetSelectedName(&state->creatureArt),
                          &g_textSmallMuted);
        }
    }
    /* Data dir at bottom */
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 6,
                  y + h - 24,
                  m12_text(state, M12_TEXT_DATA_DIR),
                  &g_textSmallMuted);
    m12_draw_language_flag(framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           x + 6,
                           y + h - 40,
                           state->settings.languageIndex);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 28,
                  y + h - 37,
                  "LAUNCHER",
                  &g_textSmallMuted);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 6,
                  y + h - 12,
                  M12_StartupMenu_GetVisibleDataDir(state),
                  &g_textSmallMuted);
}

static void m12_draw_main_view_modern(const M12_StartupMenuState* state,
                                      unsigned char* framebuffer,
                                      int framebufferWidth,
                                      int framebufferHeight) {
    int margin = framebufferWidth / 30;
    int sidebarW;
    int cardsX;
    int cardsW;
    int cardW;
    int cardGap;
    int cardH;
    int cardsTop;
    int cardColumns = 3;
    int i;
    int settingsSelected;
    if (margin < 12) {
        margin = 12;
    }
    sidebarW = (framebufferWidth * 24) / 100;
    if (sidebarW < 100) {
        sidebarW = 100;
    }
    cardsX = margin + sidebarW + 10;
    cardsW = framebufferWidth - margin - cardsX;
    cardGap = 8;
    cardW = (cardsW - (cardGap * (cardColumns - 1))) / cardColumns;
    cardsTop = margin + (state->quickResumeAvailable ? 26 : 0);
    cardH = (framebufferHeight - (margin * 2) - 18 - cardGap -
             (state->quickResumeAvailable ? 26 : 0)) / 2;
    settingsSelected = (state->selectedIndex == m12_entry_count() - 1);

    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);

    /* Left sidebar: logo, about, museum, credits, settings */
    m12_draw_info_sidebar(state,
                          framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          margin,
                          margin,
                          sidebarW,
                          cardH,
                          settingsSelected);

    /* Quick resume banner (modern view) */
    if (state->quickResumeAvailable) {
        const M12_TextStyle* qrStyle = (state->selectedIndex == -1)
            ? &g_textSmallShadow : &g_textSmallMuted;
        unsigned char qrBorder = (state->selectedIndex == -1)
            ? M12_COLOR_LIGHT_GRAY : M12_COLOR_DARK_GRAY;
        unsigned char qrFill = M12_COLOR_BLACK;
        int qrW = cardsW;
        int qrH = 20;
        int qrX = cardsX;
        int qrY = margin - qrH - 4;
        if (qrY < 2) { qrY = 2; }
        m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight,
                       qrX, qrY, qrW, qrH, qrBorder, qrFill);
        {
            int tw = m12_measure_text("» CONTINUE", qrStyle->scale, qrStyle->tracking);
            m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                          qrX + (qrW - tw) / 2, qrY + 6,
                          "» CONTINUE", qrStyle);
        }
    }

    /* Five catalogued games occupy the same 3+2 grid as the modern renderer.
     * Keeping this fallback in sync makes Theron visible and selectable even
     * when the richer renderer is unavailable. */
    for (i = 0; i < M12_CONFIG_GAME_COUNT; ++i) {
        m12_draw_game_card(state,
                           framebuffer,
                           framebufferWidth,
                           framebufferHeight,
                           cardsX + (i % cardColumns) * (cardW + cardGap),
                           cardsTop + (i / cardColumns) * (cardH + cardGap),
                           cardW,
                           cardH,
                           i,
                           i == state->selectedIndex);
    }

    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    m12_text(state, M12_TEXT_MAIN_FOOTER));
}

static void m12_draw_settings_view_modern(const M12_StartupMenuState* state,
                                          unsigned char* framebuffer,
                                          int framebufferWidth,
                                          int framebufferHeight) {
    M12_MenuEntry settingsCard = {
        .title = _("SETTINGS"),
        .gameId = NULL,
        .kind = M12_MENU_ENTRY_SETTINGS,
        .sourceKind = M12_MENU_SOURCE_SYSTEM,
        .available = 1
    };
    int margin = framebufferWidth / 30;
    int heroH = framebufferHeight / 3;
    int contentY;
    int leftW;
    int panelX;
    if (margin < 12) {
        margin = 12;
    }
    if (heroH < 82) {
        heroH = 82;
    }
    contentY = margin + heroH + 10;
    leftW = (framebufferWidth * 38) / 100;
    panelX = margin + leftW + 12;
    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state,
                         framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         margin,
                         margin,
                         framebufferWidth - (margin * 2),
                         heroH,
                         m12_text(state, M12_TEXT_SETTINGS_TITLE));
    m12_draw_modern_sidebar(state,
                            framebuffer,
                            framebufferWidth,
                            framebufferHeight,
                            margin,
                            contentY,
                            leftW,
                            framebufferHeight - contentY - 28,
                            &settingsCard,
                            NULL,
                            m12_text(state, M12_TEXT_PERSISTED_OPTIONS),
                            m12_text(state, M12_TEXT_SETTINGS_SAVED));
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   panelX,
                   contentY,
                   framebufferWidth - margin - panelX,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  panelX + 10,
                  contentY + 10,
                  m12_text(state, M12_TEXT_PERSISTED_OPTIONS),
                  &g_textSmallAccent);
    {
        int rowY = contentY + 36;
        int rowHeight = M12_MENU_ROW_SETTINGS_DENSE_PITCH;
        int availableH = framebufferHeight - contentY - 92;
        int visibleRows = availableH / rowHeight;
        int firstRow;
        int row;
        int lastGroup = -1;
        if (visibleRows < 4) {
            visibleRows = 4;
        }
        if (visibleRows > M12_SETTINGS_ROW_COUNT) {
            visibleRows = M12_SETTINGS_ROW_COUNT;
        }
        firstRow = state->settingsSelectedIndex - (visibleRows / 2);
        if (firstRow < 0) {
            firstRow = 0;
        }
        if (firstRow > M12_SETTINGS_ROW_COUNT - visibleRows) {
            firstRow = M12_SETTINGS_ROW_COUNT - visibleRows;
        }
        if (firstRow < 0) {
            firstRow = 0;
        }
        for (row = firstRow; row < M12_SETTINGS_ROW_COUNT && row < firstRow + visibleRows; ++row) {
            if (row == M12_SETTINGS_ROW_RESERVED_WAS) continue;
            int groupId = row;
            if (row > M12_SETTINGS_ROW_LANGUAGE && row <= M12_SETTINGS_ROW_GRAPHICS) groupId = M12_SETTINGS_ROW_GRAPHICS;
            else if (row > M12_SETTINGS_ROW_GRAPHICS && row <= M12_SETTINGS_ROW_VIEWPORT_STYLE) groupId = M12_SETTINGS_ROW_RENDERER_BACKEND;
            else if (row > M12_SETTINGS_ROW_VIEWPORT_STYLE && row <= M12_SETTINGS_ROW_SMOOTH_TURN_PAN) groupId = M12_SETTINGS_ROW_INPUT_MODE;
            else if (row > M12_SETTINGS_ROW_SMOOTH_TURN_PAN && row <= M12_SETTINGS_ROW_DATA_STATUS) groupId = M12_SETTINGS_ROW_DATA_DIR;
            else if (row > M12_SETTINGS_ROW_DATA_STATUS && row <= M12_SETTINGS_ROW_DEVELOPER_GATES) groupId = M12_SETTINGS_ROW_DEBUG_OVERLAY;
            else if (row > M12_SETTINGS_ROW_DEVELOPER_GATES && row <= M12_SETTINGS_ROW_AUDIO_MUTED) groupId = M12_SETTINGS_ROW_AUDIO_MASTER;
            else if (row > M12_SETTINGS_ROW_AUDIO_MUTED && row <= M12_SETTINGS_ROW_AUTO_PAUSE) groupId = M12_SETTINGS_ROW_FONT_SCALE;
            else if (row > M12_SETTINGS_ROW_AUTO_PAUSE && row <= M12_SETTINGS_ROW_RA_ENDPOINT) groupId = M12_SETTINGS_ROW_RETROACHIEVEMENTS;
            else if (row > M12_SETTINGS_ROW_RA_ENDPOINT) groupId = M12_SETTINGS_ROW_THEME;
            if (groupId != lastGroup) {
                m12_draw_text(framebuffer,
                              framebufferWidth,
                              framebufferHeight,
                              panelX + 12,
                              rowY - 10,
                              m12_settings_group_label(state, row),
                              &g_textSmallAccent);
                lastGroup = groupId;
            }
            m12_draw_modern_settings_row(framebuffer,
                                         framebufferWidth,
                                         framebufferHeight,
                                         panelX + 10,
                                         rowY,
                                         framebufferWidth - margin - panelX - 20,
                                         M12_StartupMenu_GetSettingsLabel(state, row),
                                         M12_StartupMenu_GetSettingsValue(state, row),
                                         state->settingsSelectedIndex == row,
                                         state->settings.languageIndex,
                                         row == M12_SETTINGS_ROW_LANGUAGE);
            rowY += rowHeight;
        }
    }
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  panelX + 10,
                  framebufferHeight - 48,
                  m12_text(state, M12_TEXT_SETTINGS_SAVED),
                  &g_textSmallMuted);
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    m12_text(state, M12_TEXT_SETTINGS_FOOTER));
}

static void m12_draw_museum_category_row(unsigned char* framebuffer,
                                         int framebufferWidth,
                                         int framebufferHeight,
                                         int x,
                                         int y,
                                         int w,
                                         const char* title,
                                         int selected) {
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   w,
                   24,
                   selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY,
                   selected ? M12_COLOR_NAVY : M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 8,
                  y + 8,
                  title,
                  selected ? &g_textSmallShadow : &g_textSmallMuted);
}

static void m12_draw_changelog_view_modern(const M12_StartupMenuState* state,
                                           unsigned char* framebuffer,
                                           int framebufferWidth,
                                           int framebufferHeight) {
    int margin = framebufferWidth / 30;
    int heroH = framebufferHeight / 4;
    int contentY;
    int panelW;
    int scrollOff = state ? state->changelog.scrollOffset : 0;
    int lineCount = M12_Changelog_LineCount();
    int visible = M12_CHANGELOG_VISIBLE_LINES;
    int i;
    char titleBuf[48];
    char scrollIndicator[32];

    if (margin < 12) {
        margin = 12;
    }
    if (heroH < 64) {
        heroH = 64;
    }
    contentY = margin + heroH + 10;
    panelW = framebufferWidth - (margin * 2);

    snprintf(titleBuf, sizeof(titleBuf), "VERSION %s", M12_Changelog_VersionString());

    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state,
                         framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         margin,
                         margin,
                         panelW,
                         heroH,
                         titleBuf);

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   margin,
                   contentY,
                   panelW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);

    if (visible > lineCount - scrollOff) {
        visible = lineCount - scrollOff;
    }
    if (visible < 0) {
        visible = 0;
    }

    for (i = 0; i < visible; ++i) {
        const char* line = M12_Changelog_GetLine(scrollOff + i);
        if (!line) {
            break;
        }
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      margin + 14,
                      contentY + 14 + i * 20,
                      line,
                      (i == 0 && scrollOff == 0) ? &g_textMediumShadow : &g_textSmall);
    }

    snprintf(scrollIndicator, sizeof(scrollIndicator), "LINE %d/%d", scrollOff + 1, lineCount);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  margin + panelW - 80,
                  contentY + 14,
                  scrollIndicator,
                  &g_textSmallAccent);

    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  margin + 14,
                  framebufferHeight - 24,
                  "UP/DOWN SCROLL  LEFT/RIGHT PAGE  ESC BACK",
                  &g_textSmallAccent);
}

/* ── Bestiary view (M12_MENU_VIEW_BESTIARY) ───────────────────
 * Renders the source-locked bestiary database (bestiary_m12.c) as a
 * scrollable list.  The category filter cycles with LEFT/RIGHT,
 * the cursor moves with UP/DOWN.  Replaces the v2.7.13-era
 * m12_draw_bestiary_stub placeholder.
 *
 * Source: bestiary_m12.c G_BESTIARY_COUNT, M12_Bestiary_FilteredCount.
 */
static void m12_draw_bestiary_view_modern(const M12_StartupMenuState* state,
                                          unsigned char* framebuffer,
                                          int framebufferWidth,
                                          int framebufferHeight) {
    int margin = framebufferWidth / 30;

    int heroH = framebufferHeight / 4;
    int contentY;
    int panelW;
    int visible = M12_BESTIARY_VISIBLE_LINES;
    int filteredCount;
    int scrollOff;
    int i;
    char titleBuf[96];
    char subBuf[96];
    const M12_BestiaryEntry* sel;
    char atkBuf[32];

    if (margin < 12) margin = 12;
    if (heroH < 64) heroH = 64;
    contentY = margin + heroH + 10;
    panelW = framebufferWidth - (margin * 2);

    filteredCount = M12_Bestiary_FilteredCount(&state->bestiary);
    scrollOff = state->bestiary.scrollOffset;
    if (visible > filteredCount - scrollOff) {
        visible = filteredCount - scrollOff;
    }
    if (visible < 0) visible = 0;

    snprintf(titleBuf, sizeof(titleBuf), "BESTIARY — %s",
             M12_Bestiary_CategoryName(state->bestiary.categoryFilter));
    snprintf(subBuf, sizeof(subBuf), "%d OF %d CREATURES",
             filteredCount, M12_Bestiary_TotalCount());


    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state, framebuffer, framebufferWidth, framebufferHeight,
                         margin, margin, panelW, heroH, titleBuf);
    /* Group 7: subtitle is drawn AFTER m12_apply_graphics_overlay
     * (which BLACK-fills the overlay frame) so it stays visible. */
    snprintf(g_m12_extras_subtitle_buf, sizeof(g_m12_extras_subtitle_buf), "%s", subBuf);
    g_m12_extras_subtitle_active = 1;
    g_m12_extras_subtitle_x_offset = 14;
    g_m12_extras_subtitle_y_offset = 14;
    g_m12_extras_subtitle_style = &g_textSmallShadow;
    g_m12_extras_subtitle_right_active = 0;

    m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight,
                   margin, contentY, panelW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY, M12_COLOR_BLACK);

    for (i = 0; i < visible; ++i) {
        const M12_BestiaryEntry* e =
            M12_Bestiary_GetFiltered(&state->bestiary, scrollOff + i);
        if (!e) break;
        switch (e->attackType) {
            case M12_BESTIARY_ATK_RANGED: snprintf(atkBuf, sizeof(atkBuf), "RANGED"); break;
            case M12_BESTIARY_ATK_MAGIC:  snprintf(atkBuf, sizeof(atkBuf), "MAGIC");  break;
            case M12_BESTIARY_ATK_POISON: snprintf(atkBuf, sizeof(atkBuf), "POISON"); break;
            case M12_BESTIARY_ATK_FIRE:   snprintf(atkBuf, sizeof(atkBuf), "FIRE");   break;
            case M12_BESTIARY_ATK_SOURCE: snprintf(atkBuf, sizeof(atkBuf), "PC34 SOURCE"); break;
            case M12_BESTIARY_ATK_MELEE:
            default:                      snprintf(atkBuf, sizeof(atkBuf), "MELEE");  break;
        }
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 14, contentY + 14 + i * 22,
                      e->name,
                      (i == state->bestiary.selectedIndex - scrollOff)
                          ? &g_textMediumShadow : &g_textSmall);
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 200, contentY + 14 + i * 22,
                      atkBuf, &g_textSmallAccent);
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 280, contentY + 14 + i * 22,
                      e->weakness ? e->weakness : "", &g_textSmall);
    }

    sel = M12_Bestiary_GetSelected(&state->bestiary);
    if (sel && sel->description) {
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 14,
                      framebufferHeight - 44,
                      sel->description, &g_textSmall);
    }
    m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                  margin + 14, framebufferHeight - 24,
                  "UP/DOWN SCROLL  LEFT/RIGHT CATEGORY  ESC BACK",
                  &g_textSmallAccent);
}

/* ── Item Encyclopedia view (M12_MENU_VIEW_ITEM_ENCYCLOPEDIA) ────
 * Renders the authenticated DM1 PC34 subtype-name catalog.  Numeric
 * properties are deliberately omitted until the launcher has a live
 * DUNGEON.DAT owner; a name-only row is preferable to invented values.
 */
static void m12_draw_item_encyclopedia_view_modern(
    const M12_StartupMenuState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight)
{
    int margin = framebufferWidth / 30;

    int heroH = framebufferHeight / 4;
    int contentY;
    int panelW;
    int i;
    int total;
    int scrollOff = state->itemEncyclopediaScrollOffset;
    int sel = state->itemEncyclopediaSelectedIndex;
    int cat = state->itemEncyclopediaCategory;
    char titleBuf[96];
    char tabBuf[256];
    char statBuf[32];
    const FS_ItemEntry* selItem;
    int visible = 12;
    int rendered = 0;

    if (margin < 12) margin = 12;
    if (heroH < 64) heroH = 64;
    contentY = margin + heroH + 10;
    panelW = framebufferWidth - (margin * 2);

    total = fs_item_encyclopedia_count();
    snprintf(titleBuf, sizeof(titleBuf), "ITEM ENCYCLOPEDIA");
    snprintf(tabBuf, sizeof(tabBuf), "CATEGORY: %s  [%d / %d]",
             fs_item_category_name((FS_ItemCategory)cat),
             cat + 1, FS_ITEM_CAT_COUNT);

    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state, framebuffer, framebufferWidth, framebufferHeight,
                         margin, margin, panelW, heroH, titleBuf);
    /* Group 7: subtitle drawn after overlay so it survives the
     * m12_apply_graphics_overlay mode 1 BLACK-filled frame. */
    snprintf(g_m12_extras_subtitle_buf, sizeof(g_m12_extras_subtitle_buf), "%s", tabBuf);
    g_m12_extras_subtitle_active = 1;
    g_m12_extras_subtitle_x_offset = 14;
    g_m12_extras_subtitle_y_offset = 14;
    g_m12_extras_subtitle_style = &g_textSmallShadow;
    g_m12_extras_subtitle_right_active = 0;

    m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight,
                   margin, contentY, panelW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY, M12_COLOR_BLACK);

    for (i = 0; i < total && rendered < visible; ++i) {
        const FS_ItemEntry* e = fs_item_encyclopedia_get(i);
        if (!e) break;
        if ((int)e->category != cat) continue;
        if (i < scrollOff) continue;
        if (e->attack < 0 || e->defense < 0 || e->weight < 0) {
            snprintf(statBuf, sizeof(statBuf), "PC34 SOURCE");
        } else if (e->category == (FS_ItemCategory)cat && e->attack > 0) {
            snprintf(statBuf, sizeof(statBuf), "ATK %2d  WT %2d",
                     e->attack, e->weight);
        } else if (e->category == (FS_ItemCategory)cat && e->defense > 0) {
            snprintf(statBuf, sizeof(statBuf), "DEF %2d  WT %2d",
                     e->defense, e->weight);
        } else {
            snprintf(statBuf, sizeof(statBuf), "WT %2d", e->weight);
        }
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 14, contentY + 14 + rendered * 22,
                      e->name,
                      (i == sel) ? &g_textMediumShadow : &g_textSmall);
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 220, contentY + 14 + rendered * 22,
                      statBuf, &g_textSmallAccent);
        ++rendered;
    }
    if (rendered == 0) {
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 14, contentY + 14,
                      "(no items in this category)", &g_textSmallMuted);
    }
    selItem = fs_item_encyclopedia_get(sel);
    if (selItem && selItem->description) {
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 14, framebufferHeight - 44,
                      selItem->description, &g_textSmall);
    }
    m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                  margin + 14, framebufferHeight - 24,
                  "UP/DOWN SCROLL  LEFT/RIGHT CATEGORY  ESC BACK",
                  &g_textSmallAccent);
}

/* ── Screenshot Gallery view (M12_MENU_VIEW_SCREENSHOT_GALLERY) ──
 * Renders the verification-screens/ directory as a scrollable list
 * of filenames with size info.  The full M12_ScreenshotGallery_Draw
 * grid/fullscreen is not used here; the modern renderer needs a
 * scrollable list view to match the rest of the launcher.  The
 * screenshot_gallery_m12.c M12_ScreenshotGallery_Scan() is called
 * lazily on first entry.
 *
 * Source: verification-screens/ directory contents.
 */
static void m12_draw_screenshot_gallery_view_modern(
    const M12_StartupMenuState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight)
{
    int margin = framebufferWidth / 30;

    int heroH = framebufferHeight / 4;
    int contentY;
    int panelW;
    int i;
    const M12_ScreenshotGalleryState* gal = &state->screenshotGallery;
    int total = gal->entryCount;
    int sel = gal->selectedIndex;
    int scrollOff = gal->scrollOffset;
    int visible = 12;
    int rendered = 0;
    char titleBuf[96];
    char subBuf[96];
    char indexBuf[32];
    char sizeBuf[32];

    if (margin < 12) margin = 12;
    if (heroH < 64) heroH = 64;
    contentY = margin + heroH + 10;
    panelW = framebufferWidth - (margin * 2);

    snprintf(titleBuf, sizeof(titleBuf), "SCREENSHOT GALLERY");
    if (total > 0) {
        snprintf(subBuf, sizeof(subBuf), "%d SCREENSHOTS — verification-screens/",
                 total);
        snprintf(indexBuf, sizeof(indexBuf), "%d / %d", sel + 1, total);
    } else {
        snprintf(subBuf, sizeof(subBuf), "verification-screens/ NOT FOUND");
        snprintf(indexBuf, sizeof(indexBuf), "0 / 0");
    }

    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state, framebuffer, framebufferWidth, framebufferHeight,
                         margin, margin, panelW, heroH, titleBuf);
    /* Group 7: subtitles drawn after overlay (which BLACK-fills the
     * mode 1 frame at y=34-680) so they stay visible. */
    snprintf(g_m12_extras_subtitle_buf, sizeof(g_m12_extras_subtitle_buf), "%s", subBuf);
    g_m12_extras_subtitle_active = 1;
    g_m12_extras_subtitle_x_offset = 14;
    g_m12_extras_subtitle_y_offset = 14;
    g_m12_extras_subtitle_style = &g_textSmallShadow;
    snprintf(g_m12_extras_subtitle_right_buf, sizeof(g_m12_extras_subtitle_right_buf), "%s", indexBuf);
    g_m12_extras_subtitle_right_active = 1;

    m12_draw_frame(framebuffer, framebufferWidth, framebufferHeight,
                   margin, contentY, panelW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY, M12_COLOR_BLACK);

    if (total == 0) {
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 14, contentY + 14,
                      "(no screenshots found in verification-screens/)",
                      &g_textSmallMuted);
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      margin + 14, contentY + 36,
                      "(run a verification probe to generate screens)",
                      &g_textSmallMuted);
    } else {
        for (i = 0; i < total && rendered < visible; ++i) {
            int line = i - scrollOff;
            const M12_ScreenshotGalleryEntry* e;
            if (line < 0) continue;
            if (line >= visible) break;
            e = &gal->entries[i];
            if (e->fileSize < 1024) {
                snprintf(sizeBuf, sizeof(sizeBuf), "%ld B", e->fileSize);
            } else if (e->fileSize < 1024 * 1024) {
                snprintf(sizeBuf, sizeof(sizeBuf), "%ld KB", e->fileSize / 1024);
            } else {
                snprintf(sizeBuf, sizeof(sizeBuf), "%.1f MB",
                         e->fileSize / (1024.0 * 1024.0));
            }
            m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                          margin + 14, contentY + 14 + line * 22,
                          e->filename,
                          (i == sel) ? &g_textMediumShadow : &g_textSmall);
            m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                          margin + 380, contentY + 14 + line * 22,
                          sizeBuf, &g_textSmallAccent);
            if (e->width > 0 && e->height > 0) {
                char dimBuf[32];
                snprintf(dimBuf, sizeof(dimBuf), "%dx%d", e->width, e->height);
                m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                              margin + 460, contentY + 14 + line * 22,
                              dimBuf, &g_textSmallAccent);
            }
            ++rendered;
        }
    }

    m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                  margin + 14, framebufferHeight - 24,
                  "UP/DOWN SCROLL  ACCEPT OPEN  ESC BACK",
                  &g_textSmallAccent);
}

static void m12_draw_museum_view_modern(const M12_StartupMenuState* state,
                                        unsigned char* framebuffer,
                                        int framebufferWidth,
                                        int framebufferHeight) {
    int margin = framebufferWidth / 30;
    int heroH = framebufferHeight / 4;
    int contentY;
    int leftW;
    int panelX;
    int panelW;
    int categoryIndex = m12_clamp_index(state ? state->museumSelectedIndex : 0,
                                        M12_MUSEUM_CATEGORY_COUNT);
    const M12_MuseumCategory* category = &g_museumCategories[categoryIndex];
    int pageIndex = m12_clamp_index(state ? state->museumPageIndex : 0,
                                    category->pageCount);
    int i;
    if (margin < 12) {
        margin = 12;
    }
    if (heroH < 64) {
        heroH = 64;
    }
    contentY = margin + heroH + 10;
    leftW = (framebufferWidth * 32) / 100;
    panelX = margin + leftW + 12;
    panelW = framebufferWidth - margin - panelX;

    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state,
                         framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         margin,
                         margin,
                         framebufferWidth - (margin * 2),
                         heroH,
                         "MUSEUM OF LORE");

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   margin,
                   contentY,
                   leftW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  margin + 10,
                  contentY + 10,
                  "ARCHIVE SECTIONS",
                  &g_textSmallAccent);
    for (i = 0; i < M12_MUSEUM_CATEGORY_COUNT; ++i) {
        m12_draw_museum_category_row(framebuffer,
                                     framebufferWidth,
                                     framebufferHeight,
                                     margin + 10,
                                     contentY + 30 + i * 28,
                                     leftW - 20,
                                     g_museumCategories[i].title,
                                     i == categoryIndex);
    }

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   panelX,
                   contentY,
                   panelW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  panelX + 10,
                  contentY + 10,
                  category->title,
                  &g_textMediumShadow);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  panelX + 10,
                  contentY + 30,
                  category->subtitle,
                  &g_textSmallAccent);
    {
        char pageLine[32];
        snprintf(pageLine, sizeof(pageLine), "PAGE %d/%d", pageIndex + 1, category->pageCount);
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      panelX + panelW - 72,
                      contentY + 14,
                      pageLine,
                      &g_textSmallMuted);
    }
    for (i = 0; i < 5; ++i) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      panelX + 18,
                      contentY + 58 + i * 20,
                      category->pages[pageIndex][i],
                      i == 0 ? &g_textSmallShadow : &g_textSmallMuted);
    }
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    "ESC: BACK  UP/DOWN: SECTION  LEFT/RIGHT: PAGE");
}

static void m12_draw_manual_docs_view_modern(const M12_StartupMenuState* state,
                                             unsigned char* framebuffer,
                                             int framebufferWidth,
                                             int framebufferHeight) {
    int margin = framebufferWidth / 30;
    int heroH = framebufferHeight / 4;
    int contentY;
    int panelW;
    int leftW;
    int rightX;
    int rightW;
    static const char* const primaryDocs[] = {
        "README.md",
        "RELEASE_NOTES.md",
        "docs/FIRESTAFF_GAP_LIST.md",
        "docs/DATA_ACQUISITION_CHECKLIST.md",
        "docs/DMWEB_REFERENCE.md"
    };
    static const char* const runbooks[] = {
        "docs/parity/DM1_V1_ORIGINAL_CAPTURE_RUNBOOK.md",
        "docs/theron/THERON_CAPTURE_READINESS.md",
        "docs/FIRESTAFF_GAP_LIST.md section G1",
        "GitHub README: https://github.com/yeager/firestaff#readme"
    };
    int i;
    (void)state;
    if (margin < 12) {
        margin = 12;
    }
    if (heroH < 64) {
        heroH = 64;
    }
    contentY = margin + heroH + 10;
    panelW = framebufferWidth - (margin * 2);
    leftW = (panelW - 12) / 2;
    rightX = margin + leftW + 12;
    rightW = framebufferWidth - margin - rightX;

    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state,
                         framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         margin,
                         margin,
                         panelW,
                         heroH,
                         "MANUAL / DOCS");
    snprintf(g_m12_extras_subtitle_buf,
             sizeof(g_m12_extras_subtitle_buf),
             "LOCAL PROJECT MANUAL, RUNBOOKS, DATA CHECKLISTS");
    g_m12_extras_subtitle_active = 1;
    g_m12_extras_subtitle_x_offset = 14;
    g_m12_extras_subtitle_y_offset = 14;
    g_m12_extras_subtitle_style = &g_textSmallShadow;
    g_m12_extras_subtitle_right_active = 0;

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   margin,
                   contentY,
                   leftW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  margin + 10,
                  contentY + 10,
                  "START HERE",
                  &g_textSmallAccent);
    for (i = 0; i < (int)(sizeof(primaryDocs) / sizeof(primaryDocs[0])); ++i) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      margin + 18,
                      contentY + 34 + i * 22,
                      primaryDocs[i],
                      i == 0 ? &g_textSmallShadow : &g_textSmall);
    }

    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   rightX,
                   contentY,
                   rightW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  rightX + 10,
                  contentY + 10,
                  "RUNBOOKS",
                  &g_textSmallAccent);
    for (i = 0; i < (int)(sizeof(runbooks) / sizeof(runbooks[0])); ++i) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      rightX + 18,
                      contentY + 34 + i * 22,
                      runbooks[i],
                      &g_textSmall);
    }
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  rightX + 18,
                  contentY + 140,
                  "Original game files stay user-supplied.",
                  &g_textSmallMuted);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  rightX + 18,
                  contentY + 162,
                  "Screenshots in README must be real captures.",
                  &g_textSmallMuted);
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    "ESC: BACK  ENTER: README URL IS LISTED ABOVE");
}

static void m12_draw_game_opt_row(unsigned char* framebuffer,
                                  int framebufferWidth,
                                  int framebufferHeight,
                                  int x,
                                  int y,
                                  int w,
                                  const char* label,
                                  const char* value,
                                  int selected,
                                  int dimmed,
                                  int languageIndex,
                                  int showFlag) {
    unsigned char fill = selected ? M12_COLOR_NAVY : M12_COLOR_BLACK;
    unsigned char border = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
    unsigned char valueFill = dimmed ? M12_COLOR_DARK_GRAY
                                     : (selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY);
    unsigned char valueTextC = dimmed ? M12_COLOR_DARK_GRAY
                                      : (selected ? M12_COLOR_BLACK : M12_COLOR_WHITE);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   x,
                   y,
                   w,
                   28,
                   border,
                   fill);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  x + 10,
                  y + 10,
                  label,
                  dimmed ? &g_textSmallMuted : &g_textSmallShadow);
    m12_draw_modern_status_pill(framebuffer,
                                framebufferWidth,
                                framebufferHeight,
                                x + w - 92,
                                y + 7,
                                82,
                                value,
                                valueFill,
                                border,
                                valueTextC);
    if (showFlag) {
        m12_draw_language_flag(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               x + w - 116,
                               y + 8,
                               languageIndex);
    }
}

static void m12_draw_game_options_view_modern(const M12_StartupMenuState* state,
                                              unsigned char* framebuffer,
                                              int framebufferWidth,
                                              int framebufferHeight) {
    const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(state, state->activatedIndex);
    const M12_GameCardArt* art = (state->activatedIndex >= 0 && state->activatedIndex < m12_entry_count())
                                     ? &state->cardArt[state->activatedIndex]
                                     : NULL;
    int gi = entry && entry->kind == M12_MENU_ENTRY_GAME
        ? m12_game_slot_from_id(entry->gameId)
        : -1;
    const M12_GameOptions* opts;
    int margin = framebufferWidth / 30;
    int heroH = framebufferHeight / 4;
    int contentY;
    int leftW;
    int panelX;
    int panelW;
    int rowY;
    int speedDimmed;
    int pmode;
    int aspectLocked;
    int resLocked;
    const M12_AssetVersionStatus* version;
    unsigned char gameFill;
    if (gi < 0) {
        return;
    }
    if (state->gameCardFlowStage < 2) {
        m12_draw_game_card_flow_view(state, framebuffer, framebufferWidth,
                                     framebufferHeight, entry);
        return;
    }
    opts = &state->gameOptions[gi];
    if (margin < 12) {
        margin = 12;
    }
    if (heroH < 64) {
        heroH = 64;
    }
    contentY = margin + heroH + 10;
    leftW = (framebufferWidth * 35) / 100;
    panelX = margin + leftW + 12;
    panelW = framebufferWidth - margin - panelX;
    gameFill = entry ? m12_game_card_fill(entry->gameId) : M12_COLOR_DARK_GRAY;
    speedDimmed = !opts->cheatsEnabled;
    pmode = m12_clamp_index(state->gameOptions[gi].presentationModeIndex,
                            M12_PRESENTATION_MODE_COUNT);
    aspectLocked = M12_GameOptions_RowLockedByMode(M12_GAME_OPT_ROW_ASPECT, pmode);
    resLocked = M12_GameOptions_RowLockedByMode(M12_GAME_OPT_ROW_RESOLUTION, pmode);
    version = m12_selected_version_status(state, gi);

    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state,
                         framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         margin,
                         margin,
                         framebufferWidth - (margin * 2),
                         heroH,
                         entry ? entry->title : "GAME OPTIONS");

    /* Left: card art preview */
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   margin,
                   contentY,
                   leftW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_card_preview(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          entry,
                          art,
                          margin + 10,
                          contentY + 10,
                          leftW - 20,
                          (framebufferHeight - contentY - 28) / 2,
                          gameFill,
                          M12_COLOR_YELLOW);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  margin + 10,
                  contentY + (framebufferHeight - contentY - 28) / 2 + 16,
                  entry ? entry->title : "UNKNOWN",
                  &g_textSmallShadow);
    if (entry && version && version->matched) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      margin + 10,
                      contentY + (framebufferHeight - contentY - 28) / 2 + 30,
                      "VERIFIED DATA READY",
                      &g_textSmallAccent);
    }

    /* Right: options panel */
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   panelX,
                   contentY,
                   panelW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  panelX + 10,
                  contentY + 10,
                  m12_tr(state, "GAME OPTIONS"),
                  &g_textSmallAccent);
    /* Mode badge */
    {
        const char* modeLabel = g_presentationModes[pmode];
        char modeBadge[64];
        M12_StartupLaunchGate presentationGate;
        memset(&presentationGate, 0, sizeof(presentationGate));
        if (pmode == M12_PRESENTATION_V22_MODERN &&
            M12_StartupMenu_GetLaunchGate(state, state->activatedIndex,
                                          &presentationGate) &&
            presentationGate.presentationFallback) {
            snprintf(modeBadge, sizeof(modeBadge), "%s",
                     m12_tr(state, "V2.1 UPSCALED"));
            modeLabel = modeBadge;
        }
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      panelX + 10,
                      contentY + 20,
                      m12_tr(state, modeLabel),
                      pmode == M12_PRESENTATION_V22_MODERN ? &g_textSmallMuted : &g_textSmallShadow);
    }
    {
        char rendererLine[96];
        snprintf(rendererLine, sizeof(rendererLine), "%s: %s (%s)",
                 m12_tr(state, "RENDERER"),
                 m12_tr(state, M12_StartupMenu_GetRendererBackendLabel(state)),
                 m12_tr(state, M12_StartupMenu_GetRendererBackendStatusLabel(state)));
        m12_draw_text(framebuffer, framebufferWidth, framebufferHeight,
                      panelX + 10, contentY + 30, rendererLine,
                      M12_StartupMenu_RendererBackendAvailable(state->settings.rendererBackendIndex) ? &g_textSmallAccent : &g_textSmallMuted);
    }
    rowY = contentY + 48;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "ARCHITECTURE"),
                          M12_Architecture_Label(opts->architectureIndex),
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_ARCHITECTURE,
                          0,
                          0,
                          0);
    rowY += 32;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "VERSION"),
                          version ? m12_tr(state, version->shortLabel) : "UNKNOWN",
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_VERSION,
                          0,
                          0,
                          0);
    if (version) {
        m12_draw_status_icon(framebuffer,
                             framebufferWidth,
                             framebufferHeight,
                             panelX + panelW - 132,
                             rowY + 8,
                             version->matched);
    }
    rowY += 32;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "PATCH"),
                          m12_tr(state, "UNAVAILABLE"),
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_PATCH,
                          1,
                          0,
                          0);
    rowY += 32;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "LANGUAGE"),
                          m12_game_value_language_name(state, opts),
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_LANGUAGE,
                          0,
                          opts->languageIndex,
                          1);
    rowY += 32;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "CHEATS"),
                          m12_tr(state, g_cheatsToggle[opts->cheatsEnabled]),
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_CHEATS,
                          0,
                          0,
                          0);
    rowY += 32;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "SPEED"),
                          m12_tr(state, g_speedLabels[m12_clamp_index(opts->gameSpeed, 3)]),
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_SPEED,
                          speedDimmed,
                          0,
                          0);
    if (speedDimmed) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      panelX + 10,
                      rowY + 28,
                      m12_tr(state, "ENABLE CHEATS TO UNLOCK SPEED / HOTKEYS"),
                      &g_textSmallMuted);
    }
    rowY += speedDimmed ? 42 : 32;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "ASPECT RATIO"),
                          m12_tr(state, g_aspectRatios[m12_clamp_index(opts->aspectRatio, M12_ASPECT_COUNT)]),
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_ASPECT,
                          aspectLocked,
                          0,
                          0);
    if (aspectLocked) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      panelX + 10,
                      rowY + 28,
                      m12_tr(state, "LOCKED BY V1 ORIGINAL MODE"),
                      &g_textSmallMuted);
    }
    rowY += aspectLocked ? 42 : 32;
    m12_draw_game_opt_row(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10,
                          rowY,
                          panelW - 20,
                          m12_tr(state, "RESOLUTION"),
                          m12_tr(state, g_resolutionSizes[
                              m12_clamp_index(opts->resolution, M12_RES_COUNT)].label),
                          state->gameOptSelectedRow == M12_GAME_OPT_ROW_RESOLUTION,
                          resLocked,
                          0,
                          0);
    if (resLocked) {
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      panelX + 10,
                      rowY + 28,
                      m12_tr(state,
                             pmode == M12_PRESENTATION_V20_FILTERED
                                 ? "LOCKED BY V2.0 FILTERED MODE"
                                 : "LOCKED BY V1 ORIGINAL MODE"),
                      &g_textSmallMuted);
    }
    rowY += resLocked ? 42 : 36;
    {
        int launchSelected = state->gameOptSelectedRow >= M12_GAME_OPT_ROW_COUNT;
        unsigned char launchFill = launchSelected ? M12_COLOR_GREEN : M12_COLOR_DARK_GRAY;
        unsigned char launchBorder = launchSelected ? M12_COLOR_YELLOW : M12_COLOR_GREEN;
        m12_draw_frame(framebuffer,
                       framebufferWidth,
                       framebufferHeight,
                       panelX + 10,
                       rowY,
                       panelW - 20,
                       28,
                       launchBorder,
                       launchFill);
        {
            const char* launchLabel = (entry && entry->gameId &&
                                       !M12_AssetStatus_GameAvailable(&state->assetStatus, entry->gameId))
                                          ? m12_tr(state, "> DATA FILES NOT FOUND")
                                          : (!M12_StartupMenu_RendererBackendAvailable(state->settings.rendererBackendIndex))
                                          ? m12_tr(state, "> RENDERER UNAVAILABLE")
                                          : m12_tr(state, "> LAUNCH");
            m12_draw_text(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          panelX + 10 + (panelW - 20) / 2 - 24,
                          rowY + 10,
                          launchLabel,
                          launchSelected ? &g_textSmallShadow : &g_textSmallMuted);
        }
    }
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    m12_tr(state, "ESC: BACK  ARROWS: NAVIGATE  ENTER: SELECT"));
}

static void m12_draw_message_view_modern(const M12_StartupMenuState* state,
                                         unsigned char* framebuffer,
                                         int framebufferWidth,
                                         int framebufferHeight) {
    const M12_MenuEntry* entry = M12_StartupMenu_GetEntry(state, state->activatedIndex);
    const M12_GameCardArt* art = (state->activatedIndex >= 0 && state->activatedIndex < m12_entry_count())
                                     ? &state->cardArt[state->activatedIndex]
                                     : NULL;
    int margin = framebufferWidth / 30;
    int heroH = framebufferHeight / 3;
    int contentY;
    int boxX;
    int boxW;
    unsigned char messageColor = entry && !entry->available ? M12_COLOR_LIGHT_RED : M12_COLOR_LIGHT_GREEN;
    if (margin < 12) {
        margin = 12;
    }
    if (heroH < 82) {
        heroH = 82;
    }
    contentY = margin + heroH + 14;
    boxX = margin + 18;
    boxW = framebufferWidth - ((margin + 18) * 2);
    m12_draw_modern_background(state, framebuffer, framebufferWidth, framebufferHeight);
    m12_draw_modern_hero(state,
                         framebuffer,
                         framebufferWidth,
                         framebufferHeight,
                         margin,
                         margin,
                         framebufferWidth - (margin * 2),
                         heroH,
                         m12_text(state, M12_TEXT_STATUS));
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   boxX,
                   contentY,
                   boxW,
                   framebufferHeight - contentY - 28,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    m12_draw_card_preview(framebuffer,
                          framebufferWidth,
                          framebufferHeight,
                          entry,
                          art,
                          boxX + 12,
                          contentY + 12,
                          132,
                          82,
                          entry && entry->kind == M12_MENU_ENTRY_SETTINGS
                              ? M12_COLOR_DARK_GRAY
                              : m12_game_card_fill(entry ? entry->gameId : NULL),
                          entry && entry->available ? M12_COLOR_YELLOW : M12_COLOR_LIGHT_RED);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  boxX + 160,
                  contentY + 18,
                  state->messageLine1,
                  &(M12_TextStyle){2, 1, messageColor, 1, 1, M12_COLOR_BLACK});
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  boxX + 160,
                  contentY + 52,
                  state->messageLine2,
                  &g_textSmallShadow);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  boxX + 160,
                  contentY + 74,
                  state->messageLine3,
                  &g_textSmallMuted);
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   boxX + 160,
                   contentY + 104,
                   86,
                   24,
                   M12_COLOR_YELLOW,
                   M12_COLOR_BLACK);
    m12_draw_text(framebuffer,
                  framebufferWidth,
                  framebufferHeight,
                  boxX + 190,
                  contentY + 111,
                  state->dataDirScanActive ? "CANCEL" : "OK",
                  &g_textSmallAccent);
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    m12_text(state, M12_TEXT_MESSAGE_FOOTER));
}

static void m12_draw_save_browser_view(const M12_StartupMenuState* state,
                                       unsigned char* framebuffer,
                                       int framebufferWidth,
                                       int framebufferHeight) {
    int margin = 28;
    int rowY = 86;
    int rowHeight = m12_menu_row_save_browser_pitch(state ? state->settings.fontScale : 1);
    int visibleRows;
    int i;

    if (!state) {
        return;
    }
    M12_SaveBrowser_Draw(&state->saveBrowser,
                         framebuffer,
                         framebufferWidth,
                         framebufferHeight);
    m12_draw_title(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   state,
                   m12_text(state, M12_TEXT_EYEBROW),
                   m12_tr(state, "SAVE BROWSER"));
    m12_draw_frame(framebuffer,
                   framebufferWidth,
                   framebufferHeight,
                   margin,
                   64,
                   framebufferWidth - margin * 2,
                   framebufferHeight - 112,
                   M12_COLOR_DARK_GRAY,
                   M12_COLOR_BLACK);
    visibleRows = (framebufferHeight - 150) / rowHeight;
    if (visibleRows < 1) {
        visibleRows = 1;
    }
    for (i = state->saveBrowser.scrollOffset;
         i < state->saveBrowser.entryCount &&
         i < state->saveBrowser.scrollOffset + visibleRows;
         ++i) {
        const M12_SaveBrowserEntry* entry = &state->saveBrowser.entries[i];
        int selected = (i == state->saveBrowser.selectedIndex);
        unsigned char frame = selected ? M12_COLOR_YELLOW : M12_COLOR_DARK_GRAY;
        unsigned char fill = selected ? M12_COLOR_NAVY : M12_COLOR_BLACK;
        m12_draw_frame(framebuffer,
                       framebufferWidth,
                       framebufferHeight,
                       margin + 10,
                       rowY - 4,
                       framebufferWidth - margin * 2 - 20,
                       rowHeight - 2,
                       frame,
                       fill);
        m12_draw_text(framebuffer,
                      framebufferWidth,
                      framebufferHeight,
                      margin + 18,
                      rowY,
                      entry->label[0] ? entry->label : entry->filename,
                      selected ? &g_textSmallAccent : &g_textSmall);
        rowY += rowHeight;
    }
    if (state->saveBrowser.entryCount <= 0) {
        m12_draw_centered_text(framebuffer,
                               framebufferWidth,
                               framebufferHeight,
                               framebufferHeight / 2,
                               m12_tr(state, "NO SAVES FOUND"),
                               &g_textSmallAccent);
    }
    m12_draw_footer(framebuffer,
                    framebufferWidth,
                    framebufferHeight,
                    M12_StartupMenu_SaveBrowserFooterText(state));
}

void M12_StartupMenu_Draw(const M12_StartupMenuState* state,
                          unsigned char* framebuffer,
                          int framebufferWidth,
                          int framebufferHeight) {
    if (!state || !framebuffer || framebufferWidth <= 0 || framebufferHeight <= 0) {
        return;
    }

    g_m12_active_font_scale = state->settings.fontScale;
    if (g_m12_active_font_scale < 1) {
        g_m12_active_font_scale = 1;
    } else if (g_m12_active_font_scale > 3) {
        g_m12_active_font_scale = 3;
    }
    g_m12_active_high_contrast = state->settings.highContrast ? 1 : 0;
    memset(framebuffer,
           M12_COLOR_BLACK,
           (size_t)framebufferWidth * (size_t)framebufferHeight);
    if (m12_is_original_sparse_path(state)) {
        if (state->view == M12_MENU_VIEW_MESSAGE) {
            m12_draw_sparse_message_view(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_SETTINGS) {
            m12_draw_sparse_settings_view(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_GAME_OPTIONS) {
            m12_draw_sparse_game_options_view(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_CHANGELOG) {
            m12_draw_sparse_changelog_view(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_MUSEUM) {
            m12_draw_sparse_museum_view(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_MANUAL_DOCS) {
            m12_draw_sparse_manual_docs_view(framebuffer, framebufferWidth, framebufferHeight);
        } else {
            m12_draw_sparse_main_view(state, framebuffer, framebufferWidth, framebufferHeight);
        }
        /* Screen-reader / automation manifest for the launcher (gap:
         * "Screen reader launcher state manifest"). Privacy: data-dir
         * line is suppressed by default. */
        m12_launcher_a11y_emit(state, framebufferWidth, framebufferHeight, 0);
        return;
    }
    if (m12_use_modern_layout(framebufferWidth, framebufferHeight)) {
        if (state->view == M12_MENU_VIEW_MESSAGE) {
            m12_draw_message_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_SETTINGS) {
            m12_draw_settings_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_GAME_OPTIONS) {
            m12_draw_game_options_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_CHANGELOG) {
            m12_draw_changelog_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_MUSEUM) {
            m12_draw_museum_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_MANUAL_DOCS) {
            m12_draw_manual_docs_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_BESTIARY) {
            m12_draw_bestiary_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_ITEM_ENCYCLOPEDIA) {
            m12_draw_item_encyclopedia_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_SCREENSHOT_GALLERY) {
            m12_draw_screenshot_gallery_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        } else if (state->view == M12_MENU_VIEW_SAVE_BROWSER) {
            m12_draw_save_browser_view(state, framebuffer, framebufferWidth, framebufferHeight);
        } else {
            m12_draw_main_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
        }
        m12_apply_graphics_overlay(state, framebuffer, framebufferWidth, framebufferHeight);
        /* Group 7: re-draw the extras subtitle on top of the overlay
         * so the BLACK-filled mode 1 frame does not hide it. */
        m12_draw_extras_subtitle_overlay(state, framebuffer, framebufferWidth, framebufferHeight);
        /* Screen-reader / automation manifest for the launcher (gap:
         * "Screen reader launcher state manifest"). */
        m12_launcher_a11y_emit(state, framebufferWidth, framebufferHeight, 0);
        return;
    }
    m12_draw_background(state, framebuffer, framebufferWidth, framebufferHeight);
    if (state->view == M12_MENU_VIEW_MESSAGE) {
        m12_draw_message_view(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_SETTINGS) {
        m12_draw_settings_view(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_GAME_OPTIONS) {
        m12_draw_game_options_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_CHANGELOG) {
        m12_draw_changelog_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_MUSEUM) {
        m12_draw_museum_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_MANUAL_DOCS) {
        m12_draw_manual_docs_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_BESTIARY) {
        m12_draw_bestiary_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_ITEM_ENCYCLOPEDIA) {
        m12_draw_item_encyclopedia_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_SCREENSHOT_GALLERY) {
        m12_draw_screenshot_gallery_view_modern(state, framebuffer, framebufferWidth, framebufferHeight);
    } else if (state->view == M12_MENU_VIEW_SAVE_BROWSER) {
        m12_draw_save_browser_view(state, framebuffer, framebufferWidth, framebufferHeight);
    } else {
        m12_draw_main_view(state, framebuffer, framebufferWidth, framebufferHeight);
    }
    m12_apply_graphics_overlay(state, framebuffer, framebufferWidth, framebufferHeight);
    /* Screen-reader / automation manifest for the launcher (gap:
     * "Screen reader launcher state manifest"). */
    m12_launcher_a11y_emit(state, framebufferWidth, framebufferHeight, 0);
}

int M12_StartupMenu_GetRenderPaletteLevel(const M12_StartupMenuState* state) {
    int graphicsIndex = state ? m12_clamp_index(state->settings.graphicsIndex,
                                                (int)(sizeof(g_presentationModes) /
                                                      sizeof(g_presentationModes[0])))
                              : 0;
    switch (graphicsIndex) {
        case 0:
            return 0;
        case 1:
            return 1;
        default:
            return 2;
    }
}

int M12_StartupMenu_GetPresentationMode(const M12_StartupMenuState* state) {
    if (!state) {
        return M12_PRESENTATION_V1_ORIGINAL;
    }
    return m12_clamp_index(state->settings.graphicsIndex, M12_PRESENTATION_MODE_COUNT);
}

const char* M12_StartupMenu_GetPresentationModeLabel(const M12_StartupMenuState* state) {
    int mode = M12_StartupMenu_GetPresentationMode(state);
    return g_presentationModes[mode];
}

int M12_StartupMenu_RendererBackendAvailable(int rendererBackend) {
    rendererBackend = m12_clamp_index(rendererBackend, M12_RENDERER_BACKEND_COUNT);
    return rendererBackend == M12_RENDERER_BACKEND_AUTO ||
           rendererBackend == M12_RENDERER_BACKEND_SOFTWARE ||
           rendererBackend == M12_RENDERER_BACKEND_SDL;
}

int M12_StartupMenu_GetRendererBackend(const M12_StartupMenuState* state) {
    if (!state) {
        return M12_RENDERER_BACKEND_AUTO;
    }
    return m12_clamp_index(state->settings.rendererBackendIndex, M12_RENDERER_BACKEND_COUNT);
}

const char* M12_StartupMenu_GetRendererBackendLabel(const M12_StartupMenuState* state) {
    int backend = M12_StartupMenu_GetRendererBackend(state);
    return g_rendererBackendLabels[backend];
}

const char* M12_StartupMenu_GetRendererBackendStatusLabel(const M12_StartupMenuState* state) {
    int backend = M12_StartupMenu_GetRendererBackend(state);
    return g_rendererBackendAvailable[backend];
}

/* Return the display title for a Museum of Lore category index, or
 * NULL if the index is out of range. The category data is private
 * to menu_startup_m12.c, but the screen-reader manifest in
 * menu_startup_a11y_m12.c needs the title to label the MUSEUM_CATEGORY
 * element. This getter keeps the data private and gives the a11y
 * layer a single, stable string per index. */
const char* M12_Museum_GetCategoryTitle(int index)
{
    int i = m12_clamp_index(index, M12_MUSEUM_CATEGORY_COUNT);
    if (i < 0 || i >= M12_MUSEUM_CATEGORY_COUNT) {
        return NULL;
    }
    return g_museumCategories[i].title;
}

/* Return the number of pages in the active museum category, or 0 if
 * the index is out of range. Pairs with M12_Museum_GetCategoryTitle
 * so the a11y manifest can size the page-bullet emission correctly. */
int M12_Museum_GetCategoryPageCount(int index)
{
    int i = m12_clamp_index(index, M12_MUSEUM_CATEGORY_COUNT);
    if (i < 0 || i >= M12_MUSEUM_CATEGORY_COUNT) {
        return 0;
    }
    return g_museumCategories[i].pageCount;
}

/* Return the bullet text at (category, page, bullet) in the museum.
 * Returns NULL on any out-of-range index. The bullet is the visible
 * lore line drawn at contentY + 58 + bulletIndex * 20 by
 * m12_draw_museum_view_modern. */
const char* M12_Museum_GetBullet(int categoryIndex, int pageIndex, int bulletIndex)
{
    int ci = m12_clamp_index(categoryIndex, M12_MUSEUM_CATEGORY_COUNT);
    const M12_MuseumCategory* cat;
    int pi;
    if (ci < 0 || ci >= M12_MUSEUM_CATEGORY_COUNT) {
        return NULL;
    }
    cat = &g_museumCategories[ci];
    pi = m12_clamp_index(pageIndex, cat->pageCount);
    if (pi < 0 || pi >= cat->pageCount) {
        return NULL;
    }
    if (bulletIndex < 0 || bulletIndex >= 5) {
        return NULL;
    }
    return cat->pages[pi][bulletIndex];
}

static int m12_update_custom_music_dir_dialog(
    M12_StartupMenuState* state) {
    M12_FolderDialogJob* job;
    if (!state) {
        return 0;
    }
    job = (M12_FolderDialogJob*)state->customMusicDirDialogJob;
    if (!job || job->kind != M12_FOLDER_DIALOG_CUSTOM_MUSIC ||
        !SDL_GetAtomicInt(&job->done)) {
        return 0;
    }
    state->customMusicDirDialogJob = NULL;
    state->dataDirPickerActive = 0;
    if (job->result == M12_FOLDER_DIALOG_SELECTED &&
        M12_StartupMenu_SetCustomMusicPath(state, job->path)) {
        m12_save_config(state);
        m12_set_buffered_message(state,
                                 m12_tr(state, "CUSTOM MUSIC FOLDER SELECTED"),
                                 state->settings.customMusicPath,
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    } else if (job->result == M12_FOLDER_DIALOG_CANCELLED) {
        m12_set_buffered_message(state,
                                 m12_tr(state, "CUSTOM MUSIC FOLDER UNCHANGED"),
                                 m12_tr(state, "NO FOLDER SELECTED"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    } else {
        m12_set_buffered_message(state,
                                 m12_tr(state, "CUSTOM MUSIC FOLDER UNCHANGED"),
                                 m12_tr(state, "FOLDER MISSING OR PATH TOO LONG"),
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    }
    m12_release_folder_dialog_job(job);
    return 1;
}

static int m12_update_unicode_font_dialog(M12_StartupMenuState* state) {
    M12_FolderDialogJob* job;
    if (!state) {
        return 0;
    }
    job = (M12_FolderDialogJob*)state->unicodeFontDialogJob;
    if (!job || job->kind != M12_FOLDER_DIALOG_UNICODE_FONT ||
        !SDL_GetAtomicInt(&job->done)) {
        return 0;
    }
    state->unicodeFontDialogJob = NULL;
    state->dataDirPickerActive = 0;
    if (job->result == M12_FOLDER_DIALOG_SELECTED &&
        strlen(job->path) < sizeof(state->settings.unicodeFontPath)) {
        memcpy(state->settings.unicodeFontPath, job->path,
               strlen(job->path) + 1U);
        m12_save_config(state);
        m12_set_buffered_message(state,
                                 m12_tr(state, "UNICODE FONT SELECTED"),
                                 state->settings.unicodeFontPath,
                                 m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    } else {
        m12_set_buffered_message(
            state,
            m12_tr(state, "UNICODE FONT UNCHANGED"),
            job->result == M12_FOLDER_DIALOG_CANCELLED
                ? m12_tr(state, "NO FILE SELECTED")
                : m12_tr(state, "FILE PATH TOO LONG"),
            m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    }
    m12_release_folder_dialog_job(job);
    return 1;
}

static int m12_update_artpack_dialog(M12_StartupMenuState* state) {
    M12_FolderDialogJob* job;
    if (!state) {
        return 0;
    }
    job = (M12_FolderDialogJob*)state->artpackDialogJob;
    if (!job || job->kind != M12_FOLDER_DIALOG_ARTPACK ||
        !SDL_GetAtomicInt(&job->done)) {
        return 0;
    }
    state->artpackDialogJob = NULL;
    state->dataDirPickerActive = 0;
    if (job->result == M12_FOLDER_DIALOG_SELECTED) {
        M12_ArtpackAdmissionReceipt receipt;
        if (M12_StartupMenu_SelectArtpackPath(state, job->path, &receipt)) {
            m12_save_config(state);
            m12_set_buffered_message(
                state,
                m12_tr(state, "V2.2 ARTPACK SELECTED"),
                state->settings.artpackPath,
                m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        } else {
            m12_set_buffered_message(
                state,
                m12_tr(state, "V2.2 ARTPACK REJECTED"),
                M12_ArtpackAdmission_StatusName(receipt.status),
                m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
        }
    } else {
        m12_set_buffered_message(
            state,
            m12_tr(state, "V2.2 ARTPACK UNCHANGED"),
            job->result == M12_FOLDER_DIALOG_CANCELLED
                ? m12_tr(state, "NO FILE SELECTED")
                : m12_tr(state, "FILE PATH TOO LONG"),
            m12_text(state, M12_TEXT_ESC_RETURNS_TO_MENU));
    }
    m12_release_folder_dialog_job(job);
    return 1;
}

static int m12_update_data_dir_dialog(M12_StartupMenuState* state) {
    M12_FolderDialogJob* job;
    if (!state) {
        return 0;
    }
    job = (M12_FolderDialogJob*)state->dataDirDialogJob;
    if (!job || job->kind != M12_FOLDER_DIALOG_DATA_DIRECTORY ||
        !SDL_GetAtomicInt(&job->done)) {
        return 0;
    }
    state->dataDirDialogJob = NULL;
    state->dataDirPickerActive = 0;
    if (job->result == M12_FOLDER_DIALOG_SELECTED &&
        !m12_data_directory_dialog_token_is_placeholder(job->path)) {
        (void)m12_begin_async_data_dir_scan(state, job->path, 0);
    } else {
        m12_show_data_dir_result_popup(state, 0);
        /* m12_begin_data_dir_browse captured the view that opened the
         * picker. Preserve it so cancelling from Settings returns to
         * Settings, while a picker opened from the launcher root returns
         * there naturally. */
    }
    m12_release_folder_dialog_job(job);
    return 1;
}

static int m12_update_deferred_startup_scan(M12_StartupMenuState* state) {
    M12_DeferredStartupScanJob* job;
    int threadStatus = 0;
    int partialSnapshotPublished = 0;
    M12_Config config;
    if (!state || !state->deferredScanJob) return 0;
    job = (M12_DeferredStartupScanJob*)state->deferredScanJob; M12_StartupMenu_DebugScanTraceDrain(job);
    if (job->mutex) SDL_LockMutex(job->mutex);
    state->deferredScanProgress = job->progress;
    if (job->publishedGameMask > state->deferredScanCompletedGameMask) {
        state->assetStatus = job->publishedStatus;
        state->deferredScanCompletedGameMask = job->publishedGameMask;
        partialSnapshotPublished = 1;
    }
    if (job->mutex) SDL_UnlockMutex(job->mutex);
    if (partialSnapshotPublished) {
        m12_sync_entries_from_assets(state);
        m12_apply_auto_platform_versions(state);
        (void)M12_Config_Load(&config, NULL);
        m12_apply_persisted_version_ids(state, &config);
        m12_publish_game_availability(state);
        m12_sync_card_art(state);
        if (state->debugStartup) {
            fprintf(stderr,
                    "firestaff: scan partial-ready games=dm1:%s,csb:%s,dm2:%s,nexus:%s,theron:%s\n",
                    M12_AssetStatus_GameAvailable(&state->assetStatus, "dm1")
                        ? "yes" : "no",
                    M12_AssetStatus_GameAvailable(&state->assetStatus, "csb")
                        ? "yes" : "no",
                    M12_AssetStatus_GameAvailable(&state->assetStatus, "dm2")
                        ? "yes" : "no",
                    M12_AssetStatus_GameAvailable(&state->assetStatus, "nexus")
                        ? "yes" : "no",
                    M12_AssetStatus_GameAvailable(&state->assetStatus, "theron")
                        ? "yes" : "no");
        }
    }
    if (!SDL_GetAtomicInt(&job->done)) return 1;
    if (job->thread) SDL_WaitThread(job->thread, &threadStatus);
    (void)threadStatus; M12_StartupMenu_DebugScanTraceDrain(job);
    state->deferredScanJob = NULL;
    state->deferredScanActive = 0;
    state->deferredScanProgress = job->scanState.assetStatus.scanProgress;
    if (state->debugStartup) {
        static const char* const gameIds[] = {
            "dm1", "csb", "dm2", "nexus", "theron"
        };
        const M12_AssetStatus* status = &job->scanState.assetStatus;
        const int cancelled = state->deferredScanProgress.cancelled ? 1 : 0;
        const char* result = !job->result ? "failed" :
            (cancelled ? "cancelled" : "completed");
        size_t gameIndex;
        fprintf(stderr,
                "firestaff: scan complete elapsed-ms=%llu result=%s games=",
                (unsigned long long)(SDL_GetTicks() - job->startedMs), result);
        for (gameIndex = 0U;
             gameIndex < sizeof(gameIds) / sizeof(gameIds[0]);
             ++gameIndex) {
            if (gameIndex) fputc(',', stderr);
            fprintf(stderr, "%s:%s", gameIds[gameIndex],
                    M12_AssetStatus_GameAvailable(status, gameIds[gameIndex])
                        ? "yes" : "no");
        }
        fprintf(stderr, " original-candidate=%s data=%s\n",
                M12_AssetStatus_HasOriginalFileCandidate(status)
                    ? "yes" : "no",
                M12_AssetStatus_GetDataDir(status)[0]
                    ? M12_AssetStatus_GetDataDir(status) : "(none)");
    }
    if (job->result && !state->deferredScanProgress.cancelled) {
        char canonicalDataDir[M12_ASSET_DATA_DIR_CAPACITY];
        const char* scannedDataDir;
        state->assetStatus = job->scanState.assetStatus;
        state->deferredScanCompletedGameMask = M12_DEFERRED_SCAN_ALL;
        scannedDataDir = M12_AssetStatus_GetDataDir(&state->assetStatus);
        if (job->config.dataDir[0] &&
            !m12_data_directory_dialog_token_is_placeholder(job->config.dataDir)) {
            snprintf(state->selectedDataDir, sizeof(state->selectedDataDir),
                     "%s", job->config.dataDir);
        } else if (m12_canonicalize_data_directory(
                       scannedDataDir, canonicalDataDir,
                       sizeof(canonicalDataDir))) {
            snprintf(state->selectedDataDir, sizeof(state->selectedDataDir),
                     "%s", canonicalDataDir);
        }
        config = job->config;
        config.v22_modern_assets_installed =
            M12_AssetStatus_V22ModernAssetsInstalled(&state->assetStatus);
        M12_Config_Save(&config);
        m12_apply_completed_asset_scan(state);
        m12_finalize_scan_messages(state);
        if (state->dm1LanguageRescanPending) {
            m12_request_dm1_language_scan(state);
        }
    }
    m12_free_deferred_startup_scan_job(job);
    return 1;
}

int M12_StartupMenu_Update(M12_StartupMenuState* state) {
    M12_DataDirScanJob* job;
    int changed;
    if (!state) {
        return 0;
    }
    changed = m12_update_custom_music_dir_dialog(state);
    if (m12_update_unicode_font_dialog(state)) {
        changed = 1;
    }
    if (m12_update_artpack_dialog(state)) {
        changed = 1;
    }
    if (m12_update_data_dir_dialog(state)) {
        changed = 1;
    }
    if (m12_update_deferred_startup_scan(state)) {
        changed = 1;
    }
    if (m12_resume_deferred_theron_selection(state)) {
        changed = 1;
    }
    job = (M12_DataDirScanJob*)state->dataDirScanJob;
    if (!job) {
        return changed;
    }
    if (job->mutex) {
        SDL_LockMutex(job->mutex);
    }
    state->dataDirScanProgress = job->progress;
    if (job->mutex) {
        SDL_UnlockMutex(job->mutex);
    }
    if (state->dataDirScanActive) {
        m12_update_data_dir_scan_message(state);
        changed = 1;
    }
    if (SDL_GetAtomicInt(&job->done)) {
        char restartRoot[M12_ASSET_DATA_DIR_CAPACITY]={0};
        int returnView=job->returnView, returnNavLevel=job->returnNavLevel;
        int languageMismatch=job->dm1DungeonLanguage!=m12_dm1_dungeon_language(state);
        int threadStatus = 0;
        if (languageMismatch || state->dm1LanguageRescanPending)
            snprintf(restartRoot,sizeof(restartRoot),"%s",job->selectedDataDir);
        SDL_WaitThread(job->thread, &threadStatus);
        (void)threadStatus;
        state->dataDirScanProgress =
            *M12_AssetStatus_GetScanProgress(&job->assetStatus);
        state->dataDirScanActive = 0;
        /* Input can cancel after the worker's final progress callback but
         * before this UI-thread publication. Honor that accepted request even
         * when the completed worker did not observe it. */
        state->dataDirScanCancelled = state->dataDirScanProgress.cancelled ||
            state->dataDirScanCancelRequested ||
            SDL_GetAtomicInt(&job->cancelRequested) || languageMismatch;
        if (state->dataDirScanCancelled) {
            state->dataDirScanProgress.cancelRequested = 1;
            state->dataDirScanProgress.cancelled = 1;
        }
        state->dataDirScanJob = NULL;
        if (job->result && !state->dataDirScanCancelled) {
            state->assetStatus = job->assetStatus;
            m12_preserve_selected_data_directory(state,
                                                 job->selectedDataDir);
            m12_apply_completed_asset_scan(state);
            if (job->languageRescan) {
                state->view=job->returnView;
                g_nav_level=(M12_NavLevel)job->returnNavLevel;
            } else m12_show_completed_data_dir_scan_message(state);
        } else if (job->languageRescan) {
            m12_show_language_scan_result(state,state->dataDirScanCancelled,
                job->returnView,job->returnNavLevel);
        } else {
            char line3[160];
            m12_format_data_dir_line(state, line3, sizeof(line3));
            m12_enter_message_view(state);
            state->messageReturnView = M12_MENU_VIEW_MAIN;
            state->messageReturnNavLevel = (int)M12_NAV_MAIN;
            m12_set_buffered_message(
                state,
                state->dataDirScanCancelled
                    ? m12_tr(state, "DATA SCAN CANCELLED")
                    : m12_tr(state, "DATA SCAN FAILED"),
                state->dataDirScanCancelled
                    ? m12_tr(state, "GAME AVAILABILITY WAS NOT UPDATED")
                    : m12_tr(state, "CHOOSE AN EXISTING FOLDER"),
                line3);
        }
        m12_free_data_dir_scan_job(job);
        state->dm1LanguageRescanPending=0;
        if (restartRoot[0]) {
            state->view=returnView;
            g_nav_level=(M12_NavLevel)returnNavLevel;
            (void)m12_begin_async_data_dir_scan(state,restartRoot,1);
        }
        changed = 1;
    }
    return changed;
}

static void m12_draw_scan_progress_localized(
    const M12_AssetScanProgress* progress,
    int languageIndex,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight,
    int clearFramebuffer) {
    size_t pct = 0U;
    int cardX, cardY, cardW, cardH;
    int barX, barY, barW, barH, fillW;
    char line1[64];
    char line2[128];
    char percentText[16];
    if (!framebuffer || framebufferWidth <= 0 || framebufferHeight <= 0) {
        return;
    }
    if (clearFramebuffer) {
        memset(framebuffer, 0,
               (size_t)framebufferWidth * (size_t)framebufferHeight);
    }
    if (progress && progress->totalSteps > 0U) {
        pct = (progress->completedSteps * 100U +
               progress->currentStepPercent) / progress->totalSteps;
        if (pct > 100U) pct = 100U;
    }
    snprintf(line1, sizeof(line1), "%s",
             m12_translate_for_locale(
                 m12_clamp_index(languageIndex, M12_UI_LANGUAGE_COUNT),
                 "SCANNING GAME DATA"));
    snprintf(percentText, sizeof(percentText), "%zu%%", pct);
    if (progress && progress->currentGameId[0] != '\0') {
        snprintf(line2, sizeof(line2), "%s  %s",
                 m12_scan_game_display_title_for_locale(
                     languageIndex, progress->currentGameId),
                 m12_scan_task_for_locale(languageIndex,
                                          progress->currentTask));
    } else if (progress && progress->currentTask[0] != '\0') {
        snprintf(line2, sizeof(line2), "%s",
                 m12_scan_task_for_locale(languageIndex,
                                          progress->currentTask));
    } else {
        line2[0] = '\0';
    }
    /* Keep the progress card in the lower middle of the launcher. The
     * narrower silhouette leaves room around it while staying readable at
     * the launcher's 480x270 working resolution. */
    cardW = framebufferWidth * 78 / 100;
    if (cardW > 560) cardW = 560;
    if (cardW > framebufferWidth - 12) cardW = framebufferWidth - 12;
    cardH = 80;
    if (cardH > framebufferHeight - 12) cardH = framebufferHeight - 12;
    if (cardW < 1 || cardH < 1) return;
    cardX = (framebufferWidth - cardW) / 2;
    cardY = framebufferHeight * 61 / 100;
    if (cardY + cardH > framebufferHeight - 6) {
        cardY = framebufferHeight - cardH - 6;
    }
    if (cardY < 6) cardY = 6;
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                  cardX, cardY, cardW, cardH, M12_COLOR_NAVY);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                  cardX, cardY, cardW, 1, M12_COLOR_DARK_GRAY);
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                  cardX, cardY + cardH - 1, cardW, 1,
                  M12_COLOR_DARK_GRAY);
    {
        int textWidth;
        int haveTtfLine1 = m11_ttf_measure_string(line1, 16, &textWidth);
        if (!haveTtfLine1) textWidth = m12_measure_text(line1, 2, 1);
        int textX = cardX + 18;
        if (!haveTtfLine1 ||
            m11_ttf_render_string(framebuffer, framebufferWidth,
                                  framebufferHeight, textX, cardY + 12,
                                  line1, 16, M12_COLOR_WHITE) == 0) {
            m12_draw_centered_text(framebuffer, framebufferWidth,
                                   framebufferHeight, cardY + 12, line1,
                                   &g_textMediumShadow);
        }
        if (m11_ttf_measure_string(percentText, 16, &textWidth)) {
            int percentX = cardX + cardW - 18 - textWidth;
            (void)m11_ttf_render_string(framebuffer, framebufferWidth,
                                        framebufferHeight, percentX,
                                        cardY + 12, percentText, 16,
                                        M12_COLOR_WHITE);
        }
        if (line2[0] != '\0') {
            int haveTtfLine2 = m11_ttf_measure_string(line2, 11, &textWidth);
            if (!haveTtfLine2) textWidth = m12_measure_text(line2, 1, 1);
            textX = (framebufferWidth - textWidth) / 2;
            if (!haveTtfLine2 ||
                m11_ttf_render_string(framebuffer, framebufferWidth,
                                  framebufferHeight, textX, cardY + 35,
                                      line2, 11, M12_COLOR_LIGHT_CYAN) == 0) {
                m12_draw_centered_text(framebuffer, framebufferWidth,
                                       framebufferHeight, cardY + 34, line2,
                                       &g_textSmallAccent);
            }
        }
    }
    barX = cardX + 22;
    barY = cardY + cardH - 14;
    barW = cardW - 44;
    barH = 4;
    m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                  barX, barY, barW, barH, M12_COLOR_DARK_GRAY);
    fillW = (int)((size_t)barW * pct / 100U);
    if (fillW > 0) {
        m12_fill_rect(framebuffer, framebufferWidth, framebufferHeight,
                      barX, barY, fillW, barH,
                      M12_COLOR_LIGHT_CYAN);
    }
}

void M12_StartupMenu_DrawScanProgressLocalized(
    const M12_AssetScanProgress* progress,
    int languageIndex,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight) {
    m12_draw_scan_progress_localized(progress, languageIndex, framebuffer,
                                     framebufferWidth, framebufferHeight, 1);
}

void M12_StartupMenu_DrawScanProgressOverlayLocalized(
    const M12_AssetScanProgress* progress,
    int languageIndex,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight) {
    m12_draw_scan_progress_localized(progress, languageIndex, framebuffer,
                                     framebufferWidth, framebufferHeight, 0);
}

void M12_StartupMenu_DrawScanProgress(const M12_AssetScanProgress* progress,
                                      unsigned char* framebuffer,
                                      int framebufferWidth,
                                      int framebufferHeight) {
    M12_StartupMenu_DrawScanProgressLocalized(progress, 0, framebuffer,
                                              framebufferWidth,
                                              framebufferHeight);
}

void M12_StartupMenu_Destroy(M12_StartupMenuState* state) {
    M12_DataDirScanJob* job;
    M12_DeferredStartupScanJob* deferredJob;
    M12_FolderDialogJob* musicDialogJob;
    M12_FolderDialogJob* dataDialogJob;
    M12_FolderDialogJob* unicodeFontDialogJob;
    M12_FolderDialogJob* artpackDialogJob;
    if (!state) {
        return;
    }
    musicDialogJob = (M12_FolderDialogJob*)
        state->customMusicDirDialogJob;
    state->customMusicDirDialogJob = NULL;
    dataDialogJob = (M12_FolderDialogJob*)state->dataDirDialogJob;
    state->dataDirDialogJob = NULL;
    unicodeFontDialogJob = (M12_FolderDialogJob*)state->unicodeFontDialogJob;
    state->unicodeFontDialogJob = NULL;
    artpackDialogJob = (M12_FolderDialogJob*)state->artpackDialogJob;
    state->artpackDialogJob = NULL;
    if (dataDialogJob || musicDialogJob || unicodeFontDialogJob ||
        artpackDialogJob) {
        state->dataDirPickerActive = 0;
    }
    m12_release_folder_dialog_job(dataDialogJob);
    m12_release_folder_dialog_job(musicDialogJob);
    m12_release_folder_dialog_job(unicodeFontDialogJob);
    m12_release_folder_dialog_job(artpackDialogJob);
    deferredJob = (M12_DeferredStartupScanJob*)state->deferredScanJob;
    if (deferredJob) {
        SDL_SetAtomicInt(&deferredJob->cancelRequested, 1);
        if (deferredJob->thread) {
            int threadStatus = 0;
            SDL_WaitThread(deferredJob->thread, &threadStatus);
            (void)threadStatus;
        }
        state->deferredScanJob = NULL;
        state->deferredScanActive = 0;
        m12_free_deferred_startup_scan_job(deferredJob);
    }
    job = (M12_DataDirScanJob*)state->dataDirScanJob;
    if (job) {
        SDL_SetAtomicInt(&job->cancelRequested, 1);
        if (job->thread) {
            int threadStatus = 0;
            SDL_WaitThread(job->thread, &threadStatus);
            (void)threadStatus;
        }
        state->dataDirScanJob = NULL;
        state->dataDirScanActive = 0;
        m12_free_data_dir_scan_job(job);
    }
}

static int m12_theron_campaign_media_identity_matches(
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* left,
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* right)
{
    if (!left || !right ||
        left->status != THERON_V1_TRACK02_CAMPAIGN_MEDIA_READY ||
        right->status != THERON_V1_TRACK02_CAMPAIGN_MEDIA_READY ||
        left->ambiguous || right->ambiguous ||
        left->virtual_container || right->virtual_container ||
        left->no_media_extracted || right->no_media_extracted ||
        !left->launchable_direct_media || !right->launchable_direct_media ||
        !left->exact_layout_bound || !right->exact_layout_bound ||
        left->track02_variant != right->track02_variant ||
        strcmp(left->track02_md5, right->track02_md5) != 0 ||
        strcmp(left->candidate_path, right->candidate_path) != 0 ||
        strcmp(left->direct_media.payload_path, right->direct_media.payload_path) != 0 ||
        strcmp(left->direct_media.track02_md5, right->direct_media.track02_md5) != 0 ||
        left->direct_media.cue_consumed != right->direct_media.cue_consumed ||
        left->direct_media.mode1_2352 != right->direct_media.mode1_2352 ||
        left->direct_media.mode1_2048 != right->direct_media.mode1_2048 ||
        left->direct_media.cue_index01_sector != right->direct_media.cue_index01_sector ||
        left->direct_media.payload_bytes != right->direct_media.payload_bytes ||
        left->direct_media.sector_count != right->direct_media.sector_count ||
        left->direct_media.first_user_data_offset != right->direct_media.first_user_data_offset ||
        left->direct_media.logical_user_data_window_bytes != right->direct_media.logical_user_data_window_bytes) {
        return 0;
    }
    return 1;
}

static void m12_theron_clear_trace_campaign_bindings(M12_StartupMenuState* state)
{
    if (!state) return;
    memset(&state->theronLaunchTraceIdentity, 0,
           sizeof(state->theronLaunchTraceIdentity));
    state->theronLaunchTraceIdentityBound = 0;
    memset(&state->theronTraceBundle, 0, sizeof(state->theronTraceBundle));
    state->theronTraceBundleBound = 0;
    memset(&state->theronSectorRecordCorpus, 0,
           sizeof(state->theronSectorRecordCorpus));
    state->theronSectorRecordCorpusBound = 0;
    memset(&state->theronHandoffArtifactCorpus, 0,
           sizeof(state->theronHandoffArtifactCorpus));
    state->theronHandoffArtifactCorpusBound = 0;
    memset(&state->theronDungeonCapturePlan, 0,
           sizeof(state->theronDungeonCapturePlan));
    state->theronDungeonCapturePlanBound = 0;
    memset(&state->theronLaterRouteCandidate, 0,
           sizeof(state->theronLaterRouteCandidate));
    state->theronLaterRouteCandidateBound = 0;
    memset(&state->theronLaterRouteCandidateIndex, 0,
           sizeof(state->theronLaterRouteCandidateIndex));
    state->theronLaterRouteCandidateIndexBound = 0;
}

static int m12_theron_later_route_candidate_index_current(
    const M12_StartupMenuState* state,
    const Theron_V1Track02LaterRouteCandidateCampaignIndex* index)
{
    Theron_V1Track02LaterRouteCandidateCampaignIndex current;
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* media;

    if (!state || !index || !state->theronLaunchTraceIdentityBound ||
        !state->theronLaunchTraceIdentity.valid ||
        !state->theronLaunchTraceIdentity.direct_campaign_consumed ||
        !state->theronLaunchTraceIdentity.loader_trace_consumed ||
        !state->theronLaunchTraceIdentity.event_log_consumed ||
        !state->theronLaunchTraceIdentity.campaign_layout_epoch ||
        !state->theronLaunchTraceIdentity.track02_md5[0]) {
        return 0;
    }
    media = M12_AssetStatus_GetTheronCampaignMedia(&state->assetStatus);
    if (!M12_AssetStatus_TheronCampaignMediaLaunchReady(&state->assetStatus) ||
        !media || strcmp(state->theronLaunchTraceIdentity.track02_md5,
                         media->track02_md5) != 0) {
        return 0;
    }
    return theron_v1_track02_later_route_candidate_campaign_index_current(
        index, state->theronLaunchTraceIdentity.campaign_layout_epoch, &current);
}

static int m12_theron_later_route_candidate_indexes_match(
    const Theron_V1Track02LaterRouteCandidateCampaignIndex* left,
    const Theron_V1Track02LaterRouteCandidateCampaignIndex* right)
{
    unsigned i;

    if (!left || !right || left->count != right->count) return 0;
    for (i = 0u; i < left->count; ++i) {
        const Theron_V1Track02LaterRouteCandidateReceipt* a = &left->entries[i];
        const Theron_V1Track02LaterRouteCandidateReceipt* b = &right->entries[i];
        if (a->status != b->status ||
            a->observed_trace_row_consumed != b->observed_trace_row_consumed ||
            a->direct_media_consumed != b->direct_media_consumed ||
            a->replay_tail_consumed != b->replay_tail_consumed ||
            a->opaque_only != b->opaque_only || a->loader_pc != b->loader_pc ||
            a->record != b->record || a->raw_sector != b->raw_sector ||
            a->destination_identity != b->destination_identity ||
            a->campaign_layout_epoch != b->campaign_layout_epoch) return 0;
    }
    return 1;
}

int M12_StartupMenu_ScanTheronCampaignMedia(
    M12_StartupMenuState* state,
    const char* requestedMediaPath,
    const char* expectedTrack02Md5,
    const Theron_V1Track02CaptureTargetPlan* plan)
{
    Theron_V1Track02CampaignMediaDiscoveryReceipt previous_media;
    uint32_t previous_plan_identity;
    uint32_t current_plan_identity;
    int launch_ready;

    if (!state) return 0;
    previous_media = state->assetStatus.theronCampaignMedia;
    previous_plan_identity = theron_v1_track02_capture_target_plan_identity(
        &state->assetStatus.theronCampaignMediaPlan);
    launch_ready = M12_AssetStatus_ScanTheronCampaignMedia(
        &state->assetStatus, requestedMediaPath, expectedTrack02Md5, plan);
    ++state->theronCampaignMediaScanEpoch;
    if (!state->theronCampaignMediaScanEpoch) {
        state->theronCampaignMediaScanEpoch = 1u;
    }
    current_plan_identity = theron_v1_track02_capture_target_plan_identity(
        &state->assetStatus.theronCampaignMediaPlan);
    if (!launch_ready || !previous_plan_identity ||
        !m12_theron_campaign_media_identity_matches(
            &previous_media, &state->assetStatus.theronCampaignMedia) ||
        previous_plan_identity != current_plan_identity) {
        m12_theron_clear_trace_campaign_bindings(state);
    }
    return launch_ready;
}

int M12_StartupMenu_ValidateTheronCampaignLaunchIntent(
    const M12_StartupMenuState* state,
    const M12_LaunchIntent* intent)
{
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* current;
    uint32_t current_plan_identity;
    uint32_t intent_plan_identity;
    int candidate_index_valid;
    if (!state || !intent || !intent->valid || !intent->gameId ||
        strcmp(intent->gameId, "theron") != 0 || !intent->theronCampaignMediaBound ||
        !intent->theronCampaignMediaScanEpoch ||
        intent->theronCampaignMediaScanEpoch != state->theronCampaignMediaScanEpoch ||
        !M12_AssetStatus_TheronCampaignMediaLaunchReady(&state->assetStatus)) {
        return 0;
    }
    current = M12_AssetStatus_GetTheronCampaignMedia(&state->assetStatus);
    current_plan_identity = theron_v1_track02_capture_target_plan_identity(
        &state->assetStatus.theronCampaignMediaPlan);
    intent_plan_identity = theron_v1_track02_capture_target_plan_identity(
        &intent->theronCampaignMediaPlan);
    candidate_index_valid =
        intent->theronLaterRouteCandidateIndexBound ==
            state->theronLaterRouteCandidateIndexBound &&
        (!intent->theronLaterRouteCandidateIndexBound ||
         (m12_theron_later_route_candidate_index_current(
              state, &state->theronLaterRouteCandidateIndex) &&
          m12_theron_later_route_candidate_index_current(
              state, &intent->theronLaterRouteCandidateIndex) &&
          m12_theron_later_route_candidate_indexes_match(
              &intent->theronLaterRouteCandidateIndex,
              &state->theronLaterRouteCandidateIndex)));
    return m12_theron_campaign_media_identity_matches(&intent->theronCampaignMedia,
                                                       current) &&
        theron_v1_track02_campaign_media_bind_capture_plan(
            &intent->theronCampaignMedia, &intent->theronCampaignMediaPlan) &&
        theron_v1_track02_campaign_media_bind_capture_plan(
            current, &state->assetStatus.theronCampaignMediaPlan) &&
        intent->theronSrmCampaignReplayBound == state->theronSrmCampaignReplayBound &&
        (!intent->theronSrmCampaignReplayBound ||
         (intent->theronSrmCampaignReplay.valid && state->theronSrmCampaignReplay.valid &&
          !strcmp(intent->theronSrmCampaignReplay.srm_md5, state->theronSrmCampaignReplay.srm_md5) &&
          intent->theronSrmCampaignReplay.srm_size == state->theronSrmCampaignReplay.srm_size &&
          intent->theronSrmCampaignReplay.srm_identity_fnv1a == state->theronSrmCampaignReplay.srm_identity_fnv1a &&
          intent->theronSrmCampaignReplay.campaign_layout_epoch == state->theronSrmCampaignReplay.campaign_layout_epoch &&
          intent->theronSrmCampaignReplay.replay_final_record == state->theronSrmCampaignReplay.replay_final_record &&
          intent->theronSrmCampaignReplay.replay_final_raw_sector == state->theronSrmCampaignReplay.replay_final_raw_sector)) &&
        intent->theronSrmLaunchDiscoveryBound == state->theronSrmLaunchDiscoveryBound &&
        (!intent->theronSrmLaunchDiscoveryBound ||
         (intent->theronSrmLaunchDiscovery.status == THERON_V1_SRM_LAUNCH_DISCOVERY_READY &&
          state->theronSrmLaunchDiscovery.status == THERON_V1_SRM_LAUNCH_DISCOVERY_READY &&
          intent->theronSrmLaunchDiscovery.direct_candidate_count == state->theronSrmLaunchDiscovery.direct_candidate_count &&
          intent->theronSrmLaunchDiscovery.virtual_candidate_count == state->theronSrmLaunchDiscovery.virtual_candidate_count &&
          !strcmp(intent->theronSrmLaunchDiscovery.admission.srm_md5, state->theronSrmLaunchDiscovery.admission.srm_md5) &&
          intent->theronSrmLaunchDiscovery.admission.srm_size == state->theronSrmLaunchDiscovery.admission.srm_size &&
          !strcmp(intent->theronSrmLaunchDiscovery.track02_md5, state->theronSrmLaunchDiscovery.track02_md5))) &&
        intent->theronLaunchTraceIdentityBound == state->theronLaunchTraceIdentityBound &&
        (!intent->theronLaunchTraceIdentityBound ||
         (intent->theronLaunchTraceIdentity.valid && state->theronLaunchTraceIdentity.valid &&
          !strcmp(intent->theronLaunchTraceIdentity.source_trace_md5, state->theronLaunchTraceIdentity.source_trace_md5) &&
          !strcmp(intent->theronLaunchTraceIdentity.event_log_md5, state->theronLaunchTraceIdentity.event_log_md5) &&
          intent->theronLaunchTraceIdentity.campaign_layout_epoch == state->theronLaunchTraceIdentity.campaign_layout_epoch &&
          intent->theronLaunchTraceIdentity.final_track02_record == state->theronLaunchTraceIdentity.final_track02_record &&
          intent->theronLaunchTraceIdentity.final_raw_sector == state->theronLaunchTraceIdentity.final_raw_sector)) &&
        intent->theronTraceBundleBound == state->theronTraceBundleBound &&
        (!intent->theronTraceBundleBound ||
         (intent->theronTraceBundle.status == THERON_V1_TRACK02_TRACE_BUNDLE_READY &&
          state->theronTraceBundle.status == THERON_V1_TRACK02_TRACE_BUNDLE_READY &&
          !strcmp(intent->theronTraceBundle.trace.source_trace_md5, state->theronTraceBundle.trace.source_trace_md5) &&
          !strcmp(intent->theronTraceBundle.trace.event_log_md5, state->theronTraceBundle.trace.event_log_md5) &&
          intent->theronTraceBundle.campaign_layout_epoch == state->theronTraceBundle.campaign_layout_epoch &&
          current_plan_identity && intent_plan_identity &&
          intent->theronTraceBundle.capture_target_plan_identity == current_plan_identity &&
          state->theronTraceBundle.capture_target_plan_identity == current_plan_identity)) &&
        intent->theronSectorRecordCorpusBound == state->theronSectorRecordCorpusBound &&
        (!intent->theronSectorRecordCorpusBound ||
         (intent->theronSectorRecordCorpus.status == THERON_V1_TRACK02_SECTOR_RECORD_CORPUS_READY &&
          state->theronSectorRecordCorpus.status == THERON_V1_TRACK02_SECTOR_RECORD_CORPUS_READY &&
          intent->theronSectorRecordCorpus.direct_candidate_count == 1u &&
          state->theronSectorRecordCorpus.direct_candidate_count == 1u &&
          intent->theronSectorRecordCorpus.direct_regular_files_verified &&
          state->theronSectorRecordCorpus.direct_regular_files_verified &&
          intent->theronSectorRecordCorpus.track02_md5_verified &&
          state->theronSectorRecordCorpus.track02_md5_verified &&
          intent->theronSectorRecordCorpus.trace_md5_verified &&
          state->theronSectorRecordCorpus.trace_md5_verified &&
          !strcmp(intent->theronSectorRecordCorpus.coalesced_trace_md5,
                  state->theronSectorRecordCorpus.coalesced_trace_md5) &&
          !strcmp(intent->theronSectorRecordCorpus.media.track02_md5,
                  current->track02_md5) &&
          !strcmp(intent->theronSectorRecordCorpus.sector_record.track02_md5,
                  current->track02_md5) &&
          intent->theronSectorRecordCorpus.sector_record.resolved_track02_record ==
              state->theronSectorRecordCorpus.sector_record.resolved_track02_record &&
          intent->theronSectorRecordCorpus.sector_record.record_user_data_hash ==
              state->theronSectorRecordCorpus.sector_record.record_user_data_hash &&
          intent->theronSectorRecordCorpus.sector_record.observed_raw_sector_checksum ==
              state->theronSectorRecordCorpus.sector_record.observed_raw_sector_checksum &&
          (!state->theronLaunchTraceIdentityBound ||
           (!strcmp(intent->theronSectorRecordCorpus.coalesced_trace_md5,
                    state->theronLaunchTraceIdentity.source_trace_md5))))) &&
        intent->theronHandoffArtifactCorpusBound == state->theronHandoffArtifactCorpusBound &&
        (!intent->theronHandoffArtifactCorpusBound ||
         (intent->theronHandoffArtifactCorpus.status == THERON_V1_TRACK02_HANDOFF_ARTIFACT_CORPUS_READY &&
          state->theronHandoffArtifactCorpus.status == THERON_V1_TRACK02_HANDOFF_ARTIFACT_CORPUS_READY &&
          intent->theronHandoffArtifactCorpus.direct_candidate_count == 1u &&
          state->theronHandoffArtifactCorpus.direct_candidate_count == 1u &&
          intent->theronHandoffArtifactCorpus.no_draw_only &&
          state->theronHandoffArtifactCorpus.no_draw_only &&
          intent->theronHandoffArtifactCorpus.capture_target_plan_identity == current_plan_identity &&
          state->theronHandoffArtifactCorpus.capture_target_plan_identity == current_plan_identity &&
          intent->theronHandoffArtifactCorpus.artifact.descriptor_selector ==
              state->theronHandoffArtifactCorpus.artifact.descriptor_selector &&
          intent->theronHandoffArtifactCorpus.artifact.descriptor_ordinal ==
              state->theronHandoffArtifactCorpus.artifact.descriptor_ordinal &&
          intent->theronHandoffArtifactCorpus.artifact.descriptor_source_hash ==
              state->theronHandoffArtifactCorpus.artifact.descriptor_source_hash &&
          !strcmp(intent->theronHandoffArtifactCorpus.track02_md5, current->track02_md5) &&
          !strcmp(state->theronHandoffArtifactCorpus.track02_md5, current->track02_md5) &&
          ((!state->theronLaunchTraceIdentityBound ||
            (!strcmp(intent->theronHandoffArtifactCorpus.source_trace_md5,
                     state->theronLaunchTraceIdentity.source_trace_md5) &&
             !strcmp(state->theronHandoffArtifactCorpus.source_trace_md5,
                     state->theronLaunchTraceIdentity.source_trace_md5))) &&
           theron_v1_track02_handoff_artifact_corpus_matches_plan(
               &intent->theronHandoffArtifactCorpus,
               &state->assetStatus.theronCampaignMediaPlan,
               state->theronLaunchTraceIdentityBound ?
                   state->theronLaunchTraceIdentity.source_trace_md5 : NULL) &&
           theron_v1_track02_handoff_artifact_corpus_matches_plan(
               &state->theronHandoffArtifactCorpus,
               &state->assetStatus.theronCampaignMediaPlan,
               state->theronLaunchTraceIdentityBound ?
                   state->theronLaunchTraceIdentity.source_trace_md5 : NULL)))) &&
        candidate_index_valid;
}

int M12_StartupMenu_ValidateTheronCampaignCaptureRequiredIntent(
    const M12_StartupMenuState* state,
    const M12_LaunchIntent* intent)
{
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* current;

    if (!state || !intent || !intent->valid || !intent->gameId ||
        strcmp(intent->gameId, "theron") != 0 ||
        !intent->theronCampaignMediaBound ||
        !intent->theronCampaignMediaScanEpoch ||
        intent->theronCampaignMediaScanEpoch != state->theronCampaignMediaScanEpoch ||
        !M12_AssetStatus_TheronCampaignMediaLaunchReady(&state->assetStatus) ||
        intent->theronSrmCampaignReplayBound ||
        intent->theronSrmLaunchDiscoveryBound ||
        intent->theronLaunchTraceIdentityBound ||
        intent->theronTraceBundleBound ||
        intent->theronSectorRecordCorpusBound ||
        intent->theronDungeonCapturePlanBound ||
        intent->theronHandoffArtifactCorpusBound ||
        intent->theronLaterRouteCandidateBound ||
        intent->theronLaterRouteCandidateIndexBound) {
        return 0;
    }
    current = M12_AssetStatus_GetTheronCampaignMedia(&state->assetStatus);
    if (intent->theronCampaignMedia.direct_media.status !=
            THERON_V1_TRACK02_MEDIA_INTAKE_READY ||
        intent->theronCampaignMedia.direct_media.failure_reason !=
            THERON_V1_TRACK02_MEDIA_REASON_NONE ||
        (!intent->theronCampaignMedia.direct_media.mode1_2352 &&
         !intent->theronCampaignMedia.direct_media.mode1_2048) ||
        (intent->theronCampaignMedia.direct_media.mode1_2352 &&
         intent->theronCampaignMedia.direct_media.mode1_2048) ||
        !intent->theronCampaignMedia.direct_media.payload_path[0] ||
        !intent->theronCampaignMedia.direct_media.payload_bytes ||
        !intent->theronCampaignMedia.direct_media.sector_count ||
        !intent->theronCampaignMedia.direct_media.logical_user_data_window_bytes) {
        return 0;
    }
    return m12_theron_campaign_media_identity_matches(
               &intent->theronCampaignMedia, current) &&
        theron_v1_track02_campaign_media_bind_capture_plan(
            &intent->theronCampaignMedia, &intent->theronCampaignMediaPlan) &&
        theron_v1_track02_campaign_media_bind_capture_plan(
            current, &state->assetStatus.theronCampaignMediaPlan);
}

int M12_StartupMenu_BindTheronSrmCampaignReplay(M12_StartupMenuState* state,
    const Theron_V1SrmCampaignReplayReceipt* receipt) {
    if (!state || !receipt || !receipt->valid || !receipt->opaque_save_consumed ||
        !receipt->direct_campaign_consumed || !receipt->replay_consumed ||
        receipt->save_semantics_decoded || receipt->synthetic_fallback_used) {
        if (state) { memset(&state->theronSrmCampaignReplay, 0, sizeof(state->theronSrmCampaignReplay)); state->theronSrmCampaignReplayBound = 0; }
        return 0;
    }
    if (!receipt->srm_size || !receipt->srm_identity_fnv1a || !receipt->srm_md5[0] ||
        !receipt->track02_md5[0] || !receipt->campaign_layout_epoch ||
        !receipt->replay_final_record || !receipt->replay_final_raw_sector) {
        memset(&state->theronSrmCampaignReplay, 0, sizeof(state->theronSrmCampaignReplay));
        state->theronSrmCampaignReplayBound = 0;
        return 0;
    }
    state->theronSrmCampaignReplay = *receipt;
    state->theronSrmCampaignReplayBound = 1;
    return 1;
}

int M12_StartupMenu_BindTheronSrmLaunchDiscovery(M12_StartupMenuState* state,
    const Theron_V1SrmLaunchDiscoveryReceipt* receipt) {
    if (!state || !receipt || receipt->status != THERON_V1_SRM_LAUNCH_DISCOVERY_READY ||
        receipt->virtual_candidate_count || !receipt->direct_regular_file_verified ||
        !receipt->source_md5_verified || !receipt->track02_identity_verified ||
        receipt->save_semantics_decoded || receipt->synthetic_fallback_used ||
        receipt->track02_variant != state->assetStatus.theronCampaignMedia.track02_variant ||
        strcmp(receipt->track02_md5, state->assetStatus.theronCampaignMedia.track02_md5)) {
        if (state) { memset(&state->theronSrmLaunchDiscovery, 0, sizeof(state->theronSrmLaunchDiscovery)); state->theronSrmLaunchDiscoveryBound = 0; }
        return 0;
    }
    state->theronSrmLaunchDiscovery = *receipt;
    state->theronSrmLaunchDiscoveryBound = 1;
    return 1;
}

int M12_StartupMenu_BindTheronLaunchTraceIdentity(M12_StartupMenuState* state,
    const Theron_V1Track02LaunchTraceIdentityReceipt* receipt) {
    if (!state || !receipt || !receipt->valid || !receipt->direct_campaign_consumed ||
        !receipt->loader_trace_consumed || !receipt->event_log_consumed ||
        !receipt->source_trace_md5[0] || !receipt->event_log_md5[0] ||
        !receipt->campaign_layout_epoch || !receipt->final_track02_record || !receipt->final_raw_sector ||
        receipt->track02_variant != state->assetStatus.theronCampaignMedia.track02_variant ||
        strcmp(receipt->track02_md5, state->assetStatus.theronCampaignMedia.track02_md5) ||
        receipt->level_object_semantics_allowed || receipt->bitmap_palette_admission_allowed ||
        receipt->pixel_decode_allowed || receipt->dungeon_draw_allowed || receipt->fallback_visuals_allowed) return 0;
    state->theronLaunchTraceIdentity = *receipt;
    state->theronLaunchTraceIdentityBound = 1;
    return 1;
}
int M12_StartupMenu_BindTheronTraceBundle(M12_StartupMenuState* state, const Theron_V1Track02TraceBundleReceipt* receipt) {
    if (!state || !receipt || receipt->status != THERON_V1_TRACK02_TRACE_BUNDLE_READY ||
        receipt->virtual_candidate_count || receipt->direct_candidate_count != 1u || !receipt->opaque_only ||
        !state->theronLaunchTraceIdentityBound ||
        !theron_v1_track02_capture_target_plan_identity(&state->assetStatus.theronCampaignMediaPlan) ||
        receipt->capture_target_plan_identity != theron_v1_track02_capture_target_plan_identity(&state->assetStatus.theronCampaignMediaPlan) ||
        receipt->campaign_layout_epoch != state->theronLaunchTraceIdentity.campaign_layout_epoch ||
        strcmp(receipt->trace.source_trace_md5, state->theronLaunchTraceIdentity.source_trace_md5) ||
        strcmp(receipt->trace.event_log_md5, state->theronLaunchTraceIdentity.event_log_md5)) {
        if (state) {
            memset(&state->theronTraceBundle, 0, sizeof(state->theronTraceBundle));
            state->theronTraceBundleBound = 0;
        }
        return 0;
    }
    state->theronTraceBundle = *receipt; state->theronTraceBundleBound = 1; return 1;
}

int M12_StartupMenu_BindTheronSectorRecordCorpusDiscovery(
    M12_StartupMenuState* state,
    const Theron_V1Track02SectorRecordCorpusDiscoveryReceipt* receipt)
{
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* media;

    if (!state || !receipt ||
        receipt->status != THERON_V1_TRACK02_SECTOR_RECORD_CORPUS_READY ||
        receipt->direct_candidate_count != 1u ||
        !receipt->direct_regular_files_verified ||
        !receipt->track02_md5_verified || !receipt->trace_md5_verified ||
        !receipt->coalesced_trace_md5[0] ||
        receipt->media.status != THERON_V1_TRACK02_MEDIA_INTAKE_READY ||
        !receipt->media.cue_consumed ||
        receipt->sector_record.status != THERON_V1_TRACK02_SECTOR_RECORD_READY ||
        !receipt->sector_record.raw_cue_bin_identity_consumed ||
        !receipt->sector_record.stage3_directory_consumed ||
        !receipt->sector_record.observed_later_loader_consumed ||
        !receipt->sector_record.nonstartup_record_consumed ||
        receipt->sector_record.level_object_semantics_allowed ||
        receipt->sector_record.bitmap_palette_admission_allowed ||
        receipt->sector_record.pixel_decode_allowed ||
        receipt->sector_record.dungeon_draw_allowed ||
        receipt->sector_record.fallback_visuals_allowed ||
        !M12_AssetStatus_TheronCampaignMediaLaunchReady(&state->assetStatus)) {
        if (state) {
            memset(&state->theronSectorRecordCorpus, 0,
                   sizeof(state->theronSectorRecordCorpus));
            state->theronSectorRecordCorpusBound = 0;
        }
        return 0;
    }
    media = M12_AssetStatus_GetTheronCampaignMedia(&state->assetStatus);
    if (!media || receipt->sector_record.track02_variant != media->track02_variant ||
        strcmp(receipt->media.track02_md5, media->track02_md5) ||
        strcmp(receipt->sector_record.track02_md5, media->track02_md5) ||
        (state->theronLaunchTraceIdentityBound &&
         (!state->theronLaunchTraceIdentity.valid ||
          strcmp(receipt->coalesced_trace_md5,
                 state->theronLaunchTraceIdentity.source_trace_md5)))) {
        memset(&state->theronSectorRecordCorpus, 0,
               sizeof(state->theronSectorRecordCorpus));
        state->theronSectorRecordCorpusBound = 0;
        return 0;
    }
    state->theronSectorRecordCorpus = *receipt;
    state->theronSectorRecordCorpusBound = 1;
    return 1;
}

int M12_StartupMenu_BindTheronLevelObjectDescriptorCaptureIntake(
    M12_StartupMenuState* state,
    const Theron_V1Track02LevelObjectDescriptorCaptureIntakeReceipt* receipt)
{
    if (!state || !receipt ||
        receipt->status != THERON_V1_TRACK02_LEVEL_OBJECT_DESCRIPTOR_CAPTURE_READY ||
        !receipt->direct_cue_bin_consumed ||
        !receipt->coalesced_loader_trace_consumed || !receipt->replay_tail_consumed ||
        !receipt->opaque_descriptor_only || !receipt->campaign_layout_epoch ||
        !receipt->campaign_media_scan_epoch ||
        receipt->campaign_media_scan_epoch != state->theronCampaignMediaScanEpoch ||
        !state->theronLaunchTraceIdentityBound ||
        receipt->campaign_layout_epoch !=
            state->theronLaunchTraceIdentity.campaign_layout_epoch ||
        strcmp(receipt->coalesced_trace_md5,
               state->theronLaunchTraceIdentity.source_trace_md5)) {
        if (state) {
            memset(&state->theronSectorRecordCorpus, 0,
                   sizeof(state->theronSectorRecordCorpus));
            state->theronSectorRecordCorpusBound = 0;
        }
        return 0;
    }
    return M12_StartupMenu_BindTheronSectorRecordCorpusDiscovery(
        state, &receipt->corpus);
}

int M12_StartupMenu_BindTheronDungeonCapturePlan(
    M12_StartupMenuState* state,
    const Theron_V1Track02DungeonCapturePlanAdmissionReceipt* receipt)
{
    if (!state || !receipt ||
        (receipt->status != THERON_V1_TRACK02_DUNGEON_CAPTURE_PLAN_CAPTURE_REQUIRED &&
         receipt->status != THERON_V1_TRACK02_DUNGEON_CAPTURE_PLAN_RESUME_READY) ||
        !receipt->direct_cue_bin_consumed || !receipt->system_card_required ||
        !receipt->replay_tail_consumed || !receipt->capture_plan_consumed ||
        !receipt->opaque_artifact_required || !receipt->presentation_no_draw ||
        !receipt->campaign_layout_epoch || !receipt->campaign_media_scan_epoch ||
        receipt->campaign_media_scan_epoch != state->theronCampaignMediaScanEpoch ||
        receipt->track02_variant != state->assetStatus.theronCampaignMedia.track02_variant ||
        strcmp(receipt->track02_md5, state->assetStatus.theronCampaignMedia.track02_md5) ||
        (receipt->status == THERON_V1_TRACK02_DUNGEON_CAPTURE_PLAN_RESUME_READY &&
         (!receipt->resume_route_ready || !state->theronLaunchTraceIdentityBound ||
          receipt->campaign_layout_epoch !=
              state->theronLaunchTraceIdentity.campaign_layout_epoch))) {
        if (state) {
            memset(&state->theronDungeonCapturePlan, 0,
                   sizeof(state->theronDungeonCapturePlan));
            state->theronDungeonCapturePlanBound = 0;
        }
        return 0;
    }
    state->theronDungeonCapturePlan = *receipt;
    state->theronDungeonCapturePlanBound = 1;
    return 1;
}

int M12_StartupMenu_BindTheronHandoffArtifactCorpus(M12_StartupMenuState* state,
    const Theron_V1Track02HandoffArtifactCorpusReceipt* receipt)
{
    if (!state || !receipt || receipt->status != THERON_V1_TRACK02_HANDOFF_ARTIFACT_CORPUS_READY ||
        receipt->direct_candidate_count != 1u || !receipt->direct_cue_bin_consumed ||
        !receipt->source_trace_md5_verified || !receipt->capture_target_plan_consumed ||
        !receipt->opaque_artifact_consumed || !receipt->capture_required_only || !receipt->no_draw_only ||
        !receipt->artifact.descriptor_selector || !receipt->artifact.descriptor_source_hash ||
        receipt->capture_target_plan_identity != theron_v1_track02_capture_target_plan_identity(&state->assetStatus.theronCampaignMediaPlan) ||
        strcmp(receipt->track02_md5, state->assetStatus.theronCampaignMedia.track02_md5) ||
        !theron_v1_track02_handoff_artifact_corpus_matches_plan(
            receipt, &state->assetStatus.theronCampaignMediaPlan,
            state->theronLaunchTraceIdentityBound ?
                state->theronLaunchTraceIdentity.source_trace_md5 : NULL)) {
        if (state) { memset(&state->theronHandoffArtifactCorpus, 0, sizeof(state->theronHandoffArtifactCorpus)); state->theronHandoffArtifactCorpusBound = 0; }
        return 0;
    }
    state->theronHandoffArtifactCorpus = *receipt;
    state->theronHandoffArtifactCorpusBound = 1;
    return 1;
}

int M12_StartupMenu_ImportTheronHandoffArtifactCorpus(
    M12_StartupMenuState* state,
    const Theron_V1Track02ExternalCaptureReceipt* handoff,
    const Theron_V1Track02HandoffArtifactCorpusCandidate* candidates,
    unsigned int candidateCount,
    Theron_V1Track02HandoffArtifactCorpusReceipt* outReceipt)
{
    Theron_V1Track02HandoffArtifactCorpusReceipt receipt = {0};
    uint32_t planIdentity;

    if (!state) return 0;
    planIdentity = theron_v1_track02_capture_target_plan_identity(
        &state->assetStatus.theronCampaignMediaPlan);
    if (!state->assetStatus.theronCampaignMediaLaunchReady ||
        state->assetStatus.theronCampaignMedia.status !=
            THERON_V1_TRACK02_CAMPAIGN_MEDIA_READY ||
        !state->assetStatus.theronCampaignMedia.launchable_direct_media ||
        !state->assetStatus.theronCampaignMedia.exact_layout_bound ||
        !state->theronCampaignMediaScanEpoch || !planIdentity ||
        !state->theronLaunchTraceIdentityBound ||
        !state->theronLaunchTraceIdentity.valid ||
        !state->theronSectorRecordCorpusBound ||
        !handoff ||
        handoff->status != THERON_V1_TRACK02_EXTERNAL_CAPTURE_RUNTIME_READY ||
        !handoff->raw_media_intake_verified ||
        !handoff->mednafen_trace_source_verified ||
        !handoff->capture_target_plan_verified ||
        !handoff->positive_handoff_capture_required ||
        handoff->capture_target_plan_identity != planIdentity ||
        strcmp(handoff->track02_md5,
               state->assetStatus.theronCampaignMedia.track02_md5) ||
        strcmp(handoff->mednafen_trace_source_md5,
               state->theronLaunchTraceIdentity.source_trace_md5) ||
        !theron_v1_track02_handoff_artifact_corpus_import(
            handoff, &state->assetStatus.theronCampaignMediaPlan,
            candidates, candidateCount, &receipt) ||
        !theron_v1_track02_handoff_artifact_corpus_matches_sector_record(
            &receipt, &state->theronSectorRecordCorpus,
            &state->assetStatus.theronCampaignMediaPlan,
            state->theronLaunchTraceIdentity.source_trace_md5) ||
        !M12_StartupMenu_BindTheronHandoffArtifactCorpus(state, &receipt)) {
        if (receipt.status == THERON_V1_TRACK02_HANDOFF_ARTIFACT_CORPUS_UNAVAILABLE &&
            (!handoff || candidateCount)) {
            receipt.status = THERON_V1_TRACK02_HANDOFF_ARTIFACT_CORPUS_REJECTED;
        }
        memset(&state->theronHandoffArtifactCorpus, 0,
               sizeof(state->theronHandoffArtifactCorpus));
        state->theronHandoffArtifactCorpusBound = 0;
        if (outReceipt) *outReceipt = receipt;
        return 0;
    }
    if (outReceipt) *outReceipt = receipt;
    return 1;
}

int M12_StartupMenu_BindTheronLaterRouteCandidate(
    M12_StartupMenuState* state,
    const Theron_V1Track02LaterRouteCandidateReceipt* receipt)
{
    if (!state || !receipt ||
        receipt->status != THERON_V1_TRACK02_LATER_ROUTE_CAPTURE_REQUIRED ||
        !receipt->observed_trace_row_consumed || !receipt->direct_media_consumed ||
        !receipt->replay_tail_consumed || !receipt->opaque_only ||
        !receipt->loader_pc || !receipt->record ||
        receipt->record != receipt->raw_sector || !receipt->destination_identity ||
        !receipt->campaign_layout_epoch ||
        !state->theronLaunchTraceIdentityBound ||
        receipt->campaign_layout_epoch !=
            state->theronLaunchTraceIdentity.campaign_layout_epoch) {
        if (state) { memset(&state->theronLaterRouteCandidate, 0,
                            sizeof(state->theronLaterRouteCandidate));
                     state->theronLaterRouteCandidateBound = 0; }
        return 0;
    }
    state->theronLaterRouteCandidate = *receipt;
    state->theronLaterRouteCandidateBound = 1;
    return 1;
}
int M12_StartupMenu_BindTheronLaterRouteCandidateIndex(M12_StartupMenuState* state,const Theron_V1Track02LaterRouteCandidateCampaignIndex* index){if(!state||!m12_theron_later_route_candidate_index_current(state,index)){if(state){memset(&state->theronLaterRouteCandidateIndex,0,sizeof(state->theronLaterRouteCandidateIndex));state->theronLaterRouteCandidateIndexBound=0;}return 0;}state->theronLaterRouteCandidateIndex=*index;state->theronLaterRouteCandidateIndexBound=1;return 1;}

M12_LaunchIntent M12_StartupMenu_GetLaunchIntent(const M12_StartupMenuState* state) {
    M12_LaunchIntent intent;
    M12_StartupLaunchGate gate;
    const M12_AssetVersionStatus* version;
    int selectedVersionIndex;
    int gi;
    int pmode;
    int hasGate;
    memset(&intent, 0, sizeof(intent));
    intent.valid = 0;
    if (!state || state->activatedIndex < 0 || state->activatedIndex >= m12_entry_count()) {
        return intent;
    }
    intent.gameId = state->entries[state->activatedIndex].gameId;
    /* The menu also contains non-game system entries, and card order is a UI
     * detail. Resolve settings from the game id and reject system actions
     * before indexing the per-game options array. */
    gi = state->entries[state->activatedIndex].kind == M12_MENU_ENTRY_GAME
        ? m12_game_slot_from_id(intent.gameId)
        : -1;
    if (gi < 0) {
        return intent;
    }
    pmode = m12_clamp_index(state->gameOptions[gi].presentationModeIndex,
                            M12_PRESENTATION_MODE_COUNT);
    hasGate = M12_StartupMenu_GetLaunchGate(state, state->activatedIndex, &gate);
    if (!hasGate || !gate.handled || !gate.presentationReady) {
        return intent;
    }
    pmode = gate.resolvedPresentationMode;
    selectedVersionIndex = state->gameOptions[gi].versionIndex;
    version = selectedVersionIndex >= 0
        ? M12_AssetStatus_GetVersion(&state->assetStatus,
                                     intent.gameId,
                                     (size_t)selectedVersionIndex)
        : NULL;
    if (version && version->matched &&
        state->gameOptions[gi].architectureIndex != M12_ARCH_AUTO &&
        M12_AssetStatus_GetVersionArchitecture(
            intent.gameId, (size_t)selectedVersionIndex) !=
            state->gameOptions[gi].architectureIndex) {
        /* The detailed options row can change architecture independently of
         * the persisted version row. Never let a still-matched old release
         * override that explicit platform choice at the launch boundary. */
        version = NULL;
    }
    /* AUTO is a platform policy, not a persisted catalogue row. A prior
     * scan/configuration may leave a matched but lower-priority release in
     * versionIndex; honoring that stale row would bypass the game-specific
     * FM Towns-first decision made by the scanner and launch gate. The
     * version-row handler promotes an explicit release choice to its source
     * architecture, so this branch applies only to a true AUTO selection. */
    if (state->gameOptions[gi].architectureIndex == M12_ARCH_AUTO) {
        int autoVersion = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            &state->assetStatus, intent.gameId, M12_ARCH_AUTO);
        if (autoVersion >= 0) {
            version = M12_AssetStatus_GetVersion(&state->assetStatus,
                                                 intent.gameId,
                                                 (size_t)autoVersion);
            selectedVersionIndex = autoVersion;
        }
    }
    if (!version || !version->matched) {
        /* For DM1/CSB/DM2 the gate owns recovery policy. Do not replace an
         * explicitly chosen missing edition with a sibling at this boundary. */
        int archVersion = gi < 3 ? gate.autoSelectedVersionIndex :
            M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
                &state->assetStatus, intent.gameId,
                state->gameOptions[gi].architectureIndex);
        if (archVersion >= 0) {
            version = M12_AssetStatus_GetVersion(&state->assetStatus,
                                                 intent.gameId,
                                                 (size_t)archVersion);
            selectedVersionIndex = archVersion;
        } else if (gate.autoSelectedVersionIndex >= 0) {
            version = M12_AssetStatus_GetVersion(&state->assetStatus,
                                                 intent.gameId,
                                                 (size_t)gate.autoSelectedVersionIndex);
            selectedVersionIndex = gate.autoSelectedVersionIndex;
        }
    }
    intent.versionId = version ? version->versionId : NULL;
    intent.presentationMode = pmode;
    intent.requestedPresentationMode = gate.requestedPresentationMode;
    intent.rendererBackend = M12_StartupMenu_GetRendererBackend(state);
    intent.rendererBackendAvailable = M12_StartupMenu_RendererBackendAvailable(intent.rendererBackend);
    intent.options = state->gameOptions[gi];
    if (intent.gameId && strcmp(intent.gameId, "dm1") == 0) {
        /* Use the same effective AUTO language as the inventory snapshot. */
        intent.options.languageIndex =
            m12_resolved_locale_index(intent.options.languageIndex);
    }
    intent.artpackPath = state->settings.artpackPath[0] ?
        state->settings.artpackPath : NULL;
    intent.options.versionIndex = selectedVersionIndex;
    intent.options.presentationModeIndex = pmode;
    /* Older config files may contain use_patch=1 from the placeholder menu
     * toggle. No original-edition patch set is implemented, so a launch
     * receipt must not propagate that stale value as if it were active. */
    intent.options.usePatch = 0;
    if (state->quickResumeAvailable &&
        state->quickResumeLaunchRequested &&
        state->quickResumeSavePath[0] != '\0' &&
        state->quickResumeGameId[0] != '\0' &&
        intent.gameId &&
        strcmp(state->quickResumeGameId, intent.gameId) == 0) {
        intent.savePath = state->quickResumeSavePath;
    }
    if (state->csbImportDm1LaunchRequested &&
        state->csbImportDm1SavePath[0] != '\0' &&
        intent.gameId &&
        strcmp(intent.gameId, "csb") == 0) {
        intent.csbImportDm1SavePath = state->csbImportDm1SavePath;
    }
    /* Enforce constraints on the returned options */
    m12_enforce_mode_constraints(&intent.options, pmode);
    /* Launch-intent floor for resolution-choice modes (V2.1/V2.2):
     * the actual upscaled/modern render path requires at least
     * 640x400, so a stored 320x200 must be promoted to 640x400 at
     * launch time.  This floor lives only here in the launch intent,
     * NOT in m12_enforce_mode_constraints, because that helper also
     * runs on the ACCEPT/cycle path and an early auto-bump there
     * would pre-empt the full resolution cycle (INV_M12_18:
     * 320x200 -> 640x400 -> 1280x960 -> ...).  Keeping the floor
     * launch-only lets the menu cycle the entire range while still
     * guaranteeing a >=640x400 launch resolution. */
    if (M12_PresentationMode_AllowsResolutionChoice(pmode) &&
        intent.options.resolution < M12_RES_640x400) {
        intent.options.resolution = M12_RES_640x400;
    }
    intent.options.resolution = M12_Resolution_ForGame(intent.options.resolution,
        gi, gate.requestedPresentationMode);
    M12_Resolution_Dimensions(intent.options.resolution,
                              &intent.resolutionWidth,
                              &intent.resolutionHeight);
    /* Jobb F2: export the launcher-options runtime handoff snapshot
     * alongside the per-game options.  Bound even when the launch itself
     * is blocked (gate.canLaunch == 0) so M11 diagnostics can inspect the
     * intended options; M11 only consumes it when intent.valid is 1. */
    M12_StartupMenu_ExportLauncherRuntimeOptions(state, gi,
                                                 &intent.launcherOptions);
    intent.launcherOptions.languageIndex = intent.options.languageIndex;
    intent.launcherOptions.cheatsEnabled =
        intent.options.cheatsEnabled ? 1 : 0;
    intent.launcherOptions.gameSpeed = intent.options.gameSpeed;
    intent.launcherOptionsBound = 1;
    /* Keep the supported-game guard explicit at the intent boundary even
     * though gate.canLaunch already implies it (gate.boot.supported is
     * m12_game_supported): the launch intent must never become valid for a
     * game id the launcher does not support. */
    intent.valid = m12_game_supported(intent.gameId) &&
                   gate.canLaunch && version && version->matched ? 1 : 0;
    if (intent.valid && state->launchRequested &&
        m12_missing_dm1_language_file(state,version)) intent.valid=0;
    if (intent.valid && intent.gameId && strcmp(intent.gameId, "theron") == 0) {
        const Theron_V1Track02CampaignMediaDiscoveryReceipt* media =
            M12_AssetStatus_GetTheronCampaignMedia(&state->assetStatus);
        if (version && strstr(version->matchedPath, "::") != NULL) {
            /* The normal campaign receipt is an optional later-route proof.
             * A ZIP Track 02 is already admitted by the M12 hash receipt and
             * can start through the native in-memory loader without a
             * disk-materialized campaign package. */
            return intent;
        }
        if (!M12_AssetStatus_TheronCampaignMediaLaunchReady(&state->assetStatus) ||
            !m12_theron_campaign_media_identity_matches(media, media)) {
            intent.valid = 0;
            return intent;
        }
        intent.theronCampaignMedia = *media;
        intent.theronCampaignMediaPlan = state->assetStatus.theronCampaignMediaPlan;
        intent.theronCampaignMediaBound = 1;
        intent.theronCampaignMediaScanEpoch = state->theronCampaignMediaScanEpoch;
        intent.theronSrmCampaignReplay = state->theronSrmCampaignReplay;
        intent.theronSrmCampaignReplayBound = state->theronSrmCampaignReplayBound;
        intent.theronSrmLaunchDiscovery = state->theronSrmLaunchDiscovery;
        intent.theronSrmLaunchDiscoveryBound = state->theronSrmLaunchDiscoveryBound;
        intent.theronLaunchTraceIdentity = state->theronLaunchTraceIdentity;
        intent.theronLaunchTraceIdentityBound = state->theronLaunchTraceIdentityBound;
        intent.theronTraceBundle = state->theronTraceBundle;
        intent.theronTraceBundleBound = state->theronTraceBundleBound;
        intent.theronSectorRecordCorpus = state->theronSectorRecordCorpus;
        intent.theronSectorRecordCorpusBound = state->theronSectorRecordCorpusBound;
        intent.theronDungeonCapturePlan = state->theronDungeonCapturePlan;
        intent.theronDungeonCapturePlanBound = state->theronDungeonCapturePlanBound;
        intent.theronHandoffArtifactCorpus = state->theronHandoffArtifactCorpus;
        intent.theronHandoffArtifactCorpusBound = state->theronHandoffArtifactCorpusBound;
        intent.theronLaterRouteCandidate = state->theronLaterRouteCandidate;
        intent.theronLaterRouteCandidateBound = state->theronLaterRouteCandidateBound;
        intent.theronLaterRouteCandidateIndex = state->theronLaterRouteCandidateIndex;
        intent.theronLaterRouteCandidateIndexBound =
            state->theronLaterRouteCandidateIndexBound;
    }
    return intent;
}

void M12_StartupMenu_BindCSBSaveCandidateIdentity(
    M12_StartupMenuState* state, uint32_t candidate_identity)
{
    if (!state) return;
    state->csbSaveCandidateIdentity = candidate_identity;
}

int M12_StartupMenu_ConsumeCSBSaveCandidateDiscovery(
    M12_StartupMenuState* state,
    const CSB_V1_CSBWinSaveCorpusDiscoveryReceipt_PC34* discovery)
{
    if (!state || !discovery || !discovery->valid ||
        discovery->admitted_count != 1u ||
        discovery->rejected_mixed_candidates ||
        discovery->candidate.candidate_hash == 0u ||
        !discovery->candidate.source_path[0] ||
        !state->quickResumeSavePath[0] ||
        strcmp(state->quickResumeGameId, "csb") != 0 ||
        strcmp(state->quickResumeSavePath, discovery->candidate.source_path) != 0) {
        if (state) state->csbSaveCandidateIdentity = 0u;
        return 0;
    }
    state->csbSaveCandidateIdentity = discovery->candidate.candidate_hash;
    return 1;
}

/* ══════════════════════════════════════════════════════════════════════
 * Redesigned menu input handling — hierarchical navigation
 * Main → Play/Settings/Extras/Quit
 * Play → Game Select → Game Mode
 * Escape = back one level
 * ══════════════════════════════════════════════════════════════════════ */

void m12_redesigned_handle_input(M12_StartupMenuState *state,
    int key_up, int key_down, int key_left, int key_right,
    int key_enter, int key_escape)
{
    if (!state) return;

    switch (g_nav_level) {
        case M12_NAV_MAIN:
            if (key_up && state->mainMenuSelected > 0)
                state->mainMenuSelected--;
            if (key_down && state->mainMenuSelected < M12_MAIN_MENU_COUNT - 1)
                state->mainMenuSelected++;
            if (key_enter) {
                switch (state->mainMenuSelected) {
                    case M12_MAIN_MENU_PLAY:
                        g_nav_level = M12_NAV_GAME_SELECT;
                        state->gameSelectSelected = M12_GAME_SELECT_DM1;
                        break;
                    case M12_MAIN_MENU_SETTINGS:
                        g_nav_level = M12_NAV_SETTINGS;
                        state->view = M12_MENU_VIEW_SETTINGS;
                        break;
                    case M12_MAIN_MENU_EXTRAS:
                        g_nav_level = M12_NAV_EXTRAS;
                        state->extrasSelected = M12_EXTRAS_MUSEUM;
                        break;
                    case M12_MAIN_MENU_QUIT:
                        state->shouldExit = 1;
                        break;
                    case M12_MAIN_MENU_COUNT:
                    default:
                        break;  /* sentinel / out-of-range — ignore */
                }
            }
            break;

        case M12_NAV_GAME_SELECT:
            if (key_up && state->gameSelectSelected > 0)
                state->gameSelectSelected--;
            if (key_down && state->gameSelectSelected < M12_GAME_SELECT_COUNT - 1)
                state->gameSelectSelected++;
            if (key_enter) {
                if (m12_game_select_available_for_state(state,
                                                        (int)state->gameSelectSelected)) {
                    g_nav_level = M12_NAV_GAME_MODE;
                    state->selectedGameId = state->gameSelectSelected;
                    state->gameModeSelected = M12_GAME_MODE_NEW_V1;
                } else {
                    m12_show_missing_game_data_popup(
                        state,
                        m12_game_select_game_id((int)state->gameSelectSelected));
                    state->messageReturnView = M12_MENU_VIEW_MAIN;
                    state->messageReturnNavLevel = (int)M12_NAV_GAME_SELECT;
                }
            }
            if (key_escape) g_nav_level = M12_NAV_MAIN;
            break;

        case M12_NAV_GAME_MODE:
            if (key_up && state->gameModeSelected > 0)
                state->gameModeSelected--;
            if (key_down && state->gameModeSelected < M12_GAME_MODE_COUNT - 1)
                state->gameModeSelected++;
            if (key_enter && g_game_mode_available[state->gameModeSelected]) {
                state->launchRequested = 1;
                /* Map game+mode to launch intent */
            }
            if (key_escape) g_nav_level = M12_NAV_GAME_SELECT;
            break;

        case M12_NAV_SETTINGS:
            /* Tab navigation: left/right switch tabs, up/down navigate rows */
            if (key_left && state->settingsTabIndex > 0)
                state->settingsTabIndex--;
            if (key_right && state->settingsTabIndex < M12_SETTINGS_TAB_COUNT - 1)
                state->settingsTabIndex++;
            if (key_up && state->settingsTabRowIndex > 0)
                state->settingsTabRowIndex--;
            if (key_down) state->settingsTabRowIndex++;
            if (key_escape) {
                m12_return_to_main_view(state);
            }
            break;

        case M12_NAV_EXTRAS:
            if (key_up && state->extrasSelected > 0)
                state->extrasSelected--;
            if (key_down && state->extrasSelected < M12_EXTRAS_COUNT - 1)
                state->extrasSelected++;
            if (key_enter) {
                if (g_extras_available[state->extrasSelected]) {
                    switch (state->extrasSelected) {
                        case M12_EXTRAS_MUSEUM: state->view = M12_MENU_VIEW_MUSEUM; break;
                        case M12_EXTRAS_MANUAL: state->view = M12_MENU_VIEW_MANUAL_DOCS; break;
                        case M12_EXTRAS_BESTIARY: state->view = M12_MENU_VIEW_BESTIARY; break;
                        case M12_EXTRAS_ITEMS: state->view = M12_MENU_VIEW_ITEM_ENCYCLOPEDIA; break;
                        case M12_EXTRAS_CHANGELOG: state->view = M12_MENU_VIEW_CHANGELOG; break;
                        case M12_EXTRAS_SCREENSHOTS: state->view = M12_MENU_VIEW_SCREENSHOT_GALLERY; break;
                        default: break;
                    }
                } else {
                    m12_show_unavailable_extra_popup(state, state->extrasSelected);
                }
            }
            if (key_escape) {
                m12_return_to_main_view(state);
            }
            break;
    }
}

int m12_get_nav_level(void) { return (int)g_nav_level; }

/* ── Extras view stubs (#9) — replaced in v2.7.14 ───────────
 *
 * MANUAL / DOCS, BESTIARY, ITEM ENCYCLOPEDIA, and SCREENSHOT GALLERY now have
 * their own modern draw functions (m12_draw_*_view_modern) that
 * use local project docs or source-locked data APIs (bestiary_m12.c,
 * firestaff_item_encyclopedia.c, screenshot_gallery_m12.c). The
 * dispatch in M12_StartupMenu_DrawFramebuffer routes to those
 * functions when state->view matches.
 *
 * SPELL REFERENCE and MAP VIEWER remain unavailable (g_extras
 * available flag = 0) because they have no data source yet.  They
 * will be wired in a follow-up when a data source lands. */
/* ── Default to redesigned menu (#11) ─────────────────────────────── */

int m12_should_use_redesigned_menu(void) {
    return 1; /* Always use redesigned hierarchical menu */
}


/* ── Localized menu labels (#5) ───────────────────────────────────── */

const char *m12_localized_main_label(int index) {
    switch (index) {
        case 0: return fs_l10n_get(FS_STR_PLAY);
        case 1: return fs_l10n_get(FS_STR_SETTINGS);
        case 2: return fs_l10n_get(FS_STR_EXTRAS);
        case 3: return fs_l10n_get(FS_STR_QUIT);
        default: return "???";
    }
}

const char *m12_localized_tab_label(int tab) {
    switch (tab) {
        case 0: return fs_l10n_get(FS_STR_DISPLAY);
        case 1: return fs_l10n_get(FS_STR_VIDEO);
        case 2: return fs_l10n_get(FS_STR_AUDIO);
        case 3: return fs_l10n_get(FS_STR_CONTROLS);
        case 4: return fs_l10n_get(FS_STR_ACCESSIBILITY);
        default: return "???";
    }
}

const char *m12_localized_extras_label(int index) {
    switch (index) {
        case 0: return fs_l10n_get(FS_STR_MUSEUM);
        case 1: return fs_l10n_get(FS_STR_MANUAL);
        case 2: return fs_l10n_get(FS_STR_BESTIARY);
        case 3: return fs_l10n_get(FS_STR_SPELLS);
        case 4: return fs_l10n_get(FS_STR_MAP_VIEWER);
        case 5: return fs_l10n_get(FS_STR_ITEMS);
        case 6: return fs_l10n_get(FS_STR_CHANGELOG);
        case 7: return fs_l10n_get(FS_STR_SCREENSHOTS);
        default: return "???";
    }
}

static int m12_theron_modern_limit(int resolution) {
    const int width = g_resolutionSizes[resolution].width;
    const int height = g_resolutionSizes[resolution].height;
    if (width <= 4096 && height <= 2160) return resolution;
    if (width * 9 >= height * 32) return M12_RES_3840x1080;
    if (width * 9 >= height * 21) return M12_RES_3840x1600;
    return M12_RES_3840x2160;
}
