#ifndef FIRESTAFF_MENU_STARTUP_M12_H
#define FIRESTAFF_MENU_STARTUP_M12_H

#include "menu_input_m12.h"
#include "asset_status_m12.h"
#include "card_art_m12.h"
#include "creature_art_m12.h"
#include "bestiary_m12.h"
#include "screenshot_gallery_m12.h"
#include "config_m12.h"
#include "changelog_m12.h"
#include "save_browser_m12.h"
#include "artpack_admission_m12.h"
#include "csb_v1_csbwin_dsa_runtime_admission_pc34_compat.h"
#include "theron_v1_srm_campaign_replay_receipt.h"
#include "theron_v1_srm_launch_discovery.h"
#include "theron_v1_track02_launch_trace_identity.h"
#include "theron_v1_track02_trace_bundle_discovery.h"
#include "theron_v1_track02_sector_record_corpus_discovery.h"
#include "theron_v1_track02_level_object_descriptor_capture_intake.h"
#include "theron_v1_track02_dungeon_handoff_capture_plan_admission.h"
#include "theron_v1_track02_handoff_artifact_corpus.h"
#include "theron_v1_track02_later_route_candidate_intake.h"
#include "theron_v1_track02_later_route_candidate_campaign_index.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    M12_MENU_VIEW_MAIN = 0,
    M12_MENU_VIEW_SETTINGS,
    M12_MENU_VIEW_MESSAGE,
    M12_MENU_VIEW_GAME_OPTIONS,
    M12_MENU_VIEW_MUSEUM,
    M12_MENU_VIEW_MANUAL_DOCS,
    M12_MENU_VIEW_DATA_VALIDATOR,
    M12_MENU_VIEW_AUDIO_SETTINGS,
    M12_MENU_VIEW_CHANGELOG,
    M12_MENU_VIEW_ACCESSIBILITY,
    M12_MENU_VIEW_THEME,
    M12_MENU_VIEW_SAVE_BROWSER,
    M12_MENU_VIEW_INPUT_REMAP,
    M12_MENU_VIEW_BESTIARY,
    M12_MENU_VIEW_CUSTOM_DUNGEON,
    M12_MENU_VIEW_ITEM_ENCYCLOPEDIA,
    M12_MENU_VIEW_CAMPAIGN,
    M12_MENU_VIEW_SPELL_REFERENCE,
    M12_MENU_VIEW_MAP_VIEWER,
    M12_MENU_VIEW_TOUCH_LAYOUT,
    M12_MENU_VIEW_SCREENSHOT_GALLERY,
    M12_MENU_VIEW_PRESENTATION_PREVIEW
} M12_MenuView;

typedef enum {
    M12_MENU_ENTRY_GAME = 0,
    M12_MENU_ENTRY_SETTINGS,
    M12_MENU_ENTRY_MUSEUM,
    M12_MENU_ENTRY_CSB_HINT_ORACLE,
    M12_MENU_ENTRY_CSB_FMTOWNS_UTILITY
} M12_MenuEntryKind;

typedef enum {
    M12_MENU_SOURCE_BUILTIN_CATALOG = 0,
    M12_MENU_SOURCE_CUSTOM_DUNGEON,
    M12_MENU_SOURCE_SYSTEM
} M12_MenuSourceKind;

typedef enum {
    M12_STARTUP_SETTINGS_ROW_LANGUAGE = 0,
    M12_STARTUP_SETTINGS_ROW_GRAPHICS = 1,
    M12_STARTUP_SETTINGS_ROW_WINDOW_MODE = 3,
    M12_STARTUP_SETTINGS_ROW_SMOOTH_TURN_PAN = 14,
    M12_STARTUP_SETTINGS_ROW_DATA_DIR = 15,
    M12_STARTUP_SETTINGS_ROW_DATA_STATUS = 16,
    M12_STARTUP_SETTINGS_ROW_AUDIO_MUSIC = 20,
    M12_STARTUP_SETTINGS_ROW_RETROACHIEVEMENTS = 30,
    M12_STARTUP_SETTINGS_ROW_RA_HARDCORE = 31,
    M12_STARTUP_SETTINGS_ROW_RA_USERNAME = 32,
    M12_STARTUP_SETTINGS_ROW_RA_TOKEN = 33,
    M12_STARTUP_SETTINGS_ROW_RA_ENDPOINT = 34,
    M12_STARTUP_SETTINGS_ROW_SESSION_TIMER = 36,
    M12_STARTUP_SETTINGS_ROW_EXPORT = 48,
    M12_STARTUP_SETTINGS_ROW_IMPORT = 49,
    M12_STARTUP_SETTINGS_ROW_UNICODE_FONT = 52,
    M12_STARTUP_SETTINGS_ROW_ARTPACK = 53,
    M12_STARTUP_SETTINGS_ROW_FPS_OVERLAY = 56,
    /* Global host preferences added after the original public row contract.
     * Keep their numeric identities explicit so UI, accessibility clients and
     * settings probes can address the same rows as the launcher. */
    M12_STARTUP_SETTINGS_ROW_AUDIO_DEVICE = 57,
    M12_STARTUP_SETTINGS_ROW_DISPLAY_BRIGHTNESS = 58
} M12_StartupSettingsRow;

/* The modern settings panel switches to two columns after eight rows.  Sixteen
 * rows remain inside its fixed 1920x1080 panel geometry (eight per column)
 * and therefore have matching renderer and hit-test coverage. */
#define M12_SETTINGS_MAX_ROWS_PER_TAB 16

typedef struct {
    const char* title;
    const char* gameId;
    M12_MenuEntryKind kind;
    M12_MenuSourceKind sourceKind;
    int available;
} M12_MenuEntry;

typedef struct {
    int languageIndex;
    int graphicsIndex;
    int rendererBackendIndex;
    int windowModeIndex;
    int scaleModeIndex;
    int displayAspectMode;
    int integerScaling;
    int scalingFilterIndex;
    int vsyncIndex;
    int showFpsOverlay;
    int wasdMovementEnabled;
    int inputModeIndex;
    int touchControlsIndex;
    int movementModeIndex;
    int dm1V2SmoothTurnPanEnabled;
    int viewportStyleIndex;
    int debugOverlayIndex;
    int developerGatesIndex;
    int audioMasterVolume;
    int audioMusicVolume;
    int audioSfxVolume;
    int audioMuted;
    int displayBrightness;
    char audioDeviceName[128];
    int fontScale;
    char unicodeFontPath[M12_CONFIG_DATA_DIR_CAPACITY];
    int highContrast;
    int colorblindMode;
    int autoPause;
    int themeIndex;
    int bgAnimationPreset;
    int quickResumeEnabled;
    char artpackPath[M12_CONFIG_DATA_DIR_CAPACITY];
    int minimapEnabled;
    int autoMapEnabled;
    int combatLogEnabled;
    int soundtrackMode;
    int ambientEnabled;
    int ambientVolume;
    int uiScale;
    int streamerMode;
    int retroAchievementsEnabled;
    int retroAchievementsHardcore;
    char retroAchievementsUsername[64];
    char retroAchievementsToken[128];
    char retroAchievementsEndpoint[128];
    int sessionTimerIndex;
    int windowWidth;
    int windowHeight;
    /* ── Previously missing persisted fields ── */
    int controlSchemeIndex;        /* 0 = original (A/D turn), 1 = hybrid (A/D strafe) */
    int minimapSize;              /* 64-256, default 128 */
    int minimapCorner;            /* 0=TR,1=TL,2=BR,3=BL; default 0 */
    int combatLogMaxLines;        /* 50-500, default 200 */
    int gameSpeedMultiplier;      /* 50/100/150/200, default 100 */
    /* ── DM1 V2.0 filter chain ── */
    int dm1V2ScalePercent;                /* 100-400, default 100 */
    int dm1V2SmoothingEnabled;            /* 0/1, default 1 */
    int dm1V2DynamicLightingEnabled;     /* 0/1, default 1 */
    int dm1V2AccessibilityTouchEnabled;   /* 0/1, default 0 */
    int dm1V2AspectMode;                  /* 0=4:3, 1=16:9, default 0 */
    int dm1V2CrtScanlinesEnabled;        /* 0/1, default 0 */
    int dm1V2CrtScanlineStrength;         /* 0-100, default 35 */
    int dm1V2PaletteCorrectionEnabled;    /* 0/1, default 0 */
    int dm1V2PaletteGamma;                /* 80-260, default 220 */
    int dm1V2PaletteBrightness;           /* -50..+50, default 0 */
    int dm1V2PaletteContrast;             /* -50..+50, default 0 */
    int dm1V2DitherCleanupEnabled;       /* 0/1, default 0 */
    int dm1V2SharpeningEnabled;          /* 0/1, default 0 */
    int dm1V2SharpeningStrength;         /* 0-100, default 30 */
    int dm1V2PhosphorPersistenceEnabled; /* 0/1, default 0 */
    int dm1V2PhosphorDecay;              /* 0-100, default 60 */
    int dm1V2ColorPreset;                /* 0..6, default 0 */
    int dm1V2PixelGridEnabled;           /* 0/1, default 0 */
    int dm1V2PixelGridIntensity;         /* 0-100, default 20 */
    int dm1V2MotionBlurEnabled;         /* 0/1, default 0 */
    int dm1V2MotionBlurStrength;         /* 0-100, default 30 */

    /* CSB V2.1/V2.2 settings (per-game, persisted). */
    int csbV2ScalePercent;               /* 100-400, default 200 (2x EPX) */
    int csbV2BilinearEnabled;            /* 0/1, default 0 (EPX) */
    int csbV2CrtScanlinesEnabled;        /* 0/1, default 0 */
    int csbV2CrtScanlineStrength;        /* 0-100, default 35 */
    int csbV2PaletteCorrectionEnabled;   /* 0/1, default 0 */
    int csbV2DitherCleanupEnabled;       /* 0/1, default 0 */

    /* Theron V2.1/V2.2 settings (per-game, persisted). */
    int theronV2ScalePercent;            /* 100-400, default 200 (2x EPX) */
    int theronV2BilinearEnabled;         /* 0/1, default 0 (EPX) */
    int theronV2CrtScanlinesEnabled;     /* 0/1, default 0 */
    int theronV2CrtScanlineStrength;     /* 0-100, default 35 */
    int theronV2PaletteCorrectionEnabled; /* 0/1, default 0 */
    int theronV2DitherCleanupEnabled;    /* 0/1, default 0 */

    char customMusicPath[M12_CONFIG_DATA_DIR_CAPACITY];
    char customDungeonPath[M12_CONFIG_DATA_DIR_CAPACITY];
    char screenshotPath[M12_CONFIG_DATA_DIR_CAPACITY];
} M12_MenuSettingsState;

typedef enum {
    /* These are implementation profiles.  The player-facing selector is
     * intentionally binary: Original (v1) or Modern (any v2.x profile).
     * Retaining the profile values keeps old configuration files and the
     * individual native render paths compatible. */
    M12_PRESENTATION_V1_ORIGINAL = 0,
    M12_PRESENTATION_V20_FILTERED,
    M12_PRESENTATION_V21_UPSCALED,
    M12_PRESENTATION_V22_MODERN,
    M12_PRESENTATION_MODE_COUNT
} M12_PresentationMode;

typedef enum {
    M12_RENDERER_BACKEND_AUTO = 0,
    M12_RENDERER_BACKEND_SOFTWARE,
    M12_RENDERER_BACKEND_SDL,
    M12_RENDERER_BACKEND_OPENGL,
    M12_RENDERER_BACKEND_VULKAN,
    M12_RENDERER_BACKEND_COUNT
} M12_RendererBackend;

typedef enum {
    M12_ASPECT_ORIGINAL = 0,
    M12_ASPECT_4_3,
    M12_ASPECT_16_9,
    M12_ASPECT_16_10,
    M12_ASPECT_32_9,
    M12_ASPECT_21_9,
    M12_ASPECT_COUNT
} M12_AspectRatio;

typedef enum {
    M12_RES_320x200 = 0,
    M12_RES_640x400,
    M12_RES_800x600,
    M12_RES_1024x768,
    M12_RES_1280x960,
    M12_RES_1600x1000,
    M12_RES_1920x1080,
    M12_RES_2560x1440,
    M12_RES_3200x2000,
    M12_RES_3840x2160,
    /* Saved per game by numeric index. Keep existing entries in order. */
    M12_RES_3840x1080,
    M12_RES_5120x1440,
    M12_RES_7680x2160,
    M12_RES_2560x1080,
    M12_RES_3440x1440,
    M12_RES_4096x2160,
    M12_RES_1920x1200,
    M12_RES_2560x1600,
    M12_RES_3840x1600,
    M12_RES_5120x2160,
    M12_RES_COUNT
} M12_Resolution;

typedef enum {
    M12_GAME_SPEED_SLOWER = -1,
    M12_GAME_SPEED_NORMAL = 0,
    M12_GAME_SPEED_FASTER = 1
} M12_GameSpeed;

typedef enum {
    M12_ARCH_AUTO = 0,
    M12_ARCH_PC,
    M12_ARCH_AMIGA,
    M12_ARCH_ATARI_ST,
    M12_ARCH_FM_TOWNS,
    M12_ARCH_MAC,
    M12_ARCH_X68000,
    M12_ARCH_PC98,
    M12_ARCH_PCE,
    M12_ARCH_SATURN,
    M12_ARCH_APPLE_IIGS,
    M12_ARCH_COUNT
} M12_Architecture;

typedef enum {
    M12_GAME_OPT_ROW_PRESENTATION = 0,
    M12_GAME_OPT_ROW_ARCHITECTURE,
    M12_GAME_OPT_ROW_VERSION,
    M12_GAME_OPT_ROW_PATCH,
    M12_GAME_OPT_ROW_LANGUAGE,
    M12_GAME_OPT_ROW_CHEATS,
    M12_GAME_OPT_ROW_SPEED,
    M12_GAME_OPT_ROW_ASPECT,
    M12_GAME_OPT_ROW_RESOLUTION,
    M12_GAME_OPT_ROW_COUNT
} M12_GameOptRow;

typedef struct {
    int presentationModeIndex;
    int architectureIndex;
    int versionIndex;
    int usePatch;
    int languageIndex;
    int cheatsEnabled;
    int gameSpeed;
    int aspectRatio;
    int resolution;
    int bug_patches[M12_BUG_PATCH_COUNT];
} M12_GameOptions;

int M12_GameOptions_SpeedHotkeysEnabled(const M12_GameOptions* opts);
int M12_GameOptions_RowLockedByMode(int row, int presentationMode);

/* Launcher-options runtime handoff (Jobb F2).
 *
 * One bounded value snapshot of the launcher-owned options that the M11
 * runtime needs at game start.  M12 owns the settings lifecycle
 * (persistence in config_m12); this struct is the canonical handoff
 * receipt carried by M12_LaunchIntent into M11_GameLaunchSpec and from
 * there into M11_GameViewState.  Per-game launch rows that already live
 * in M12_GameOptions (language / cheats / speed) are folded in so the
 * runtime has a single canonical options receipt.
 *
 * M12_StartupMenu_ExportLauncherRuntimeOptions() fills the struct from
 * state->settings + the selected gameOptions slot with the same clamps
 * the settings loader applies. */
typedef struct {
    /* Per-game launch rows (folded from M12_GameOptions for convenience). */
    int languageIndex;
    int cheatsEnabled;
    int gameSpeed;               /* M12_GameSpeed: -1 slower / 0 / +1 faster */
    /* Global launcher settings (M12_MenuSettingsState). */
    int quickResumeEnabled;
    int minimapEnabled;
    int minimapSize;             /* clamped 64..256 */
    int minimapCorner;           /* clamped 0..3 (0=TR,1=TL,2=BR,3=BL) */
    int autoMapEnabled;
    int combatLogEnabled;
    int combatLogMaxLines;       /* clamped 50..500 */
    int soundtrackMode;
    int ambientEnabled;
    int ambientVolume;
    int uiScale;
    int streamerMode;
    int audioMasterVolume;
    int audioMusicVolume;
    int audioSfxVolume;
    int audioMuted;
    int displayBrightness;
    char audioDeviceName[128];
    int wasdMovementEnabled;
    int controlSchemeIndex;      /* 0 = original, 1 = hybrid */
    int gameSpeedMultiplier;     /* 50/100/150/200 */
    int fontScale;               /* clamped 1..3 */
    int sessionTimerIndex;
    int sessionTimerLimitMinutes;/* M12_SessionTimer_MinutesForIndex result */
    char customMusicPath[M12_CONFIG_DATA_DIR_CAPACITY];
    char customDungeonPath[M12_CONFIG_DATA_DIR_CAPACITY];
    char screenshotPath[M12_CONFIG_DATA_DIR_CAPACITY];
} M12_LauncherRuntimeOptions;

typedef struct {
    const char* gameId;
    const char* versionId;
    int presentationMode;
    int rendererBackend;
    int rendererBackendAvailable;
    M12_GameOptions options;
    int resolutionWidth;
    int resolutionHeight;
    int valid;
    /* Jobb F2: bounded launcher-options runtime handoff snapshot. Bound
     * whenever the launch gate was handled and the options snapshot was
     * exported (independent of `valid` so diagnostics can inspect the
     * intended options even for a blocked launch). */
    M12_LauncherRuntimeOptions launcherOptions;
    int launcherOptionsBound;
    /* Optional user-selected .fsart package. M12 owns the selection while
     * M11 materializes it into a game-specific runtime cache at launch. */
    const char* artpackPath;
    const char* savePath;  /* Non-NULL when launching via quick resume */
    const char* csbImportDm1SavePath; /* Non-NULL when CSB utility-imports a DM1 save */
    /* Theron carries a value copy of M12's direct campaign-media identity.
     * It is deliberately absent for ordinary path-only availability. */
    Theron_V1Track02CampaignMediaDiscoveryReceipt theronCampaignMedia;
    Theron_V1Track02CaptureTargetPlan theronCampaignMediaPlan;
    int theronCampaignMediaBound;
    uint32_t theronCampaignMediaScanEpoch;
    Theron_V1SrmCampaignReplayReceipt theronSrmCampaignReplay;
    int theronSrmCampaignReplayBound;
    Theron_V1SrmLaunchDiscoveryReceipt theronSrmLaunchDiscovery;
    int theronSrmLaunchDiscoveryBound;
    Theron_V1Track02LaunchTraceIdentityReceipt theronLaunchTraceIdentity;
    int theronLaunchTraceIdentityBound;
    Theron_V1Track02TraceBundleReceipt theronTraceBundle;
    int theronTraceBundleBound;
    Theron_V1Track02SectorRecordCorpusDiscoveryReceipt theronSectorRecordCorpus;
    int theronSectorRecordCorpusBound;
    Theron_V1Track02HandoffArtifactCorpusReceipt theronHandoffArtifactCorpus;
    int theronHandoffArtifactCorpusBound;
    Theron_V1Track02DungeonCapturePlanAdmissionReceipt theronDungeonCapturePlan;
    int theronDungeonCapturePlanBound;
    Theron_V1Track02LaterRouteCandidateReceipt theronLaterRouteCandidate;
    int theronLaterRouteCandidateBound;
    Theron_V1Track02LaterRouteCandidateCampaignIndex theronLaterRouteCandidateIndex;
    int theronLaterRouteCandidateIndexBound;
    /* The mode the player chose. It stays V2.2 Modern when presentationMode
     * falls back to V2.1 because the edition has no Modern scene renderer. */
    int requestedPresentationMode;
} M12_LaunchIntent;

typedef struct {
    int handled;
    const char* gameId;
    int supported;
    int dataReady;
    int versionReady;
    int fullStartGraphicsExpected;
    int fullStartGraphicsReady;
    int startupMenuReady;
    int startupStepCount;
    int startupStepReadyCount;
    int startupContractExpected;
    int startupContractReady;
    int packagedCaptureExpected;
    int packagedCaptureReady;
    int packagedCaptureRoute;
    int packagedCaptureCommandCount;
    int packagedCaptureFirstDrawKind;
    int packagedCaptureWarningFrames;
    int packagedCaptureTitleReadyFrame;
    int packagedCaptureTitleFrameMax;
    int packagedCaptureTitlePromptVisible;
    int dm1HoCRealAssetCaptureReady;
    int dm1HoCMacWindowCaptureReady;
    int dm1HoCReleaseAppCaptureReady;
    int dm1HoCHostCaptureRouteReady;
    int dm1HoCReleaseCaptureOwnershipReady;
    int dm1HoCHostRenderConsumerReady;
    int dm1HoCM12CaptureConsumerReady;
    int dm1HoCLaunchPathReady;
    int dm1HoCRequiredAssetCaptureReady;
    int dm1HoCReceiptOnlyConsumerReady;
    int dm1HoCNoHostFallbackVisualsReady;
    int dm1HoCLowerLevelHelpersReady;
    int dm1HoCHostDrawUsesOwnedReceiptReady;
    int dm1HoCHostDrawConsumesBackingAssetReady;
    int dm1HoCHostDrawRejectsBackingFallbackReady;
    int dm1HoCHoCAssetCaptureReady;
    int dm1HoCHostWindowCaptureReady;
    int dm1HoCPresentedCaptureReady;
    int dm1HoCPresentedCaptureWidth;
    int dm1HoCPresentedCaptureHeight;
    int dm1HoCPresentedCaptureGeometryReady;
    int dm1HoCPresentedCapturePixelsReady;
    int dm1HoCPresentedCaptureBytes;
    unsigned int dm1HoCPresentedCaptureHash;
    int dm1HoCPresentedCaptureChainReady;
    unsigned int dm1HoCPresentedCaptureConsumerMask;
    unsigned int dm1HoCPresentedCaptureChainHash;
    int dm1HoCHostCaptureRoutePackagedReady;
    unsigned int dm1HoCHostCaptureRouteMask;
    unsigned int dm1HoCHostCaptureRouteHash;
    int dm1HoCPresentedCaptureRoutePackagedReady;
    int dm1HoCOpenedEntranceFrameReady;
    int dm1HoCHallMirrorOverlayReady;
    int dm1HoCBlockedEnterUntilChampionReady;
    int dm1HoCRenderCommandCount;
    unsigned int expectedStepMask;
    unsigned int readyStepMask;
    unsigned int blockedStepMask;
    const char* nextStepLabel;
    const char* activeProofLabel;
    const char* startupPathLabel;
    const char* startupContractLabel;
    const char* packagedCaptureLabel;
    const char* statusLabel;
    const char* detailLabel;
} M12_StartupBootReadiness;

enum {
    M12_STARTUP_BOOT_STEP_DATA = 1u << 0,
    M12_STARTUP_BOOT_STEP_VERSION = 1u << 1,
    M12_STARTUP_BOOT_STEP_STARTUP_MENU = 1u << 2,
    M12_STARTUP_BOOT_STEP_FULL_GRAPHICS = 1u << 3,
    M12_STARTUP_BOOT_STEP_CONTRACT = 1u << 4,
    M12_STARTUP_BOOT_STEP_CAPTURE = 1u << 5
};

typedef struct {
    int handled;
    int entryIndex;
    int canLaunch;
    int rendererReady;
    int presentationReady;
    int requestedPresentationMode;
    int resolvedPresentationMode;
    int presentationFallback;
    int dataReady;
    int versionReady;
    int fullStartGraphicsReady;
    int startupContractReady;
    int packagedCaptureReady;
    int autoSelectedVersionIndex;
    const char* blockedLabel;
    const char* blockedDetail;
    M12_StartupBootReadiness boot;
} M12_StartupLaunchGate;

typedef struct M12_DM1HoCPresentedCaptureReceipt {
    int handled;
    int presentedCaptureReady;
    int hostWindowPresent;
    int capturedFromMacWindow;
    int capturedFromReleaseApp;
    int width;
    int height;
    int byteCount;
    unsigned int framebufferHash;
    unsigned int consumerMask;
    unsigned int chainHash;
} M12_DM1HoCPresentedCaptureReceipt;


/* ── Redesigned main menu items (pass604) ─────────────────────────── */
typedef enum {
    M12_MAIN_MENU_PLAY = 0,
    M12_MAIN_MENU_SETTINGS,
    M12_MAIN_MENU_EXTRAS,
    M12_MAIN_MENU_QUIT,
    M12_MAIN_MENU_COUNT
} M12_MainMenuItem;

/* ── Game selection sub-menu ──────────────────────────────────────── */
typedef enum {
    M12_GAME_SELECT_DM1 = 0,
    M12_GAME_SELECT_CSB,
    M12_GAME_SELECT_DM2,
    M12_GAME_SELECT_NEXUS,
    M12_GAME_SELECT_THERON,   /* PC Engine / TurboGrafx-16 */
    M12_GAME_SELECT_COUNT
} M12_GameSelectItem;

/* ── Game mode sub-menu ───────────────────────────────────────────── */
typedef enum {
    M12_GAME_MODE_NEW_V1 = 0,
    M12_GAME_MODE_NEW_V20,
    M12_GAME_MODE_NEW_V21,
    M12_GAME_MODE_CONTINUE,
    M12_GAME_MODE_NEW_V22,
    M12_GAME_MODE_COUNT
} M12_GameModeItem;

/* ── Extras sub-menu ──────────────────────────────────────────────── */
typedef enum {
    M12_EXTRAS_MUSEUM = 0,
    M12_EXTRAS_MANUAL,
    M12_EXTRAS_BESTIARY,
    M12_EXTRAS_SPELLS,
    M12_EXTRAS_MAP_VIEWER,
    M12_EXTRAS_ITEMS,
    M12_EXTRAS_CHANGELOG,
    M12_EXTRAS_SCREENSHOTS,
    M12_EXTRAS_COUNT
} M12_ExtrasItem;

typedef enum {
    M12_NAV_MAIN = 0,
    M12_NAV_GAME_SELECT,
    M12_NAV_GAME_MODE,
    M12_NAV_SETTINGS,
    M12_NAV_EXTRAS
} M12_NavLevel;

/* ── Settings tabs (renamed for clarity) ──────────────────────────── */
typedef enum {
    M12_SETTINGS_TAB2_DISPLAY = 0,
    M12_SETTINGS_TAB2_VIDEO,
    M12_SETTINGS_TAB2_AUDIO,
    M12_SETTINGS_TAB2_CONTROLS,
    M12_SETTINGS_TAB2_ACCESSIBILITY,
    M12_SETTINGS_TAB2_COUNT
} M12_SettingsTab2;

/* ── Settings tabs (m12_draw_tabbed_settings_view) ───────────────────
 * These tabs power the legacy / redrawn settings view.  Mapped
 * 1:1 to the layout in menu_startup_m12.c.  The hit-test in
 * menu_hit_m12.c uses this enum to size the tab-strip rect. */
typedef enum {
    M12_SETTINGS_TAB_GAME = 0,
    M12_SETTINGS_TAB_GRAPHICS,
    M12_SETTINGS_TAB_CONTROLS,
    M12_SETTINGS_TAB_AUDIO,
    M12_SETTINGS_TAB_ACCESSIBILITY,
    M12_SETTINGS_TAB_ONLINE,
    M12_SETTINGS_TAB_COUNT
} M12_SettingsTab;

typedef struct M12_StartupMenuState {
    M12_MenuEntry entries[9];
    M12_GameCardArt cardArt[9];
    int selectedIndex;
    int settingsSelectedIndex;
    int settingsTabIndex;      /* 0=Display 1=Video 2=Audio 3=Misc */
    int settingsTabRowIndex;   /* selected row within current tab */
    M12_MainMenuItem mainMenuSelected;
    M12_GameSelectItem gameSelectSelected;
    M12_GameModeItem gameModeSelected;
    /* Card-driven game launch flow: 0=platform cards, 1=Original/Modern/
     * Custom cards, 2=advanced Custom options. */
    int gameCardFlowStage;
    int gameCardSelected;
    M12_ExtrasItem extrasSelected;
    int selectedGameId; /* which game is selected in game select */
    int shouldExit;
    int launchRequested;
    int csbHintOracleLaunchRequested;
    int csbFmtownsUtilityLaunchRequested;
    int activatedIndex;
    M12_MenuView view;
    const char* messageLine1;
    const char* messageLine2;
    const char* messageLine3;
    char messageLine1Storage[128];
    char messageLine2Storage[256];
    char messageLine3Storage[160];
    int messageIsMissingGameData;
    int messageRescanAllGamesOnDismiss;
    int rescanAllGamesRequested;
    char messageGameId[16];
    M12_MenuView messageReturnView;
    int messageReturnNavLevel;
    M12_MenuSettingsState settings;
    int languageExplicit;
    int languagePopupOpen;
    int languagePopupSelectedIndex;
    int textEditActive;
    int textEditRow;
    char textEditBuffer[128];
    M12_AssetStatus assetStatus;
    M12_GameOptions gameOptions[M12_CONFIG_GAME_COUNT];
    int gameOptSelectedRow;
    int museumSelectedIndex;
    int museumPageIndex;
    M12_CreatureArtState creatureArt;
    M12_ChangelogState changelog;
    M12_BestiaryState bestiary;
    /* Item Encyclopedia / Screenshot Gallery scroll state.
     * Both are simple scrollable lists with cursor + window. */
    int itemEncyclopediaSelectedIndex;
    int itemEncyclopediaScrollOffset;
    int itemEncyclopediaCategory;
    /* Screenshot Gallery: we own the full M12_ScreenshotGalleryState
     * so we can call M12_ScreenshotGallery_Scan / Draw directly. */
    M12_ScreenshotGalleryState screenshotGallery;
    M12_SaveBrowserState saveBrowser;
    /* Monotonically-increasing animation tick consumed by the modern
     * renderer. Incremented by the runtime once per present. Safe to
     * leave at zero in headless probes (no visible change). */
    unsigned int frameTick;
    /* Last mouse hover (1280x720 canvas coords). -1 = no hover. Used
     * by the modern renderer to highlight the item under the mouse. */
    int hoverX;
    int hoverY;
    /* Quick resume: if a quicksave exists for a game, allow direct
     * continue from the main menu without navigating game options. */
    int quickResumeAvailable;
    int quickResumeLaunchRequested;
    char quickResumeGameId[32];
    char quickResumeSavePath[256];
    /* CLI-only explicit companion for a selected DM2 FM Towns launch. M12's
     * normal game picker discovers the same corpus by hash; this path keeps
     * direct launch equally source-gated without unpacking either archive. */
    char dm2EnglishCompanionPath[1024];
    uint32_t csbSaveCandidateIdentity;
    Theron_V1SrmCampaignReplayReceipt theronSrmCampaignReplay;
    int theronSrmCampaignReplayBound;
    Theron_V1SrmLaunchDiscoveryReceipt theronSrmLaunchDiscovery;
    int theronSrmLaunchDiscoveryBound;
    Theron_V1Track02LaunchTraceIdentityReceipt theronLaunchTraceIdentity;
    int theronLaunchTraceIdentityBound;
    Theron_V1Track02TraceBundleReceipt theronTraceBundle;
    int theronTraceBundleBound;
    Theron_V1Track02SectorRecordCorpusDiscoveryReceipt theronSectorRecordCorpus;
    int theronSectorRecordCorpusBound;
    Theron_V1Track02HandoffArtifactCorpusReceipt theronHandoffArtifactCorpus;
    int theronHandoffArtifactCorpusBound;
    Theron_V1Track02DungeonCapturePlanAdmissionReceipt theronDungeonCapturePlan;
    int theronDungeonCapturePlanBound;
    Theron_V1Track02LaterRouteCandidateReceipt theronLaterRouteCandidate;
    int theronLaterRouteCandidateBound;
    Theron_V1Track02LaterRouteCandidateCampaignIndex theronLaterRouteCandidateIndex;
    int theronLaterRouteCandidateIndexBound;
    uint32_t theronCampaignMediaScanEpoch;
    int csbImportDm1LaunchRequested;
    char csbImportDm1SavePath[256];
    int csbImportDm1ConfirmActive;
    int csbNewAdventureConfirmActive; /* the confirmed save is a prison party */
    char csbImportDm1ConfirmPath[256];
    char csbImportDm1ConfirmFilename[128];
    M12_MenuView saveBrowserReturnView;
    int dataDirPickerActive;
    /* SDL's native folder-dialog callback may run off-thread. This opaque
     * result job is owned by the state and detached on completion/destroy. */
    void* customMusicDirDialogJob;
    void* dataDirDialogJob;
    void* unicodeFontDialogJob;
    void* artpackDialogJob;
    /* Last folder explicitly accepted by the launcher. Asset scans can
     * temporarily expose a platform-dialog token such as "."; it must
     * never replace the path shown or persisted by Settings. */
    char selectedDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    int dataDirScanActive;
    int dataDirScanCancelRequested;
    int dataDirScanCancelled;
    int dm1LanguageRescanPending;
    M12_AssetScanProgress dataDirScanProgress;
    void* dataDirScanJob;
    M12_DM1HoCPresentedCaptureReceipt dm1HoCPresentedCaptureReceipt;
    /* Successful M12 publication only; zero/cleared receipts always retry. */
    unsigned int dm1HoCPresentedCaptureLaunchSerial;
    int deferredScanPending;
    int deferredScanActive;
    unsigned int deferredScanCompletedGameMask;
    int deferredTheronSelectionPending;
    int debugStartup;
    M12_AssetScanProgress deferredScanProgress;
    void* deferredScanJob;
    char deferredDataDir[M12_ASSET_DATA_DIR_CAPACITY];
    char deferredGameId[16];
    int deferredLooseFilesOnly;
    int deferredHasExplicitDataDir;
    int deferredScanAllGames;
} M12_StartupMenuState;

typedef struct M12_StartupMenuInitOptions {
    int skipScreenshotGalleryScan;
    int looseFilesOnlyAssetScan;
    int skipAssetScan;
    int scanAllGames;
    M12_AssetStatusScanProgressFn scanProgressFn;
    void* scanProgressUserData;
    int hasLanguageOverride;
    int languageOverride;
} M12_StartupMenuInitOptions;

void M12_StartupMenu_Init(M12_StartupMenuState* state);
void M12_StartupMenu_InitWithDataDir(M12_StartupMenuState* state,
                                     const char* dataDir,
                                     const char* gameId);
void M12_StartupMenu_InitWithOptions(M12_StartupMenuState* state,
                                     const char* dataDir,
                                     const char* gameId,
                                     const M12_StartupMenuInitOptions* options);
/* Resolve the fixed per-game options slot independently of menu row order.
 * Returns -1 for unknown game ids. */
int M12_StartupMenu_GetGameOptionsSlot(const char* gameId);
void M12_StartupMenu_RunDeferredScan(M12_StartupMenuState* state,
                                     M12_AssetStatusScanProgressFn progressFn,
                                     void* progressUserData);
/* Start the deferred startup scan without blocking the launcher thread. The
 * isolated result is published by M12_StartupMenu_Update after the worker
 * completes. */
int M12_StartupMenu_BeginDeferredScan(M12_StartupMenuState* state);
void M12_StartupMenu_CancelDeferredScan(M12_StartupMenuState* state);
int M12_StartupMenu_GetDeferredScanProgress(
    const M12_StartupMenuState* state,
    M12_AssetScanProgress* outProgress);
void M12_StartupMenu_DebugScanTraceBegin(const void* owner, int enabled,
                                         int languageIndex,
                                         uint64_t startedMs);
void M12_StartupMenu_DebugScanTraceRecord(
    const void* owner, const M12_AssetScanProgress* progress);
void M12_StartupMenu_DebugScanTraceDrain(const void* owner);
void M12_StartupMenu_DebugScanTraceDestroy(const void* owner);
/* UI thread only, after a deferred scan worker has completed and joined,
 * or after synchronous RescanAllGames returns. Never call from the worker.
 * Pending, incomplete and cancelled scans do not publish modal messages. */
void M12_StartupMenu_FinalizeDeferredScanMessages(M12_StartupMenuState* state);
void M12_StartupMenu_RescanAllGames(
    M12_StartupMenuState* state,
    M12_AssetStatusScanProgressFn progressFn,
    void* progressUserData);
/* Consume the rescan request attached to an access-denied message. */
int M12_StartupMenu_TakeRescanAllGamesRequest(
    M12_StartupMenuState* state);
/* Mac DM2 save parsing currently stops before the complete SKProject
 * DM2_GAME_LOAD record/possession stream, so Resume is unavailable there. */
int M12_StartupMenu_DM2ResumeSupportedOnSelectedPlatform(
    const M12_StartupMenuState* state);
int M12_SessionTimer_MinutesForIndex(int index);
int M12_SessionTimer_IndexForMinutes(int minutes);
int M12_StartupMenu_SessionTimerLimitMinutes(const M12_StartupMenuState* state);
int M12_StartupMenu_SessionTimerRemainingSeconds(const M12_StartupMenuState* state,
                                                 int elapsedSeconds);
/* Jobb F2: extract the launcher-options runtime handoff snapshot from
 * the menu state.  `gameSlot` selects the per-game options row (clamped
 * to 0..M12_CONFIG_GAME_COUNT-1; pass a negative value to leave the
 * per-game fields at their zero defaults).  NULL-safe. */
void M12_StartupMenu_ExportLauncherRuntimeOptions(
    const M12_StartupMenuState* state,
    int gameSlot,
    M12_LauncherRuntimeOptions* out);
void M12_StartupMenu_HandleInput(M12_StartupMenuState* state,
                                 M12_MenuInput input);
typedef struct M12_StartupTextInputHostReceipt {
    int handled;
    int textEditActive;
    int startTextInput;
    int stopTextInput;
    int physicalKeyboardValid;
    int onscreenKeyboardValid;
} M12_StartupTextInputHostReceipt;

int M12_StartupMenu_TextEditActive(const M12_StartupMenuState* state);
int M12_StartupMenu_TextInputHostReceipt(const M12_StartupMenuState* state,
                                         int hostTextInputActive,
                                         M12_StartupTextInputHostReceipt* out);
int M12_StartupMenu_ConsumeTextInput(M12_StartupMenuState* state,
                                     const char* text);
int M12_StartupMenu_TextEditBackspace(M12_StartupMenuState* state);
int M12_StartupMenu_TextEditCommit(M12_StartupMenuState* state);
int M12_StartupMenu_TextEditCancel(M12_StartupMenuState* state);
int M12_StartupMenu_Update(M12_StartupMenuState* state);
void M12_StartupMenu_Destroy(M12_StartupMenuState* state);
void m12_redesigned_handle_input(M12_StartupMenuState* state,
                                 int key_up,
                                 int key_down,
                                 int key_left,
                                 int key_right,
                                 int key_enter,
                                 int key_escape);
int m12_get_nav_level(void);
void M12_StartupMenu_Draw(const M12_StartupMenuState* state,
                          unsigned char* framebuffer,
                          int framebufferWidth,
                          int framebufferHeight);
void M12_StartupMenu_DrawScanProgress(const M12_AssetScanProgress* progress,
                                      unsigned char* framebuffer,
                                      int framebufferWidth,
                                      int framebufferHeight);
void M12_StartupMenu_DrawScanProgressLocalized(
    const M12_AssetScanProgress* progress,
    int languageIndex,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);
void M12_StartupMenu_DrawScanProgressOverlayLocalized(
    const M12_AssetScanProgress* progress,
    int languageIndex,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);
const char* M12_StartupMenu_GameDisplayTitleForLocale(int languageIndex,
                                                       const char* gameId);
const char* M12_StartupMenu_TranslateForLocale(int languageIndex,
                                                const char* english);
const char* M12_StartupMenu_ScanTaskDisplayForLocale(int languageIndex,
                                                      const char* task);

int M12_StartupMenu_GetEntryCount(void);
const M12_MenuEntry* M12_StartupMenu_GetEntry(const M12_StartupMenuState* state,
                                              int index);
/* Return the distinct native-platform cards shown by the launcher, in catalog
 * order. The legacy keyboard view, modern renderer and pointer hit-test share
 * this list. `outArchitectures` may be NULL when only the count is needed;
 * otherwise it must hold M12_ARCH_COUNT integers. */
int M12_StartupMenu_GetPlatformCardArchitectures(
    const char* gameId,
    int outArchitectures[M12_ARCH_COUNT]);
const int* M12_StartupMenu_GetSettingsRowsForTab(int tab, int* outCount);
const char* M12_StartupMenu_Translate(const M12_StartupMenuState* state,
                                      const char* english);
const char* M12_StartupMenu_GetSettingsLabel(const M12_StartupMenuState* state,
                                             int row);
const char* M12_StartupMenu_GetSettingsValue(const M12_StartupMenuState* state,
                                             int row);
const char* M12_StartupMenu_GetUnicodeFontPath(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetArtpackPath(const M12_StartupMenuState* state);
/* Admit an existing directory and store its absolute path without saving
 * configuration. Rejection preserves the previous selection. */
int M12_StartupMenu_SetCustomMusicPath(M12_StartupMenuState* state,
                                      const char* path);
/* Native file/folder dialog adapters. Begin returns a callback-owned opaque
 * token while the menu retains its own reference. The callback must complete
 * that token exactly once, including cancellation or dialog error. Completion
 * is thread-safe; M12_StartupMenu_Update applies any result on the main thread. */
void* M12_StartupMenu_BeginCustomMusicDirDialog(M12_StartupMenuState* state);
void M12_StartupMenu_CompleteCustomMusicDirDialog(void* callbackToken,
                                                  const char* selectedPath);
void* M12_StartupMenu_BeginDataDirDialog(M12_StartupMenuState* state);
void M12_StartupMenu_CompleteDataDirDialog(void* callbackToken,
                                           const char* selectedPath);
void* M12_StartupMenu_BeginUnicodeFontDialog(M12_StartupMenuState* state);
void M12_StartupMenu_CompleteUnicodeFontDialog(void* callbackToken,
                                              const char* selectedPath);
void* M12_StartupMenu_BeginArtpackDialog(M12_StartupMenuState* state);
void M12_StartupMenu_CompleteArtpackDialog(void* callbackToken,
                                           const char* selectedPath);
int M12_StartupMenu_SelectArtpackPath(M12_StartupMenuState* state,
                                      const char* path,
                                      M12_ArtpackAdmissionReceipt* outReceipt);
int M12_StartupMenu_GetRenderPaletteLevel(const M12_StartupMenuState* state);
int M12_StartupMenu_GetPresentationMode(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetPresentationModeLabel(const M12_StartupMenuState* state);
int M12_PresentationMode_AllowsResolutionChoice(int presentationMode);
int M12_Resolution_Dimensions(int resolution, int* outWidth, int* outHeight);
int M12_Resolution_ForGame(int resolution, int gameSlot, int presentationMode);
int M12_CycleResolution(int resolution, int delta, int gameSlot, int presentationMode);
int M12_CycleAspect(int aspect, int delta, int allowWide);
/* True when the game's Modern mode accepts 21:9, 32:9 and DCI 4K targets. */
int M12_AllowsWideOutput(int gameSlot, int presentationMode);
const char* M12_AspectRatio_Label(int aspect);
const char* M12_Resolution_Label(int resolution);
int M12_StartupMenu_GetRendererBackend(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetRendererBackendLabel(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetRendererBackendStatusLabel(const M12_StartupMenuState* state);
int M12_StartupMenu_RendererBackendAvailable(int rendererBackend);
/* Remembered user selection, including temporarily offline paths; display
 * only. Streamer mode masks it. Use AssetDataDir for runtime source ownership. */
const char* M12_StartupMenu_GetVisibleDataDir(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetDataStatusValue(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetRetroAchievementsStatusValue(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetRetroAchievementsTokenValue(const M12_StartupMenuState* state);
const char* M12_StartupMenu_GetRetroAchievementsEndpointValue(const M12_StartupMenuState* state);
int M12_StartupMenu_GetBootReadiness(const M12_StartupMenuState* state,
                                     int entryIndex,
                                     M12_StartupBootReadiness* outReadiness);
int M12_StartupMenu_SetDM1HoCPresentedCaptureReceipt(
    M12_StartupMenuState* state,
    const M12_DM1HoCPresentedCaptureReceipt* receipt);
/* The host installed the 3D renderer that DM2's Modern mode needs. */
void M12_StartupMenu_SetDm2ModernAvailable(int available);
int M12_StartupMenu_GetLaunchGate(const M12_StartupMenuState* state,
                                  int entryIndex,
                                  M12_StartupLaunchGate* outGate);
const char* M12_StartupMenu_GetEntryLaunchStatusLabel(
    const M12_StartupMenuState* state,
    int entryIndex);
const char* M12_StartupMenu_GetEntryLaunchDetailLabel(
    const M12_StartupMenuState* state,
    int entryIndex);
const char* M12_StartupMenu_GetEntryBootStatusLabel(
    const M12_StartupMenuState* state,
    int entryIndex);
const char* M12_StartupMenu_GetEntryBootDetailLabel(
    const M12_StartupMenuState* state,
    int entryIndex);
const char* M12_StartupMenu_GetEntryCaptureProofLabel(
    const M12_StartupMenuState* state,
    int entryIndex);
int M12_StartupMenu_SetDataDirectory(M12_StartupMenuState* state,
                                     const char* dataDir);
int M12_StartupMenu_ExportQuickResumeDM1PC34(M12_StartupMenuState* state,
                                             char* outPath,
                                             int outPathSize);
int M12_StartupMenu_OpenSaveBrowser(M12_StartupMenuState* state);
int M12_StartupMenu_ExportSelectedSaveBrowserDM1PC34(M12_StartupMenuState* state,
                                                     char* outPath,
                                                     int outPathSize);
int M12_StartupMenu_ExportSaveBrowserDM1PC34CorpusReceipt(
    M12_StartupMenuState* state,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt);
int M12_StartupMenu_ImportDM1PC34CorpusReceipt(
    M12_StartupMenuState* state,
    const char* importDir,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt);
const char* M12_StartupMenu_SaveBrowserFooterText(
    const M12_StartupMenuState* state);
M12_LaunchIntent M12_StartupMenu_GetLaunchIntent(const M12_StartupMenuState* state);
/* Rechecks the copied Theron campaign-media identity against the current M12
 * status immediately before launch. Virtual or stale path-only intents fail. */
int M12_StartupMenu_ValidateTheronCampaignLaunchIntent(
    const M12_StartupMenuState* state,
    const M12_LaunchIntent* intent);
/* Accepts a current direct Track 02 capture plan before the later original
 * trace/artifact evidence exists. This is a no-draw capture-required launch,
 * never a gameplay or graphics admission. */
int M12_StartupMenu_ValidateTheronCampaignCaptureRequiredIntent(
    const M12_StartupMenuState* state,
    const M12_LaunchIntent* intent);
int M12_StartupMenu_BindTheronSrmCampaignReplay(
    M12_StartupMenuState* state, const Theron_V1SrmCampaignReplayReceipt* receipt);
int M12_StartupMenu_BindTheronSrmLaunchDiscovery(
    M12_StartupMenuState* state, const Theron_V1SrmLaunchDiscoveryReceipt* receipt);
int M12_StartupMenu_BindTheronLaunchTraceIdentity(
    M12_StartupMenuState* state, const Theron_V1Track02LaunchTraceIdentityReceipt* receipt);
int M12_StartupMenu_BindTheronTraceBundle(M12_StartupMenuState* state, const Theron_V1Track02TraceBundleReceipt* receipt);
int M12_StartupMenu_BindTheronSectorRecordCorpusDiscovery(
    M12_StartupMenuState* state,
    const Theron_V1Track02SectorRecordCorpusDiscoveryReceipt* receipt);
int M12_StartupMenu_BindTheronLevelObjectDescriptorCaptureIntake(
    M12_StartupMenuState* state,
    const Theron_V1Track02LevelObjectDescriptorCaptureIntakeReceipt* receipt);
int M12_StartupMenu_BindTheronDungeonCapturePlan(
    M12_StartupMenuState* state,
    const Theron_V1Track02DungeonCapturePlanAdmissionReceipt* receipt);
int M12_StartupMenu_BindTheronHandoffArtifactCorpus(M12_StartupMenuState* state,
    const Theron_V1Track02HandoffArtifactCorpusReceipt* receipt);
/* Operator-only direct-corpus ingress.  This is the only M12 path that reads
 * an external handoff bundle: it rechecks the current direct campaign media,
 * trace identity, and capture plan before retaining opaque no-draw evidence.
 * A missing or invalid corpus clears any older handoff receipt. */
int M12_StartupMenu_ImportTheronHandoffArtifactCorpus(
    M12_StartupMenuState* state,
    const Theron_V1Track02ExternalCaptureReceipt* handoff,
    const Theron_V1Track02HandoffArtifactCorpusCandidate* candidates,
    unsigned int candidateCount,
    Theron_V1Track02HandoffArtifactCorpusReceipt* outReceipt);
int M12_StartupMenu_BindTheronLaterRouteCandidate(
    M12_StartupMenuState* state,
    const Theron_V1Track02LaterRouteCandidateReceipt* receipt);
int M12_StartupMenu_BindTheronLaterRouteCandidateIndex(M12_StartupMenuState* state,const Theron_V1Track02LaterRouteCandidateCampaignIndex* index);
/* Re-scans only explicit direct Track 02 media. Any changed or rejected media
 * layout/opaque capture plan clears the trace campaign bindings. */
int M12_StartupMenu_ScanTheronCampaignMedia(
    M12_StartupMenuState* state,
    const char* requestedMediaPath,
    const char* expectedTrack02Md5,
    const Theron_V1Track02CaptureTargetPlan* plan);
void M12_StartupMenu_BindCSBSaveCandidateIdentity(
    M12_StartupMenuState* state, uint32_t candidate_identity);
int M12_StartupMenu_ConsumeCSBSaveCandidateDiscovery(
    M12_StartupMenuState* state,
    const CSB_V1_CSBWinSaveCorpusDiscoveryReceipt_PC34* discovery);
void M12_StartupMenu_SaveConfig(M12_StartupMenuState* state);
/* Apply an exported save manifest through the menu's normal validation.
 * NULL selects the standard manifest location used by Settings. */
int M12_StartupMenu_ImportSaveManifestPath(M12_StartupMenuState* state,
                                           const char* path);

/* ── Language cycle accessors ───────────────────────────────────────
 * M12_StartupMenu_GetLanguageCount() returns the number of locales
 * the user can cycle through in the launcher (20 concrete locales plus
 * the AUTO policy entry).  The
 * same index range feeds the M12 settings row, the credits panel
 * overlay, and the in-game M11 l10n switch (see
 * m12_fs_language_from_menu_index for the >5 fallback to EN).
 *
 * GetLanguageCode(index) returns the short locale code that maps to
 * po/startup-menu.<code>.po on disk (e.g. "EN", "SV", "FR", "DE",
 * "JA", "ZH", "CS", "DA", "ES", "FI", "HU", "IT", "KO", "NL", "NO",
 * "PL", "PT", "RU", "TR", "ID", "AUTO").  AUTO resolves to the
 * operating-system language and is not passed as a game-data locale.
 * GetLanguageName(index) returns the human-readable display name for the
 * same slot.
 *
 * Exposed so layout/l10n probes and the screen-reader manifest can
 * drive the locale picker from the production source of truth
 * (g_languages[] / g_languageNames[]) without hardcoding a magic
 * number that drifts the moment a locale is added or removed. */
int M12_StartupMenu_GetLanguageCount(void);
const char* M12_StartupMenu_GetLanguageCode(int index);
const char* M12_StartupMenu_GetLanguageName(int index);

/* ── Museum of Lore content accessors ───────────────────────────────
 * The category table itself is private to menu_startup_m12.c (it is
 * a static const array). The screen-reader manifest in
 * menu_startup_a11y_m12.c needs the per-index display title and the
 * active page bullets so it can label the MUSEUM_CATEGORY /
 * MUSEUM_BULLET elements. These getters expose the minimum surface
 * needed for accessibility without leaking the static data. */
const char* M12_Museum_GetCategoryTitle(int index);
int M12_Museum_GetCategoryPageCount(int index);
const char* M12_Museum_GetBullet(int categoryIndex, int pageIndex, int bulletIndex);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_MENU_STARTUP_M12_H */
