#ifndef FIRESTAFF_CONFIG_M12_H
#define FIRESTAFF_CONFIG_M12_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    M12_CONFIG_PATH_CAPACITY = 512,
    M12_CONFIG_DATA_DIR_CAPACITY = 512,
    M12_CONFIG_VERSION_ID_CAPACITY = 96,
    M12_CONFIG_LAST_SAVE_PATH_CAPACITY = 256,
    M12_CONFIG_SAVE_EXPORT_PATH_CAPACITY = 512,
    M12_CONFIG_GAME_COUNT = 5  /* DM1, CSB, DM2, Nexus, Theron */
};

typedef struct {
    int languageIndex;
    int languageExplicit;
    /* CSB A35M native game language, -1 until selected (0 EN, 1 FR, 2 DE). */
    int csbAmiga35LanguageIndex;
    int graphicsIndex;
    int rendererBackendIndex;
    int windowModeIndex;
    int scaleModeIndex;
    /* Renderer aspect enum: 0 = 4:3, 1 = 16:9, 2 = original content,
     * 3 = 16:10, 4 = 32:9.  All modes remain FIT/letterboxed; none changes
     * the source framebuffer's geometry. */
    int displayAspectMode;
    int integerScaling;
    int layoutMigrationVersion;
    int scalingFilterIndex;
    int vsyncIndex;
    int showFpsOverlay;     /* 0 = off, 1 = show measured presented FPS */
    int wasdMovementEnabled;
    int inputModeIndex;       /* 0 = auto, 1 = keyboard/mouse, 2 = touch, 3 = gamepad */
    int touchControlsIndex;   /* 0 = off, 1 = minimal, 2 = full, 3 = large */
    int movementModeIndex;    /* 0 = original, 1 = fast, 2 = smooth */
    int viewportStyleIndex;   /* 0 = original, 1 = expanded, 2 = widescreen frame */
    int debugOverlayIndex;    /* 0 = off, 1 = coordinates, 2 = queue, 3 = draw order */
    int developerGatesIndex;  /* 0 = off, 1 = quick, 2 = full */
    int windowWidth;
    int windowHeight;
    int audioMasterVolume;
    int audioMusicVolume;
    int audioSfxVolume;
    int audioMuted;
    int displayBrightness; /* 50..150 percent, applied to launcher and every game */
    char audioDeviceName[128]; /* Empty = SDL system-default playback device. */
    char dataDir[M12_CONFIG_DATA_DIR_CAPACITY];
    char path[M12_CONFIG_PATH_CAPACITY];

    /* Per-game options (indexed by game slot 0..M12_CONFIG_GAME_COUNT-1) */
    int gameArchitectureIndex[M12_CONFIG_GAME_COUNT];
    int gameUsePatch[M12_CONFIG_GAME_COUNT];
    int gameVersionIndex[M12_CONFIG_GAME_COUNT];
    char gameVersionId[M12_CONFIG_GAME_COUNT][M12_CONFIG_VERSION_ID_CAPACITY];
    int gameLanguageIndex[M12_CONFIG_GAME_COUNT];
    int gameCheatsEnabled[M12_CONFIG_GAME_COUNT];
    int gameGodMode[M12_CONFIG_GAME_COUNT];
    int gameInfiniteMana[M12_CONFIG_GAME_COUNT];
    int gameInfiniteStamina[M12_CONFIG_GAME_COUNT];
    int gameSpeed[M12_CONFIG_GAME_COUNT];
    int gameAspectRatio[M12_CONFIG_GAME_COUNT];
    int gameResolution[M12_CONFIG_GAME_COUNT];

    /* Quick resume: path to the last quicksave file written */
    char lastSavePath[M12_CONFIG_LAST_SAVE_PATH_CAPACITY];

    /* Accessibility options */
    int fontScale;          /* 1-3, default 1 */
    char unicodeFontPath[M12_CONFIG_DATA_DIR_CAPACITY]; /* Optional broad Unicode TTF/OTF. */
    int highContrast;       /* 0 = off, 1 = on */
    int colorblindMode;     /* 0 = off, 1 = deuteranopia, 2 = protanopia, 3 = tritanopia */
    int autoPause;          /* 0 = off, 1 = pause on focus loss */
    int controlSchemeIndex;  /* 0 = original (A/D turn, Q/E strafe), 1 = hybrid (A/D strafe, Q/E turn) */

    /* Theme selector */
    int themeIndex;         /* 0 = classic, see M12_Theme enum in theme_m12.h */

    /* Animated background preset */
    int bgAnimationPreset;  /* 0 = static, see M12_BgPreset in animated_bg_m12.h */

    /* DM1 V2 presentation settings (V2-only; V1 launch path ignores these) */
    int dm1V2ScalePercent;                 /* 100-400, default 100 */
    int dm1V2SmoothingEnabled;             /* 0 = nearest, 1 = smooth */
    int dm1V2DynamicLightingEnabled;       /* 0 = off, 1 = V2 lighting overlays */
    int dm1V2AccessibilityTouchEnabled;    /* 0 = off, 1 = larger/touch-friendly V2 controls */
    int dm1V2AspectMode;                   /* 0 = 4:3 original, 1 = 16:9 widescreen envelope */
    int dm1V2SmoothTurnPanEnabled;         /* 0 = source snap, 1 = V2 visual turn pan */

    /* DM1 V2.0 filter chain (V2-only; V1 launch path ignores these) */
    int dm1V2CrtScanlinesEnabled;        /* 0 = off, 1 = on (darken even rows) */
    int dm1V2CrtScanlineStrength;        /* 0-100, percent darken; default 35 */
    int dm1V2PaletteCorrectionEnabled;   /* 0 = off, 1 = on */
    int dm1V2PaletteGamma;               /* 80-260 (= 0.80..2.60 x100); default 220 */
    int dm1V2PaletteBrightness;          /* -50..+50 percent; default 0 */
    int dm1V2PaletteContrast;            /* -50..+50 percent; default 0 */
    int dm1V2DitherCleanupEnabled;       /* 0 = off, 1 = on (3x3 mode filter on indexed) */
    int dm1V2SharpeningEnabled;          /* 0 = off, 1 = on */
    int dm1V2SharpeningStrength;         /* 0-100, percent; default 30 */

    /* DM1 V2.0 visual extras: phosphor persistence (CRT afterglow). */
    int dm1V2PhosphorPersistenceEnabled; /* 0 = off, 1 = on */
    int dm1V2PhosphorDecay;              /* 0-100, decay percent; default 60 */

    /* DM1 V2.0 color grading preset (0 = Original/identity). */
    int dm1V2ColorPreset;                /* 0..M11_COLOR_PRESET_COUNT-1 */

    /* DM1 V2.0 pixel grid overlay (post-upscale). */
    int dm1V2PixelGridEnabled;           /* 0 = off, 1 = on */
    int dm1V2PixelGridIntensity;         /* 0-100, percent darken; default 20 */

    /* DM1 V2.0 motion blur during active movement. */
    int dm1V2MotionBlurEnabled;          /* 0 = off, 1 = on */
    int dm1V2MotionBlurStrength;         /* 0-100, percent; default 30 */

    /* CSB V2.1 upscale + V2.2 fallback (per-game settings). */
    int csbV2ScalePercent;               /* 100-400, default 200 (2x EPX) */
    int csbV2BilinearEnabled;            /* 0 = EPX, 1 = bilinear; default 0 */
    int csbV2CrtScanlinesEnabled;        /* 0 = off, 1 = on; default 0 */
    int csbV2CrtScanlineStrength;        /* 0-100, percent darken; default 35 */
    int csbV2PaletteCorrectionEnabled;   /* 0 = off, 1 = on; default 0 */
    int csbV2DitherCleanupEnabled;       /* 0 = off, 1 = on; default 0 */

    /* Theron V2.1 upscale + V2.2 fallback (per-game settings). */
    int theronV2ScalePercent;            /* 100-400, default 200 (2x EPX) */
    int theronV2BilinearEnabled;         /* 0 = EPX, 1 = bilinear; default 0 */
    int theronV2CrtScanlinesEnabled;     /* 0 = off, 1 = on; default 0 */
    int theronV2CrtScanlineStrength;     /* 0-100, percent darken; default 35 */
    int theronV2PaletteCorrectionEnabled; /* 0 = off, 1 = on; default 0 */
    int theronV2DitherCleanupEnabled;    /* 0 = off, 1 = on; default 0 */

    /* Gameplay & QoL */
    int gameSpeedMultiplier;     /* 50/100/150/200; default 100 */
    int minimapEnabled;          /* 0=off, 1=on; default 0 */
    int minimapSize;             /* 64-256; default 128 */
    int minimapCorner;           /* 0=TR,1=TL,2=BR,3=BL; default 0 */
    int autoMapEnabled;          /* 0=off, 1=on; default 1 */
    int combatLogEnabled;        /* 0=off, 1=on; default 0 */
    int combatLogMaxLines;       /* 50-500; default 200 */

    /* Soundtrack selector (audio extra). */
    int soundtrackMode;                  /* 0 = Original, 1 = Remastered, 2 = Custom */
    char customMusicPath[M12_CONFIG_DATA_DIR_CAPACITY];

    /* Ambient sound layer (audio extra). */
    int ambientEnabled;                  /* 0 = off, 1 = on */
    int ambientVolume;                   /* 0-100, default 40 */

    /* UI scale (accessibility extra). Multiplier in percent for
     * HUD and menu text rendering. */
    int uiScale;                         /* 100, 150, 200 (default 100) */

    /* Quick resume gating. */
    int quickResumeEnabled;              /* 0 = off, 1 = on; default 1 */
    int retroAchievementsEnabled;        /* 0 = off, 1 = on; default 0 */
    int retroAchievementsHardcore;       /* 0 = softcore, 1 = hardcore */
    char retroAchievementsUsername[64];  /* Empty = not configured. */
    char retroAchievementsToken[128];    /* Empty = not configured; UI never displays it. */
    char retroAchievementsEndpoint[128]; /* RetroAchievements server URL. */

    /* Launcher-owned session reminder timer. 0=off, 1=15m, 2=30m,
     * 3=60m, 4=120m. The launcher stores the preference; runtime
     * enforcement is deliberately out of scope for this setting. */
    int sessionTimerIndex;

    /* Custom dungeon directory (community dungeons). */
    char customDungeonPath[M12_CONFIG_DATA_DIR_CAPACITY];

    /* Screenshot output directory. */
    char screenshotPath[M12_CONFIG_DATA_DIR_CAPACITY];

    /* Privacy option for captures/streams: hide local filesystem paths. */
    int streamerMode;

    /* V2.2 Modern Graphics — set to 1 if the modern asset pack was
     * detected at startup, 0 otherwise. Read-only from config I/O
     * perspective (set by M12_AssetStatus_Scan at launch). */
    int v22_modern_assets_installed;
    char artpackPath[M12_CONFIG_DATA_DIR_CAPACITY]; /* Optional .fsart artpack selected by launcher. */

    /* Cloud sync settings. */
    int cloudSyncEnabled;          /* 0 = off, 1 = on */
    int cloudSyncPolicy;           /* M12_SYNC_POLICY_NEWER_WINS, LOCAL_WINS, CLOUD_WINS */
    char cloudSyncDir[M12_CONFIG_DATA_DIR_CAPACITY];  /* empty = default (~/.firestaff/sync/) */
} M12_Config;

/* A nonempty FIRESTAFF_CONFIG_PATH selects a per-process config file.
 * An overlong override fails closed instead of writing to the user profile. */
void M12_Config_SetDefaults(M12_Config* config);
int M12_Config_Load(M12_Config* config, const char* dataDirOverride);
int M12_Config_Save(const M12_Config* config);
const char* M12_Config_GetPath(const M12_Config* config);
int M12_Config_GetAutoLanguageIndex(void);
int M12_Config_FindDefaultUnicodeFontPath(char* out, size_t outSize);
void M12_Config_SetLastSavePath(const char* path);
/* The path given to M12_Config_SetLastSavePath in this session, or "". */
const char* M12_Config_GetSessionSavePath(void);

/* Export/import settings as JSON.
 * M12_Config_ExportJSON: serializes config to a JSON file.
 *   - config: the settings to export.
 *   - exportPath: destination path. If NULL, uses ~/.firestaff/firestaff-settings-export.json.
 *   Returns 1 on success, 0 on failure.
 * M12_Config_ImportJSON: deserializes settings from a JSON file into config.
 *   - config: output buffer to fill.
 *   - importPath: source path. If NULL, uses the default export path.
 *   Returns 1 on success, 0 on failure (file not found or parse error).
 * M12_Config_GetExportPath: returns the default export/import file path
 *   (caller-owned static buffer, do not free).
 */
int M12_Config_ExportJSON(const M12_Config* config, const char* exportPath);
int M12_Config_ImportJSON(M12_Config* config, const char* importPath);
const char* M12_Config_GetExportPath(void);

/* Launcher-owned save export/import manifest.
 * This deliberately records portable launcher state only. It does not
 * copy game save bytes or claim cross-game/per-version save migration.
 */
int M12_Config_ExportSaveManifestJSON(const M12_Config* config, const char* exportPath);
int M12_Config_ImportSaveManifestJSON(M12_Config* config, const char* importPath);
const char* M12_Config_GetSaveExportPath(void);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_CONFIG_M12_H */

/* Bug-patch settings count */
#define M12_BUG_PATCH_COUNT 9
