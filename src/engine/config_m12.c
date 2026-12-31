#include "config_m12.h"
#include "fs_portable_compat.h"
#include "firestaff_l10n.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if !defined(_WIN32)
#include <unistd.h>
#endif

enum {
    M12_LAYOUT_MIGRATION_VERSION_CURRENT = 2,
    M12_CONFIG_SCALE_1X = 0,
    M12_CONFIG_SCALE_4X = 3,
    M12_CONFIG_SCALE_FIT = 4,
    M12_CONFIG_DISPLAY_ASPECT_CONTENT = 2,
    M12_CONFIG_DISPLAY_ASPECT_32_9 = 4
};

static void m12_copy_string(char* out, size_t outSize, const char* value) {
    if (!out || outSize == 0U) {
        return;
    }
    if (!value) {
        value = "";
    }
    snprintf(out, outSize, "%s", value);
}

static int m12_string_equals(const char* a, const char* b) {
    return a && b && strcmp(a, b) == 0;
}

static int m12_read_quoted_value(char* out, size_t outSize, const char* raw);

static void m12_trim(char* text) {
    char* start;
    char* end;
    size_t len;
    if (!text) {
        return;
    }
    start = text;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') {
        ++start;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1U);
    }
    len = strlen(text);
    while (len > 0U) {
        end = &text[len - 1U];
        if (*end != ' ' && *end != '\t' && *end != '\r' && *end != '\n') {
            break;
        }
        *end = '\0';
        --len;
    }
}

static int m12_parse_int(const char* value, int fallback) {
    char* end = NULL;
    long parsed;
    if (!value || value[0] == '\0') {
        return fallback;
    }
    parsed = strtol(value, &end, 10);
    if (!end || *end != '\0') {
        return fallback;
    }
    return (int)parsed;
}

static int m12_parse_presentation_mode(const char* raw, int fallback) {
    char value[64];
    char quoted[64];
    size_t i;
    if (!raw || raw[0] == '\0') {
        return fallback;
    }
    if (raw[0] == '"') {
        if (!m12_read_quoted_value(quoted, sizeof(quoted), raw)) {
            return fallback;
        }
        raw = quoted;
    }
    snprintf(value, sizeof(value), "%s", raw);
    m12_trim(value);
    for (i = 0U; value[i] != '\0'; ++i) {
        value[i] = (char)tolower((unsigned char)value[i]);
        if (value[i] == '_') {
            value[i] = '-';
        }
    }
    if (m12_string_equals(value, "v1") ||
        m12_string_equals(value, "v1-original") ||
        m12_string_equals(value, "original")) {
        return 0;
    }
    if (m12_string_equals(value, "v20") ||
        m12_string_equals(value, "v2.0") ||
        m12_string_equals(value, "v2") ||
        m12_string_equals(value, "v2-filtered") ||
        m12_string_equals(value, "filtered")) {
        return 1;
    }
    if (m12_string_equals(value, "v21") ||
        m12_string_equals(value, "v2.1") ||
        m12_string_equals(value, "v2-enhanced-2d") ||
        m12_string_equals(value, "enhanced-2d") ||
        m12_string_equals(value, "upscaled")) {
        return 2;
    }
    if (m12_string_equals(value, "v22") ||
        m12_string_equals(value, "v2.2") ||
        m12_string_equals(value, "v3") ||
        m12_string_equals(value, "v3-modern-3d") ||
        m12_string_equals(value, "modern-3d")) {
        return 3;
    }
    return fallback;
}

static const char* m12_presentation_mode_id(int index) {
    switch (index) {
        case 0:
            return "v1-original";
        case 1:
            return "v2.0-filtered";
        case 2:
            return "v2.1-upscaled";
        case 3:
            return "v2.2-modern";
        default:
            return "v1-original";
    }
}

int M12_Config_GetAutoLanguageIndex(void) {
    /* Use the same OS locale source as the startup menu. On macOS GUI
     * launches often inherit English shell variables even when the user's
     * preferred language is Swedish, which used to make the initial scan
     * progress appear in English while the menu itself was translated. */
    switch (fs_l10n_detect_system_language()) {
        case FS_LANG_SV: return 1;
        case FS_LANG_FR: return 2;
        case FS_LANG_DE: return 3;
        case FS_LANG_JA: return 4;
        case FS_LANG_ZH: return 5;
        case FS_LANG_CS: return 6;
        case FS_LANG_DA: return 7;
        case FS_LANG_ES: return 8;
        case FS_LANG_FI: return 9;
        case FS_LANG_HU: return 10;
        case FS_LANG_IT: return 11;
        case FS_LANG_KO: return 12;
        case FS_LANG_NL: return 13;
        case FS_LANG_NO: return 14;
        case FS_LANG_PL: return 15;
        case FS_LANG_PT: return 16;
        case FS_LANG_RU: return 17;
        case FS_LANG_TR: return 18;
        case FS_LANG_ID: return 19;
        case FS_LANG_EN:
        case FS_LANG_COUNT:
        default: return 0;
    }
}

int M12_Config_FindDefaultUnicodeFontPath(char* out, size_t outSize) {
    static const char* const candidates[] = {
#if defined(__APPLE__)
        "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
        "/System/Library/Fonts/PingFang.ttc",
        "/System/Library/Fonts/Apple Symbols.ttf",
        "/Library/Fonts/Arial Unicode.ttf",
#elif defined(_WIN32)
        "C:\\Windows\\Fonts\\NotoSans-Regular.ttf",
        "C:\\Windows\\Fonts\\arialuni.ttf",
        "C:\\Windows\\Fonts\\seguiemj.ttf",
        "C:\\Windows\\Fonts\\segoeui.ttf",
#else
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/local/share/fonts/NotoSans-Regular.ttf",
#endif
    };
    size_t i;
    if (!out || outSize == 0U) {
        return 0;
    }
    out[0] = '\0';
    {
        const char* override = getenv("FIRESTAFF_UI_FONT");
        if (override && override[0] != '\0' && FSP_FileExists(override)) {
            m12_copy_string(out, outSize, override);
            return out[0] != '\0';
        }
    }
    for (i = 0U; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
        if (FSP_FileExists(candidates[i])) {
            m12_copy_string(out, outSize, candidates[i]);
            return out[0] != '\0';
        }
    }
    return 0;
}

/* m12_build_parent_dir, m12_ensure_directory, m12_default_data_dir,
 * m12_default_config_path — replaced by fs_portable_compat. */

static void m12_default_config_path(char* out, size_t outSize) {
    char configDir[FSP_PATH_MAX];
    const char* override = getenv("FIRESTAFF_CONFIG_PATH");
    if (!out || outSize == 0U) return;
    /* Explicit per-process configuration also isolates integration tests
     * without changing HOME or the user's desktop profile directories. */
    if (override && override[0] != '\0') {
        size_t length = strlen(override);
        out[0] = '\0';
        if (length < outSize) memcpy(out, override, length + 1U);
        return;
    }
    if (FSP_GetUserConfigDir(configDir, sizeof(configDir))) {
        if (FSP_JoinPath(out, outSize, configDir, "startup-menu.toml")) {
            return;
        }
    }
    m12_copy_string(out, outSize, "startup-menu.toml");
}

static int m12_read_quoted_value(char* out, size_t outSize, const char* raw) {
    size_t src = 0U;
    size_t dst = 0U;
    if (!out || outSize == 0U || !raw) {
        return 0;
    }
    if (raw[0] != '"') {
        return 0;
    }
    ++src;
    while (raw[src] != '\0') {
        if (raw[src] == '"') {
            out[dst] = '\0';
            return 1;
        }
        if (raw[src] == '\\' && raw[src + 1U] != '\0') {
            ++src;
        }
        if (dst + 1U >= outSize) {
            return 0;
        }
        out[dst++] = raw[src++];
    }
    return 0;
}

static void m12_escape_and_write(FILE* fp, const char* value) {
    const char* p;
    fputc('"', fp);
    for (p = value ? value : ""; *p != '\0'; ++p) {
        if (*p == '\\' || *p == '"') {
            fputc('\\', fp);
        }
        fputc(*p, fp);
    }
    fputc('"', fp);
}

void M12_Config_SetDefaults(M12_Config* config) {
    if (!config) {
        return;
    }
    memset(config, 0, sizeof(*config));
    config->languageIndex = M12_Config_GetAutoLanguageIndex();
    config->languageExplicit = 0;
    config->csbAmiga35LanguageIndex = -1;
    config->graphicsIndex = 0;
    config->rendererBackendIndex = 0;
    /* Open new installs in desktop-resolution fullscreen. */
    config->windowModeIndex = 2;
    config->scaleModeIndex = 4;
    config->displayAspectMode = 2; /* content-native aspect */
    config->integerScaling = 0; /* smooth FIT for full-window content */
    config->layoutMigrationVersion = M12_LAYOUT_MIGRATION_VERSION_CURRENT;
    config->scalingFilterIndex = 0;
    config->vsyncIndex = 1;
    config->showFpsOverlay = 0;
    config->wasdMovementEnabled = 1;
    config->inputModeIndex = 0;
    config->touchControlsIndex = 0;
    config->movementModeIndex = 0;
    config->viewportStyleIndex = 0;
    config->debugOverlayIndex = 0;
    config->developerGatesIndex = 0;
    config->windowWidth = 960;
    config->windowHeight = 540;
    config->audioMasterVolume = 128;
    config->audioMusicVolume = 128;
    config->audioSfxVolume = 128;
    config->audioMuted = 0;
    config->displayBrightness = 100;
    config->audioDeviceName[0] = '\0';
    config->fontScale = 1;
    config->unicodeFontPath[0] = '\0';
    config->highContrast = 0;
    config->colorblindMode = 0;
    config->autoPause = 0;
    config->controlSchemeIndex = 0;  /* default: original DM-trogen */
    config->themeIndex = 0;
    config->bgAnimationPreset = 0;
    config->dm1V2ScalePercent = 100;
    config->dm1V2SmoothingEnabled = 1;
    config->dm1V2DynamicLightingEnabled = 1;
    config->dm1V2AccessibilityTouchEnabled = 0;
    config->dm1V2AspectMode = 0;
    config->dm1V2SmoothTurnPanEnabled = 0;
    config->dm1V2CrtScanlinesEnabled = 0;
    config->dm1V2CrtScanlineStrength = 35;
    config->dm1V2PaletteCorrectionEnabled = 0;
    config->dm1V2PaletteGamma = 220;
    config->dm1V2PaletteBrightness = 0;
    config->dm1V2PaletteContrast = 0;
    config->dm1V2DitherCleanupEnabled = 0;
    config->dm1V2SharpeningEnabled = 0;
    config->dm1V2SharpeningStrength = 30;
    config->dm1V2PhosphorPersistenceEnabled = 0;
    config->dm1V2PhosphorDecay = 60;
    config->dm1V2ColorPreset = 0;
    config->dm1V2PixelGridEnabled = 0;
    config->dm1V2PixelGridIntensity = 20;
    config->dm1V2MotionBlurEnabled = 0;
    config->dm1V2MotionBlurStrength = 30;

    /* CSB V2.1/V2.2 defaults */
    config->csbV2ScalePercent = 200;
    config->csbV2BilinearEnabled = 0;
    config->csbV2CrtScanlinesEnabled = 0;
    config->csbV2CrtScanlineStrength = 35;
    config->csbV2PaletteCorrectionEnabled = 0;
    config->csbV2DitherCleanupEnabled = 0;

    /* Theron V2.1/V2.2 defaults */
    config->theronV2ScalePercent = 200;
    config->theronV2BilinearEnabled = 0;
    config->theronV2CrtScanlinesEnabled = 0;
    config->theronV2CrtScanlineStrength = 35;
    config->theronV2PaletteCorrectionEnabled = 0;
    config->theronV2DitherCleanupEnabled = 0;
    config->gameSpeedMultiplier = 100;
    config->minimapEnabled = 0;
    config->minimapSize = 128;
    config->minimapCorner = 0;
    config->autoMapEnabled = 1;
    config->combatLogEnabled = 0;
    config->combatLogMaxLines = 200;
    config->soundtrackMode = 0;
    config->customMusicPath[0] = '\0';
    config->ambientEnabled = 0;
    config->ambientVolume = 40;
    config->uiScale = 100;
    if (!M12_Config_FindDefaultUnicodeFontPath(config->unicodeFontPath,
                                               sizeof(config->unicodeFontPath))) {
        config->unicodeFontPath[0] = '\0';
    }
    config->quickResumeEnabled = 1;
    config->artpackPath[0] = '\0';
    config->retroAchievementsEnabled = 0;
    config->retroAchievementsHardcore = 1;
    config->retroAchievementsUsername[0] = '\0';
    config->retroAchievementsToken[0] = '\0';
    m12_copy_string(config->retroAchievementsEndpoint,
                    sizeof(config->retroAchievementsEndpoint),
                    "https://retroachievements.org");
    config->sessionTimerIndex = 0;
    config->customDungeonPath[0] = '\0';
    config->screenshotPath[0] = '\0';
    config->streamerMode = 0;
    config->v22_modern_assets_installed = 0;
    config->artpackPath[0] = '\0';
    config->cloudSyncEnabled = 0;
    config->cloudSyncPolicy = 0;  /* M12_SYNC_POLICY_NEWER_WINS */
    config->cloudSyncDir[0] = '\0';
    FSP_ResolveDataDir(config->dataDir, sizeof(config->dataDir), NULL);
    m12_default_config_path(config->path, sizeof(config->path));
}

static void m12_parse_line(M12_Config* config, char* line) {
    char* equals;
    char* key;
    char* value;
    char quoted[M12_CONFIG_DATA_DIR_CAPACITY];
    if (!config || !line) {
        return;
    }
    m12_trim(line);
    if (line[0] == '\0' || line[0] == '#') {
        return;
    }
    equals = strchr(line, '=');
    if (!equals) {
        return;
    }
    *equals = '\0';
    key = line;
    value = equals + 1;
    m12_trim(key);
    m12_trim(value);

    if (m12_string_equals(key, "language_index")) {
        config->languageIndex = m12_parse_int(value, config->languageIndex);
        return;
    }
    if (m12_string_equals(key, "csb_amiga35_language_index")) {
        config->csbAmiga35LanguageIndex = m12_parse_int(value, -1);
        return;
    }
    if (m12_string_equals(key, "language_explicit")) {
        config->languageExplicit = m12_parse_int(value, config->languageExplicit) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "presentation_mode")) {
        config->graphicsIndex = m12_parse_presentation_mode(value, config->graphicsIndex);
        return;
    }
    if (m12_string_equals(key, "graphics_index") ||
        m12_string_equals(key, "presentation_mode_index")) {
        config->graphicsIndex = m12_parse_int(value, config->graphicsIndex);
        return;
    }
    if (m12_string_equals(key, "renderer_backend_index")) {
        config->rendererBackendIndex = m12_parse_int(value, config->rendererBackendIndex);
        return;
    }
    if (m12_string_equals(key, "window_mode_index")) {
        config->windowModeIndex = m12_parse_int(value, config->windowModeIndex);
        return;
    }
    if (m12_string_equals(key, "scale_mode_index")) {
        config->scaleModeIndex = m12_parse_int(value, config->scaleModeIndex);
        return;
    }
    if (m12_string_equals(key, "display_aspect_mode")) {
        { int v = m12_parse_int(value, config->displayAspectMode); config->displayAspectMode = (v >= 0 && v <= M12_CONFIG_DISPLAY_ASPECT_32_9) ? v : M12_CONFIG_DISPLAY_ASPECT_CONTENT; }
        return;
    }
    if (m12_string_equals(key, "integer_scaling")) {
        config->integerScaling = m12_parse_int(value, config->integerScaling) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "layout_migration_version")) {
        config->layoutMigrationVersion = m12_parse_int(value, config->layoutMigrationVersion);
        return;
    }
    if (m12_string_equals(key, "scaling_filter_index")) {
        config->scalingFilterIndex = m12_parse_int(value, config->scalingFilterIndex);
        return;
    }
    if (m12_string_equals(key, "vsync_index")) {
        config->vsyncIndex = m12_parse_int(value, config->vsyncIndex);
        return;
    }
    if (m12_string_equals(key, "show_fps_overlay")) {
        config->showFpsOverlay = m12_parse_int(value, config->showFpsOverlay) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "wasd_movement_enabled")) {
        config->wasdMovementEnabled = m12_parse_int(value, config->wasdMovementEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "input_mode_index")) {
        config->inputModeIndex = m12_parse_int(value, config->inputModeIndex);
        return;
    }
    if (m12_string_equals(key, "touch_controls_index")) {
        config->touchControlsIndex = m12_parse_int(value, config->touchControlsIndex);
        return;
    }
    if (m12_string_equals(key, "movement_mode_index")) {
        config->movementModeIndex = m12_parse_int(value, config->movementModeIndex);
        return;
    }
    if (m12_string_equals(key, "viewport_style_index")) {
        config->viewportStyleIndex = m12_parse_int(value, config->viewportStyleIndex);
        return;
    }
    if (m12_string_equals(key, "debug_overlay_index")) {
        config->debugOverlayIndex = m12_parse_int(value, config->debugOverlayIndex);
        return;
    }
    if (m12_string_equals(key, "developer_gates_index")) {
        config->developerGatesIndex = m12_parse_int(value, config->developerGatesIndex);
        return;
    }
    if (m12_string_equals(key, "window_width")) {
        config->windowWidth = m12_parse_int(value, config->windowWidth);
        return;
    }
    if (m12_string_equals(key, "window_height")) {
        config->windowHeight = m12_parse_int(value, config->windowHeight);
        return;
    }
    if (m12_string_equals(key, "audio_master_volume")) {
        config->audioMasterVolume = m12_parse_int(value, config->audioMasterVolume);
        return;
    }
    if (m12_string_equals(key, "audio_music_volume")) {
        config->audioMusicVolume = m12_parse_int(value, config->audioMusicVolume);
        return;
    }
    if (m12_string_equals(key, "audio_sfx_volume")) {
        config->audioSfxVolume = m12_parse_int(value, config->audioSfxVolume);
        return;
    }
    if (m12_string_equals(key, "audio_muted")) {
        config->audioMuted = m12_parse_int(value, config->audioMuted);
        return;
    }
    if (m12_string_equals(key, "display_brightness")) {
        int brightness = m12_parse_int(value, config->displayBrightness);
        config->displayBrightness = brightness < 50 ? 50 : (brightness > 150 ? 150 : brightness);
        return;
    }
    if (m12_string_equals(key, "audio_device_name")) {
        if (m12_read_quoted_value(quoted, sizeof(quoted), value)) {
            m12_copy_string(config->audioDeviceName,
                            sizeof(config->audioDeviceName), quoted);
        }
        return;
    }
    if (m12_string_equals(key, "game_speed_multiplier")) {
        int v = m12_parse_int(value, config->gameSpeedMultiplier);
        if (v != 50 && v != 100 && v != 150 && v != 200) v = 100;
        config->gameSpeedMultiplier = v;
        return;
    }
    if (m12_string_equals(key, "minimap_enabled")) {
        config->minimapEnabled = m12_parse_int(value, config->minimapEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "minimap_size")) {
        int v = m12_parse_int(value, config->minimapSize);
        if (v < 64) v = 64; else if (v > 256) v = 256;
        config->minimapSize = v;
        return;
    }
    if (m12_string_equals(key, "minimap_corner")) {
        int v = m12_parse_int(value, config->minimapCorner);
        if (v < 0 || v > 3) v = 0;
        config->minimapCorner = v;
        return;
    }
    if (m12_string_equals(key, "auto_map_enabled")) {
        config->autoMapEnabled = m12_parse_int(value, config->autoMapEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "combat_log_enabled")) {
        config->combatLogEnabled = m12_parse_int(value, config->combatLogEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "combat_log_max_lines")) {
        int v = m12_parse_int(value, config->combatLogMaxLines);
        if (v < 50) v = 50; else if (v > 500) v = 500;
        config->combatLogMaxLines = v;
        return;
    }
    if (strncmp(key, "game_", 5) == 0) {
        int gameIndex = -1;
        char field[64];
        if (sscanf(key, "game_%d_%63s", &gameIndex, field) == 2 &&
            gameIndex >= 0 && gameIndex < M12_CONFIG_GAME_COUNT) {
            if (m12_string_equals(field, "use_patch")) {
                config->gameUsePatch[gameIndex] = m12_parse_int(value, config->gameUsePatch[gameIndex]);
                return;
            }
            if (m12_string_equals(field, "architecture_index")) {
                config->gameArchitectureIndex[gameIndex] = m12_parse_int(value, config->gameArchitectureIndex[gameIndex]);
                return;
            }
            if (m12_string_equals(field, "version_index")) {
                config->gameVersionIndex[gameIndex] = m12_parse_int(value, config->gameVersionIndex[gameIndex]);
                return;
            }
            if (m12_string_equals(field, "version_id")) {
                if (m12_read_quoted_value(quoted, sizeof(quoted), value)) {
                    m12_copy_string(config->gameVersionId[gameIndex],
                                    sizeof(config->gameVersionId[gameIndex]),
                                    quoted);
                }
                return;
            }
            if (m12_string_equals(field, "language_index")) {
                config->gameLanguageIndex[gameIndex] = m12_parse_int(value, config->gameLanguageIndex[gameIndex]);
                return;
            }
            if (m12_string_equals(field, "cheats_enabled")) {
                config->gameCheatsEnabled[gameIndex] = m12_parse_int(value, config->gameCheatsEnabled[gameIndex]);
                return;
            }
            if (m12_string_equals(field, "god_mode")) {
                config->gameGodMode[gameIndex] = m12_parse_int(value, config->gameGodMode[gameIndex]) ? 1 : 0;
                return;
            }
            if (m12_string_equals(field, "infinite_mana")) {
                config->gameInfiniteMana[gameIndex] = m12_parse_int(value, config->gameInfiniteMana[gameIndex]) ? 1 : 0;
                return;
            }
            if (m12_string_equals(field, "infinite_stamina")) {
                config->gameInfiniteStamina[gameIndex] = m12_parse_int(value, config->gameInfiniteStamina[gameIndex]) ? 1 : 0;
                return;
            }
            if (m12_string_equals(field, "speed")) {
                config->gameSpeed[gameIndex] = m12_parse_int(value, config->gameSpeed[gameIndex]);
                return;
            }
            if (m12_string_equals(field, "aspect_ratio")) {
                config->gameAspectRatio[gameIndex] = m12_parse_int(value, config->gameAspectRatio[gameIndex]);
                return;
            }
            if (m12_string_equals(field, "resolution")) {
                config->gameResolution[gameIndex] = m12_parse_int(value, config->gameResolution[gameIndex]);
                return;
            }
        }
    }
    if (m12_string_equals(key, "font_scale")) {
        int val = m12_parse_int(value, config->fontScale);
        if (val < 1) val = 1;
        if (val > 3) val = 3;
        config->fontScale = val;
        return;
    }
    if (m12_string_equals(key, "high_contrast")) {
        config->highContrast = m12_parse_int(value, config->highContrast) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "colorblind_mode")) {
        int val = m12_parse_int(value, config->colorblindMode);
        if (val < 0) val = 0;
        if (val > 3) val = 3;
        config->colorblindMode = val;
        return;
    }
    if (m12_string_equals(key, "auto_pause")) {
        config->autoPause = m12_parse_int(value, config->autoPause) ? 1 : 0;
        return;
    }
    if (strcmp(key, "control_scheme") == 0) {
        config->controlSchemeIndex = m12_parse_int(value, config->controlSchemeIndex);
        if (config->controlSchemeIndex < 0 || config->controlSchemeIndex > 1) config->controlSchemeIndex = 0;
        return;
    }
    if (m12_string_equals(key, "theme_index")) {
        int val = m12_parse_int(value, config->themeIndex);
        if (val < 0) val = 0;
        if (val >= 4) val = 3;
        config->themeIndex = val;
        return;
    }
    if (m12_string_equals(key, "bg_animation_preset")) {
        int val = m12_parse_int(value, config->bgAnimationPreset);
        if (val < 0) val = 0;
        if (val >= 4) val = 3;
        config->bgAnimationPreset = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_scale_percent")) {
        int val = m12_parse_int(value, config->dm1V2ScalePercent);
        if (val < 100) val = 100;
        if (val > 400) val = 400;
        config->dm1V2ScalePercent = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_smoothing_enabled")) {
        config->dm1V2SmoothingEnabled = m12_parse_int(value, config->dm1V2SmoothingEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_dynamic_lighting_enabled")) {
        config->dm1V2DynamicLightingEnabled = m12_parse_int(value, config->dm1V2DynamicLightingEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_accessibility_touch_enabled")) {
        config->dm1V2AccessibilityTouchEnabled = m12_parse_int(value, config->dm1V2AccessibilityTouchEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_aspect_mode")) {
        config->dm1V2AspectMode = m12_parse_int(value, config->dm1V2AspectMode) == 1 ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_smooth_turn_pan_enabled")) {
        config->dm1V2SmoothTurnPanEnabled = m12_parse_int(value, config->dm1V2SmoothTurnPanEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_crt_scanlines_enabled")) {
        config->dm1V2CrtScanlinesEnabled = m12_parse_int(value, config->dm1V2CrtScanlinesEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_crt_scanline_strength")) {
        int val = m12_parse_int(value, config->dm1V2CrtScanlineStrength);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->dm1V2CrtScanlineStrength = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_palette_correction_enabled")) {
        config->dm1V2PaletteCorrectionEnabled = m12_parse_int(value, config->dm1V2PaletteCorrectionEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_palette_gamma")) {
        int val = m12_parse_int(value, config->dm1V2PaletteGamma);
        if (val < 80) val = 80;
        if (val > 260) val = 260;
        config->dm1V2PaletteGamma = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_palette_brightness")) {
        int val = m12_parse_int(value, config->dm1V2PaletteBrightness);
        if (val < -50) val = -50;
        if (val > 50) val = 50;
        config->dm1V2PaletteBrightness = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_palette_contrast")) {
        int val = m12_parse_int(value, config->dm1V2PaletteContrast);
        if (val < -50) val = -50;
        if (val > 50) val = 50;
        config->dm1V2PaletteContrast = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_dither_cleanup_enabled")) {
        config->dm1V2DitherCleanupEnabled = m12_parse_int(value, config->dm1V2DitherCleanupEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_sharpening_enabled")) {
        config->dm1V2SharpeningEnabled = m12_parse_int(value, config->dm1V2SharpeningEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_sharpening_strength")) {
        int val = m12_parse_int(value, config->dm1V2SharpeningStrength);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->dm1V2SharpeningStrength = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_phosphor_persistence_enabled")) {
        config->dm1V2PhosphorPersistenceEnabled = m12_parse_int(value, config->dm1V2PhosphorPersistenceEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_phosphor_decay")) {
        int val = m12_parse_int(value, config->dm1V2PhosphorDecay);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->dm1V2PhosphorDecay = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_color_preset")) {
        int val = m12_parse_int(value, config->dm1V2ColorPreset);
        if (val < 0) val = 0;
        if (val > 6) val = 6;
        config->dm1V2ColorPreset = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_pixel_grid_enabled")) {
        config->dm1V2PixelGridEnabled = m12_parse_int(value, config->dm1V2PixelGridEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_pixel_grid_intensity")) {
        int val = m12_parse_int(value, config->dm1V2PixelGridIntensity);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->dm1V2PixelGridIntensity = val;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_motion_blur_enabled")) {
        config->dm1V2MotionBlurEnabled = m12_parse_int(value, config->dm1V2MotionBlurEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "dm1_v2_motion_blur_strength")) {
        int val = m12_parse_int(value, config->dm1V2MotionBlurStrength);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->dm1V2MotionBlurStrength = val;
        return;
    }
    /* CSB V2.1/V2.2 settings */
    if (m12_string_equals(key, "csb_v2_scale_percent")) {
        int val = m12_parse_int(value, config->csbV2ScalePercent);
        if (val < 100) val = 100;
        if (val > 400) val = 400;
        config->csbV2ScalePercent = val;
        return;
    }
    if (m12_string_equals(key, "csb_v2_bilinear_enabled")) {
        config->csbV2BilinearEnabled = m12_parse_int(value, config->csbV2BilinearEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "csb_v2_crt_scanlines_enabled")) {
        config->csbV2CrtScanlinesEnabled = m12_parse_int(value, config->csbV2CrtScanlinesEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "csb_v2_crt_scanline_strength")) {
        int val = m12_parse_int(value, config->csbV2CrtScanlineStrength);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->csbV2CrtScanlineStrength = val;
        return;
    }
    if (m12_string_equals(key, "csb_v2_palette_correction_enabled")) {
        config->csbV2PaletteCorrectionEnabled = m12_parse_int(value, config->csbV2PaletteCorrectionEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "csb_v2_dither_cleanup_enabled")) {
        config->csbV2DitherCleanupEnabled = m12_parse_int(value, config->csbV2DitherCleanupEnabled) ? 1 : 0;
        return;
    }
    /* Theron V2.1/V2.2 settings */
    if (m12_string_equals(key, "theron_v2_scale_percent")) {
        int val = m12_parse_int(value, config->theronV2ScalePercent);
        if (val < 100) val = 100;
        if (val > 400) val = 400;
        config->theronV2ScalePercent = val;
        return;
    }
    if (m12_string_equals(key, "theron_v2_bilinear_enabled")) {
        config->theronV2BilinearEnabled = m12_parse_int(value, config->theronV2BilinearEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "theron_v2_crt_scanlines_enabled")) {
        config->theronV2CrtScanlinesEnabled = m12_parse_int(value, config->theronV2CrtScanlinesEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "theron_v2_crt_scanline_strength")) {
        int val = m12_parse_int(value, config->theronV2CrtScanlineStrength);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->theronV2CrtScanlineStrength = val;
        return;
    }
    if (m12_string_equals(key, "theron_v2_palette_correction_enabled")) {
        config->theronV2PaletteCorrectionEnabled = m12_parse_int(value, config->theronV2PaletteCorrectionEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "theron_v2_dither_cleanup_enabled")) {
        config->theronV2DitherCleanupEnabled = m12_parse_int(value, config->theronV2DitherCleanupEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "soundtrack_mode")) {
        int val = m12_parse_int(value, config->soundtrackMode);
        if (val < 0) val = 0;
        if (val > 2) val = 2;
        config->soundtrackMode = val;
        return;
    }
    if (m12_string_equals(key, "custom_music_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->customMusicPath, sizeof(config->customMusicPath), quoted);
        return;
    }
    if (m12_string_equals(key, "unicode_font_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->unicodeFontPath, sizeof(config->unicodeFontPath), quoted);
        return;
    }
    if (m12_string_equals(key, "ambient_enabled")) {
        config->ambientEnabled = m12_parse_int(value, config->ambientEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "ambient_volume")) {
        int val = m12_parse_int(value, config->ambientVolume);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        config->ambientVolume = val;
        return;
    }
    if (m12_string_equals(key, "ui_scale")) {
        int val = m12_parse_int(value, config->uiScale);
        if (val <= 100) val = 100;
        else if (val <= 150) val = 150;
        else val = 200;
        config->uiScale = val;
        return;
    }
    if (m12_string_equals(key, "unicode_font_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->unicodeFontPath, sizeof(config->unicodeFontPath), quoted);
        return;
    }
    if (m12_string_equals(key, "data_dir") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->dataDir, sizeof(config->dataDir), quoted);
        return;
    }
    if (m12_string_equals(key, "quick_resume_enabled")) {
        config->quickResumeEnabled = m12_parse_int(value, config->quickResumeEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "artpack_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->artpackPath, sizeof(config->artpackPath), quoted);
        return;
    }
    if (m12_string_equals(key, "retroachievements_enabled")) {
        config->retroAchievementsEnabled =
            m12_parse_int(value, config->retroAchievementsEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "retroachievements_hardcore")) {
        config->retroAchievementsHardcore =
            m12_parse_int(value, config->retroAchievementsHardcore) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "retroachievements_username") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->retroAchievementsUsername,
                        sizeof(config->retroAchievementsUsername),
                        quoted);
        return;
    }
    if (m12_string_equals(key, "retroachievements_token") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->retroAchievementsToken,
                        sizeof(config->retroAchievementsToken),
                        quoted);
        return;
    }
    if (m12_string_equals(key, "retroachievements_endpoint") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->retroAchievementsEndpoint,
                        sizeof(config->retroAchievementsEndpoint),
                        quoted);
        return;
    }
    if (m12_string_equals(key, "session_timer_index")) {
        int val = m12_parse_int(value, config->sessionTimerIndex);
        if (val < 0) val = 0;
        if (val > 4) val = 4;
        config->sessionTimerIndex = val;
        return;
    }
    if (m12_string_equals(key, "custom_dungeon_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->customDungeonPath, sizeof(config->customDungeonPath), quoted);
        return;
    }
    if (m12_string_equals(key, "screenshot_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->screenshotPath, sizeof(config->screenshotPath), quoted);
        return;
    }
    if (m12_string_equals(key, "streamer_mode")) {
        config->streamerMode = m12_parse_int(value, config->streamerMode) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "cloud_sync_enabled")) {
        config->cloudSyncEnabled = m12_parse_int(value, config->cloudSyncEnabled) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "cloud_sync_policy")) {
        config->cloudSyncPolicy = m12_parse_int(value, config->cloudSyncPolicy);
        return;
    }
    if (m12_string_equals(key, "cloud_sync_dir") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->cloudSyncDir, sizeof(config->cloudSyncDir), quoted);
        return;
    }
    if (m12_string_equals(key, "v22_modern_assets_installed")) {
        config->v22_modern_assets_installed = m12_parse_int(value, 0) ? 1 : 0;
        return;
    }
    if (m12_string_equals(key, "artpack_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->artpackPath, sizeof(config->artpackPath), quoted);
        return;
    }
    if (m12_string_equals(key, "last_save_path") &&
        m12_read_quoted_value(quoted, sizeof(quoted), value)) {
        m12_copy_string(config->lastSavePath, sizeof(config->lastSavePath), quoted);
    }
}

static int m12_config_data_dir_is_placeholder(const char* path) {
    const char* cursor;
    int sawDot = 0;
    if (!path || path[0] == '\0') {
        return 1;
    }
    /* SDL's native macOS folder chooser has returned several spellings of
     * the current-directory display token.  None identify a durable game
     * data location, so treat a path made exclusively of '.' components as
     * an invalid persisted value.  Do not reject '..' or '../Games'. */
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

/* Configuration is a durable user preference, unlike the command-line data
 * resolver.  Never let FIRESTAFF_DATA="." turn into a persisted directory:
 * use the normal per-user originals root when the candidate is only a native
 * dialog/current-directory token. */
static int m12_config_resolve_persisted_data_dir(char* out, size_t outSize) {
    const char* envData;
    if (!out || outSize == 0U) {
        return 0;
    }
    envData = getenv("FIRESTAFF_DATA");
    if (envData && envData[0] != '\0' &&
        !m12_config_data_dir_is_placeholder(envData)) {
        m12_copy_string(out, outSize, envData);
        return 1;
    }
    return FSP_GetDefaultOriginalsDir(out, outSize);
}

int M12_Config_Save(const M12_Config* config) {
    char parentDir[M12_CONFIG_PATH_CAPACITY];
    char tmpPath[M12_CONFIG_PATH_CAPACITY + 16];
    char persistedDataDir[M12_CONFIG_DATA_DIR_CAPACITY];
    FILE* fp;
    if (!config || config->path[0] == '\0') {
        return 0;
    }
    /* The native folder picker has, on macOS, reported "." for a selected
     * directory. Config writes are the final persistence boundary: never
     * serialize that placeholder, even when it entered outside the dialog. */
    if (m12_config_data_dir_is_placeholder(config->dataDir)) {
        if (!m12_config_resolve_persisted_data_dir(persistedDataDir,
                                                   sizeof(persistedDataDir))) {
            return 0;
        }
    } else {
        snprintf(persistedDataDir, sizeof(persistedDataDir), "%s",
                 config->dataDir);
    }
    if (FSP_ParentDir(parentDir, sizeof(parentDir), config->path)) {
        if (!FSP_CreateDirectoryRecursive(parentDir)) {
            return 0;
        }
    }
    snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", config->path);
    fp = fopen(tmpPath, "wb");
    if (!fp) {
        return 0;
    }
    fprintf(fp, "# Firestaff startup menu config\n");
    fprintf(fp, "language_index = %d\n", config->languageIndex);
    fprintf(fp, "language_explicit = %d\n", config->languageExplicit ? 1 : 0);
    fprintf(fp, "csb_amiga35_language_index = %d\n", config->csbAmiga35LanguageIndex);
    fprintf(fp, "presentation_mode_index = %d\n", config->graphicsIndex);
    fprintf(fp, "graphics_index = %d\n", config->graphicsIndex);
    fputs("presentation_mode = ", fp);
    m12_escape_and_write(fp, m12_presentation_mode_id(config->graphicsIndex));
    fputc('\n', fp);
    fprintf(fp, "renderer_backend_index = %d\n", config->rendererBackendIndex);
    fprintf(fp, "window_mode_index = %d\n", config->windowModeIndex);
    fprintf(fp, "scale_mode_index = %d\n", config->scaleModeIndex);
    fprintf(fp, "display_aspect_mode = %d\n", config->displayAspectMode);
    fprintf(fp, "integer_scaling = %d\n", config->integerScaling ? 1 : 0);
    fprintf(fp, "layout_migration_version = %d\n", config->layoutMigrationVersion);
    fprintf(fp, "scaling_filter_index = %d\n", config->scalingFilterIndex);
    fprintf(fp, "vsync_index = %d\n", config->vsyncIndex);
    fprintf(fp, "show_fps_overlay = %d\n", config->showFpsOverlay ? 1 : 0);
    fprintf(fp, "wasd_movement_enabled = %d\n", config->wasdMovementEnabled ? 1 : 0);
    fprintf(fp, "input_mode_index = %d\n", config->inputModeIndex);
    fprintf(fp, "touch_controls_index = %d\n", config->touchControlsIndex);
    fprintf(fp, "movement_mode_index = %d\n", config->movementModeIndex);
    fprintf(fp, "viewport_style_index = %d\n", config->viewportStyleIndex);
    fprintf(fp, "debug_overlay_index = %d\n", config->debugOverlayIndex);
    fprintf(fp, "developer_gates_index = %d\n", config->developerGatesIndex);
    fprintf(fp, "window_width = %d\n", config->windowWidth);
    fprintf(fp, "window_height = %d\n", config->windowHeight);
    fprintf(fp, "audio_master_volume = %d\n", config->audioMasterVolume);
    fprintf(fp, "audio_music_volume = %d\n", config->audioMusicVolume);
    fprintf(fp, "audio_sfx_volume = %d\n", config->audioSfxVolume);
    fprintf(fp, "audio_muted = %d\n", config->audioMuted ? 1 : 0);
    fprintf(fp, "display_brightness = %d\n", config->displayBrightness);
    fputs("audio_device_name = ", fp);
    m12_escape_and_write(fp, config->audioDeviceName);
    fputc('\n', fp);
    fprintf(fp, "game_speed_multiplier = %d\n", config->gameSpeedMultiplier);
    fprintf(fp, "minimap_enabled = %d\n", config->minimapEnabled ? 1 : 0);
    fprintf(fp, "minimap_size = %d\n", config->minimapSize);
    fprintf(fp, "minimap_corner = %d\n", config->minimapCorner);
    fprintf(fp, "auto_map_enabled = %d\n", config->autoMapEnabled ? 1 : 0);
    fprintf(fp, "combat_log_enabled = %d\n", config->combatLogEnabled ? 1 : 0);
    fprintf(fp, "combat_log_max_lines = %d\n", config->combatLogMaxLines);
    {
        int gi;
        for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
            fprintf(fp, "game_%d_use_patch = %d\n", gi, config->gameUsePatch[gi]);
            fprintf(fp, "game_%d_architecture_index = %d\n", gi, config->gameArchitectureIndex[gi]);
            fprintf(fp, "game_%d_version_index = %d\n", gi, config->gameVersionIndex[gi]);
            fprintf(fp, "game_%d_version_id = ", gi);
            m12_escape_and_write(fp, config->gameVersionId[gi]);
            fputc('\n', fp);
            fprintf(fp, "game_%d_language_index = %d\n", gi, config->gameLanguageIndex[gi]);
            fprintf(fp, "game_%d_cheats_enabled = %d\n", gi, config->gameCheatsEnabled[gi]);
            fprintf(fp, "game_%d_god_mode = %d\n", gi, config->gameGodMode[gi]);
            fprintf(fp, "game_%d_infinite_mana = %d\n", gi, config->gameInfiniteMana[gi]);
            fprintf(fp, "game_%d_infinite_stamina = %d\n", gi, config->gameInfiniteStamina[gi]);
            fprintf(fp, "game_%d_speed = %d\n", gi, config->gameSpeed[gi]);
            fprintf(fp, "game_%d_aspect_ratio = %d\n", gi, config->gameAspectRatio[gi]);
            fprintf(fp, "game_%d_resolution = %d\n", gi, config->gameResolution[gi]);
        }
    }
    fprintf(fp, "font_scale = %d\n", config->fontScale);
    fprintf(fp, "high_contrast = %d\n", config->highContrast ? 1 : 0);
    fprintf(fp, "colorblind_mode = %d\n", config->colorblindMode);
    fprintf(fp, "auto_pause = %d\n", config->autoPause ? 1 : 0);
    fprintf(fp, "control_scheme = %d\n", config->controlSchemeIndex);
    fprintf(fp, "theme_index = %d\n", config->themeIndex);
    fprintf(fp, "bg_animation_preset = %d\n", config->bgAnimationPreset);
    fprintf(fp, "dm1_v2_scale_percent = %d\n", config->dm1V2ScalePercent);
    fprintf(fp, "dm1_v2_smoothing_enabled = %d\n", config->dm1V2SmoothingEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_dynamic_lighting_enabled = %d\n", config->dm1V2DynamicLightingEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_accessibility_touch_enabled = %d\n", config->dm1V2AccessibilityTouchEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_aspect_mode = %d\n", config->dm1V2AspectMode == 1 ? 1 : 0);
    fprintf(fp, "dm1_v2_smooth_turn_pan_enabled = %d\n", config->dm1V2SmoothTurnPanEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_crt_scanlines_enabled = %d\n", config->dm1V2CrtScanlinesEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_crt_scanline_strength = %d\n", config->dm1V2CrtScanlineStrength);
    fprintf(fp, "dm1_v2_palette_correction_enabled = %d\n", config->dm1V2PaletteCorrectionEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_palette_gamma = %d\n", config->dm1V2PaletteGamma);
    fprintf(fp, "dm1_v2_palette_brightness = %d\n", config->dm1V2PaletteBrightness);
    fprintf(fp, "dm1_v2_palette_contrast = %d\n", config->dm1V2PaletteContrast);
    fprintf(fp, "dm1_v2_dither_cleanup_enabled = %d\n", config->dm1V2DitherCleanupEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_sharpening_enabled = %d\n", config->dm1V2SharpeningEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_sharpening_strength = %d\n", config->dm1V2SharpeningStrength);
    fprintf(fp, "dm1_v2_phosphor_persistence_enabled = %d\n", config->dm1V2PhosphorPersistenceEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_phosphor_decay = %d\n", config->dm1V2PhosphorDecay);
    fprintf(fp, "dm1_v2_color_preset = %d\n", config->dm1V2ColorPreset);
    fprintf(fp, "dm1_v2_pixel_grid_enabled = %d\n", config->dm1V2PixelGridEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_pixel_grid_intensity = %d\n", config->dm1V2PixelGridIntensity);
    fprintf(fp, "dm1_v2_motion_blur_enabled = %d\n", config->dm1V2MotionBlurEnabled ? 1 : 0);
    fprintf(fp, "dm1_v2_motion_blur_strength = %d\n", config->dm1V2MotionBlurStrength);
    fprintf(fp, "csb_v2_scale_percent = %d\n", config->csbV2ScalePercent);
    fprintf(fp, "csb_v2_bilinear_enabled = %d\n", config->csbV2BilinearEnabled ? 1 : 0);
    fprintf(fp, "csb_v2_crt_scanlines_enabled = %d\n", config->csbV2CrtScanlinesEnabled ? 1 : 0);
    fprintf(fp, "csb_v2_crt_scanline_strength = %d\n", config->csbV2CrtScanlineStrength);
    fprintf(fp, "csb_v2_palette_correction_enabled = %d\n", config->csbV2PaletteCorrectionEnabled ? 1 : 0);
    fprintf(fp, "csb_v2_dither_cleanup_enabled = %d\n", config->csbV2DitherCleanupEnabled ? 1 : 0);
    fprintf(fp, "theron_v2_scale_percent = %d\n", config->theronV2ScalePercent);
    fprintf(fp, "theron_v2_bilinear_enabled = %d\n", config->theronV2BilinearEnabled ? 1 : 0);
    fprintf(fp, "theron_v2_crt_scanlines_enabled = %d\n", config->theronV2CrtScanlinesEnabled ? 1 : 0);
    fprintf(fp, "theron_v2_crt_scanline_strength = %d\n", config->theronV2CrtScanlineStrength);
    fprintf(fp, "theron_v2_palette_correction_enabled = %d\n", config->theronV2PaletteCorrectionEnabled ? 1 : 0);
    fprintf(fp, "theron_v2_dither_cleanup_enabled = %d\n", config->theronV2DitherCleanupEnabled ? 1 : 0);
    fprintf(fp, "soundtrack_mode = %d\n", config->soundtrackMode);
    fputs("custom_music_path = ", fp);
    m12_escape_and_write(fp, config->customMusicPath);
    fputc('\n', fp);
    fputs("unicode_font_path = ", fp);
    m12_escape_and_write(fp, config->unicodeFontPath);
    fputc('\n', fp);
    fprintf(fp, "ambient_enabled = %d\n", config->ambientEnabled ? 1 : 0);
    fprintf(fp, "ambient_volume = %d\n", config->ambientVolume);
    fprintf(fp, "ui_scale = %d\n", config->uiScale);
    fputs("unicode_font_path = ", fp); m12_escape_and_write(fp, config->unicodeFontPath); fputc('\n', fp);
    fprintf(fp, "quick_resume_enabled = %d\n", config->quickResumeEnabled ? 1 : 0);
    fputs("artpack_path = ", fp);
    m12_escape_and_write(fp, config->artpackPath);
    fputc('\n', fp);
    fprintf(fp, "retroachievements_enabled = %d\n", config->retroAchievementsEnabled ? 1 : 0);
    fprintf(fp, "retroachievements_hardcore = %d\n", config->retroAchievementsHardcore ? 1 : 0);
    fputs("retroachievements_username = ", fp);
    m12_escape_and_write(fp, config->retroAchievementsUsername);
    fputc('\n', fp);
    fputs("retroachievements_token = ", fp);
    m12_escape_and_write(fp, config->retroAchievementsToken);
    fputc('\n', fp);
    fputs("retroachievements_endpoint = ", fp);
    m12_escape_and_write(fp, config->retroAchievementsEndpoint);
    fputc('\n', fp);
    fprintf(fp, "session_timer_index = %d\n", config->sessionTimerIndex);
    fputs("custom_dungeon_path = ", fp); m12_escape_and_write(fp, config->customDungeonPath); fputc('\n', fp);
    fputs("screenshot_path = ", fp); m12_escape_and_write(fp, config->screenshotPath); fputc('\n', fp);
    fprintf(fp, "streamer_mode = %d\n", config->streamerMode ? 1 : 0);
    fprintf(fp, "cloud_sync_enabled = %d\n", config->cloudSyncEnabled ? 1 : 0);
    fprintf(fp, "cloud_sync_policy = %d\n", config->cloudSyncPolicy);
    fprintf(fp, "cloud_sync_dir = "); m12_escape_and_write(fp, config->cloudSyncDir); fputc('\n', fp);
    fprintf(fp, "v22_modern_assets_installed = %d\n", config->v22_modern_assets_installed ? 1 : 0);
    fputs("artpack_path = ", fp); m12_escape_and_write(fp, config->artpackPath); fputc('\n', fp);
    fputs("data_dir = ", fp);
    m12_escape_and_write(fp, persistedDataDir);
    fputc('\n', fp);
    fputs("last_save_path = ", fp);
    m12_escape_and_write(fp, config->lastSavePath);
    fputc('\n', fp);
    if (fclose(fp) != 0) {
        remove(tmpPath);
        return 0;
    }
    if (!FSP_ReplaceFile(tmpPath, config->path)) {
        remove(tmpPath);
        return 0;
    }
    return 1;
}

static int m12_apply_layout_migrations(M12_Config* config) {
    int changed = 0;
    if (!config) {
        return 0;
    }
    if (config->layoutMigrationVersion < 1) {
        if (config->scaleModeIndex >= M12_CONFIG_SCALE_1X &&
            config->scaleModeIndex <= M12_CONFIG_SCALE_4X) {
            config->scaleModeIndex = M12_CONFIG_SCALE_FIT;
            config->displayAspectMode = M12_CONFIG_DISPLAY_ASPECT_CONTENT;
            config->integerScaling = 0;
            changed = 1;
        }
        config->layoutMigrationVersion = 1;
        changed = 1;
    }
    /* Firestaff now presents every game through the common M11 framebuffer.
     * Older installs can retain an explicit native 1x--4x value forever,
     * which makes DM1/CSB/DM2/Theron/Nexus occupy only a small part of a
     * modern or Retina window.  Upgrade those legacy display preferences to
     * FIT once; users still retain aspect, filter, and fullscreen choices. */
    if (config->layoutMigrationVersion < 2) {
        if (config->scaleModeIndex >= M12_CONFIG_SCALE_1X &&
            config->scaleModeIndex <= M12_CONFIG_SCALE_4X) {
            config->scaleModeIndex = M12_CONFIG_SCALE_FIT;
            changed = 1;
        }
        config->layoutMigrationVersion = 2;
        changed = 1;
    }
    if (config->layoutMigrationVersion < M12_LAYOUT_MIGRATION_VERSION_CURRENT) {
        config->layoutMigrationVersion = M12_LAYOUT_MIGRATION_VERSION_CURRENT;
        changed = 1;
    }
    return changed;
}

int M12_Config_Load(M12_Config* config, const char* dataDirOverride) {
    FILE* fp;
    char line[1024];
    const char* envDataDir = NULL;
    int hadExistingFile;
    int shouldSave = 0;
    if (!config) {
        return 0;
    }
    M12_Config_SetDefaults(config);
    if (dataDirOverride && dataDirOverride[0] != '\0') {
        m12_copy_string(config->dataDir, sizeof(config->dataDir), dataDirOverride);
    }
    fp = fopen(config->path, "rb");
    if (!fp) {
        /* M12_Config_Save protects the file from a native-dialog "."
         * token, but it cannot modify this caller-owned structure.  Repair
         * the in-memory value as well, otherwise the first launcher session
         * can still display "." until it is restarted. */
        if (m12_config_data_dir_is_placeholder(config->dataDir)) {
            (void)m12_config_resolve_persisted_data_dir(config->dataDir,
                                                         sizeof(config->dataDir));
        }
        M12_Config_Save(config);
        return 0;
    }
    hadExistingFile = 1;
    config->layoutMigrationVersion = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        m12_parse_line(config, line);
    }
    fclose(fp);
    if (m12_apply_layout_migrations(config)) {
        shouldSave = 1;
    }
    if (!config->languageExplicit) {
        int autoLanguage = M12_Config_GetAutoLanguageIndex();
        if (config->languageIndex != autoLanguage) {
            config->languageIndex = autoLanguage;
            shouldSave = 1;
        }
    }
    if (dataDirOverride && dataDirOverride[0] != '\0') {
        m12_copy_string(config->dataDir, sizeof(config->dataDir), dataDirOverride);
        shouldSave = 1;
    } else {
        envDataDir = getenv("FIRESTAFF_DATA");
        if (envDataDir && envDataDir[0] != '\0' &&
            !m12_config_data_dir_is_placeholder(envDataDir) &&
            strcmp(config->dataDir, envDataDir) != 0) {
            m12_copy_string(config->dataDir, sizeof(config->dataDir), envDataDir);
            shouldSave = 1;
        }
    }
    /* Older launcher builds could persist the native-dialog relative token
     * ".". It is not a durable game-data selection, so repair it only when
     * no explicit command-line or environment override owns the path. */
    if ((!dataDirOverride || dataDirOverride[0] == '\0') &&
        (!envDataDir || envDataDir[0] == '\0' ||
         m12_config_data_dir_is_placeholder(envDataDir)) &&
        m12_config_data_dir_is_placeholder(config->dataDir)) {
        m12_config_resolve_persisted_data_dir(config->dataDir,
                                              sizeof(config->dataDir));
        shouldSave = 1;
    }
    if (shouldSave) {
        M12_Config_Save(config);
    }
    return hadExistingFile;
}

const char* M12_Config_GetPath(const M12_Config* config) {
    if (!config || config->path[0] == '\0') {
        return "startup-menu.toml";
    }
    return config->path;
}

/* The save this session wrote or loaded last. */
static char s_m12_session_save_path[M12_CONFIG_LAST_SAVE_PATH_CAPACITY];

const char* M12_Config_GetSessionSavePath(void) {
    return s_m12_session_save_path;
}

void M12_Config_SetLastSavePath(const char* path) {
    M12_Config config;
    m12_copy_string(s_m12_session_save_path, sizeof(s_m12_session_save_path),
                    path ? path : "");
    M12_Config_Load(&config, NULL);
    m12_copy_string(config.lastSavePath, sizeof(config.lastSavePath),
                    path ? path : "");
    M12_Config_Save(&config);
}

/* ── JSON export path helper ─────────────────────────────────────────── */
static void m12_default_export_path(char* out, size_t outSize) {
    char configDir[FSP_PATH_MAX];
    if (FSP_GetUserConfigDir(configDir, sizeof(configDir))) {
        if (FSP_JoinPath(out, outSize, configDir, "firestaff-settings-export.json")) {
            return;
        }
    }
    m12_copy_string(out, outSize, "firestaff-settings-export.json");
}

static void m12_default_save_export_path(char* out, size_t outSize) {
    char configDir[FSP_PATH_MAX];
    if (FSP_GetUserConfigDir(configDir, sizeof(configDir))) {
        if (FSP_JoinPath(out, outSize, configDir, "firestaff-save-export-manifest.json")) {
            return;
        }
    }
    m12_copy_string(out, outSize, "firestaff-save-export-manifest.json");
}

/* ── JSON string serialization helpers ───────────────────────────────── */
static void m12_json_write_string(FILE* fp, const char* value) {
    const char* p;
    fputc('"', fp);
    for (p = value ? value : ""; *p != '\0'; ++p) {
        switch (*p) {
            case '\\': fputs("\\\\", fp); break;
            case '"':  fputs("\\\"", fp); break;
            case '\n': fputs("\\n", fp);  break;
            case '\r': fputs("\\r", fp);  break;
            case '\t': fputs("\\t", fp);  break;
            default:   fputc(*p, fp);       break;
        }
    }
    fputc('"', fp);
}

/* ── M12_Config_ExportJSON ─────────────────────────────────────────────
 * Serializes the full M12_Config to a JSON file at exportPath.
 * Returns 1 on success, 0 on failure.
 * If exportPath is NULL, uses the default path in the user config dir.
 * ───────────────────────────────────────────────────────────────────── */
int M12_Config_ExportJSON(const M12_Config* config, const char* exportPath) {
    char pathBuf[FSP_PATH_MAX];
    char tmpPathBuf[FSP_PATH_MAX + 16];
    const char* path;
    FILE* fp;
    int gi;

    if (!config) {
        return 0;
    }

    if (!exportPath || exportPath[0] == '\0') {
        m12_default_export_path(pathBuf, sizeof(pathBuf));
        path = pathBuf;
    } else {
        path = exportPath;
    }

    /* Ensure parent directory exists */
    {
        char parentDir[FSP_PATH_MAX];
        if (FSP_ParentDir(parentDir, sizeof(parentDir), path)) {
            FSP_CreateDirectoryRecursive(parentDir);
        }
    }

    snprintf(tmpPathBuf, sizeof(tmpPathBuf), "%s.tmp", path);
    fp = fopen(tmpPathBuf, "wb");
    if (!fp) {
        return 0;
    }

    fprintf(fp, "{\n");
    fprintf(fp, "  \"version\": \"1.0\",\n");
    fprintf(fp, "  \"type\": \"firestaff-launcher-settings\",\n");

    /* ── Global settings ── */
    fprintf(fp, "  \"language_index\": %d,\n", config->languageIndex);
    fprintf(fp, "  \"language_explicit\": %d,\n", config->languageExplicit ? 1 : 0);
    fprintf(fp, "  \"csb_amiga35_language_index\": %d,\n", config->csbAmiga35LanguageIndex);
    fprintf(fp, "  \"graphics_index\": %d,\n", config->graphicsIndex);
    fprintf(fp, "  \"renderer_backend_index\": %d,\n", config->rendererBackendIndex);
    fprintf(fp, "  \"window_mode_index\": %d,\n", config->windowModeIndex);
    fprintf(fp, "  \"scale_mode_index\": %d,\n", config->scaleModeIndex);
    fprintf(fp, "  \"display_aspect_mode\": %d,\n", config->displayAspectMode);
    fprintf(fp, "  \"integer_scaling\": %d,\n", config->integerScaling ? 1 : 0);
    fprintf(fp, "  \"scaling_filter_index\": %d,\n", config->scalingFilterIndex);
    fprintf(fp, "  \"vsync_index\": %d,\n", config->vsyncIndex);
    fprintf(fp, "  \"wasd_movement_enabled\": %d,\n", config->wasdMovementEnabled ? 1 : 0);
    fprintf(fp, "  \"input_mode_index\": %d,\n", config->inputModeIndex);
    fprintf(fp, "  \"touch_controls_index\": %d,\n", config->touchControlsIndex);
    fprintf(fp, "  \"movement_mode_index\": %d,\n", config->movementModeIndex);
    fprintf(fp, "  \"viewport_style_index\": %d,\n", config->viewportStyleIndex);
    fprintf(fp, "  \"debug_overlay_index\": %d,\n", config->debugOverlayIndex);
    fprintf(fp, "  \"developer_gates_index\": %d,\n", config->developerGatesIndex);
    fprintf(fp, "  \"window_width\": %d,\n", config->windowWidth);
    fprintf(fp, "  \"window_height\": %d,\n", config->windowHeight);
    fprintf(fp, "  \"audio_master_volume\": %d,\n", config->audioMasterVolume);
    fprintf(fp, "  \"audio_music_volume\": %d,\n", config->audioMusicVolume);
    fprintf(fp, "  \"audio_sfx_volume\": %d,\n", config->audioSfxVolume);
    fprintf(fp, "  \"audio_muted\": %d,\n", config->audioMuted ? 1 : 0);
    fprintf(fp, "  \"display_brightness\": %d,\n", config->displayBrightness);
    fputs("  \"audio_device_name\": ", fp);
    m12_json_write_string(fp, config->audioDeviceName);
    fputs(",\n", fp);
    fprintf(fp, "  \"font_scale\": %d,\n", config->fontScale);
    fprintf(fp, "  \"high_contrast\": %d,\n", config->highContrast ? 1 : 0);
    fprintf(fp, "  \"colorblind_mode\": %d,\n", config->colorblindMode);
    fprintf(fp, "  \"auto_pause\": %d,\n", config->autoPause ? 1 : 0);
    fprintf(fp, "  \"control_scheme\": %d,\n", config->controlSchemeIndex);
    fprintf(fp, "  \"theme_index\": %d,\n", config->themeIndex);
    fprintf(fp, "  \"bg_animation_preset\": %d,\n", config->bgAnimationPreset);
    fprintf(fp, "  \"dm1_v2_scale_percent\": %d,\n", config->dm1V2ScalePercent);
    fprintf(fp, "  \"dm1_v2_smoothing_enabled\": %d,\n", config->dm1V2SmoothingEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_dynamic_lighting_enabled\": %d,\n", config->dm1V2DynamicLightingEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_accessibility_touch_enabled\": %d,\n", config->dm1V2AccessibilityTouchEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_aspect_mode\": %d,\n", config->dm1V2AspectMode ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_smooth_turn_pan_enabled\": %d,\n", config->dm1V2SmoothTurnPanEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_crt_scanlines_enabled\": %d,\n", config->dm1V2CrtScanlinesEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_crt_scanline_strength\": %d,\n", config->dm1V2CrtScanlineStrength);
    fprintf(fp, "  \"dm1_v2_palette_correction_enabled\": %d,\n", config->dm1V2PaletteCorrectionEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_palette_gamma\": %d,\n", config->dm1V2PaletteGamma);
    fprintf(fp, "  \"dm1_v2_palette_brightness\": %d,\n", config->dm1V2PaletteBrightness);
    fprintf(fp, "  \"dm1_v2_palette_contrast\": %d,\n", config->dm1V2PaletteContrast);
    fprintf(fp, "  \"dm1_v2_dither_cleanup_enabled\": %d,\n", config->dm1V2DitherCleanupEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_sharpening_enabled\": %d,\n", config->dm1V2SharpeningEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_sharpening_strength\": %d,\n", config->dm1V2SharpeningStrength);
    fprintf(fp, "  \"dm1_v2_phosphor_persistence_enabled\": %d,\n", config->dm1V2PhosphorPersistenceEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_phosphor_decay\": %d,\n", config->dm1V2PhosphorDecay);
    fprintf(fp, "  \"dm1_v2_color_preset\": %d,\n", config->dm1V2ColorPreset);
    fprintf(fp, "  \"dm1_v2_pixel_grid_enabled\": %d,\n", config->dm1V2PixelGridEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_pixel_grid_intensity\": %d,\n", config->dm1V2PixelGridIntensity);
    fprintf(fp, "  \"dm1_v2_motion_blur_enabled\": %d,\n", config->dm1V2MotionBlurEnabled ? 1 : 0);
    fprintf(fp, "  \"dm1_v2_motion_blur_strength\": %d,\n", config->dm1V2MotionBlurStrength);
    fprintf(fp, "  \"csb_v2_scale_percent\": %d,\n", config->csbV2ScalePercent);
    fprintf(fp, "  \"csb_v2_bilinear_enabled\": %d,\n", config->csbV2BilinearEnabled ? 1 : 0);
    fprintf(fp, "  \"csb_v2_crt_scanlines_enabled\": %d,\n", config->csbV2CrtScanlinesEnabled ? 1 : 0);
    fprintf(fp, "  \"csb_v2_crt_scanline_strength\": %d,\n", config->csbV2CrtScanlineStrength);
    fprintf(fp, "  \"csb_v2_palette_correction_enabled\": %d,\n", config->csbV2PaletteCorrectionEnabled ? 1 : 0);
    fprintf(fp, "  \"csb_v2_dither_cleanup_enabled\": %d,\n", config->csbV2DitherCleanupEnabled ? 1 : 0);
    fprintf(fp, "  \"theron_v2_scale_percent\": %d,\n", config->theronV2ScalePercent);
    fprintf(fp, "  \"theron_v2_bilinear_enabled\": %d,\n", config->theronV2BilinearEnabled ? 1 : 0);
    fprintf(fp, "  \"theron_v2_crt_scanlines_enabled\": %d,\n", config->theronV2CrtScanlinesEnabled ? 1 : 0);
    fprintf(fp, "  \"theron_v2_crt_scanline_strength\": %d,\n", config->theronV2CrtScanlineStrength);
    fprintf(fp, "  \"theron_v2_palette_correction_enabled\": %d,\n", config->theronV2PaletteCorrectionEnabled ? 1 : 0);
    fprintf(fp, "  \"theron_v2_dither_cleanup_enabled\": %d,\n", config->theronV2DitherCleanupEnabled ? 1 : 0);
    fprintf(fp, "  \"game_speed_multiplier\": %d,\n", config->gameSpeedMultiplier);
    fprintf(fp, "  \"minimap_enabled\": %d,\n", config->minimapEnabled ? 1 : 0);
    fprintf(fp, "  \"minimap_size\": %d,\n", config->minimapSize);
    fprintf(fp, "  \"minimap_corner\": %d,\n", config->minimapCorner);
    fprintf(fp, "  \"auto_map_enabled\": %d,\n", config->autoMapEnabled ? 1 : 0);
    fprintf(fp, "  \"combat_log_enabled\": %d,\n", config->combatLogEnabled ? 1 : 0);
    fprintf(fp, "  \"combat_log_max_lines\": %d,\n", config->combatLogMaxLines);
    fprintf(fp, "  \"soundtrack_mode\": %d,\n", config->soundtrackMode);
    fprintf(fp, "  \"ambient_enabled\": %d,\n", config->ambientEnabled ? 1 : 0);
    fprintf(fp, "  \"ambient_volume\": %d,\n", config->ambientVolume);
    fprintf(fp, "  \"ui_scale\": %d,\n", config->uiScale);
    fprintf(fp, "  \"unicode_font_path\": ");
    m12_json_write_string(fp, config->unicodeFontPath);
    fprintf(fp, ",\n");
    fprintf(fp, "  \"quick_resume_enabled\": %d,\n", config->quickResumeEnabled ? 1 : 0);
    fprintf(fp, "  \"unicode_font_path\": ");
    m12_json_write_string(fp, config->unicodeFontPath);
    fprintf(fp, ",\n");
    fprintf(fp, "  \"artpack_path\": ");
    m12_json_write_string(fp, config->artpackPath);
    fprintf(fp, ",\n");
    fprintf(fp, "  \"retroachievements_enabled\": %d,\n", config->retroAchievementsEnabled ? 1 : 0);
    fprintf(fp, "  \"retroachievements_hardcore\": %d,\n", config->retroAchievementsHardcore ? 1 : 0);
    fprintf(fp, "  \"retroachievements_username\": ");
    m12_json_write_string(fp, config->retroAchievementsUsername);
    fprintf(fp, ",\n");
    fprintf(fp, "  \"retroachievements_token\": ");
    m12_json_write_string(fp, config->retroAchievementsToken);
    fprintf(fp, ",\n");
    fprintf(fp, "  \"retroachievements_endpoint\": ");
    m12_json_write_string(fp, config->retroAchievementsEndpoint);
    fprintf(fp, ",\n");
    fprintf(fp, "  \"session_timer_index\": %d,\n", config->sessionTimerIndex);
    fprintf(fp, "  \"streamer_mode\": %d,\n", config->streamerMode ? 1 : 0);
    fprintf(fp, "  \"cloud_sync_enabled\": %d,\n", config->cloudSyncEnabled ? 1 : 0);
    fprintf(fp, "  \"cloud_sync_policy\": %d,\n", config->cloudSyncPolicy);
    fprintf(fp, "  \"cloud_sync_dir\": "); m12_json_write_string(fp, config->cloudSyncDir); fprintf(fp, ","); fputc('\n', fp);
    fprintf(fp, "  \"artpack_path\": ");
    m12_json_write_string(fp, config->artpackPath);
    fprintf(fp, ",\n");
    fprintf(fp, "  \"custom_music_path\": ");
    m12_json_write_string(fp, config->customMusicPath);
    fprintf(fp, ",\n  \"custom_dungeon_path\": ");
    m12_json_write_string(fp, config->customDungeonPath);
    fprintf(fp, ",\n  \"screenshot_path\": ");
    m12_json_write_string(fp, config->screenshotPath);
    fprintf(fp, ",\n  \"data_dir\": ");
    m12_json_write_string(fp, config->dataDir);
    fprintf(fp, ",\n  \"last_save_path\": ");
    m12_json_write_string(fp, config->lastSavePath);
    fprintf(fp, "\n,\n");

    /* ── Per-game settings ── */
    fprintf(fp, "  \"game_options\": [\n");
    for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
        fprintf(fp, "    {\n");
        fprintf(fp, "      \"use_patch\": %d,\n", config->gameUsePatch[gi]);
        fprintf(fp, "      \"architecture_index\": %d,\n", config->gameArchitectureIndex[gi]);
        fprintf(fp, "      \"version_index\": %d,\n", config->gameVersionIndex[gi]);
        fprintf(fp, "      \"version_id\": ");
        m12_json_write_string(fp, config->gameVersionId[gi]);
        fprintf(fp, ",\n");
        fprintf(fp, "      \"language_index\": %d,\n", config->gameLanguageIndex[gi]);
        fprintf(fp, "      \"cheats_enabled\": %d,\n", config->gameCheatsEnabled[gi]);
        fprintf(fp, "      \"god_mode\": %d,\n", config->gameGodMode[gi]);
        fprintf(fp, "      \"infinite_mana\": %d,\n", config->gameInfiniteMana[gi]);
        fprintf(fp, "      \"infinite_stamina\": %d,\n", config->gameInfiniteStamina[gi]);
        fprintf(fp, "      \"speed\": %d,\n", config->gameSpeed[gi]);
        fprintf(fp, "      \"aspect_ratio\": %d,\n", config->gameAspectRatio[gi]);
        fprintf(fp, "      \"resolution\": %d\n", config->gameResolution[gi]);
        fprintf(fp, "    }%s\n", (gi < M12_CONFIG_GAME_COUNT - 1) ? "," : "");
    }
    fprintf(fp, "  ]\n");

    fprintf(fp, "}\n");

    if (fclose(fp) != 0) {
        remove(tmpPathBuf);
        return 0;
    }
    if (!FSP_ReplaceFile(tmpPathBuf, path)) {
        remove(tmpPathBuf);
        return 0;
    }
    return 1;
}

/* ── JSON import helpers ─────────────────────────────────────────────── */

static int m12_json_next_token(FILE* fp, char* tokenBuf, size_t tokenBufSize) {
    int c;
    size_t pos = 0;
    /* Skip whitespace */
    do {
        c = fgetc(fp);
        if (c == EOF) return 0;
    } while (c == ' ' || c == '\t' || c == '\n' || c == '\r');

    if (c == '{' || c == '}' || c == '[' || c == ']' || c == ':' || c == ',') {
        tokenBuf[0] = (char)c;
        tokenBuf[1] = '\0';
        return 1;
    }

    if (c == '"') {
        /* Read a string token */
        tokenBuf[0] = (char)c;
        pos = 1;
        while (pos < tokenBufSize - 1) {
            c = fgetc(fp);
            if (c == EOF) break;
            if (c == '\\' && pos < tokenBufSize - 2) {
                tokenBuf[pos++] = (char)c;
                c = fgetc(fp);
                if (c == EOF) break;
                tokenBuf[pos++] = (char)c;
            } else {
                tokenBuf[pos++] = (char)c;
                if (c == '"') break;
            }
        }
        tokenBuf[pos] = '\0';
        return 1;
    }

    /* Number or true/false/null */
    tokenBuf[0] = (char)c;
    pos = 1;
    while (pos < tokenBufSize - 1) {
        c = fgetc(fp);
        if (c == EOF || c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
            c == ',' || c == '}' || c == ']') {
            if (c != EOF) ungetc(c, fp);
            break;
        }
        tokenBuf[pos++] = (char)c;
    }
    tokenBuf[pos] = '\0';
    return 1;
}

static void m12_json_read_string_content(const char* quoted, char* out, size_t outSize) {
    size_t src = 0, dst = 0;
    if (!quoted || quoted[0] != '"') {
        m12_copy_string(out, outSize, "");
        return;
    }
    src = 1;
    while (src < strlen(quoted) && dst < outSize - 1) {
        if (quoted[src] == '\\' && src + 1 < strlen(quoted)) {
            ++src;
            switch (quoted[src]) {
                case 'n': out[dst++] = '\n'; break;
                case 'r': out[dst++] = '\r'; break;
                case 't': out[dst++] = '\t'; break;
                case '\\': out[dst++] = '\\'; break;
                case '"': out[dst++] = '"'; break;
                default: out[dst++] = quoted[src]; break;
            }
        } else if (quoted[src] == '"') {
            break;
        } else {
            out[dst++] = quoted[src];
        }
        ++src;
    }
    out[dst] = '\0';
}

static int m12_manifest_path_is_valid(const char* path, size_t cap) {
    size_t i;
    if (!path) {
        return 0;
    }
    if (strlen(path) >= cap) {
        return 0;
    }
    for (i = 0U; path[i] != '\0'; ++i) {
        unsigned char ch = (unsigned char)path[i];
        if (ch < 32U || ch == 127U) {
            return 0;
        }
    }
    return 1;
}

/* ── M12_Config_ImportJSON ─────────────────────────────────────────────
 * Deserializes settings from a JSON file at importPath into config.
 * Returns 1 on success, 0 on failure (file not found, parse error).
 * ───────────────────────────────────────────────────────────────────── */
int M12_Config_ImportJSON(M12_Config* config, const char* importPath) {
    M12_Config parsed;
    M12_Config* destination = config;
    char pathBuf[FSP_PATH_MAX];
    const char* path;
    FILE* fp;
    char token[256];
    char key[128];
    int gi;
    int root_closed = 0;

    if (!config) {
        return 0;
    }

    /* Keep malformed or truncated settings files from partially mutating
     * the caller's live configuration. Commit only after a full root object. */
    parsed = *config;
    config = &parsed;

    if (!importPath || importPath[0] == '\0') {
        m12_default_export_path(pathBuf, sizeof(pathBuf));
        path = pathBuf;
    } else {
        path = importPath;
    }

    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }

    /* Read opening brace */
    if (!m12_json_next_token(fp, token, sizeof(token)) || strcmp(token, "{") != 0) {
        fclose(fp);
        return 0;
    }

    /* Parse JSON object — read key-value pairs */
    while (m12_json_next_token(fp, token, sizeof(token))) {
        if (strcmp(token, "}") == 0) {
            root_closed = 1;
            break;  /* End of object */
        }
        if (strcmp(token, ",") == 0) {
            continue;  /* Skip comma, read next key */
        }
        if (token[0] != '"') {
            /* Unexpected token */
            fclose(fp);
            return 0;
        }

        /* Extract key name from quoted string */
        {
            size_t i = 0;
            size_t src = 1;
            while (src < strlen(token) - 1 && i < sizeof(key) - 1) {
                if (token[src] == '\\' && src + 1 < strlen(token) - 1) {
                    ++src;
                }
                if (token[src] == '"') {
                    break;
                }
                key[i++] = token[src++];
            }
            key[i] = '\0';
        }

        /* Expect colon */
        if (!m12_json_next_token(fp, token, sizeof(token)) || strcmp(token, ":") != 0) {
            fclose(fp);
            return 0;
        }

        /* Read value token */
        if (!m12_json_next_token(fp, token, sizeof(token))) {
            fclose(fp);
            return 0;
        }

        /* ── Match key and assign value ── */
        #define SET_INT(K, field) \
            if (strcmp(key, K) == 0) { \
                config->field = m12_parse_int(token, config->field); \
                continue; \
            }
        #define SET_BOOL(K, field) \
            if (strcmp(key, K) == 0) { \
                if (strcmp(token, "true") == 0) config->field = 1; \
                else if (strcmp(token, "false") == 0) config->field = 0; \
                else config->field = m12_parse_int(token, config->field) ? 1 : 0; \
                continue; \
            }
        #define SET_STRING(K, field, size) \
            if (strcmp(key, K) == 0) { \
                char tmp_[size]; \
                m12_json_read_string_content(token, tmp_, sizeof(tmp_)); \
                m12_copy_string(config->field, sizeof(config->field), tmp_); \
                continue; \
            }

        SET_INT("language_index", languageIndex)
        SET_INT("language_explicit", languageExplicit)
        SET_INT("csb_amiga35_language_index", csbAmiga35LanguageIndex)
        SET_INT("graphics_index", graphicsIndex)
        SET_INT("renderer_backend_index", rendererBackendIndex)
        SET_INT("window_mode_index", windowModeIndex)
        SET_INT("scale_mode_index", scaleModeIndex)
        SET_INT("display_aspect_mode", displayAspectMode)
        SET_INT("integer_scaling", integerScaling)
        SET_INT("scaling_filter_index", scalingFilterIndex)
        SET_INT("vsync_index", vsyncIndex)
        SET_INT("wasd_movement_enabled", wasdMovementEnabled)
        SET_INT("input_mode_index", inputModeIndex)
        SET_INT("touch_controls_index", touchControlsIndex)
        SET_INT("movement_mode_index", movementModeIndex)
        SET_INT("viewport_style_index", viewportStyleIndex)
        SET_INT("debug_overlay_index", debugOverlayIndex)
        SET_INT("developer_gates_index", developerGatesIndex)
        SET_INT("window_width", windowWidth)
        SET_INT("window_height", windowHeight)
        SET_INT("audio_master_volume", audioMasterVolume)
        SET_INT("audio_music_volume", audioMusicVolume)
        SET_INT("audio_sfx_volume", audioSfxVolume)
        SET_BOOL("audio_muted", audioMuted)
        SET_INT("display_brightness", displayBrightness)
        SET_INT("font_scale", fontScale)
        SET_BOOL("high_contrast", highContrast)
        SET_INT("colorblind_mode", colorblindMode)
        SET_BOOL("auto_pause", autoPause)
        SET_INT("control_scheme", controlSchemeIndex)
        SET_INT("theme_index", themeIndex)
        SET_INT("bg_animation_preset", bgAnimationPreset)
        SET_INT("dm1_v2_scale_percent", dm1V2ScalePercent)
        SET_BOOL("dm1_v2_smoothing_enabled", dm1V2SmoothingEnabled)
        SET_BOOL("dm1_v2_dynamic_lighting_enabled", dm1V2DynamicLightingEnabled)
        SET_BOOL("dm1_v2_accessibility_touch_enabled", dm1V2AccessibilityTouchEnabled)
        SET_BOOL("dm1_v2_aspect_mode", dm1V2AspectMode)
        SET_BOOL("dm1_v2_smooth_turn_pan_enabled", dm1V2SmoothTurnPanEnabled)
        SET_BOOL("dm1_v2_crt_scanlines_enabled", dm1V2CrtScanlinesEnabled)
        SET_INT("dm1_v2_crt_scanline_strength", dm1V2CrtScanlineStrength)
        SET_BOOL("dm1_v2_palette_correction_enabled", dm1V2PaletteCorrectionEnabled)
        SET_INT("dm1_v2_palette_gamma", dm1V2PaletteGamma)
        SET_INT("dm1_v2_palette_brightness", dm1V2PaletteBrightness)
        SET_INT("dm1_v2_palette_contrast", dm1V2PaletteContrast)
        SET_BOOL("dm1_v2_dither_cleanup_enabled", dm1V2DitherCleanupEnabled)
        SET_BOOL("dm1_v2_sharpening_enabled", dm1V2SharpeningEnabled)
        SET_INT("dm1_v2_sharpening_strength", dm1V2SharpeningStrength)
        SET_BOOL("dm1_v2_phosphor_persistence_enabled", dm1V2PhosphorPersistenceEnabled)
        SET_INT("dm1_v2_phosphor_decay", dm1V2PhosphorDecay)
        SET_INT("dm1_v2_color_preset", dm1V2ColorPreset)
        SET_BOOL("dm1_v2_pixel_grid_enabled", dm1V2PixelGridEnabled)
        SET_INT("dm1_v2_pixel_grid_intensity", dm1V2PixelGridIntensity)
        SET_BOOL("dm1_v2_motion_blur_enabled", dm1V2MotionBlurEnabled)
        SET_INT("dm1_v2_motion_blur_strength", dm1V2MotionBlurStrength)
        SET_INT("csb_v2_scale_percent", csbV2ScalePercent)
        SET_BOOL("csb_v2_bilinear_enabled", csbV2BilinearEnabled)
        SET_BOOL("csb_v2_crt_scanlines_enabled", csbV2CrtScanlinesEnabled)
        SET_INT("csb_v2_crt_scanline_strength", csbV2CrtScanlineStrength)
        SET_BOOL("csb_v2_palette_correction_enabled", csbV2PaletteCorrectionEnabled)
        SET_BOOL("csb_v2_dither_cleanup_enabled", csbV2DitherCleanupEnabled)
        SET_INT("theron_v2_scale_percent", theronV2ScalePercent)
        SET_BOOL("theron_v2_bilinear_enabled", theronV2BilinearEnabled)
        SET_BOOL("theron_v2_crt_scanlines_enabled", theronV2CrtScanlinesEnabled)
        SET_INT("theron_v2_crt_scanline_strength", theronV2CrtScanlineStrength)
        SET_BOOL("theron_v2_palette_correction_enabled", theronV2PaletteCorrectionEnabled)
        SET_BOOL("theron_v2_dither_cleanup_enabled", theronV2DitherCleanupEnabled)
        SET_INT("game_speed_multiplier", gameSpeedMultiplier)
        SET_BOOL("minimap_enabled", minimapEnabled)
        SET_INT("minimap_size", minimapSize)
        SET_INT("minimap_corner", minimapCorner)
        SET_BOOL("auto_map_enabled", autoMapEnabled)
        SET_BOOL("combat_log_enabled", combatLogEnabled)
        SET_INT("combat_log_max_lines", combatLogMaxLines)
        SET_INT("soundtrack_mode", soundtrackMode)
        SET_BOOL("ambient_enabled", ambientEnabled)
        SET_INT("ambient_volume", ambientVolume)
        SET_INT("ui_scale", uiScale)
        SET_STRING("unicode_font_path", unicodeFontPath, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_BOOL("quick_resume_enabled", quickResumeEnabled)
        SET_STRING("unicode_font_path", unicodeFontPath, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_STRING("artpack_path", artpackPath, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_BOOL("retroachievements_enabled", retroAchievementsEnabled)
        SET_BOOL("retroachievements_hardcore", retroAchievementsHardcore)
        SET_STRING("retroachievements_username", retroAchievementsUsername, sizeof(config->retroAchievementsUsername))
        SET_STRING("retroachievements_token", retroAchievementsToken, sizeof(config->retroAchievementsToken))
        SET_STRING("retroachievements_endpoint", retroAchievementsEndpoint, sizeof(config->retroAchievementsEndpoint))
        SET_INT("session_timer_index", sessionTimerIndex)
        SET_BOOL("streamer_mode", streamerMode)
        SET_BOOL("cloud_sync_enabled", cloudSyncEnabled)
        SET_INT("cloud_sync_policy", cloudSyncPolicy)
        SET_STRING("cloud_sync_dir", cloudSyncDir, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_STRING("artpack_path", artpackPath, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_STRING("custom_music_path", customMusicPath, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_STRING("custom_dungeon_path", customDungeonPath, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_STRING("screenshot_path", screenshotPath, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_STRING("data_dir", dataDir, M12_CONFIG_DATA_DIR_CAPACITY)
        SET_STRING("last_save_path", lastSavePath, M12_CONFIG_LAST_SAVE_PATH_CAPACITY)

        /* Handle game_options array */
        if (strcmp(key, "game_options") == 0) {
            if (strcmp(token, "[") != 0) {
                /* Skip to matching ] */
                int depth = 1;
                while (depth > 0 && m12_json_next_token(fp, token, sizeof(token))) {
                    if (strcmp(token, "[") == 0) depth++;
                    else if (strcmp(token, "]") == 0) depth--;
                }
                continue;
            }
            gi = 0;
            while (m12_json_next_token(fp, token, sizeof(token))) {
                char t2[256];
                if (strcmp(token, "]") == 0) {
                    break;
                }
                if (strcmp(token, ",") == 0) {
                    continue;
                }
                if (strcmp(token, "{") != 0) {
                    fclose(fp);
                    return 0;
                }

                /* Parse game object */
                while (m12_json_next_token(fp, t2, sizeof(t2))) {
                    if (strcmp(t2, "}") == 0) break;
                    if (strcmp(t2, ",") == 0) continue;
                    if (t2[0] != '"') {
                        /* Skip */
                        if (!m12_json_next_token(fp, token, sizeof(token))) break;
                        if (!m12_json_next_token(fp, token, sizeof(token))) break; /* colon + value */
                        continue;
                    }
                    /* Extract field name */
                    {
                        size_t ki = 0, si = 1;
                        while (si < strlen(t2) - 1 && ki < sizeof(key) - 1) {
                            if (t2[si] == '\\' && si + 1 < strlen(t2) - 1) ++si;
                            if (t2[si] == '"') break;
                            key[ki++] = t2[si++];
                        }
                        key[ki] = '\0';
                    }
                    /* Expect : */
                    if (!m12_json_next_token(fp, t2, sizeof(t2)) || strcmp(t2, ":") != 0) break;
                    /* Read value */
                    if (!m12_json_next_token(fp, t2, sizeof(t2))) break;

                    if (gi < M12_CONFIG_GAME_COUNT) {
                        if (strcmp(key, "use_patch") == 0) {
                            config->gameUsePatch[gi] = m12_parse_int(t2, config->gameUsePatch[gi]);
                        } else if (strcmp(key, "architecture_index") == 0) {
                            config->gameArchitectureIndex[gi] = m12_parse_int(t2, config->gameArchitectureIndex[gi]);
                        } else if (strcmp(key, "version_index") == 0) {
                            config->gameVersionIndex[gi] = m12_parse_int(t2, config->gameVersionIndex[gi]);
                        } else if (strcmp(key, "version_id") == 0) {
                            char versionId[M12_CONFIG_VERSION_ID_CAPACITY];
                            m12_json_read_string_content(t2, versionId,
                                                         sizeof(versionId));
                            m12_copy_string(config->gameVersionId[gi],
                                            sizeof(config->gameVersionId[gi]),
                                            versionId);
                        } else if (strcmp(key, "language_index") == 0) {
                            config->gameLanguageIndex[gi] = m12_parse_int(t2, config->gameLanguageIndex[gi]);
                        } else if (strcmp(key, "cheats_enabled") == 0) {
                            config->gameCheatsEnabled[gi] = m12_parse_int(t2, config->gameCheatsEnabled[gi]);
                        } else if (strcmp(key, "god_mode") == 0) {
                            config->gameGodMode[gi] = m12_parse_int(t2, config->gameGodMode[gi]) ? 1 : 0;
                        } else if (strcmp(key, "infinite_mana") == 0) {
                            config->gameInfiniteMana[gi] = m12_parse_int(t2, config->gameInfiniteMana[gi]) ? 1 : 0;
                        } else if (strcmp(key, "infinite_stamina") == 0) {
                            config->gameInfiniteStamina[gi] = m12_parse_int(t2, config->gameInfiniteStamina[gi]) ? 1 : 0;
                        } else if (strcmp(key, "speed") == 0) {
                            config->gameSpeed[gi] = m12_parse_int(t2, config->gameSpeed[gi]);
                        } else if (strcmp(key, "aspect_ratio") == 0) {
                            config->gameAspectRatio[gi] = m12_parse_int(t2, config->gameAspectRatio[gi]);
                        } else if (strcmp(key, "resolution") == 0) {
                            config->gameResolution[gi] = m12_parse_int(t2, config->gameResolution[gi]);
                        }
                    }
                }
                if (strcmp(t2, "}") != 0) {
                    fclose(fp);
                    return 0;
                }
                ++gi;
            }
            continue;
        }

        #undef SET_INT
        #undef SET_BOOL
        #undef SET_STRING

        (void)0; /* placeholder to absorb the defines */
    }

    if (!root_closed || m12_json_next_token(fp, token, sizeof(token))) {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    *destination = parsed;
    return 1;
}

/* Get the default export/import path */
const char* M12_Config_GetExportPath(void) {
    static char pathBuf[FSP_PATH_MAX];
    m12_default_export_path(pathBuf, sizeof(pathBuf));
    return pathBuf;
}

int M12_Config_ExportSaveManifestJSON(const M12_Config* config, const char* exportPath) {
    char pathBuf[FSP_PATH_MAX];
    char tmpPathBuf[FSP_PATH_MAX + 16];
    const char* path;
    FILE* fp;
    int gi;
    int exportsQuickResume;

    if (!config) {
        return 0;
    }
    if (!exportPath || exportPath[0] == '\0') {
        m12_default_save_export_path(pathBuf, sizeof(pathBuf));
        path = pathBuf;
    } else {
        path = exportPath;
    }
    if (!m12_manifest_path_is_valid(path, FSP_PATH_MAX)) {
        return 0;
    }
    /* A default configuration can have the preference enabled before any
     * save exists. Do not emit a self-contradictory manifest that advertises
     * Quick Resume while exporting an empty last_save_path. */
    exportsQuickResume = config->quickResumeEnabled &&
        config->lastSavePath[0] != '\0' &&
        m12_manifest_path_is_valid(config->lastSavePath,
                                   sizeof(config->lastSavePath));
    {
        char parentDir[FSP_PATH_MAX];
        if (FSP_ParentDir(parentDir, sizeof(parentDir), path)) {
            if (!FSP_CreateDirectoryRecursive(parentDir)) {
                return 0;
            }
        }
    }
    snprintf(tmpPathBuf, sizeof(tmpPathBuf), "%s.tmp", path);
    fp = fopen(tmpPathBuf, "wb");
    if (!fp) {
        return 0;
    }
    fprintf(fp, "{\n");
    fprintf(fp, "  \"version\": \"1.0\",\n");
    fprintf(fp, "  \"type\": \"firestaff-launcher-save-export-manifest\",\n");
    fprintf(fp, "  \"scope\": \"launcher-known-save-paths\",\n");
    fprintf(fp, "  \"runtime_save_bytes_included\": 0,\n");
    fprintf(fp, "  \"quick_resume_enabled\": %d,\n", exportsQuickResume ? 1 : 0);
    fprintf(fp, "  \"last_save_path\": ");
    m12_json_write_string(fp, config->lastSavePath);
    fprintf(fp, ",\n  \"data_dir\": ");
    m12_json_write_string(fp, config->dataDir);
    fprintf(fp, ",\n  \"game_options\": [\n");
    for (gi = 0; gi < M12_CONFIG_GAME_COUNT; ++gi) {
        fprintf(fp, "    {\"version_index\": %d, \"language_index\": %d}%s\n",
                config->gameVersionIndex[gi],
                config->gameLanguageIndex[gi],
                gi + 1 < M12_CONFIG_GAME_COUNT ? "," : "");
    }
    fprintf(fp, "  ]\n");
    fprintf(fp, "}\n");
    if (fclose(fp) != 0) {
        remove(tmpPathBuf);
        return 0;
    }
    if (!FSP_ReplaceFile(tmpPathBuf, path)) {
        remove(tmpPathBuf);
        return 0;
    }
    return 1;
}

int M12_Config_ImportSaveManifestJSON(M12_Config* config, const char* importPath) {
    char pathBuf[FSP_PATH_MAX];
    const char* path;
    FILE* fp;
    char token[256];
    char key[128];
    char manifestType[96];
    char importedLastSave[M12_CONFIG_LAST_SAVE_PATH_CAPACITY];
    int importedQuickResume;
    int sawType = 0;
    int sawLastSave = 0;

    if (!config) {
        return 0;
    }
    if (!importPath || importPath[0] == '\0') {
        m12_default_save_export_path(pathBuf, sizeof(pathBuf));
        path = pathBuf;
    } else {
        path = importPath;
    }
    if (!m12_manifest_path_is_valid(path, FSP_PATH_MAX)) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (!m12_json_next_token(fp, token, sizeof(token)) || strcmp(token, "{") != 0) {
        fclose(fp);
        return 0;
    }

    manifestType[0] = '\0';
    importedQuickResume = config->quickResumeEnabled ? 1 : 0;
    importedLastSave[0] = '\0';

    while (m12_json_next_token(fp, token, sizeof(token))) {
        if (strcmp(token, "}") == 0) {
            break;
        }
        if (strcmp(token, ",") == 0) {
            continue;
        }
        if (token[0] != '"') {
            fclose(fp);
            return 0;
        }
        {
            size_t i = 0U;
            size_t src = 1U;
            while (src < strlen(token) - 1U && i < sizeof(key) - 1U) {
                if (token[src] == '\\' && src + 1U < strlen(token) - 1U) {
                    ++src;
                }
                if (token[src] == '"') {
                    break;
                }
                key[i++] = token[src++];
            }
            key[i] = '\0';
        }
        if (!m12_json_next_token(fp, token, sizeof(token)) || strcmp(token, ":") != 0) {
            fclose(fp);
            return 0;
        }
        if (!m12_json_next_token(fp, token, sizeof(token))) {
            fclose(fp);
            return 0;
        }
        if (strcmp(key, "type") == 0) {
            m12_json_read_string_content(token, manifestType, sizeof(manifestType));
            sawType = 1;
        } else if (strcmp(key, "quick_resume_enabled") == 0) {
            importedQuickResume = m12_parse_int(token, importedQuickResume) ? 1 : 0;
        } else if (strcmp(key, "last_save_path") == 0) {
            m12_json_read_string_content(token, importedLastSave, sizeof(importedLastSave));
            sawLastSave = 1;
        } else if (strcmp(token, "{") == 0 || strcmp(token, "[") == 0) {
            char openToken[2];
            char closeToken[2];
            int depth = 1;
            openToken[0] = token[0];
            openToken[1] = '\0';
            closeToken[0] = token[0] == '{' ? '}' : ']';
            closeToken[1] = '\0';
            while (depth > 0 && m12_json_next_token(fp, token, sizeof(token))) {
                if (strcmp(token, openToken) == 0) {
                    ++depth;
                } else if (strcmp(token, closeToken) == 0) {
                    --depth;
                }
            }
            if (depth != 0) {
                fclose(fp);
                return 0;
            }
        }
    }
    fclose(fp);

    /* A launcher with no resumable save exports an intentionally empty
     * last_save_path.  It must round-trip: require a safe path only when one
     * is present, and require one when Quick Resume is actually enabled. */
    if (!sawType ||
        strcmp(manifestType, "firestaff-launcher-save-export-manifest") != 0 ||
        !sawLastSave ||
        (importedQuickResume && importedLastSave[0] == '\0') ||
        (importedLastSave[0] != '\0' &&
         !m12_manifest_path_is_valid(importedLastSave,
                                     sizeof(importedLastSave)))) {
        return 0;
    }
    config->quickResumeEnabled = importedQuickResume ? 1 : 0;
    m12_copy_string(config->lastSavePath, sizeof(config->lastSavePath), importedLastSave);
    return 1;
}

const char* M12_Config_GetSaveExportPath(void) {
    static char pathBuf[FSP_PATH_MAX];
    m12_default_save_export_path(pathBuf, sizeof(pathBuf));
    return pathBuf;
}
